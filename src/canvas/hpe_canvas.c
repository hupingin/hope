/* Hope UI Engine - HTML canvas 2D surface (v0.27), see hpe_canvas.h */
#include "canvas/hpe_canvas.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "base/hpe_util.h"
#include "canvas/hpe_canvas_internal.h"

/* node -> surface registry; surfaces are owned here, not by the DOM node */
typedef struct CanvasEntry {
    HpeDomNode *node;
    HpeCanvas *surface;
} CanvasEntry;

static CanvasEntry *g_entries = NULL;
static size_t g_count = 0, g_cap = 0;
static void (*g_invalidate)(void) = NULL;

/**
 * @brief 注册画布内容变更回调 / Register the canvas-content-changed callback
 *
 * @param[in]     fn 变更回调函数，无参数 / The change callback, invoked with no arguments
 *
 * @note 回调保存在全局变量 `g_invalidate`，由 hpe_canvas_notify 触发 / Stored in the global `g_invalidate` and fired by hpe_canvas_notify
 *
 * @see hpe_canvas_notify
 */
void hpe_canvas_set_invalidate(void (*fn)(void))
{
    g_invalidate = fn;
}

/**
 * @brief 触发已注册的重绘回调（若有）/ Fire the registered repaint callback, if any
 *
 * @note 内部辅助函数，仅当 `g_invalidate` 非空时调用 / Internal helper; calls `g_invalidate` only when it is non-NULL
 */
static void canvas_invalidate(void)
{
    if (g_invalidate)
        g_invalidate();
}

/**
 * @brief 通知画布内容已变更 / Notify that canvas content changed
 *
 * @note 转发到 hpe_canvas_set_invalidate 注册的回调 / Forwards to the callback registered by hpe_canvas_set_invalidate
 *
 * @see hpe_canvas_set_invalidate
 */
void hpe_canvas_notify(void)
{
    canvas_invalidate();
}
/* ---- registry ---- */


/**
 * @brief 查询节点是否已注册绘制表面（不创建）/ Query whether a node already has a registered surface without creating one
 *
 * @param[in]     node 要查询的 DOM 节点 / DOM node to look up
 *
 * @return 对应绘制表面；`node` 为 `NULL` 或未注册时返回 `NULL` / The matching surface, or `NULL` when `node` is `NULL` or unregistered
 *
 * @see hpe_canvas_get
 */

HpeCanvas *hpe_canvas_find(const HpeDomNode *node)
{
    size_t i = 0;
    if (!node)
        return NULL;
    for (i = 0; i < g_count; i++)
        if (g_entries[i].node == node)
            return g_entries[i].surface;
    return NULL;
}

/**
 * @brief 把绘制表面重置为初始绘制状态 / Reset a surface to its initial drawing state
 *
 * @details 填充与描边色置黑、`line_width` 置 1、`global_alpha` 置 1，并把仿射矩阵置为单位矩阵（`a=d=1`，其余 0）/ Fill and stroke become black, `line_width` 1, `global_alpha` 1, and the affine matrix is set to identity (`a=d=1`, the rest 0)
 *
 * @param[out]    c 待初始化的绘制表面 / Surface to initialise
 *
 * @note 仅设置状态字段，不分配像素缓冲 / Only sets the state fields; it does not allocate the pixel buffer
 */
static void canvas_init_state(HpeCanvas *c)
{
    c->fill_style = hpe_rgb(0, 0, 0);
    c->stroke_style = hpe_rgb(0, 0, 0);
    c->fill_paint.kind = HPE_CANVAS_PAINT_COLOR;
    c->fill_paint.color = c->fill_style;
    c->stroke_paint.kind = HPE_CANVAS_PAINT_COLOR;
    c->stroke_paint.color = c->stroke_style;
    c->line_width = 1.0f;
    c->global_alpha = 1.0f;
    c->miter_limit = HPE_CANVAS_MITER_LIMIT;
    c->line_cap = HPE_CANVAS_CAP_BUTT;
    c->line_join = HPE_CANVAS_JOIN_MITER;
    c->font_size = 10.0f;
    c->font_weight = HPE_CANVAS_NORMAL_WEIGHT;
    c->font_family = HPE_FONT_SANS;
    c->text_align = HPE_CANVAS_ALIGN_START;
    c->text_baseline = HPE_CANVAS_BASELINE_ALPHABETIC;
    c->a = 1.0f;
    c->d = 1.0f;
}

/**
 * @brief 读取节点数值属性并夹取到 [1,4096] / Read a numeric node attribute clamped to [1,4096]
 *
 * @param[in]     node 被查询的 DOM 节点 / DOM node to read from
 * @param[in]     name 属性名，如 `width`/`height` / Attribute name such as `width` or `height`
 * @param[in]     fallback 属性缺失或为空时返回的兜底值 / Value returned when the attribute is missing or empty
 *
 * @return 夹取后的整数尺寸 / The clamped integer size
 *
 * @note 非正数被抬到 1，超过 4096 被压到 4096 / Non-positive values are raised to 1 and values above 4096 are lowered to 4096
 */
static int canvas_attr_size(const HpeDomNode *node, const char *name, int fallback)
{
    const char *v = hpe_dom_attr(node, name);
    int n = 0;
    if (!v || !v[0])
        return fallback;
    n = atoi(v);
    if (n < 1)
        n = 1;
    if (n > HPE_CANVAS_DIM_MAX)
        n = HPE_CANVAS_DIM_MAX;
    return n;
}

/**
 * @brief 取得（或按需创建）`<canvas>` 节点的绘制表面 / Get (or lazily create) the drawing surface of a `<canvas>` node
 *
 * @details 首次访问时按节点的 `width`/`height` 属性（默认 300x150，上限 4096）创建 32bpp 离屏缓冲并注册到全局表 / On first access it creates a 32bpp offscreen buffer sized from the node's `width`/`height` attributes (default 300x150, clamped to 4096) and registers it in the global table
 *
 * @param[in,out] node `<canvas>` DOM 节点 / A `<canvas>` DOM node
 *
 * @return 绘制表面指针；非 canvas 节点或 `node` 为 `NULL` 时返回 `NULL` / The surface, or `NULL` when `node` is `NULL` or not a `<canvas>`
 *
 * @note 表面由本模块拥有，不作为 DOM 节点的一部分 / The surface is owned by this module, not by the DOM node
 */
HpeCanvas *hpe_canvas_get(HpeDomNode *node)
{
    HpeCanvas *c = NULL;
    int w = 0, h = 0;
    if (!node || !node->tag || strcmp(node->tag, "canvas"))
        return NULL;
    c = hpe_canvas_find(node);
    if (c)
        return c;
    w = canvas_attr_size(node, "width", HPE_CANVAS_DEFAULT_W);
    h = canvas_attr_size(node, "height", HPE_CANVAS_DEFAULT_H);
    c = (HpeCanvas *)hpe_calloc(1, sizeof(*c));
    canvas_init_state(c);
    hpe_pixmap_init(&c->pm, w, h);
    hpe_pixmap_clear(&c->pm, hpe_rgba(0, 0, 0, 0));
    if (g_count == g_cap) {
        g_entries = (CanvasEntry *)hpe_grow(g_entries, &g_cap,
                                            g_count + 1, sizeof(CanvasEntry));
    }
    g_entries[g_count].node = node;
    g_entries[g_count].surface = c;
    g_count++;
    return c;
}

/**
 * @brief 释放全部画布表面并清空注册表 / Free every canvas surface and clear the registry
 *
 * @details 逐个释放每个表面的像素缓冲与结构体，再释放注册表数组并把计数清零 / Frees each surface's pixmap and struct, then frees the registry array and resets the counters
 *
 * @note 引擎销毁或加载新文档时调用 / Called when the engine is destroyed or a new document loads
 */
void hpe_canvas_shutdown(void)
{
    size_t i = 0;
    for (i = 0; i < g_count; i++) {
        hpe_pixmap_free(&g_entries[i].surface->pm);
        hpe_free(g_entries[i].surface);
    }
    hpe_free(g_entries);
    g_entries = NULL;
    g_count = g_cap = 0;
    hpe_canvas_paint_shutdown();
}

/**
 * @brief 把画布像素清为完全透明 / Clear the canvas pixels to fully transparent
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 *
 * @note `c` 为 `NULL` 时无操作 / No-op when `c` is `NULL`
 */
void hpe_canvas_clear(HpeCanvas *c)
{
    if (c)
        hpe_pixmap_clear(&c->pm, hpe_rgba(0, 0, 0, 0));
}
/* ---- float helpers ---- */


/**
 * @brief 求四个 float 的最小值 / Return the minimum of four floats
 *
 * @param[in]     a 第一个操作数 / First operand
 * @param[in]     b 第二个操作数 / Second operand
 * @param[in]     c2 第三个操作数 / Third operand
 * @param[in]     d 第四个操作数 / Fourth operand
 *
 * @return 四个参数中的最小值 / The smallest of the four values
 */

static float min4f(float a, float b, float c2, float d)
{
    float m = a;
    if (b < m) m = b;
    if (c2 < m) m = c2;
    if (d < m) m = d;
    return m;
}

