/* Hope UI Engine - canvas gradient / pattern paint sources (v0.34)
 *
 * Gradients and patterns are referenced by pointer from a drawing state, so they
 * own a small registry that is released with the canvas module. Sampling happens
 * in user space: the device-space pixel is mapped back through the inverse of the
 * transform in force at draw time, which is what the spec describes.
 */
#include "canvas/hpe_canvas_internal.h"

#include <math.h>
#include <string.h>

#include "base/hpe_util.h"
#include "render/hpe_image.h"

/* 2π，用于锥形渐变的角归一化 / 2π, used to normalise the conic angle. */
#define PAINT_TWO_PI 6.283185307179586f

/** 注表节点：渐变或图案对象都挂在这条链上 / One registry node, either a gradient or a pattern. */
typedef struct PaintEntry {
    void *obj;
    int is_pattern;
    struct PaintEntry *next;
} PaintEntry;

static PaintEntry *g_paint_head = NULL;

/**
 * @brief 把对象登记进注表 / Register an object in the paint registry
 *
 * @param[in] obj 渐变或图案对象 / The gradient or pattern
 * @param[in] is_pattern 非 0 表示图案 / Non-zero for a pattern
 *
 * @return 登记成功返回 0，内存不足返回 -1 / 0 on success, -1 when allocation fails
 */
static int paint_track(void *obj, int is_pattern)
{
    PaintEntry *e = NULL;
    if (!obj)
        return -1;
    e = (PaintEntry *)hpe_calloc(1, sizeof(*e));
    if (!e)
        return -1;
    e->obj = obj;
    e->is_pattern = is_pattern;
    e->next = g_paint_head;
    g_paint_head = e;
    return 0;
}

/**
 * @brief 释放全部渐变与图案对象 / Release every gradient and pattern object
 *
 * @note 由 hpe_canvas_shutdown 调用；调用后所有指向它们的绘制状态都应作废 / Called from
 *       hpe_canvas_shutdown; every paint pointing at them is invalid afterwards
 */
void hpe_canvas_paint_shutdown(void)
{
    PaintEntry *e = g_paint_head;
    while (e) {
        PaintEntry *next = e->next;
        hpe_free(e->obj);
        hpe_free(e);
        e = next;
    }
    g_paint_head = NULL;
}

/**
 * @brief 新建一个渐变对象 / Allocate a gradient object
 *
 * @param[in] kind 渐变种类 / Gradient kind
 *
 * @return 渐变对象或 `NULL` / The gradient, or `NULL`
 */
static HpeCanvasGradient *grad_new(int kind)
{
    HpeCanvasGradient *g = (HpeCanvasGradient *)hpe_calloc(1, sizeof(*g));
    if (!g)
        return NULL;
    g->kind = kind;
    if (paint_track(g, 0) != 0) {
        hpe_free(g);
        return NULL;
    }
    return g;
}

/**
 * @brief 新建线性渐变对象 / Create a linear gradient
 *
 * @param[in] x0 起点 X / Start X
 * @param[in] y0 起点 Y / Start Y
 * @param[in] x1 终点 X / End X
 * @param[in] y1 终点 Y / End Y
 *
 * @return 渐变对象或 `NULL` / The gradient, or `NULL`
 */
HpeCanvasGradient *hpe_canvas_gradient_linear(float x0, float y0, float x1, float y1)
{
    HpeCanvasGradient *g = grad_new(HPE_CANVAS_PAINT_LINEAR);
    if (!g)
        return NULL;
    g->x0 = x0;
    g->y0 = y0;
    g->x1 = x1;
    g->y1 = y1;
    return g;
}

