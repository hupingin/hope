/* Hope UI Engine - HTML canvas 2D surface (v0.27), see hpe_canvas.h */
#include "canvas/hpe_canvas.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "base/hpe_util.h"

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
    c->line_width = 1.0f;
    c->global_alpha = 1.0f;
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

static void canvas_put_pixel(HpeCanvas *c, int x, int y, HpeColor col)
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
static void canvas_tf(HpeCanvas *c, float x, float y, float *ox, float *oy)
{
    *ox = c->a * x + c->c * y + c->e;
    *oy = c->b * x + c->d * y + c->f;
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
static HpeColor canvas_with_alpha(const HpeCanvas *c, HpeColor col)
{
    if (c->global_alpha < 1.0f) {
        col.a = (uint8_t)(col.a * c->global_alpha);
    }
    return col;
}
/* ---- rectangles ---- */



/**
 * @brief 对已变换的凸四边形做扫描线填充 / Scan-convert a transformed convex quad with a fill colour
 *
 * @details 逐行求边交点得到左右边界，再用 canvas_put_pixel 填充该跨度 / Per scanline the edge crossings give the left and right bounds, then canvas_put_pixel fills the span
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x0 设备空间角点 0 的 X / Corner 0 X in device space
 * @param[in]     y0 设备空间角点 0 的 Y / Corner 0 Y in device space
 * @param[in]     x1 设备空间角点 1 的 X / Corner 1 X in device space
 * @param[in]     y1 设备空间角点 1 的 Y / Corner 1 Y in device space
 * @param[in]     x2 设备空间角点 2 的 X / Corner 2 X in device space
 * @param[in]     y2 设备空间角点 2 的 Y / Corner 2 Y in device space
 * @param[in]     x3 设备空间角点 3 的 X / Corner 3 X in device space
 * @param[in]     y3 设备空间角点 3 的 Y / Corner 3 Y in device space
 * @param[in]     col 填充颜色 / Fill colour
 *
 * @note 四个角点必须为设备空间并按环形顺序给出 / The four corners must be in device space and in ring order
 */
static void canvas_fill_quad(HpeCanvas *c, float x0, float y0, float x1, float y1,
                             float x2, float y2, float x3, float y3, HpeColor col)
{
    int y = 0, ymin = 0, ymax = 0;
    col = canvas_with_alpha(c, col);
    ymin = (int)floorf(min4f(y0, y1, y2, y3));
    ymax = (int)ceilf(max4f(y0, y1, y2, y3));
    for (y = ymin; y <= ymax; y++) {
        float ty = (float)y + 0.5f;
        float xs[2] = {0};
        int nx = 0;
        float ey[4] = {y0, y1, y2, y3};
        int i = 0;
        for (i = 0; i < 4; i++) {
            int j = (i + 1) & 3;
            float ax = i == 0 ? x0 : (i == 1 ? x1 : (i == 2 ? x2 : x3));
            float bx = j == 0 ? x0 : (j == 1 ? x1 : (j == 2 ? x2 : x3));
            if ((ey[i] <= ty && ey[j] > ty) || (ey[j] <= ty && ey[i] > ty)) {
                if (nx < 2)
                    xs[nx++] = ax + (bx - ax) * (ty - ey[i]) / (ey[j] - ey[i]);
            }
        }
        if (nx >= 2) {
            int xa = (int)ceilf(xs[0] < xs[1] ? xs[0] : xs[1]);
            int xb = (int)ceilf(xs[0] < xs[1] ? xs[1] : xs[0]);
            int x = 0;
            for (x = xa; x < xb; x++)
                canvas_put_pixel(c, x, y, col);
        }
    }
}

/**
 * @brief 以 fill_style 填充一个矩形 / Fill a rectangle using fill_style
 *
 * @details 四个角经当前变换后交给 canvas_fill_quad / The four corners are transformed and handed to canvas_fill_quad
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 矩形左边界（用户空间）/ Rectangle left edge in user space
 * @param[in]     y 矩形上边界（用户空间）/ Rectangle top edge in user space
 * @param[in]     w 矩形宽度 / Rectangle width
 * @param[in]     h 矩形高度 / Rectangle height
 *
 * @note `c` 为 `NULL`、`w` 或 `h` 非正时直接返回 / Returns immediately when `c` is `NULL` or `w`/`h` is non-positive
 */
void hpe_canvas_fill_rect(HpeCanvas *c, float x, float y, float w, float h)
{
    float ax = 0, ay = 0, bx = 0, by = 0, cx2 = 0, cy2 = 0, dx = 0, dy = 0;
    if (!c || w <= 0.0f || h <= 0.0f)
        return;
    canvas_tf(c, x, y, &ax, &ay);
    canvas_tf(c, x + w, y, &bx, &by);
    canvas_tf(c, x + w, y + h, &cx2, &cy2);
    canvas_tf(c, x, y + h, &dx, &dy);
    canvas_fill_quad(c, ax, ay, bx, by, cx2, cy2, dx, dy, c->fill_style);
}

/**
 * @brief 把凸四边形像素直接清为透明 / Erase a convex quad to transparent
 *
 * @details 与 canvas_fill_quad 相同的扫描线走法，但直接写 0 并跳过混合 / The same scanline walk as canvas_fill_quad, but writes 0 directly and bypasses blending
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x0 设备空间角点 0 的 X / Corner 0 X in device space
 * @param[in]     y0 设备空间角点 0 的 Y / Corner 0 Y in device space
 * @param[in]     x1 设备空间角点 1 的 X / Corner 1 X in device space
 * @param[in]     y1 设备空间角点 1 的 Y / Corner 1 Y in device space
 * @param[in]     x2 设备空间角点 2 的 X / Corner 2 X in device space
 * @param[in]     y2 设备空间角点 2 的 Y / Corner 2 Y in device space
 * @param[in]     x3 设备空间角点 3 的 X / Corner 3 X in device space
 * @param[in]     y3 设备空间角点 3 的 Y / Corner 3 Y in device space
 *
 * @note 角点必须为设备空间 / Corners must be in device space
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
        float ty = (float)y + 0.5f, xs[2];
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
 * @details 四角经当前变换后调用 canvas_erase_quad / The corners are transformed then passed to canvas_erase_quad
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 矩形左边界（用户空间）/ Rectangle left edge in user space
 * @param[in]     y 矩形上边界（用户空间）/ Rectangle top edge in user space
 * @param[in]     w 矩形宽度 / Rectangle width
 * @param[in]     h 矩形高度 / Rectangle height
 *
 * @note `c` 为 `NULL`、`w` 或 `h` 非正时直接返回 / Returns when `c` is `NULL` or `w`/`h` is non-positive
 */
void hpe_canvas_clear_rect(HpeCanvas *c, float x, float y, float w, float h)
{
    float ax = 0, ay = 0, bx = 0, by = 0, cx2 = 0, cy2 = 0, dx = 0, dy = 0;
    if (!c || w <= 0.0f || h <= 0.0f)
        return;
    canvas_tf(c, x, y, &ax, &ay);
    canvas_tf(c, x + w, y, &bx, &by);
    canvas_tf(c, x + w, y + h, &cx2, &cy2);
    canvas_tf(c, x, y + h, &dx, &dy);
    canvas_erase_quad(c, ax, ay, bx, by, cx2, cy2, dx, dy);
}

/**
 * @brief 用给定颜色的圆盘笔刷画一条已变换的线段 / Draw a transformed line with a disc brush of the given colour
 *
 * @details 笔刷半径取 `line_width` 的一半，沿线段以约半像素步进铺设方形笔刷 / The brush radius is half of `line_width`; a square brush is stamped along the line at roughly half-pixel steps
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x0 起点 X（用户空间）/ Start X in user space
 * @param[in]     y0 起点 Y（用户空间）/ Start Y in user space
 * @param[in]     x1 终点 X（用户空间）/ End X in user space
 * @param[in]     y1 终点 Y（用户空间）/ End Y in user space
 * @param[in]     col 线条颜色 / Line colour
 *
 * @note 两端点先经当前变换 / Both endpoints are transformed first
 */
static void canvas_brush_line(HpeCanvas *c, float x0, float y0, float x1, float y1,
                              HpeColor col)
{
    float ax = 0, ay = 0, bx = 0, by = 0, dx = 0, dy = 0, len = 0, step = 0, t = 0;
    int r = (int)ceilf(c->line_width * 0.5f);
    int ix = 0, iy = 0;
    if (r < 0) r = 0;
    canvas_tf(c, x0, y0, &ax, &ay);
    canvas_tf(c, x1, y1, &bx, &by);
    dx = bx - ax;
    dy = by - ay;
    len = sqrtf(dx * dx + dy * dy);
    step = len > 0.0f ? 0.5f / len : 1.0f;
    col = canvas_with_alpha(c, col);
    for (t = 0.0f; t <= 1.0f; t += step) {
        float px = ax + dx * t, py = ay + dy * t;
        for (iy = -r; iy <= r; iy++)
            for (ix = -r; ix <= r; ix++)
                canvas_put_pixel(c, (int)floorf(px) + ix, (int)floorf(py) + iy, col);
    }
}

/**
 * @brief 以 stroke_style 描边一个矩形 / Stroke a rectangle using stroke_style
 *
 * @details 依次用笔刷画四条边线 / Draws the four edges as brush lines
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 矩形左边界（用户空间）/ Rectangle left edge in user space
 * @param[in]     y 矩形上边界（用户空间）/ Rectangle top edge in user space
 * @param[in]     w 矩形宽度 / Rectangle width
 * @param[in]     h 矩形高度 / Rectangle height
 *
 * @note `c` 为 `NULL` 时无操作 / No-op when `c` is `NULL`
 */
void hpe_canvas_stroke_rect(HpeCanvas *c, float x, float y, float w, float h)
{
    if (!c)
        return;
    canvas_brush_line(c, x, y, x + w, y, c->stroke_style);
    canvas_brush_line(c, x + w, y, x + w, y + h, c->stroke_style);
    canvas_brush_line(c, x + w, y + h, x, y + h, c->stroke_style);
    canvas_brush_line(c, x, y + h, x, y, c->stroke_style);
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
 * @note 路径点达到 HPE_CANVAS_PATH_MAX 时丢弃，并把 `closed` 置 0 / Dropped when the point count reaches HPE_CANVAS_PATH_MAX; `closed` is reset to 0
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
 * @details 先用 canvas_arc_sweep 把起止角之差规约到 `[-2π, 2π]`，再按弧长取步数（夹取到 3..128），每步用 cos/sin 采样一点；首点视路径状态用 move_to，其余用 line_to / The start-to-end difference is first normalised to `[-2π, 2π]` by canvas_arc_sweep, then steps are derived from arc length (clamped to 3..128) and each step samples one point with cos/sin; the first point uses move_to when the path is empty, the rest use line_to
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 圆心 X（用户空间）/ Arc centre X in user space
 * @param[in]     y 圆心 Y（用户空间）/ Arc centre Y in user space
 * @param[in]     r 圆弧半径 / Arc radius
 * @param[in]     a0 起始角（弧度）/ Start angle in radians
 * @param[in]     a1 终止角（弧度）/ End angle in radians
 * @param[in]     ccw 逆时针为 1、顺时针为 0 / 1 for counter-clockwise, 0 for clockwise
 *
 * @note `c` 为 `NULL` 或 `r` 非正时直接返回 / Returns when `c` is `NULL` or `r` is non-positive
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
 * @brief 对 `[start,end)` 区间的子路径做 even-odd 扫描线填充 / Even-odd scanline fill of the subpath delimited by `[start,end)`
 *
 * @details 先把点变换到设备空间，逐行收集交点并排序，再按 even-odd 成对填充 / Points are transformed to device space, the crossings per scanline are collected and sorted, then even-odd spans are filled in pairs
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     start 子路径起始路径点下标 / Index of the first path point
 * @param[in]     end 子路径结束路径点下标（不含）/ Index just past the last path point
 * @param[in]     col 填充颜色 / Fill colour
 *
 * @note 少于 3 个点时直接返回 / Returns when fewer than 3 points are given
 */
static void canvas_fill_subpath(HpeCanvas *c, int start, int end, HpeColor col)
{
    int y = 0, ymin = 0x7fffffff, ymax = -0x7fffffff;
    float miny = 0, maxy = 0;
    int i = 0;
    col = canvas_with_alpha(c, col);
    if (end - start < 3)
        return;
    /* transform points into a small local array */
    {
        float tx[HPE_CANVAS_PATH_MAX], ty[HPE_CANVAS_PATH_MAX];
        for (i = start; i < end; i++)
            canvas_tf(c, c->path[i].x, c->path[i].y, &tx[i], &ty[i]);
        miny = ty[start];
        maxy = ty[start];
        for (i = start + 1; i < end; i++) {
            if (ty[i] < miny) miny = ty[i];
            if (ty[i] > maxy) maxy = ty[i];
        }
        ymin = (int)floorf(miny);
        ymax = (int)ceilf(maxy);
        for (y = ymin; y <= ymax; y++) {
            float tyv = (float)y + 0.5f, xs[HPE_CANVAS_PATH_MAX];
            int nx = 0, j = 0;
            for (j = start; j < end; j++) {
                int k = j + 1 >= end ? start : j + 1;
                if ((ty[j] <= tyv && ty[k] > tyv) || (ty[k] <= tyv && ty[j] > tyv)) {
                    if (nx < HPE_CANVAS_PATH_MAX)
                        xs[nx++] = tx[j] + (tx[k] - tx[j]) * (tyv - ty[j]) / (ty[k] - ty[j]);
                }
            }
            /* sort crossings by x, then fill even-odd spans */
            for (j = 1; j < nx; j++) {
                float key = xs[j];
                int m = j - 1;
                while (m >= 0 && xs[m] > key) {
                    xs[m + 1] = xs[m];
                    m--;
                }
                xs[m + 1] = key;
            }
            for (j = 0; j + 1 < nx; j += 2) {
                int xa = (int)ceilf(xs[j]), xb = (int)ceilf(xs[j + 1]), x;
                for (x = xa; x < xb; x++)
                    canvas_put_pixel(c, x, y, col);
            }
        }
    }
}

/**
 * @brief 用 fill_style 填充当前路径的全部子路径 / Fill all subpaths of the current path using fill_style
 *
 * @details 以 `move` 标记切分子路径，逐段调用 canvas_fill_subpath / Subpaths are split at `move` flags and each is passed to canvas_fill_subpath
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 *
 * @note 路径点少于 3 时直接返回 / Returns when the path has fewer than 3 points
 */
void hpe_canvas_fill_path(HpeCanvas *c)
{
    int start = 0, i = 0;
    if (!c || c->path_count < 3)
        return;
    start = 0;
    for (i = 1; i <= c->path_count; i++) {
        if (i == c->path_count || c->path[i].move) {
            canvas_fill_subpath(c, start, i, c->fill_style);
            start = i;
        }
    }
}

/**
 * @brief 用 stroke_style 描边当前路径 / Stroke the current path using stroke_style
 *
 * @details 逐段用笔刷画线；若路径已闭合，再补一条从末点到首点的线 / Draws each segment as a brush line; when the path is closed, it also draws a segment from the last point back to the first
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 *
 * @note 路径点少于 2 时直接返回 / Returns when the path has fewer than 2 points
 */
void hpe_canvas_stroke_path(HpeCanvas *c)
{
    int i = 0;
    if (!c || c->path_count < 2)
        return;
    for (i = 1; i < c->path_count; i++) {
        if (c->path[i].move)
            continue;
        canvas_brush_line(c, c->path[i - 1].x, c->path[i - 1].y,
                          c->path[i].x, c->path[i].y, c->stroke_style);
    }
    if (c->closed)
        canvas_brush_line(c, c->path[c->path_count - 1].x, c->path[c->path_count - 1].y,
                          c->path[0].x, c->path[0].y, c->stroke_style);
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
    if (!c || c->stack_count >= HPE_CANVAS_STACK_MAX)
        return;
    {
        int i = c->stack_count;
        c->stack[i].fill = c->fill_style;
        c->stack[i].stroke = c->stroke_style;
        c->stack[i].line_width = c->line_width;
        c->stack[i].alpha = c->global_alpha;
        c->stack[i].a = c->a; c->stack[i].b = c->b;
        c->stack[i].c = c->c; c->stack[i].d = c->d;
        c->stack[i].e = c->e; c->stack[i].f = c->f;
        c->stack_count++;
    }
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
    c->line_width = c->stack[i].line_width;
    c->global_alpha = c->stack[i].alpha;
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