/**
 * @brief 求四个 float 的最大值 / Return the maximum of four floats
 *
 * @param[in]     a 第一个操作数 / First operand
 * @param[in]     b 第二个操作数 / Second operand
 * @param[in]     c2 第三个操作数 / Third operand
 * @param[in]     d 第四个操作数 / Fourth operand
 *
 * @return 四个参数中的最大值 / The largest of the four values
 */
static float max4f(float a, float b, float c2, float d)
{
    float m = a;
    if (b > m) m = b;
    if (c2 > m) m = c2;
    if (d > m) m = d;
    return m;
}
/* ---- pixel helpers ---- */


/**
 * @brief 按 source-over 混合写入一个像素 / Blend and write one pixel using source-over
 *
 * @details 源 alpha 为 0 直接返回；目标透明或源不透明时直接覆盖，否则做 8 位 source-over 混合 / Returns immediately when the source alpha is 0; a transparent destination or an opaque source is overwritten directly, otherwise an 8-bit source-over blend is applied
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 设备空间 X 像素坐标 / X pixel in device space
 * @param[in]     y 设备空间 Y 像素坐标 / Y pixel in device space
 * @param[in]     col 要写入的颜色 / Colour to write
 *
 * @note 越界坐标被忽略 / Out-of-bounds coordinates are ignored
 */

void hpe_canvas_put_pixel(HpeCanvas *c, int x, int y, HpeColor col)
{
    uint32_t src = 0, dst = 0, sr = 0, sa = 0, dr = 0, da = 0, out = 0;
    unsigned r = 0, g = 0, b = 0, a = 0;
    if (x < 0 || y < 0 || x >= c->pm.width || y >= c->pm.height)
        return;
    if (col.a == 0)
        return;
    src = ((uint32_t)col.a << 24) | ((uint32_t)col.r << 16) |
          ((uint32_t)col.g << 8) | (uint32_t)col.b;
    dst = c->pm.pixels[(size_t)y * (size_t)c->pm.width + (size_t)x];
    if (col.a == HPE_CHANNEL_MAX || ((dst >> 24) & 0xff) == 0) {
        c->pm.pixels[(size_t)y * (size_t)c->pm.width + (size_t)x] = src;
        return;
    }
    sa = (src >> 24) & 0xff;
    da = (dst >> 24) & 0xff;
    a = sa + da * (HPE_CHANNEL_MAX - sa) / HPE_CHANNEL_MAX;
    if (a == 0) {
        c->pm.pixels[(size_t)y * (size_t)c->pm.width + (size_t)x] = 0;
        return;
    }
    sr = (src >> 16) & 0xff;
    dr = (dst >> 16) & 0xff;
    r = (sr * sa + dr * da * (HPE_CHANNEL_MAX - sa) / HPE_CHANNEL_MAX) / a;
    sr = (src >> 8) & 0xff;
    dr = (dst >> 8) & 0xff;
    g = (sr * sa + dr * da * (HPE_CHANNEL_MAX - sa) / HPE_CHANNEL_MAX) / a;
    sr = src & 0xff;
    dr = dst & 0xff;
    b = (sr * sa + dr * da * (HPE_CHANNEL_MAX - sa) / HPE_CHANNEL_MAX) / a;
    out = (a << 24) | (r << 16) | (g << 8) | b;
    c->pm.pixels[(size_t)y * (size_t)c->pm.width + (size_t)x] = out;
}

/**
 * @brief 用当前仿射矩阵变换一个点 / Transform one point by the current affine matrix
 *
 * @details `ox = a*x + c*y + e`，`oy = b*x + d*y + f` / `ox = a*x + c*y + e`, `oy = b*x + d*y + f`
 *
 * @param[in]     c 绘制表面 / The drawing surface
 * @param[in]     x 用户空间 X 坐标 / X in user space
 * @param[in]     y 用户空间 Y 坐标 / Y in user space
 * @param[out]    ox 变换后的设备 X 坐标 / Transformed X in device space
 * @param[out]    oy 变换后的设备 Y 坐标 / Transformed Y in device space
 */
void hpe_canvas_tf(HpeCanvas *c, float x, float y, float *ox, float *oy)
{
    *ox = c->a * x + c->c * y + c->e;
    *oy = c->b * x + c->d * y + c->f;
}

/**
 * @brief 求当前矩阵的逆矩阵 / Invert the current matrix
 *
 * @param[in]     c 绘制表面 / The drawing surface
 * @param[out]    ia 逆矩阵 a / Inverse a
 * @param[out]    ib 逆矩阵 b / Inverse b
 * @param[out]    ic 逆矩阵 c / Inverse c
 * @param[out]    id 逆矩阵 d / Inverse d
 * @param[out]    ie 逆矩阵 e / Inverse e
 * @param[out]    iff 逆矩阵 f / Inverse f
 *
 * @return 可逆返回 0，退化返回 -1 / 0 when invertible, -1 when degenerate
 *
 * @note 退化判定阈值见 HPE_CANVAS_DET_EPS / The degeneracy threshold is HPE_CANVAS_DET_EPS
 */
int hpe_canvas_inverse(HpeCanvas *c, float *ia, float *ib, float *ic, float *id, float *ie,
                       float *iff)
{
    float det = 0;
    if (!c)
        return -1;
    det = c->a * c->d - c->b * c->c;
    if (fabsf(det) < HPE_CANVAS_DET_EPS)
        return -1;
    *ia = c->d / det;
    *ib = -c->b / det;
    *ic = -c->c / det;
    *id = c->a / det;
    *ie = (c->c * c->f - c->d * c->e) / det;
    *iff = (c->b * c->e - c->a * c->f) / det;
    return 0;
}

/**
 * @brief 按 global_alpha 缩放颜色的 alpha / Scale a colour's alpha by global_alpha
 *
 * @param[in]     c 绘制表面 / The drawing surface
 * @param[in]     col 待调制的颜色 / Colour to modulate
 *
 * @return 调制后的颜色 / The modulated colour
 *
 * @note `global_alpha` 为 1 时原样返回 / Returned unchanged when `global_alpha` is 1
 */
HpeColor hpe_canvas_modulate(const HpeCanvas *c, HpeColor col)
{
    if (c->global_alpha < 1.0f) {
        col.a = (uint8_t)(col.a * c->global_alpha);
    }
    return col;
}
/* ---- scan conversion helpers (v0.34) ---- */

/* 一行扫描线上的一个交点：位置与边的方向（向下 +1、向上 -1）/ One crossing of a scanline:
 * the x position and the edge direction (+1 downwards, -1 upwards). */
typedef struct CanvasCross {
    float x;
    int dir;
} CanvasCross;

/**
 * @brief 按 x 升序插入排序交点 / Sort crossings by ascending x with insertion sort
 *
 * @param[in,out] xs 交点数组 / Crossing array
 * @param[in]     n 交点个数 / Number of crossings
 *
 * @note 每行交点通常很少，插入排序比通用快排更快 / Scanlines hold few crossings, so insertion sort wins
 */
static void cross_sort(CanvasCross *xs, int n)
{
    int i = 0, j = 0;
    for (i = 1; i < n; i++) {
        CanvasCross key = xs[i];
        j = i - 1;
        while (j >= 0 && xs[j].x > key.x) {
            xs[j + 1] = xs[j];
            j--;
        }
        xs[j + 1] = key;
    }
}

/**
 * @brief 把当前路径的全部点变换到设备空间 / Transform every point of the current path into device space
 *
 * @param[in]     c 绘制表面 / The drawing surface
 * @param[out]    xs 设备空间 X 数组，容量 HPE_CANVAS_PATH_MAX / Device-space X array
 * @param[out]    ys 设备空间 Y 数组，容量 HPE_CANVAS_PATH_MAX / Device-space Y array
 */
static void path_to_device(HpeCanvas *c, float *xs, float *ys)
{
    int i = 0;
    for (i = 0; i < c->path_count; i++)
        hpe_canvas_tf(c, c->path[i].x, c->path[i].y, &xs[i], &ys[i]);
}

/**
 * @brief 由 `move` 标记求每个点所属子路径的首点下标 / Derive the first point index of each subpath
 *
 * @param[in]     c 绘制表面 / The drawing surface
 * @param[out]    starts 每个点的子路径首点下标 / Subpath start index per point
 *
 * @note 首点自身指向自己 / The first point points at itself
 */
static void path_starts(const HpeCanvas *c, int *starts)
{
    int i = 0;
    starts[0] = 0;
    for (i = 1; i < c->path_count; i++)
        starts[i] = c->path[i].move ? i : starts[i - 1];
}

/**
 * @brief 求某点在子路径内的后继点下标（末点回绕到首点）/ Successor index inside a subpath
 *
 * @param[in] starts 子路径首点下标表 / Subpath start table
 * @param[in] n 点数 / Point count
 * @param[in] i 当前点下标 / Current point index
 *
 * @return 后继点下标；子路径末点返回其首点（填充隐式闭合）/ Successor index; a subpath end wraps to
 *         its first point (fill closes subpaths implicitly)
 */
static int succ_of(const int *starts, int n, int i)
{
    if (i + 1 < n && starts[i + 1] != i + 1)
        return i + 1;
    return starts[i];
}