/**
 * @brief 新建径向渐变对象 / Create a radial gradient
 *
 * @param[in] x0 内圆心 X / Inner centre X
 * @param[in] y0 内圆心 Y / Inner centre Y
 * @param[in] r0 内圆半径 / Inner radius
 * @param[in] x1 外圆心 X / Outer centre X
 * @param[in] y1 外圆心 Y / Outer centre Y
 * @param[in] r1 外圆半径 / Outer radius
 *
 * @return 渐变对象或 `NULL` / The gradient, or `NULL`
 *
 * @note 负半径按 0 处理 / Negative radii are clamped to 0
 */
HpeCanvasGradient *hpe_canvas_gradient_radial(float x0, float y0, float r0,
                                              float x1, float y1, float r1)
{
    HpeCanvasGradient *g = grad_new(HPE_CANVAS_PAINT_RADIAL);
    if (!g)
        return NULL;
    g->x0 = x0;
    g->y0 = y0;
    g->r0 = r0 < 0.0f ? 0.0f : r0;
    g->x1 = x1;
    g->y1 = y1;
    g->r1 = r1 < 0.0f ? 0.0f : r1;
    return g;
}

/**
 * @brief 新建锥形渐变对象 / Create a conic gradient
 *
 * @param[in] angle 起始角（弧度）/ Start angle in radians
 * @param[in] x 中心 X / Centre X
 * @param[in] y 中心 Y / Centre Y
 *
 * @return 渐变对象或 `NULL` / The gradient, or `NULL`
 */
HpeCanvasGradient *hpe_canvas_gradient_conic(float angle, float x, float y)
{
    HpeCanvasGradient *g = grad_new(HPE_CANVAS_PAINT_CONIC);
    if (!g)
        return NULL;
    g->angle = angle;
    g->x0 = x;
    g->y0 = y;
    return g;
}

/**
 * @brief 给渐变追加一个色标（按 offset 插入排序）/ Append a colour stop, keeping offsets sorted
 *
 * @param[in,out] g 渐变对象 / The gradient
 * @param[in]     offset 位置 0..1 / Offset, clamped to 0..1
 * @param[in]     color 颜色 / Colour
 *
 * @return 成功返回 0，色标已满或参数非法返回 -1 / 0 on success, -1 when full or invalid
 */
int hpe_canvas_gradient_add_stop(HpeCanvasGradient *g, float offset, HpeColor color)
{
    int i = 0;
    if (!g || g->stop_count >= HPE_CANVAS_STOPS_MAX)
        return -1;
    if (offset < 0.0f) offset = 0.0f;
    if (offset > 1.0f) offset = 1.0f;
    i = g->stop_count;
    while (i > 0 && g->stops[i - 1].offset > offset) {
        g->stops[i] = g->stops[i - 1];
        i--;
    }
    g->stops[i].offset = offset;
    g->stops[i].color = color;
    g->stop_count++;
    return 0;
}

/**
 * @brief 新建图案对象 / Create a pattern object
 *
 * @param[in] img 图片源，可为 `NULL` / Image source, may be NULL
 * @param[in] canvas canvas 源，可为 `NULL` / Canvas source, may be NULL
 * @param[in] repeat 重复方式 0..3 / Repeat mode 0..3
 *
 * @return 图案对象或 `NULL`（两源皆空或内存不足）/ The pattern, or `NULL`
 */
HpeCanvasPattern *hpe_canvas_pattern_new(const struct HpeImage *img, HpeCanvas *canvas, int repeat)
{
    HpeCanvasPattern *p = NULL;
    if (!img && !canvas)
        return NULL;
    p = (HpeCanvasPattern *)hpe_calloc(1, sizeof(*p));
    if (!p)
        return NULL;
    p->img = img;
    p->canvas = canvas;
    p->repeat_x = (repeat == 1 || repeat == 2) ? 1 : 0;
    p->repeat_y = (repeat == 1 || repeat == 3) ? 1 : 0;
    if (paint_track(p, 1) != 0) {
        hpe_free(p);
        return NULL;
    }
    return p;
}