/**
 * @brief 收集一条扫描线与全部路径边的交点 / Collect the crossings of one scanline with every edge
 *
 * @param[in]     xs 设备空间 X 数组 / Device-space X array
 * @param[in]     ys 设备空间 Y 数组 / Device-space Y array
 * @param[in]     starts 子路径首点下标表 / Subpath start table
 * @param[in]     n 点数 / Point count
 * @param[in]     ty 扫描线中心 Y / Scanline centre Y
 * @param[out]    out 交点输出数组 / Crossing output array
 * @param[in]     cap 输出容量 / Output capacity
 *
 * @return 实际交点个数 / The number of crossings written
 *
 * @note 水平边不产生交点 / Horizontal edges produce no crossing
 */
static int collect_crossings(const float *xs, const float *ys, const int *starts, int n,
                             float ty, CanvasCross *out, int cap)
{
    int i = 0, got = 0, j = 0;
    for (i = 0; i < n; i++) {
        j = succ_of(starts, n, i);
        if (j == i)
            continue;
        if ((ys[i] <= ty && ys[j] > ty) || (ys[j] <= ty && ys[i] > ty)) {
            if (got < cap) {
                out[got].x = xs[i] + (xs[j] - xs[i]) * (ty - ys[i]) / (ys[j] - ys[i]);
                out[got].dir = ys[j] > ys[i] ? 1 : -1;
                got++;
            }
        }
    }
    return got;
}

/**
 * @brief 填充一条水平游程 / Fill one horizontal run
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x0 起始 X（含）/ First X, inclusive
 * @param[in]     x1 终止 X（不含）/ End X, exclusive
 * @param[in]     y 行号 / Row index
 * @param[in]     paint 填充来源 / Paint source
 *
 * @note 纯色来源只调制一次 alpha，渐变/图案逐像素采样 / A solid source is modulated once; gradients and
 *       patterns sample per pixel
 */
static void fill_run(HpeCanvas *c, int x0, int x1, int y, const HpeCanvasPaint *paint)
{
    int x = 0;
    HpeColor flat = {0};
    int solid = paint->kind == HPE_CANVAS_PAINT_COLOR;
    if (solid)
        flat = hpe_canvas_modulate(c, paint->color);
    for (x = x0; x < x1; x++) {
        if (solid)
            hpe_canvas_put_pixel(c, x, y, flat);
        else
            hpe_canvas_put_pixel(c, x, y,
                                 hpe_canvas_paint_at(c, paint, (float)x + 0.5f, (float)y + 0.5f));
    }
}

/**
 * @brief 按填充规则扫描填充一组子路径 / Scan-fill a set of subpaths with a fill rule
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     xs 设备空间 X 数组 / Device-space X array
 * @param[in]     ys 设备空间 Y 数组 / Device-space Y array
 * @param[in]     starts 子路径首点下标表 / Subpath start table
 * @param[in]     n 点数 / Point count
 * @param[in]     paint 填充来源 / Paint source
 * @param[in]     evenodd 非 0 用 even-odd / Non-zero selects even-odd
 *
 * @note 所有子路径合并求环绕数，符合规范 / All subpaths share one winding computation, per spec
 */
static void scan_fill(HpeCanvas *c, const float *xs, const float *ys, const int *starts, int n,
                      const HpeCanvasPaint *paint, int evenodd)
{
    CanvasCross cr[HPE_CANVAS_PATH_MAX] = {0};
    float miny = 0, maxy = 0;
    int i = 0, y = 0, ymin = 0, ymax = 0, k = 0;
    if (n < 3 || !c->pm.pixels)
        return;
    miny = ys[0];
    maxy = ys[0];
    for (i = 1; i < n; i++) {
        if (ys[i] < miny) miny = ys[i];
        if (ys[i] > maxy) maxy = ys[i];
    }
    ymin = (int)floorf(miny);
    ymax = (int)ceilf(maxy);
    for (y = ymin; y <= ymax; y++) {
        int nc = collect_crossings(xs, ys, starts, n, (float)y + 0.5f, cr, n);
        int wind = 0;
        cross_sort(cr, nc);
        for (k = 0; k < nc; k++) {
            wind += evenodd ? 1 : cr[k].dir;
            if (k + 1 >= nc)
                break;
            if (evenodd ? (wind & 1) : (wind != 0)) {
                int xa = (int)ceilf(cr[k].x);
                int xb = (int)ceilf(cr[k + 1].x);
                fill_run(c, xa, xb, y, paint);
            }
        }
    }
}
/* ---- rectangles ---- */

/**
 * @brief 以填充来源填充一个矩形 / Fill a rectangle with the current fill source
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 左边界（用户空间）/ Left edge in user space
 * @param[in]     y 上边界（用户空间）/ Top edge in user space
 * @param[in]     w 宽度 / Width
 * @param[in]     h 高度 / Height
 *
 * @note 四角经当前变换后按多边形扫描填充 / The corners are transformed and scan-filled as a polygon
 */
void hpe_canvas_fill_rect(HpeCanvas *c, float x, float y, float w, float h)
{
    float xs[4] = {0}, ys[4] = {0};
    int starts[4] = {0, 0, 0, 0};
    if (!c || w <= 0.0f || h <= 0.0f)
        return;
    hpe_canvas_tf(c, x, y, &xs[0], &ys[0]);
    hpe_canvas_tf(c, x + w, y, &xs[1], &ys[1]);
    hpe_canvas_tf(c, x + w, y + h, &xs[2], &ys[2]);
    hpe_canvas_tf(c, x, y + h, &xs[3], &ys[3]);
    scan_fill(c, xs, ys, starts, 4, &c->fill_paint, 1);
}

/**
 * @brief 把凸四边形像素直接清为透明 / Erase a convex quad to transparent
 *
 * @details 与扫描填充相同的走法，但直接写 0 并跳过混合 / The same scanline walk as the filler, but writes 0
 *          directly and bypasses blending
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x0 角点 0 的 X / Corner 0 X
 * @param[in]     y0 角点 0 的 Y / Corner 0 Y
 * @param[in]     x1 角点 1 的 X / Corner 1 X
 * @param[in]     y1 角点 1 的 Y / Corner 1 Y
 * @param[in]     x2 角点 2 的 X / Corner 2 X
 * @param[in]     y2 角点 2 的 Y / Corner 2 Y
 * @param[in]     x3 角点 3 的 X / Corner 3 X
 * @param[in]     y3 角点 3 的 Y / Corner 3 Y
 *
 * @note 角点必须为设备空间并按环形顺序给出 / Corners must be in device space and in ring order
 */
static void canvas_erase_quad(HpeCanvas *c, float x0, float y0, float x1, float y1,
                              float x2, float y2, float x3, float y3)
{
    int ymin = 0, ymax = 0, y = 0, x = 0, xa = 0, xb = 0;
    float ey[4] = {y0, y1, y2, y3};
    float ex[4] = {x0, x1, x2, x3};
    ymin = (int)floorf(min4f(y0, y1, y2, y3));
    ymax = (int)ceilf(max4f(y0, y1, y2, y3));
    for (y = ymin; y <= ymax; y++) {
        float ty = (float)y + 0.5f, xs[2] = {0};
        int nx = 0, i = 0;
        for (i = 0; i < 4; i++) {
            int j = (i + 1) & 3;
            if ((ey[i] <= ty && ey[j] > ty) || (ey[j] <= ty && ey[i] > ty)) {
                if (nx < 2)
                    xs[nx++] = ex[i] + (ex[j] - ex[i]) * (ty - ey[i]) / (ey[j] - ey[i]);
            }
        }
        if (nx < 2)
            continue;
        xa = (int)ceilf(xs[0] < xs[1] ? xs[0] : xs[1]);
        xb = (int)ceilf(xs[0] < xs[1] ? xs[1] : xs[0]);
        for (x = xa; x < xb; x++)
            if (x >= 0 && y >= 0 && x < c->pm.width && y < c->pm.height)
                c->pm.pixels[(size_t)y * (size_t)c->pm.width + (size_t)x] = 0;
    }
}

/**
 * @brief 清除（置透明）一个矩形区域 / Clear a rectangle to transparent
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 左边界（用户空间）/ Left edge in user space
 * @param[in]     y 上边界（用户空间）/ Top edge in user space
 * @param[in]     w 宽度 / Width
 * @param[in]     h 高度 / Height
 *
 * @note `c` 为 `NULL`、`w` 或 `h` 非正时直接返回 / Returns when `c` is NULL or `w`/`h` is non-positive
 */
void hpe_canvas_clear_rect(HpeCanvas *c, float x, float y, float w, float h)
{
    float ax = 0, ay = 0, bx = 0, by = 0, cx2 = 0, cy2 = 0, dx = 0, dy = 0;
    if (!c || w <= 0.0f || h <= 0.0f)
        return;
    hpe_canvas_tf(c, x, y, &ax, &ay);
    hpe_canvas_tf(c, x + w, y, &bx, &by);
    hpe_canvas_tf(c, x + w, y + h, &cx2, &cy2);
    hpe_canvas_tf(c, x, y + h, &dx, &dy);
    canvas_erase_quad(c, ax, ay, bx, by, cx2, cy2, dx, dy);
}

/**
 * @brief 在设备空间填充一个圆盘 / Fill a disc in device space
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     cx 圆心 X / Centre X
 * @param[in]     cy 圆心 Y / Centre Y
 * @param[in]     r 半径 / Radius
 * @param[in]     paint 填充来源 / Paint source
 *
 * @note 圆周按半径取步数细分，最多 HPE_CANVAS_ARC_STEPS_MAX 段 / The circle is tessellated by radius, capped at
 *       HPE_CANVAS_ARC_STEPS_MAX segments
 */
static void fill_disc(HpeCanvas *c, float cx, float cy, float r, const HpeCanvasPaint *paint)
{
    float xs[HPE_CANVAS_ARC_STEPS_MAX] = {0}, ys[HPE_CANVAS_ARC_STEPS_MAX] = {0};
    int n = (int)(r * 2.0f) + 8, i = 0;
    if (r <= 0.0f)
        return;
    if (n > HPE_CANVAS_ARC_STEPS_MAX) n = HPE_CANVAS_ARC_STEPS_MAX;
    if (n < 8) n = 8;
    for (i = 0; i < n; i++) {
        float ang = 2.0f * (float)M_PI * (float)i / (float)n;
        xs[i] = cx + r * cosf(ang);
        ys[i] = cy + r * sinf(ang);
    }
    hpe_canvas_fill_poly(c, xs, ys, n, paint);
}

/**
 * @brief 在设备空间填充任意多边形 / Fill an arbitrary polygon in device space
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     xs 顶点 X 数组 / Vertex X array
 * @param[in]     ys 顶点 Y 数组 / Vertex Y array
 * @param[in]     n 顶点数 / Vertex count
 * @param[in]     paint 填充来源 / Paint source
 *
 * @note 单子路径按 even-odd 填充；少于 3 个顶点不绘制 / A single subpath filled even-odd; nothing for fewer than 3 vertices
 */
void hpe_canvas_fill_poly(HpeCanvas *c, const float *xs, const float *ys, int n,
                          const HpeCanvasPaint *paint)
{
    int starts[HPE_CANVAS_PATH_MAX] = {0};
    int i = 0;
    if (!c || !xs || !ys || n < 3 || n > HPE_CANVAS_PATH_MAX)
        return;
    for (i = 0; i < n; i++)
        starts[i] = 0; /* 全部点同属一个子路径 / every point belongs to one subpath */
    scan_fill(c, xs, ys, starts, n, paint, 1);
}
/* ---- stroking ---- */

/**
 * @brief 画一段带端点样式的线段 / Draw one segment with the requested caps
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     ax 起点 X（设备空间）/ Start X in device space
 * @param[in]     ay 起点 Y（设备空间）/ Start Y in device space
 * @param[in]     bx 终点 X（设备空间）/ End X in device space
 * @param[in]     by 终点 Y（设备空间）/ End Y in device space
 * @param[in]     h 半线宽 / Half the line width
 * @param[in]     cap0 起点端点样式 / Cap style at the start
 * @param[in]     cap1 终点端点样式 / Cap style at the end
 * @param[in]     paint 描边来源 / Paint source
 *
 * @note 方形端点沿切向延长半线宽，圆形端点补圆盘 / A square cap extends by half the width, a round cap adds a disc
 */
static void stroke_seg(HpeCanvas *c, float ax, float ay, float bx, float by, float h, int cap0,
                       int cap1, const HpeCanvasPaint *paint)
{
    float dx = bx - ax, dy = by - ay, len = 0, nx = 0, ny = 0;
    float qx[4] = {0}, qy[4] = {0};
    len = sqrtf(dx * dx + dy * dy);
    if (len < HPE_CANVAS_EPS) {
        fill_disc(c, ax, ay, h, paint);
        return;
    }
    dx /= len;
    dy /= len;
    nx = -dy * h;
    ny = dx * h;
    if (cap0 == HPE_CANVAS_CAP_SQUARE) {
        ax -= dx * h;
        ay -= dy * h;
    }
    if (cap1 == HPE_CANVAS_CAP_SQUARE) {
        bx += dx * h;
        by += dy * h;
    }
    qx[0] = ax + nx; qy[0] = ay + ny;
    qx[1] = bx + nx; qy[1] = by + ny;
    qx[2] = bx - nx; qy[2] = by - ny;
    qx[3] = ax - nx; qy[3] = ay - ny;
    hpe_canvas_fill_poly(c, qx, qy, 4, paint);
    if (cap0 == HPE_CANVAS_CAP_ROUND) fill_disc(c, ax, ay, h, paint);
    if (cap1 == HPE_CANVAS_CAP_ROUND) fill_disc(c, bx, by, h, paint);
}

/**
 * @brief 在一个顶点补一侧的连接填充 / Fill one side of a vertex joint
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     px 顶点 X / Vertex X
 * @param[in]     py 顶点 Y / Vertex Y
 * @param[in]     n0x 入射边法线 X / Normal of the incoming edge, X
 * @param[in]     n0y 入射边法线 Y / Normal of the incoming edge, Y
 * @param[in]     n1x 出射边法线 X / Normal of the outgoing edge, X
 * @param[in]     n1y 出射边法线 Y / Normal of the outgoing edge, Y
 * @param[in]     h 半线宽 / Half the line width
 * @param[in]     s 侧向（+1 / -1）/ Side selector (+1 / -1)
 * @param[in]     paint 描边来源 / Paint source
 *
 * @note 先补 bevel 三角形，miter 时再在允许范围内加尖角 / Fills the bevel triangle first, then adds a miter tip
 *       when the limit allows it
 */
static void join_side(HpeCanvas *c, float px, float py, float n0x, float n0y, float n1x,
                      float n1y, float h, float s, const HpeCanvasPaint *paint)
{
    float ax = px + n0x * h * s, ay = py + n0y * h * s;
    float bx = px + n1x * h * s, by = py + n1y * h * s;
    float tx[3] = {0}, ty[3] = {0};
    float mx = 0, my = 0, ml = 0, cs = 0;
    tx[0] = px; ty[0] = py;
    tx[1] = ax; ty[1] = ay;
    tx[2] = bx; ty[2] = by;
    hpe_canvas_fill_poly(c, tx, ty, 3, paint);
    if (c->line_join != HPE_CANVAS_JOIN_MITER)
        return;
    mx = (n0x + n1x) * s;
    my = (n0y + n1y) * s;
    ml = sqrtf(mx * mx + my * my);
    if (ml < HPE_CANVAS_MITER_EPS)
        return;
    cs = (mx * n0x * s + my * n0y * s) / ml;
    if (cs < HPE_CANVAS_MITER_EPS || 1.0f / cs > c->miter_limit)
        return;
    tx[0] = ax; ty[0] = ay;
    tx[1] = px + mx / ml * h / cs; ty[1] = py + my / ml * h / cs;
    tx[2] = bx; ty[2] = by;
    hpe_canvas_fill_poly(c, tx, ty, 3, paint);
}

/**
 * @brief 在一个顶点按 lineJoin 补连接 / Join two segments at a vertex per `lineJoin`
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     px 顶点 X / Vertex X
 * @param[in]     py 顶点 Y / Vertex Y
 * @param[in]     d0x 入射方向 X / Incoming direction X
 * @param[in]     d0y 入射方向 Y / Incoming direction Y
 * @param[in]     d1x 出射方向 X / Outgoing direction X
 * @param[in]     d1y 出射方向 Y / Outgoing direction Y
 * @param[in]     h 半线宽 / Half the line width
 * @param[in]     paint 描边来源 / Paint source
 *
 * @note round 用圆盘，bevel/miter 两侧各补三角形 / A round join uses a disc, bevel and miter fill both sides
 */
static void stroke_join(HpeCanvas *c, float px, float py, float d0x, float d0y, float d1x,
                        float d1y, float h, const HpeCanvasPaint *paint)
{
    float n0x = -d0y, n0y = d0x, n1x = -d1y, n1y = d1x;
    if (c->line_join == HPE_CANVAS_JOIN_ROUND) {
        fill_disc(c, px, py, h, paint);
        return;
    }
    join_side(c, px, py, n0x, n0y, n1x, n1y, h, 1.0f, paint);
    join_side(c, px, py, n0x, n0y, n1x, n1y, h, -1.0f, paint);
}

/**
 * @brief dash 游程状态 / Dash run state
 *
 * @note 跨线段保持，使虚线段在拐点处连续 / Kept across segments so dashes stay continuous
 */
typedef struct DashState {
    int idx;   /* 当前段下标 / Current dash index */
    int on;    /* 非 0 表示正在绘制实段 / Non-zero while drawing an "on" run */
    float left; /* 当前段剩余长度 / Remaining length in the current dash */
} DashState;

/**
 * @brief 初始化 dash 状态（计入 lineDashOffset）/ Initialise dash state including `lineDashOffset`
 *
 * @param[in]     c 绘制表面 / The drawing surface
 * @param[out]    ds 待初始化的状态 / State to initialise
 *
 * @note 总长非正或段数为 0 时限位到安全值 / Degenerate patterns are clamped to a safe state
 */