/**
 * @brief 把纯色设为填充/描边来源 / Set a solid colour as the fill or stroke source
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     col 颜色 / Colour
 * @param[in]     stroke 非 0 表示描边 / Non-zero selects the stroke source
 */
void hpe_canvas_set_color(HpeCanvas *c, HpeColor col, int stroke)
{
    HpeCanvasPaint *p = NULL;
    if (!c)
        return;
    p = stroke ? &c->stroke_paint : &c->fill_paint;
    p->kind = HPE_CANVAS_PAINT_COLOR;
    p->color = col;
    p->grad = NULL;
    p->pat = NULL;
    if (stroke)
        c->stroke_style = col;
    else
        c->fill_style = col;
}

/**
 * @brief 把渐变设为填充/描边来源 / Set a gradient as the fill or stroke source
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     g 渐变对象 / The gradient
 * @param[in]     stroke 非 0 表示描边 / Non-zero selects the stroke source
 *
 * @note `g` 为 `NULL` 时无操作 / No-op for a NULL gradient
 */
void hpe_canvas_set_gradient(HpeCanvas *c, HpeCanvasGradient *g, int stroke)
{
    HpeCanvasPaint *p = NULL;
    if (!c || !g)
        return;
    p = stroke ? &c->stroke_paint : &c->fill_paint;
    p->kind = g->kind;
    p->grad = g;
    p->pat = NULL;
}

/**
 * @brief 把图案设为填充/描边来源 / Set a pattern as the fill or stroke source
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     p 图案对象 / The pattern
 * @param[in]     stroke 非 0 表示描边 / Non-zero selects the stroke source
 *
 * @note `p` 为 `NULL` 时无操作 / No-op for a NULL pattern
 */
void hpe_canvas_set_pattern(HpeCanvas *c, HpeCanvasPattern *p, int stroke)
{
    HpeCanvasPaint *dst = NULL;
    if (!c || !p)
        return;
    dst = stroke ? &c->stroke_paint : &c->fill_paint;
    dst->kind = HPE_CANVAS_PAINT_PATTERN;
    dst->pat = p;
    dst->grad = NULL;
}

/**
 * @brief 在色标表中采样颜色 / Sample the colour of a stop list
 *
 * @param[in]     g 渐变对象 / The gradient
 * @param[in]     t 位置 / Position
 * @param[out]    out 采样结果 / Receives the sampled colour
 *
 * @note 空表返回全透明；越界端点取首/末色标 / An empty list is fully transparent; out-of-range
 *       positions take the first or last stop
 */
static void grad_sample_stops(const HpeCanvasGradient *g, float t, HpeColor *out)
{
    int i = 0;
    *out = hpe_rgba(0, 0, 0, 0);
    if (g->stop_count <= 0)
        return;
    if (t <= g->stops[0].offset) {
        *out = g->stops[0].color;
        return;
    }
    if (t >= g->stops[g->stop_count - 1].offset) {
        *out = g->stops[g->stop_count - 1].color;
        return;
    }
    for (i = 1; i < g->stop_count; i++) {
        if (t <= g->stops[i].offset) {
            float span = g->stops[i].offset - g->stops[i - 1].offset;
            float f = span > HPE_CANVAS_EPS ? (t - g->stops[i - 1].offset) / span : 0.0f;
            HpeColor a = g->stops[i - 1].color, b = g->stops[i].color;
            out->r = (uint8_t)((float)a.r + ((float)b.r - (float)a.r) * f);
            out->g = (uint8_t)((float)a.g + ((float)b.g - (float)a.g) * f);
            out->b = (uint8_t)((float)a.b + ((float)b.b - (float)a.b) * f);
            out->a = (uint8_t)((float)a.a + ((float)b.a - (float)a.a) * f);
            return;
        }
    }
}