static void dash_init(const HpeCanvas *c, DashState *ds)
{
    float total = 0, off = 0;
    int i = 0;
    ds->idx = 0;
    ds->on = 1;
    ds->left = 0;
    if (c->dash_count <= 0)
        return;
    for (i = 0; i < c->dash_count; i++)
        total += c->dash[i] > 0.0f ? c->dash[i] : 0.0f;
    if (total <= 0.0f)
        return;
    off = fmodf(c->dash_offset, total);
    if (off < 0.0f)
        off += total;
    ds->left = c->dash[0] > 0.0f ? c->dash[0] : 1.0f;
    while (off > 0.0f && c->dash_count > 0) {
        if (off < ds->left) {
            ds->left -= off;
            off = 0.0f;
        } else {
            off -= ds->left;
            ds->idx = (ds->idx + 1) % c->dash_count;
            ds->on = !ds->on;
            ds->left = c->dash[ds->idx] > 0.0f ? c->dash[ds->idx] : 1.0f;
        }
    }
}

/**
 * @brief 按 dash 模式描边一条线段并推进状态 / Stroke one segment honouring dashes and advance the state
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in,out] x0 起点 X（设备空间，会被推进）/ Start X in device space, advanced in place
 * @param[in,out] y0 起点 Y（设备空间，会被推进）/ Start Y in device space, advanced in place
 * @param[in]     x1 终点 X / End X
 * @param[in]     y1 终点 Y / End Y
 * @param[in]     h 半线宽 / Half the line width
 * @param[in]     paint 描边来源 / Paint source
 * @param[in,out] ds dash 状态 / Dash state
 *
 * @note 实段两端使用当前 lineCap / "On" runs use the current `lineCap` at both ends
 */
static void dash_seg(HpeCanvas *c, float *x0, float *y0, float x1, float y1, float h,
                     const HpeCanvasPaint *paint, DashState *ds)
{
    float dx = x1 - *x0, dy = y1 - *y0, len = 0, ux = 0, uy = 0, done = 0;
    len = sqrtf(dx * dx + dy * dy);
    if (len < HPE_CANVAS_EPS)
        return;
    ux = dx / len;
    uy = dy / len;
    while (done < len) {
        float step = 0, ex = 0, ey = 0;
        if (ds->left <= HPE_CANVAS_EPS) {
            ds->idx = (ds->idx + 1) % c->dash_count;
            ds->on = !ds->on;
            ds->left = c->dash[ds->idx] > 0.0f ? c->dash[ds->idx] : 1.0f;
        }
        step = ds->left < (len - done) ? ds->left : (len - done);
        ex = *x0 + ux * step;
        ey = *y0 + uy * step;
        if (ds->on)
            stroke_seg(c, *x0, *y0, ex, ey, h, c->line_cap, c->line_cap, paint);
        *x0 = ex;
        *y0 = ey;
        ds->left -= step;
        done += step;
    }
}

/**
 * @brief 描边一条设备空间的折线 / Stroke one polyline in device space
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     xs 顶点 X 数组 / Vertex X array
 * @param[in]     ys 顶点 Y 数组 / Vertex Y array
 * @param[in]     s 首点下标 / First vertex index
 * @param[in]     e 末点下标（含）/ Last vertex index, inclusive
 * @param[in]     closed 非 0 表示闭合 / Non-zero closes the polyline
 * @param[in]     h 半线宽 / Half the line width
 * @param[in]     paint 描边来源 / Paint source
 *
 * @note 有 dash 时按 dash 游程切段，否则逐段描边并在内部顶点补连接 / With dashes the polyline is cut into runs,
 *       otherwise each segment is drawn and interior vertices are joined
 */
static void stroke_polyline(HpeCanvas *c, const float *xs, const float *ys, int s, int e, int closed,
                            float h, const HpeCanvasPaint *paint)
{
    DashState ds = {0};
    float x = 0, y = 0;
    int i = 0, n = e - s + 1;
    if (n < 2)
        return;
    if (c->dash_count > 0) {
        dash_init(c, &ds);
        for (i = s; i < e + closed; i++) {
            int j = (i + 1 > e) ? s : i + 1;
            x = xs[i];
            y = ys[i];
            dash_seg(c, &x, &y, xs[j], ys[j], h, paint, &ds);
        }
        return;
    }
    for (i = s; i < e; i++) {
        int cap0 = (i == s && !closed) ? c->line_cap : HPE_CANVAS_CAP_BUTT;
        int cap1 = (i + 1 == e && !closed) ? c->line_cap : HPE_CANVAS_CAP_BUTT;
        stroke_seg(c, xs[i], ys[i], xs[i + 1], ys[i + 1], h, cap0, cap1, paint);
    }
    if (closed)
        stroke_seg(c, xs[e], ys[e], xs[s], ys[s], h, HPE_CANVAS_CAP_BUTT,
                   HPE_CANVAS_CAP_BUTT, paint);
    for (i = s + 1; i <= (closed ? e : e - 1); i++) {
        float d0x = xs[i] - xs[i - 1], d0y = ys[i] - ys[i - 1];
        float d1x = xs[i + 1 > e ? s : i + 1] - xs[i];
        float d1y = ys[i + 1 > e ? s : i + 1] - ys[i];
        float l0 = sqrtf(d0x * d0x + d0y * d0y), l1 = sqrtf(d1x * d1x + d1y * d1y);
        if (l0 < HPE_CANVAS_EPS || l1 < HPE_CANVAS_EPS)
            continue;
        stroke_join(c, xs[i], ys[i], d0x / l0, d0y / l0, d1x / l1, d1y / l1, h, paint);
    }
}

/**
 * @brief 以当前描边来源描边一个矩形 / Stroke a rectangle with the current stroke source
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 左边界（用户空间）/ Left edge in user space
 * @param[in]     y 上边界（用户空间）/ Top edge in user space
 * @param[in]     w 宽度 / Width
 * @param[in]     h 高度 / Height
 *
 * @note 半线宽按当前矩阵的平均缩放折算 / The half width is scaled by the average scale of the current matrix
 */
void hpe_canvas_stroke_rect(HpeCanvas *c, float x, float y, float w, float h)
{
    float xs[4] = {0}, ys[4] = {0}, half = 0;
    if (!c)
        return;
    hpe_canvas_tf(c, x, y, &xs[0], &ys[0]);
    hpe_canvas_tf(c, x + w, y, &xs[1], &ys[1]);
    hpe_canvas_tf(c, x + w, y + h, &xs[2], &ys[2]);
    hpe_canvas_tf(c, x, y + h, &xs[3], &ys[3]);
    half = 0.5f * c->line_width * sqrtf(fabsf(c->a * c->d - c->b * c->c));
    if (half <= 0.0f)
        return;
    stroke_polyline(c, xs, ys, 0, 3, 1, half, &c->stroke_paint);
}
/* ---- paths ---- */

/**
 * @brief 开始一条新路径 / Begin a new path
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 *
 * @note 清空路径点并把 `closed` 置 0 / Clears the path points and resets `closed` to 0
 */
void hpe_canvas_begin_path(HpeCanvas *c)
{
    if (c) {
        c->path_count = 0;
        c->closed = 0;
    }
}

/**
 * @brief 把当前子路径标记为闭合 / Mark the current subpath as closed
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 *
 * @note 路径为空时无操作 / No-op when the path is empty
 */
void hpe_canvas_close_path(HpeCanvas *c)
{
    if (c && c->path_count > 0)
        c->closed = 1;
}

/**
 * @brief 追加一个带 `move` 标记的路径起点 / Append a path point flagged as a new subpath start
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 新子路径起点 X（用户空间）/ New subpath start X in user space
 * @param[in]     y 新子路径起点 Y（用户空间）/ New subpath start Y in user space
 *
 * @note 路径点达到 HPE_CANVAS_PATH_MAX 时丢弃，并把 `closed` 置 0 / Dropped at HPE_CANVAS_PATH_MAX; `closed` resets to 0
 */
void hpe_canvas_move_to(HpeCanvas *c, float x, float y)
{
    if (!c || c->path_count >= HPE_CANVAS_PATH_MAX)
        return;
    c->path[c->path_count].x = x;
    c->path[c->path_count].y = y;
    c->path[c->path_count].move = 1;
    c->path_count++;
    c->closed = 0;
}

/**
 * @brief 追加一个路径点作为连线终点 / Append a path point as a line end
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 连线终点 X（用户空间）/ Line end X in user space
 * @param[in]     y 连线终点 Y（用户空间）/ Line end Y in user space
 *
 * @note 路径为空时退化为 hpe_canvas_move_to / Falls back to hpe_canvas_move_to when the path is empty
 */
void hpe_canvas_line_to(HpeCanvas *c, float x, float y)
{
    int i = 0;
    if (!c || c->path_count >= HPE_CANVAS_PATH_MAX)
        return;
    if (c->path_count == 0) {
        hpe_canvas_move_to(c, x, y);
        return;
    }
    i = c->path_count;
    c->path[i].x = x;
    c->path[i].y = y;
    c->path[i].move = 0;
    c->path_count++;
}

/**
 * @brief 把起止角之差规约为规范允许的扫掠角 / Normalise the start-to-end angle difference into a spec-legal sweep
 *
 * @details 按 WHATWG canvas 规范，一段弧的扫掠角绝对值永不超过 2π：`|a1-a0| >= 2π` 时整段退化为整圆（取 ±2π）；否则按绘制方向把差值补成同向的角。用一次 `fmodf` 求余替代反复增减 2π，避免角度量级大到 2π 小于一个 ULP 时浮点减法不再改变数值、`while` 永不退出。
 *          Per the WHATWG canvas spec an arc's sweep magnitude never exceeds 2π: when `|a1-a0| >= 2π` it degenerates to a full circle (±2π); otherwise the difference is folded into the drawing direction. A single `fmodf` replaces the repeated ±2π loop, which stops making progress once the angle is large enough that 2π is below one ULP.
 *
 * @param[in] a0 起始角（弧度）/ Start angle in radians
 * @param[in] a1 终止角（弧度）/ End angle in radians
 * @param[in] ccw 逆时针为 1、顺时针为 0 / 1 for counter-clockwise, 0 for clockwise
 *
 * @return 规约后的扫掠角，符号与绘制方向一致 / The normalised sweep, signed along the drawing direction
 *
 * @note 返回值恒落在 `[-2π, 2π]`；任何输入都不会触发循环 / The result always lies within `[-2π, 2π]`; no input can spin a loop
 *
 * @see hpe_canvas_arc
 */
static float canvas_arc_sweep(float a0, float a1, int ccw)
{
    float two_pi = 2.0f * (float)M_PI;
    float d = a1 - a0;
    if (!ccw) {
        if (d >= two_pi)
            return two_pi; /* whole circle / 整圆 */
        if (d >= 0.0f)
            return d;
        return two_pi - fmodf(-d, two_pi);
    }
    if (d <= -two_pi)
        return -two_pi; /* whole circle / 整圆 */
    if (d <= 0.0f)
        return d;
    return -(two_pi - fmodf(d, two_pi));
}

/**
 * @brief 把一段圆弧细分为路径点追加到当前路径 / Tessellate an arc into path points on the current path
 *
 * @details 先用 canvas_arc_sweep 把起止角之差规约到 `[-2π, 2π]`，再按弧长取步数（夹取到 3..128），每步用 cos/sin 采样一点；首点视路径状态用 move_to，其余用 line_to / The start-to-end difference is first normalised by canvas_arc_sweep, then steps are derived from arc length (clamped to 3..128) and each step samples one point; the first point uses move_to, the rest line_to
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 圆心 X（用户空间）/ Arc centre X in user space
 * @param[in]     y 圆心 Y（用户空间）/ Arc centre Y in user space
 * @param[in]     r 圆弧半径 / Arc radius
 * @param[in]     a0 起始角（弧度）/ Start angle in radians
 * @param[in]     a1 终止角（弧度）/ End angle in radians
 * @param[in]     ccw 逆时针为 1、顺时针为 0 / 1 for counter-clockwise, 0 for clockwise
 *
 * @note `c` 为 `NULL` 或 `r` 非正时直接返回 / Returns when `c` is NULL or `r` is non-positive
 */
void hpe_canvas_arc(HpeCanvas *c, float x, float y, float r, float a0, float a1, int ccw)
{
    float sweep = 0, steps = 0, t = 0, px = 0, py = 0, ang = 0;
    int i = 0, n = 0;
    if (!c || r <= 0.0f)
        return;
    sweep = canvas_arc_sweep(a0, a1, ccw);
    steps = fabsf(sweep) * r * 0.5f;
    n = (int)steps;
    if (n < 3) n = 3;
    if (n > HPE_CANVAS_ARC_STEPS_MAX) n = HPE_CANVAS_ARC_STEPS_MAX;
    for (i = 0; i <= n; i++) {
        t = (float)i / (float)n;
        ang = a0 + sweep * t;
        px = x + r * cosf(ang);
        py = y + r * sinf(ang);
        if (i == 0 && c->path_count == 0)
            hpe_canvas_move_to(c, px, py);
        else
            hpe_canvas_line_to(c, px, py);
    }
}

/**
 * @brief 追加一个矩形子路径 / Append a rectangle subpath
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 左上角 X / Left edge
 * @param[in]     y 左上角 Y / Top edge
 * @param[in]     w 宽度 / Width
 * @param[in]     h 高度 / Height
 *
 * @note 负宽高按规范翻转为正值方向 / Negative sizes are folded into positive extents per spec
 */
void hpe_canvas_rect(HpeCanvas *c, float x, float y, float w, float h)
{
    if (!c)
        return;
    if (w < 0.0f) { x += w; w = -w; }
    if (h < 0.0f) { y += h; h = -h; }
    hpe_canvas_move_to(c, x, y);
    hpe_canvas_line_to(c, x + w, y);
    hpe_canvas_line_to(c, x + w, y + h);
    hpe_canvas_line_to(c, x, y + h);
    c->closed = 1;
}

/**
 * @brief 追加一段三次贝塞尔曲线 / Append a cubic Bézier segment
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x1 控制点 1 X / First control point X
 * @param[in]     y1 控制点 1 Y / First control point Y
 * @param[in]     x2 控制点 2 X / Second control point X
 * @param[in]     y2 控制点 2 Y / Second control point Y
 * @param[in]     x 终点 X / End point X
 * @param[in]     y 终点 Y / End point Y
 *
 * @note 路径为空时以首控制点为起点（规范行为）/ An empty path starts at the first control point, as the spec does
 */
void hpe_canvas_bezier_to(HpeCanvas *c, float x1, float y1, float x2, float y2, float x, float y)
{
    float sx = 0, sy = 0, t = 0;
    int i = 0;
    if (!c)
        return;
    if (c->path_count == 0)
        hpe_canvas_move_to(c, x1, y1);
    sx = c->path[c->path_count - 1].x;
    sy = c->path[c->path_count - 1].y;
    for (i = 1; i <= HPE_CANVAS_CURVE_STEPS; i++) {
        float u = 0, px = 0, py = 0;
        t = (float)i / (float)HPE_CANVAS_CURVE_STEPS;
        u = 1.0f - t;
        px = u * u * u * sx + 3.0f * u * u * t * x1 + 3.0f * u * t * t * x2 + t * t * t * x;
        py = u * u * u * sy + 3.0f * u * u * t * y1 + 3.0f * u * t * t * y2 + t * t * t * y;
        hpe_canvas_line_to(c, px, py);
    }
}

/**
 * @brief 追加一段二次贝塞尔曲线 / Append a quadratic Bézier segment
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     cx 控制点 X / Control point X
 * @param[in]     cy 控制点 Y / Control point Y
 * @param[in]     x 终点 X / End point X
 * @param[in]     y 终点 Y / End point Y
 *
 * @note 升阶为三次曲线后转调 hpe_canvas_bezier_to / Promoted to a cubic and forwarded
 */
void hpe_canvas_quadratic_to(HpeCanvas *c, float cx, float cy, float x, float y)
{
    float sx = 0, sy = 0;
    if (!c)
        return;
    if (c->path_count == 0)
        hpe_canvas_move_to(c, cx, cy);
    sx = c->path[c->path_count - 1].x;
    sy = c->path[c->path_count - 1].y;
    hpe_canvas_bezier_to(c, sx + 2.0f / 3.0f * (cx - sx), sy + 2.0f / 3.0f * (cy - sy),
                         x + 2.0f / 3.0f * (cx - x), y + 2.0f / 3.0f * (cy - y), x, y);
}

/**
 * @brief 追加一段椭圆弧 / Append an elliptical arc
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 椭圆中心 X / Ellipse centre X
 * @param[in]     y 椭圆中心 Y / Ellipse centre Y
 * @param[in]     rx X 半径 / Radius along X
 * @param[in]     ry Y 半径 / Radius along Y
 * @param[in]     rot 椭圆轴旋转角（弧度）/ Axis rotation in radians
 * @param[in]     a0 起始角（弧度）/ Start angle
 * @param[in]     a1 终止角（弧度）/ End angle
 * @param[in]     ccw 逆时针为 1 / 1 for counter-clockwise
 *
 * @note 半径非正或 `c` 为空时直接返回；采样步数按平均半径与扫掠角推算 / Returns for a NULL surface or a
 *       non-positive radius; the step count follows the mean radius and the sweep
 */
void hpe_canvas_ellipse(HpeCanvas *c, float x, float y, float rx, float ry, float rot,
                        float a0, float a1, int ccw)
{
    float sweep = 0, mean = 0, cs = 0, sn = 0, t = 0;
    int i = 0, n = 0;
    if (!c || rx <= 0.0f || ry <= 0.0f)
        return;
    sweep = canvas_arc_sweep(a0, a1, ccw);
    mean = 0.5f * (rx + ry);
    n = (int)(fabsf(sweep) * mean * 0.5f);
    if (n < 3) n = 3;
    if (n > HPE_CANVAS_ARC_STEPS_MAX) n = HPE_CANVAS_ARC_STEPS_MAX;
    cs = cosf(rot);
    sn = sinf(rot);
    for (i = 0; i <= n; i++) {
        float ang = 0, ex = 0, ey = 0;
        t = (float)i / (float)n;
        ang = a0 + sweep * t;
        ex = rx * cosf(ang);
        ey = ry * sinf(ang);
        if (i == 0 && c->path_count == 0)
            hpe_canvas_move_to(c, x + ex * cs - ey * sn, y + ex * sn + ey * cs);
        else
            hpe_canvas_line_to(c, x + ex * cs - ey * sn, y + ex * sn + ey * cs);
    }
}