/**
 * @brief 在用户空间求径向渐变的参数 t / Solve the radial gradient parameter in user space
 *
 * @param[in] g 渐变对象 / The gradient
 * @param[in] ux 用户空间 X / User-space X
 * @param[in] uy 用户空间 Y / User-space Y
 *
 * @return 参数 t；无解（点在两圆之外）返回 -1 / The parameter, or -1 when the point lies outside both circles
 *
 * @note 解 `|P - C(t)| = r(t)` 的二次方程，取较小的非负根 / Solves the quadratic `|P - C(t)| = r(t)` and takes
 *       the smaller non-negative root
 */
static float radial_t(const HpeCanvasGradient *g, float ux, float uy)
{
    float dx = g->x1 - g->x0, dy = g->y1 - g->y0, dr = g->r1 - g->r0;
    float px = ux - g->x0, py = uy - g->y0;
    float a = dx * dx + dy * dy - dr * dr;
    float b = -2.0f * (px * dx + py * dy + g->r0 * dr);
    float cc = px * px + py * py - g->r0 * g->r0;
    float disc = 0, sq = 0, t1 = 0, t2 = 0;
    if (fabsf(a) < HPE_CANVAS_EPS) {
        if (fabsf(b) < HPE_CANVAS_DET_EPS)
            return -1.0f;
        return -cc / b;
    }
    disc = b * b - 4.0f * a * cc;
    if (disc < 0.0f)
        return -1.0f;
    sq = sqrtf(disc);
    t1 = (-b - sq) / (2.0f * a);
    t2 = (-b + sq) / (2.0f * a);
    if (t1 > t2) {
        float tmp = t1;
        t1 = t2;
        t2 = tmp;
    }
    if (t1 >= 0.0f)
        return t1;
    return t2 >= 0.0f ? t2 : -1.0f;
}

/**
 * @brief 对一个设备空间点采样渐变 / Sample a gradient at one device-space point
 *
 * @param[in] c 绘制表面 / The drawing surface
 * @param[in] g 渐变对象 / The gradient
 * @param[in] dx 设备空间 X / Device-space X
 * @param[in] dy 设备空间 Y / Device-space Y
 *
 * @param[out] out 采样结果 / Receives the colour
 *
 * @note 变换不可逆或径向无解时输出全透明 / Writes fully transparent when the transform is singular or the
 *       radial equation has no solution
 */
static void grad_sample(HpeCanvas *c, const HpeCanvasGradient *g, float dx, float dy, HpeColor *out)
{
    float ia = 0, ib = 0, ic = 0, id = 0, ie = 0, iff = 0;
    float ux = 0, uy = 0, t = 0;
    *out = hpe_rgba(0, 0, 0, 0);
    if (hpe_canvas_inverse(c, &ia, &ib, &ic, &id, &ie, &iff) != 0)
        return;
    ux = ia * dx + ic * dy + ie;
    uy = ib * dx + id * dy + iff;
    if (g->kind == HPE_CANVAS_PAINT_LINEAR) {
        float vx = g->x1 - g->x0, vy = g->y1 - g->y0;
        float len2 = vx * vx + vy * vy;
        if (len2 < HPE_CANVAS_DET_EPS)
            t = 0.0f;
        else
            t = ((ux - g->x0) * vx + (uy - g->y0) * vy) / len2;
    } else if (g->kind == HPE_CANVAS_PAINT_RADIAL) {
        t = radial_t(g, ux, uy);
        if (t < 0.0f)
            return;
    } else {
        float ang = atan2f(uy - g->y0, ux - g->x0) - g->angle;
        while (ang < 0.0f)
            ang += PAINT_TWO_PI;
        t = ang / PAINT_TWO_PI;
    }
    grad_sample_stops(g, t, out);
}

/**
 * @brief 取图案源的一帧像素与尺寸 / Fetch the source pixels and size of a pattern
 *
 * @param[in]     p 图案对象 / The pattern
 * @param[out]    w 源宽 / Source width
 * @param[out]    h 源高 / Source height
 *
 * @return 源像素数组；无源返回 `NULL` / The source pixels, or `NULL`
 */