/**
 * @brief 求两直线交点（参数形式）/ Intersect two parametric lines
 *
 * @param[in]  ax 线 1 起点 X / Line 1 start X
 * @param[in]  ay 线 1 起点 Y / Line 1 start Y
 * @param[in]  bx 线 1 方向 X / Line 1 direction X
 * @param[in]  by 线 1 方向 Y / Line 1 direction Y
 * @param[in]  cx 线 2 起点 X / Line 2 start X
 * @param[in]  cy 线 2 起点 Y / Line 2 start Y
 * @param[in]  dx 线 2 方向 X / Line 2 direction X
 * @param[in]  dy 线 2 方向 Y / Line 2 direction Y
 * @param[out] ox 交点 X / Intersection X
 * @param[out] oy 交点 Y / Intersection Y
 *
 * @return 平行时返回 -1，否则 0 / -1 when parallel, 0 otherwise
 */
static int line_cross(float ax, float ay, float bx, float by, float cx, float cy, float dx,
                      float dy, float *ox, float *oy)
{
    float den = bx * dy - by * dx;
    float t = 0;
    if (fabsf(den) < HPE_CANVAS_DET_EPS)
        return -1;
    t = ((cx - ax) * dy - (cy - ay) * dx) / den;
    *ox = ax + bx * t;
    *oy = ay + by * t;
    return 0;
}

/**
 * @brief 用圆弧连接两条直线（`arcTo`）/ Connect two tangents with an arc (`arcTo`)
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x1 拐角 X / Corner X
 * @param[in]     y1 拐角 Y / Corner Y
 * @param[in]     x2 第二切点 X / Second tangent X
 * @param[in]     y2 第二切点 Y / Second tangent Y
 * @param[in]     r 圆角半径 / Corner radius
 *
 * @note 夹角退化（三点共线）或半径非正时退化为直线；路径为空时先 move 到拐角 / Degenerate or non-positive
 *       radius falls back to a straight line; an empty path first moves to the corner
 */
void hpe_canvas_arc_to(HpeCanvas *c, float x1, float y1, float x2, float y2, float r)
{
    float sx = 0, sy = 0, d0x = 0, d0y = 0, d1x = 0, d1y = 0, l0 = 0, l1 = 0, tan_half = 0;
    float dist = 0, p0x = 0, p0y = 0, p1x = 0, p1y = 0, cx = 0, cy = 0, a0 = 0, a1 = 0;
    if (!c)
        return;
    if (c->path_count == 0) {
        hpe_canvas_move_to(c, x1, y1);
        return;
    }
    sx = c->path[c->path_count - 1].x;
    sy = c->path[c->path_count - 1].y;
    d0x = x1 - sx; d0y = y1 - sy;
    d1x = x2 - x1; d1y = y2 - y1;
    l0 = sqrtf(d0x * d0x + d0y * d0y);
    l1 = sqrtf(d1x * d1x + d1y * d1y);
    if (r <= 0.0f || l0 < HPE_CANVAS_EPS || l1 < HPE_CANVAS_EPS) {
        hpe_canvas_line_to(c, x1, y1);
        return;
    }
    d0x /= l0; d0y /= l0; d1x /= l1; d1y /= l1;
    tan_half = sqrtf((1.0f - (d0x * d1x + d0y * d1y)) / (1.0f + (d0x * d1x + d0y * d1y)));
    if (tan_half < HPE_CANVAS_EPS) {
        hpe_canvas_line_to(c, x1, y1);
        return;
    }
    /* 切点到拐角的距离除以 tan(θ/2) 即圆角半径关系 / distance = r / tan(theta/2) */
    dist = r * tan_half;
    p0x = x1 - d0x * dist;
    p0y = y1 - d0y * dist;
    p1x = x1 + d1x * dist;
    p1y = y1 + d1y * dist;
    hpe_canvas_line_to(c, p0x, p0y);
    if (line_cross(p0x, p0y, -d0y, d0x, p1x, p1y, -d1y, d1x, &cx, &cy) != 0) {
        hpe_canvas_line_to(c, x1, y1);
        return;
    }
    a0 = atan2f(p0y - cy, p0x - cx);
    a1 = atan2f(p1y - cy, p1x - cx);
    hpe_canvas_arc(c, cx, cy, r, a0, a1, (d0x * d1y - d0y * d1x) < 0.0f);
}

/**
 * @brief 用当前填充来源填充全部子路径（非零环绕）/ Fill every subpath with the current fill source (non-zero)
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 *
 * @note 与 hpe_canvas_fill_path_rule(c, 0) 等价 / Equivalent to hpe_canvas_fill_path_rule(c, 0)
 */
void hpe_canvas_fill_path(HpeCanvas *c)
{
    hpe_canvas_fill_path_rule(c, 0);
}

/**
 * @brief 按填充规则填充当前路径 / Fill the current path with the requested rule
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     evenodd 非 0 用 even-odd，否则非零环绕 / Non-zero selects even-odd
 *
 * @note 少于 3 个路径点时不绘制 / Nothing is drawn with fewer than 3 path points
 */
void hpe_canvas_fill_path_rule(HpeCanvas *c, int evenodd)
{
    float xs[HPE_CANVAS_PATH_MAX] = {0}, ys[HPE_CANVAS_PATH_MAX] = {0};
    int starts[HPE_CANVAS_PATH_MAX] = {0};
    if (!c || c->path_count < 3)
        return;
    path_to_device(c, xs, ys);
    path_starts(c, starts);
    scan_fill(c, xs, ys, starts, c->path_count, &c->fill_paint, evenodd);
}

/**
 * @brief 用当前描边来源描边当前路径 / Stroke the current path with the current stroke source
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 *
 * @note 逐子路径描边，仅最后一段子路径受 `closed` 影响 / Each subpath is stroked; only the last one honours `closed`
 */
void hpe_canvas_stroke_path(HpeCanvas *c)
{
    float xs[HPE_CANVAS_PATH_MAX] = {0}, ys[HPE_CANVAS_PATH_MAX] = {0}, half = 0;
    int starts[HPE_CANVAS_PATH_MAX] = {0};
    int i = 0, s = 0;
    if (!c || c->path_count < 2)
        return;
    path_to_device(c, xs, ys);
    path_starts(c, starts);
    half = 0.5f * c->line_width * sqrtf(fabsf(c->a * c->d - c->b * c->c));
    if (half <= 0.0f)
        return;
    for (i = 1; i <= c->path_count; i++) {
        if (i == c->path_count || c->path[i].move) {
            int closed = (i == c->path_count) ? c->closed : 1;
            stroke_polyline(c, xs, ys, s, i - 1, closed, half, &c->stroke_paint);
            s = i;
        }
    }
}

/* ---- transform / state ---- */


/**
 * @brief 把仿射矩阵重置为单位矩阵 / Reset the affine matrix to identity
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 *
 * @note 置 `a=1`、`d=1`，`b`/`c`/`e`/`f` 归零 / Sets `a=1` and `d=1`, with `b`/`c`/`e`/`f` zeroed
 */

void hpe_canvas_reset_transform(HpeCanvas *c)
{
    if (!c)
        return;
    c->a = 1.0f; c->b = 0.0f; c->c = 0.0f;
    c->d = 1.0f; c->e = 0.0f; c->f = 0.0f;
}

/**
 * @brief 把当前绘制状态压入状态栈 / Push the current drawing state onto the state stack
 *
 * @details 保存 `fill_style`/`stroke_style`/`line_width`/`global_alpha` 及六元仿射矩阵 / Saves `fill_style`, `stroke_style`, `line_width`, `global_alpha` and the six affine components
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 *
 * @note 栈满（HPE_CANVAS_STACK_MAX）或 `c` 为 `NULL` 时无操作 / No-op when `c` is `NULL` or the stack is full (HPE_CANVAS_STACK_MAX)
 */
void hpe_canvas_save(HpeCanvas *c)
{
    int i = 0;
    if (!c || c->stack_count >= HPE_CANVAS_STACK_MAX)
        return;
    i = c->stack_count;
    c->stack[i].fill = c->fill_style;
    c->stack[i].stroke = c->stroke_style;
    c->stack[i].fill_paint = c->fill_paint;
    c->stack[i].stroke_paint = c->stroke_paint;
    c->stack[i].line_width = c->line_width;
    c->stack[i].alpha = c->global_alpha;
    c->stack[i].miter_limit = c->miter_limit;
    c->stack[i].dash_offset = c->dash_offset;
    c->stack[i].dash_count = c->dash_count;
    c->stack[i].line_cap = c->line_cap;
    c->stack[i].line_join = c->line_join;
    c->stack[i].font_size = c->font_size;
    c->stack[i].font_weight = c->font_weight;
    c->stack[i].font_family = c->font_family;
    c->stack[i].text_align = c->text_align;
    c->stack[i].text_baseline = c->text_baseline;
    memcpy(c->stack[i].dash, c->dash, sizeof(c->dash));
    c->stack[i].a = c->a; c->stack[i].b = c->b;
    c->stack[i].c = c->c; c->stack[i].d = c->d;
    c->stack[i].e = c->e; c->stack[i].f = c->f;
    c->stack_count++;
}

/**
 * @brief 从状态栈弹出并恢复绘制状态 / Pop and restore the drawing state from the state stack
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 *
 * @note 栈空或 `c` 为 `NULL` 时无操作 / No-op when `c` is `NULL` or the stack is empty
 */