static const uint32_t *pattern_source(const HpeCanvasPattern *p, int *w, int *h)
{
    if (p->img) {
        *w = p->img->width;
        *h = p->img->height;
        return p->img->pixels;
    }
    if (p->canvas) {
        *w = p->canvas->pm.width;
        *h = p->canvas->pm.height;
        return p->canvas->pm.pixels;
    }
    *w = 0;
    *h = 0;
    return NULL;
}

/**
 * @brief 对一个设备空间点采样图案 / Sample a pattern at one device-space point
 *
 * @param[in] c 绘制表面 / The drawing surface
 * @param[in] p 图案对象 / The pattern
 * @param[in] dx 设备空间 X / Device-space X
 * @param[in] dy 设备空间 Y / Device-space Y
 *
 * @param[out] out 采样结果 / Receives the colour
 *
 * @note 不平铺的轴越界时输出全透明 / An untiled axis outside its extent writes fully transparent
 */
static void pattern_sample(HpeCanvas *c, const HpeCanvasPattern *p, float dx, float dy, HpeColor *out)
{
    const uint32_t *src = NULL;
    int sw = 0, sh = 0, sx = 0, sy = 0;
    float ia = 0, ib = 0, ic = 0, id = 0, ie = 0, iff = 0, ux = 0, uy = 0;
    uint32_t px = 0;
    *out = hpe_rgba(0, 0, 0, 0);
    src = pattern_source(p, &sw, &sh);
    if (!src || sw <= 0 || sh <= 0)
        return;
    if (hpe_canvas_inverse(c, &ia, &ib, &ic, &id, &ie, &iff) != 0)
        return;
    ux = ia * dx + ic * dy + ie;
    uy = ib * dx + id * dy + iff;
    sx = (int)floorf(ux);
    sy = (int)floorf(uy);
    if (p->repeat_x) {
        sx %= sw;
        if (sx < 0) sx += sw;
    } else if (sx < 0 || sx >= sw) {
        return;
    }
    if (p->repeat_y) {
        sy %= sh;
        if (sy < 0) sy += sh;
    } else if (sy < 0 || sy >= sh) {
        return;
    }
    px = src[(size_t)sy * (size_t)sw + (size_t)sx];
    out->a = (uint8_t)((px >> 24) & 0xff);
    out->r = (uint8_t)((px >> 16) & 0xff);
    out->g = (uint8_t)((px >> 8) & 0xff);
    out->b = (uint8_t)(px & 0xff);
}

/**
 * @brief 在设备空间采样一次填充来源 / Sample a paint source once in device space
 *
 * @param[in] c 绘制表面 / The drawing surface
 * @param[in] paint 填充来源 / Paint source
 * @param[in] dx 设备空间 X / Device-space X
 * @param[in] dy 设备空间 Y / Device-space Y
 *
 * @return 该点的颜色（已按 global_alpha 调制）/ The colour, already modulated by `global_alpha`
 *
 * @note 纯色直接返回，渐变与图案走各自采样 / A solid colour returns as-is; gradients and patterns sample
 */
HpeColor hpe_canvas_paint_at(HpeCanvas *c, const HpeCanvasPaint *paint, float dx, float dy)
{
    HpeColor out = {0};
    if (!paint)
        return hpe_rgba(0, 0, 0, 0);
    switch (paint->kind) {
    case HPE_CANVAS_PAINT_LINEAR:
    case HPE_CANVAS_PAINT_RADIAL:
    case HPE_CANVAS_PAINT_CONIC:
        if (paint->grad)
            grad_sample(c, paint->grad, dx, dy, &out);
        break;
    case HPE_CANVAS_PAINT_PATTERN:
        if (paint->pat)
            pattern_sample(c, paint->pat, dx, dy, &out);
        break;
    default:
        out = paint->color;
        break;
    }
    return hpe_canvas_modulate(c, out);
}