void hpe_canvas_restore(HpeCanvas *c)
{
    int i = 0;
    if (!c || c->stack_count <= 0)
        return;
    i = --c->stack_count;
    c->fill_style = c->stack[i].fill;
    c->stroke_style = c->stack[i].stroke;
    c->fill_paint = c->stack[i].fill_paint;
    c->stroke_paint = c->stack[i].stroke_paint;
    c->line_width = c->stack[i].line_width;
    c->global_alpha = c->stack[i].alpha;
    c->miter_limit = c->stack[i].miter_limit;
    c->dash_offset = c->stack[i].dash_offset;
    c->dash_count = c->stack[i].dash_count;
    c->line_cap = c->stack[i].line_cap;
    c->line_join = c->stack[i].line_join;
    c->font_size = c->stack[i].font_size;
    c->font_weight = c->stack[i].font_weight;
    c->font_family = c->stack[i].font_family;
    c->text_align = c->stack[i].text_align;
    c->text_baseline = c->stack[i].text_baseline;
    memcpy(c->dash, c->stack[i].dash, sizeof(c->dash));
    c->a = c->stack[i].a; c->b = c->stack[i].b;
    c->c = c->stack[i].c; c->d = c->stack[i].d;
    c->e = c->stack[i].e; c->f = c->stack[i].f;
}

/**
 * @brief 把当前矩阵右乘一个仿射矩阵（`M = M * T`）/ Right-multiply the current matrix by an affine matrix (`M = M * T`)
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     a 矩阵分量 a（X 轴缩放/旋转）/ Matrix component a (X scale/rotation)
 * @param[in]     b 矩阵分量 b / Matrix component b
 * @param[in]     cc 矩阵分量 c / Matrix component c
 * @param[in]     d 矩阵分量 d（Y 轴缩放/旋转）/ Matrix component d (Y scale/rotation)
 * @param[in]     e 矩阵分量 e（X 平移）/ Matrix component e (X translation)
 * @param[in]     f 矩阵分量 f（Y 平移）/ Matrix component f (Y translation)
 *
 * @note 结果直接写回 `c` 的六个分量 / The result is written back into the six components of `c`
 */
static void canvas_mul(HpeCanvas *c, float a, float b, float cc, float d, float e, float f)
{
    float na = c->a * a + c->c * b;
    float nb = c->b * a + c->d * b;
    float nc = c->a * cc + c->c * d;
    float nd = c->b * cc + c->d * d;
    float ne = c->a * e + c->c * f + c->e;
    float nf = c->b * e + c->d * f + c->f;
    c->a = na; c->b = nb; c->c = nc; c->d = nd; c->e = ne; c->f = nf;
}

/**
 * @brief 在当前变换上叠加平移 / Concatenate a translation onto the current transform
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x X 方向平移量 / Translation along X
 * @param[in]     y Y 方向平移量 / Translation along Y
 *
 * @note 实质是右乘平移矩阵 / Implemented as a right-multiply by a translation matrix
 */
void hpe_canvas_translate(HpeCanvas *c, float x, float y)
{
    if (c)
        canvas_mul(c, 1, 0, 0, 1, x, y);
}

/**
 * @brief 在当前变换上叠加旋转 / Concatenate a rotation onto the current transform
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     rad 旋转角（弧度）/ Rotation angle in radians
 *
 * @note 用 cos/sin 构造旋转矩阵后右乘 / Builds a rotation matrix from cos/sin and right-multiplies
 */
void hpe_canvas_rotate(HpeCanvas *c, float rad)
{
    float co = cosf(rad), si = sinf(rad);
    if (c)
        canvas_mul(c, co, si, -si, co, 0, 0);
}

/**
 * @brief 在当前变换上叠加缩放 / Concatenate a scale onto the current transform
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x X 方向缩放系数 / Scale factor on X
 * @param[in]     y Y 方向缩放系数 / Scale factor on Y
 *
 * @note 以对角矩阵右乘当前变换 / Right-multiplies the current transform by a diagonal matrix
 */
void hpe_canvas_scale(HpeCanvas *c, float x, float y)
{
    if (c)
        canvas_mul(c, x, 0, 0, y, 0, 0);
}

/**
 * @brief 直接设置仿射变换矩阵 / Replace the affine transform matrix
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     a 矩阵分量 a（X 轴缩放/旋转）/ Matrix component a (X scale/rotation)
 * @param[in]     b 矩阵分量 b / Matrix component b
 * @param[in]     cc 矩阵分量 c / Matrix component c
 * @param[in]     d 矩阵分量 d（Y 轴缩放/旋转）/ Matrix component d (Y scale/rotation)
 * @param[in]     e 矩阵分量 e（X 平移）/ Matrix component e (X translation)
 * @param[in]     f 矩阵分量 f（Y 平移）/ Matrix component f (Y translation)
 *
 * @note 不叠加，直接覆盖六个分量 / Overwrites the six components rather than concatenating
 */
void hpe_canvas_set_transform(HpeCanvas *c, float a, float b, float cc, float d, float e, float f)
{
    if (!c)
        return;
    c->a = a; c->b = b; c->c = cc; c->d = d; c->e = e; c->f = f;
}

/**
 * @brief 在当前变换上叠加一个仿射矩阵（`transform()`）/ Concatenate an affine matrix (`transform()`)
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     a 矩阵分量 a / Matrix component a
 * @param[in]     b 矩阵分量 b / Matrix component b
 * @param[in]     cc 矩阵分量 c / Matrix component c
 * @param[in]     d 矩阵分量 d / Matrix component d
 * @param[in]     e 矩阵分量 e / Matrix component e
 * @param[in]     f 矩阵分量 f / Matrix component f
 *
 * @note 右乘当前矩阵，与 `setTransform` 的覆盖语义相反 / Right-multiplies, unlike the overwriting `setTransform`
 */
void hpe_canvas_transform(HpeCanvas *c, float a, float b, float cc, float d, float e, float f)
{
    if (c)
        canvas_mul(c, a, b, cc, d, e, f);
}
/* ---- pixel read / write ---- */


/**
 * @brief 读取一块矩形像素为 RGBA 字节序列 / Read a rectangle of pixels into an RGBA byte sequence
 *
 * @details 每个像素按 R、G、B、A 顺序写出；越界像素记为透明黑 0 / Each pixel is written as R, G, B, A in order; out-of-bounds pixels are written as transparent black 0
 *
 * @param[in]     c 绘制表面 / The drawing surface
 * @param[in]     x 起始 X 像素坐标 / Starting X in pixels
 * @param[in]     y 起始 Y 像素坐标 / Starting Y in pixels
 * @param[in]     w 矩形宽度（像素）/ Width in pixels
 * @param[in]     h 矩形高度（像素）/ Height in pixels
 * @param[out]    out 接收 RGBA 字节的缓冲区，至少 `w*h*4` 字节 / Buffer receiving RGBA bytes, at least `w*h*4` bytes
 *
 * @note `c` 或 `out` 为 `NULL` 时直接返回 / Returns when `c` or `out` is `NULL`
 */

void hpe_canvas_get_image_data(HpeCanvas *c, int x, int y, int w, int h, uint8_t *out)
{
    int i = 0, j = 0, k = 0;
    if (!c || !out)
        return;
    for (j = y; j < y + h; j++) {
        for (i = x; i < x + w; i++) {
            uint32_t p = 0;
            if (i >= 0 && j >= 0 && i < c->pm.width && j < c->pm.height)
                p = c->pm.pixels[(size_t)j * (size_t)c->pm.width + (size_t)i];
            out[k++] = (uint8_t)((p >> 16) & 0xff);
            out[k++] = (uint8_t)((p >> 8) & 0xff);
            out[k++] = (uint8_t)(p & 0xff);
            out[k++] = (uint8_t)((p >> 24) & 0xff);
        }
    }
}

/**
 * @brief 把 RGBA 字节序列写入一块矩形像素 / Write an RGBA byte sequence into a rectangle of pixels
 *
 * @details 按 R、G、B、A 读取并组装为 32bpp 像素；越界目标像素被跳过 / Reads R, G, B, A and assembles a 32bpp pixel; out-of-bounds destination pixels are skipped
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 起始 X 像素坐标 / Starting X in pixels
 * @param[in]     y 起始 Y 像素坐标 / Starting Y in pixels
 * @param[in]     w 矩形宽度（像素）/ Width in pixels
 * @param[in]     h 矩形高度（像素）/ Height in pixels
 * @param[in]     in 输入 RGBA 字节缓冲区，至少 `w*h*4` 字节 / Input RGBA byte buffer, at least `w*h*4` bytes
 *
 * @note `c` 或 `in` 为 `NULL` 时直接返回 / Returns when `c` or `in` is `NULL`
 */
void hpe_canvas_put_image_data(HpeCanvas *c, int x, int y, int w, int h, const uint8_t *in)
{
    int i = 0, j = 0, k = 0;
    if (!c || !in)
        return;
    for (j = y; j < y + h; j++) {
        for (i = x; i < x + w; i++) {
            uint32_t p = ((uint32_t)in[k + 3] << 24) | ((uint32_t)in[k] << 16) |
                         ((uint32_t)in[k + 1] << 8) | (uint32_t)in[k + 2];
            k += 4;
            if (i >= 0 && j >= 0 && i < c->pm.width && j < c->pm.height)
                c->pm.pixels[(size_t)j * (size_t)c->pm.width + (size_t)i] = p;
        }
    }
}
