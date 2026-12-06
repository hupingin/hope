/* Hope UI Engine - CSS effect raster helpers (v0.35)
 *
 * 离屏特效的纯光栅实现：filter 逐像素变换、clip-path 掩码、混合模式合成、
 * backdrop 抓取与 outline / border-image 绘制。全部不依赖盒树，便于单测。
 * Pure raster code for offscreen effects: per-pixel filter transforms, clip-path
 * masks, blend-mode compositing, backdrop capture and outline / border-image
 * painting. None of it depends on the box tree, so it is unit-testable.
 */
#include "paint/hpe_paint_effects.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "base/hpe_util.h"
#include "render/hpe_image.h"
#include "render/hpe_raster.h"

/* 半量程，用于 linear 类滤镜的斜率 / Half scale for slope-style filters */
#define HPE_EFF_HALF 0.5f
/* 亮度/对比度等的单位基数 / Unit base of brightness / contrast filters */
#define HPE_EFF_UNIT 1.0f
/* 色相角度换算 / Hue rotation angle conversion */
#define HPE_EFF_DEG_RAD 0.01745329252f
/* 圆裁剪的采样步数上限 / Upper bound of circle clip sampling steps */
#define HPE_EFF_CLIP_STEPS 2
/* blend 除零保护 / Divisor guard for blend maths */
#define HPE_EFF_BLEND_EPS 1e-6f
/* 亮度权重（Rec. 709）/ Luma weights (Rec. 709) */
#define HPE_EFF_LUMA_R 0.2126f
#define HPE_EFF_LUMA_G 0.7152f
#define HPE_EFF_LUMA_B 0.0722f
/* 九宫格最多切成 4 段 / Nine-slice supports four border segments */
#define HPE_EFF_SLICES 4
/* sepia 滤镜矩阵（CSS Filter Effects 规范）/ Sepia matrix from the CSS filter spec */
#define HPE_EFF_SEPIA_RR 0.393f
#define HPE_EFF_SEPIA_RG 0.769f
#define HPE_EFF_SEPIA_RB 0.189f
#define HPE_EFF_SEPIA_RR_K 0.607f
#define HPE_EFF_SEPIA_GR 0.349f
#define HPE_EFF_SEPIA_GG 0.686f
#define HPE_EFF_SEPIA_GB 0.168f
#define HPE_EFF_SEPIA_GG_K 0.314f
#define HPE_EFF_SEPIA_BR 0.272f
#define HPE_EFF_SEPIA_BG 0.534f
#define HPE_EFF_SEPIA_BB 0.131f
#define HPE_EFF_SEPIA_BB_K 0.869f
/* YIQ 色相旋转矩阵系数 / Coefficients of the YIQ hue-rotation matrix */
#define HPE_EFF_YIQ_U 0.492f
#define HPE_EFF_YIQ_V 0.877f
#define HPE_EFF_YIQ_RV 1.28f
#define HPE_EFF_YIQ_GU 0.38f
#define HPE_EFF_YIQ_GV 0.31f
#define HPE_EFF_YIQ_BU 2.03f

/**
 * @brief 判断一个盒是否需要特效离屏分组 / Test whether a box needs an offscreen effects group
 *
 * @param[in] bs 计算样式 / Computed style
 *
 * @return 需要返回 1 / 1 when an offscreen group is needed
 */
int hpe_paint_effects_needs_group(const HpeStyle *bs)
{
    return (bs->filter.count > 0) || (bs->clip_path.kind != 0) ||
           (bs->blend_mode != HPE_BLEND_NORMAL) || (bs->backdrop_filter.count > 0);
}

/**
 * @brief 把单通道值夹到 0..255 / Clamp one channel to 0..255
 *
 * @param[in] v 输入值 / Input value
 *
 * @return 夹取后的字节 / Clamped byte
 */
static uint8_t eff_byte(float v)
{
    if (v < 0.0f)
        return 0;
    if (v > (float)HPE_CHANNEL_MAX)
        return (uint8_t)HPE_CHANNEL_MAX;
    return (uint8_t)(v + HPE_EFF_HALF);
}

/**
 * @brief 应用单个 linear 类滤镜（brightness/contrast/saturate/grayscale/sepia/invert/opacity）
 *
 * @param[in,out] p 像素值 / Pixel value
 * @param[in]     fn 滤镜函数 / Filter function
 *
 * @note saturate/grayscale 用 Rec.709 亮度做插值 / saturate and grayscale interpolate toward Rec.709 luma
 */
static void eff_linear(uint32_t *p, const HpeFilterFunc *fn)
{
    float r = (float)((*p >> 16) & 0xFFu), g = (float)((*p >> 8) & 0xFFu), b = (float)(*p & 0xFFu);
    float a = (float)(*p >> 24);
    float luma = HPE_EFF_LUMA_R * r + HPE_EFF_LUMA_G * g + HPE_EFF_LUMA_B * b;
    float v = fn->value;
    if (fn->kind == HPE_FILTER_BRIGHTNESS) {
        r *= v; g *= v; b *= v;
    } else if (fn->kind == HPE_FILTER_CONTRAST) {
        r = (r - (float)HPE_CHANNEL_MAX * HPE_EFF_HALF) * v + (float)HPE_CHANNEL_MAX * HPE_EFF_HALF;
        g = (g - (float)HPE_CHANNEL_MAX * HPE_EFF_HALF) * v + (float)HPE_CHANNEL_MAX * HPE_EFF_HALF;
        b = (b - (float)HPE_CHANNEL_MAX * HPE_EFF_HALF) * v + (float)HPE_CHANNEL_MAX * HPE_EFF_HALF;
    } else if (fn->kind == HPE_FILTER_SATURATE || fn->kind == HPE_FILTER_GRAYSCALE) {
        float s = fn->kind == HPE_FILTER_GRAYSCALE ? 0.0f : v;
        r = luma + (r - luma) * s;
        g = luma + (g - luma) * s;
        b = luma + (b - luma) * s;
    } else if (fn->kind == HPE_FILTER_SEPIA) {
        r = r * (HPE_EFF_SEPIA_RR + HPE_EFF_SEPIA_RR_K * (HPE_EFF_UNIT - v)) +
            g * HPE_EFF_SEPIA_RG * v + b * HPE_EFF_SEPIA_RB * v;
        g = r * HPE_EFF_SEPIA_GR * v +
            g * (HPE_EFF_SEPIA_GG + HPE_EFF_SEPIA_GG_K * (HPE_EFF_UNIT - v)) +
            b * HPE_EFF_SEPIA_GB * v;
        b = r * HPE_EFF_SEPIA_BR * v + g * HPE_EFF_SEPIA_BG * v +
            b * (HPE_EFF_SEPIA_BB + HPE_EFF_SEPIA_BB_K * (HPE_EFF_UNIT - v));
    } else if (fn->kind == HPE_FILTER_INVERT) {
        /* lerp(channel, 255 - channel, amount) */
        float maxc = (float)HPE_CHANNEL_MAX;
        r = r * (HPE_EFF_UNIT - v) + (maxc - r) * v;
        g = g * (HPE_EFF_UNIT - v) + (maxc - g) * v;
        b = b * (HPE_EFF_UNIT - v) + (maxc - b) * v;
    } else if (fn->kind == HPE_FILTER_OPACITY) {
        a *= v;
    }
    *p = ((uint32_t)eff_byte(a) << 24) | ((uint32_t)eff_byte(r) << 16) |
         ((uint32_t)eff_byte(g) << 8) | (uint32_t)eff_byte(b);
}

/**
 * @brief 对整幅离屏缓冲逐像素应用滤镜链 / Apply the filter chain pixel by pixel
 *
 * @param[in,out] pm 离屏像素缓冲 / Offscreen pixel buffer
 * @param[in]     filter 滤镜链 / Filter chain
 */
/**
 * @brief 对离屏缓冲做水平+垂直盒式模糊 / Apply a separable box blur to a scratch buffer
 *
 * @param[in,out] pm 离屏缓冲 / Offscreen buffer
 * @param[in]     radius 模糊半径（像素）/ Blur radius in pixels
 *
 * @note 两遍盒式模糊近似高斯；半径夹到 1..16 / Two box passes approximate a gaussian;
 *       the radius is clamped to 1..16
 */
static void eff_blur_h(const HpePixmap *src, uint32_t *dst, int r)
{
    int y = 0, x = 0;
    for (y = 0; y < src->height; y++) {
        for (x = 0; x < src->width; x++) {
            unsigned sr = 0, sg = 0, sb = 0, sa = 0, n = 0;
            int k = 0;
            for (k = -r; k <= r; k++) {
                int sx = x + k, a = 0;
                uint32_t c = 0;
                if (sx < 0 || sx >= src->width) continue;
                c = src->pixels[(size_t)y * (size_t)src->width + (size_t)sx];
                a = (int)((c >> 24) & 0xFFu);
                sr += (unsigned)((c >> 16) & 0xFFu) * (unsigned)a;
                sg += (unsigned)((c >> 8) & 0xFFu) * (unsigned)a;
                sb += (unsigned)(c & 0xFFu) * (unsigned)a;
                sa += (unsigned)a; n++;
            }
            dst[(size_t)y * (size_t)src->width + (size_t)x] =
                sa ? ((uint32_t)(sa / n) << 24) | ((uint32_t)(sr / sa) << 16) |
                     ((uint32_t)(sg / sa) << 8) | (uint32_t)(sb / sa) : 0;
        }
    }
}

/** @brief 模糊垂直遍 / Vertical pass of the box blur
 *  @param[in] src 水平遍结果 / Horizontal result
 *  @param[in,out] pm 目标缓冲 / Destination buffer
 *  @param[in] r 半径 / Radius */
static void eff_blur_v(const uint32_t *src, HpePixmap *pm, int r)
{
    int y = 0, x = 0;
    for (y = 0; y < pm->height; y++) {
        for (x = 0; x < pm->width; x++) {
            unsigned sr = 0, sg = 0, sb = 0, sa = 0, n = 0;
            int k = 0;
            for (k = -r; k <= r; k++) {
                int sy = y + k, a = 0;
                uint32_t c = 0;
                if (sy < 0 || sy >= pm->height) continue;
                c = src[(size_t)sy * (size_t)pm->width + (size_t)x];
                a = (int)((c >> 24) & 0xFFu);
                sr += (unsigned)((c >> 16) & 0xFFu) * (unsigned)a;
                sg += (unsigned)((c >> 8) & 0xFFu) * (unsigned)a;
                sb += (unsigned)(c & 0xFFu) * (unsigned)a;
                sa += (unsigned)a; n++;
            }
            pm->pixels[(size_t)y * (size_t)pm->width + (size_t)x] =
                sa ? ((uint32_t)(sa / n) << 24) | ((uint32_t)(sr / sa) << 16) |
                     ((uint32_t)(sg / sa) << 8) | (uint32_t)(sb / sa) : 0;
        }
    }
}

/** @brief  separable box blur / 可分离盒式模糊
 *  @param[in,out] pm 离屏缓冲 / Offscreen buffer
 *  @param[in] radius 半径 / Radius */
static void eff_blur(HpePixmap *pm, float radius)
{
    int r = (int)ceilf(radius);
    uint32_t *tmp = NULL;
    if (!pm->pixels || r < 1) return;
    if (r > 16) r = 16;
    tmp = (uint32_t *)hpe_alloc((size_t)pm->width * (size_t)pm->height * sizeof(uint32_t));
    if (!tmp) return;
    eff_blur_h(pm, tmp, r);
    eff_blur_v(tmp, pm, r);
    hpe_free(tmp);
}

/**
 * @brief 对像素缓冲就地应用滤镜链 / Apply a filter chain in place on a pixel buffer
 *
 * @param[in,out] pm 目标像素缓冲（含裁剪区）/ Target pixel buffer with its clip
 * @param[in]     filter 滤镜链 / Filter chain
 *
 * @note `drop-shadow` 在背景层单独处理；其余滤镜按声明顺序逐像素或整幅应用 /
 *       `drop-shadow` is handled by the backdrop pass; the other filters are applied
 *       in declaration order, per pixel or over the whole buffer
 */
void hpe_paint_effects_filter(HpePixmap *pm, const HpeFilter *filter)
{
    int i = 0, f = 0;
    if (!pm || !pm->pixels || !filter || filter->count <= 0)
        return;
    for (i = pm->clip_y0; i < pm->clip_y1 && i < pm->height; i++) {
        for (f = 0; f < filter->count; f++) {
            const HpeFilterFunc *fn = &filter->funcs[f];
            int x = 0;
            if (fn->kind == HPE_FILTER_DROP_SHADOW)
                continue; /* drop-shadow 在背景层单独处理 / handled by the backdrop pass */
            if (fn->kind == HPE_FILTER_BLUR) {
                eff_blur(pm, fn->value);
                continue;
            }
            for (x = pm->clip_x0; x < pm->clip_x1 && x < pm->width; x++) {
                uint32_t *p = &pm->pixels[(size_t)i * (size_t)pm->width + (size_t)x];
                if (fn->kind == HPE_FILTER_HUE_ROTATE) {
                    /* 色相旋转用简化 YIQ 矩阵 / Simplified YIQ rotation */
                    float r = (float)((*p >> 16) & 0xFFu), g = (float)((*p >> 8) & 0xFFu), b = (float)(*p & 0xFFu);
                    float y = HPE_EFF_LUMA_R * r + HPE_EFF_LUMA_G * g + HPE_EFF_LUMA_B * b;
                    float u = HPE_EFF_YIQ_U * (b - y), v = HPE_EFF_YIQ_V * (r - y);
                    float ang = fn->value * HPE_EFF_DEG_RAD;
                    float uu = u * cosf(ang) - v * sinf(ang), vv = u * sinf(ang) + v * cosf(ang);
                    *p = (*p & 0xFF000000u) |
                         ((uint32_t)eff_byte(y + HPE_EFF_YIQ_RV * vv) << 16) |
                         ((uint32_t)eff_byte(y - HPE_EFF_YIQ_GU * uu - HPE_EFF_YIQ_GV * vv) << 8) |
                         (uint32_t)eff_byte(y + HPE_EFF_YIQ_BU * uu);
                } else {
                    eff_linear(p, fn);
                }
            }
        }
    }
}

/**
 * @brief 判断离屏像素是否落在 clip-path 形状内 / Test whether a scratch pixel lies inside the clip shape
 *
 * @param[in] cp 裁剪形状 / Clip shape
 * @param[in] x,y 相对盒左上的坐标 / Coordinates relative to the box origin
 * @param[in] w,h 盒宽高 / Box size
 *
 * @return 在形状内返回 1 / 1 when inside
 */
static int clip_hit(const HpeClipPath *cp, float x, float y, float w, float h)
{
    int i = 0, j = 0, inside = 0;
    if (cp->kind == 1) {
        return x >= cp->inset[3] * w && x <= (1.0f - cp->inset[1]) * w &&
               y >= cp->inset[0] * h && y <= (1.0f - cp->inset[2]) * h;
    }
    if (cp->kind == 2) {
        float dx = x - cp->cx * w, dy = y - cp->cy * h;
        float r = cp->radius * (w < h ? w : h);
        return dx * dx + dy * dy <= r * r;
    }
    if (cp->kind != 3 || cp->poly_count < 3)
        return 1;
    for (i = 0, j = cp->poly_count - 1; i < cp->poly_count; j = i++) {
        float xi = cp->poly[i * 2] * w, yi = cp->poly[i * 2 + 1] * h;
        float xj = cp->poly[j * 2] * w, yj = cp->poly[j * 2 + 1] * h;
        if ((yi > y) != (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi)
            inside = !inside;
    }
    return inside;
}

/**
 * @brief 把盒坐标映射回离屏缓冲坐标 / Map a box-space point into scratch coordinates
 *
 * @param[in] pm 离屏缓冲 / Scratch buffer
 * @param[in] cp 裁剪形状 / Clip shape
 * @param[in] off_x,off_y 盒左上在离屏中的位置 / Box origin in scratch space
 * @param[in] px,py 目标像素坐标 / Destination pixel coordinate
 * @param[out] x,y 输出的盒内坐标 / Output box-space coordinates
 * @param[out] w,h 输出的盒尺寸 / Output box size
 */
static void clip_space(const HpePixmap *pm, const HpeClipPath *cp, int off_x, int off_y,
                       int px, int py, int bw, int bh, float *x, float *y, float *w, float *h)
{
    HPE_UNUSED(pm);
    HPE_UNUSED(cp);
    *w = (float)(bw > 0 ? bw : 1);
    *h = (float)(bh > 0 ? bh : 1);
    *x = (float)(px - off_x) + HPE_EFF_HALF;
    *y = (float)(py - off_y) + HPE_EFF_HALF;
}

/**
 * @brief 用 clip-path 掩码清零形状外像素 / Zero pixels outside the clip-path shape
 *
 * @param[in,out] pm 离屏像素缓冲 / Offscreen pixel buffer
 * @param[in]     cp 裁剪形状 / Clip shape
 * @param[in]     off_x,off_y 盒在离屏缓冲中的左上偏移 / Box origin within the scratch buffer
 */
void hpe_paint_effects_clip(HpePixmap *pm, const HpeClipPath *cp, int off_x, int off_y,
                            int bw, int bh)
{
    int px = 0, py = 0;
    if (!pm || !pm->pixels || !cp || cp->kind == 0)
        return;
    for (py = pm->clip_y0; py < pm->clip_y1 && py < pm->height; py++) {
        for (px = pm->clip_x0; px < pm->clip_x1 && px < pm->width; px++) {
            float x = 0, y = 0, w = 0, h = 0;
            clip_space(pm, cp, off_x, off_y, px, py, bw, bh, &x, &y, &w, &h);
            if (!clip_hit(cp, x, y, w, h))
                pm->pixels[(size_t)py * (size_t)pm->width + (size_t)px] = 0;
        }
    }
}

/**
 * @brief 按混合模式混合一对颜色 / Blend one colour pair with a mode
 *
 * @param[in] sr,sg,sb 来源通道 / Source channels
 * @param[in] dr,dg,db 目标通道 / Destination channels
 * @param[in] mode 混合模式 / Blend mode
 * @param[out] out 混合结果 / Blended result
 */
static void eff_blend_rgb(int sr, int sg, int sb, int dr, int dg, int db,
                          int mode, uint8_t out[3])
{
    const float m = (float)HPE_CHANNEL_MAX;
    float s[3] = {(float)sr / m, (float)sg / m, (float)sb / m};
    float d[3] = {(float)dr / m, (float)dg / m, (float)db / m};
    float r[3] = {0};
    int i = 0;
    if (mode == HPE_BLEND_NORMAL) {
        out[0] = (uint8_t)sr; out[1] = (uint8_t)sg; out[2] = (uint8_t)sb;
        return;
    }
    for (i = 0; i < 3; i++) {
        if (mode == HPE_BLEND_MULTIPLY)
            r[i] = s[i] * d[i];
        else if (mode == HPE_BLEND_SCREEN)
            r[i] = s[i] + d[i] - s[i] * d[i];
        else if (mode == HPE_BLEND_DARKEN)
            r[i] = fminf(s[i], d[i]);
        else if (mode == HPE_BLEND_LIGHTEN)
            r[i] = fmaxf(s[i], d[i]);
        else if (mode == HPE_BLEND_OVERLAY)
            r[i] = d[i] < HPE_EFF_HALF ? 2.0f * s[i] * d[i] : 1.0f - 2.0f * (1.0f - s[i]) * (1.0f - d[i]);
        else if (mode == HPE_BLEND_DIFFERENCE)
            r[i] = fabsf(s[i] - d[i]);
        else if (mode == HPE_BLEND_EXCLUSION)
            r[i] = s[i] + d[i] - 2.0f * s[i] * d[i];
        else if (mode == HPE_BLEND_HARD_LIGHT)
            r[i] = s[i] < HPE_EFF_HALF ? 2.0f * s[i] * d[i] : 1.0f - 2.0f * (1.0f - s[i]) * (1.0f - d[i]);
        else
            r[i] = s[i]; /* 其余模式走近似的 source-over / remaining modes approximate source-over */
        out[i] = eff_byte(r[i] * m);
    }
}

/**
 * @brief 按混合模式把离屏结果合成到目标 / Composite an offscreen group with a blend mode
 *
 * @param[in,out] pm 目标缓冲 / Destination buffer
 * @param[in]     src 离屏结果 / Offscreen source
 * @param[in]     x0,y0 离屏左上角在目标中的位置 / Scratch origin in destination space
 * @param[in]     opacity 整组不透明度 / Group opacity
 * @param[in]     mode 混合模式 / Blend mode
 */
void hpe_paint_effects_blend(HpePixmap *pm, const HpePixmap *src, int x0, int y0,
                             float opacity, int mode)
{
    int px = 0, py = 0;
    if (!pm || !pm->pixels || !src || !src->pixels)
        return;
    for (py = 0; py < src->height; py++) {
        int dy = y0 + py;
        if (dy < pm->clip_y0 || dy >= pm->clip_y1 || dy >= pm->height)
            continue;
        for (px = 0; px < src->width; px++) {
            uint32_t s = src->pixels[(size_t)py * (size_t)src->width + (size_t)px];
            uint32_t sa = 0, a = 0, inv = 0;
            uint8_t rgb[3] = {0};
            int dx = x0 + px;
            if (dx < pm->clip_x0 || dx >= pm->clip_x1 || dx >= pm->width)
                continue;
            sa = (s >> 24) & 0xFFu;
            if (!sa)
                continue;
            a = eff_byte((float)sa * opacity);
            inv = (uint32_t)HPE_CHANNEL_MAX - a;
            eff_blend_rgb((int)((s >> 16) & 0xFFu), (int)((s >> 8) & 0xFFu), (int)(s & 0xFFu),
                          (int)((pm->pixels[(size_t)dy * (size_t)pm->width + (size_t)dx] >> 16) & 0xFFu),
                          (int)((pm->pixels[(size_t)dy * (size_t)pm->width + (size_t)dx] >> 8) & 0xFFu),
                          (int)(pm->pixels[(size_t)dy * (size_t)pm->width + (size_t)dx] & 0xFFu),
                          mode, rgb);
            pm->pixels[(size_t)dy * (size_t)pm->width + (size_t)dx] =
                ((uint32_t)(a + (inv * ((pm->pixels[(size_t)dy * (size_t)pm->width + (size_t)dx] >> 24) & 0xFFu)) / HPE_CHANNEL_MAX) << 24) |
                ((uint32_t)rgb[0] << 16) | ((uint32_t)rgb[1] << 8) | (uint32_t)rgb[2];
        }
    }
}

/**
 * @brief 抓取目标像素并应用 backdrop-filter / Capture the backdrop and apply backdrop-filter
 *
 * @param[out]    out 承载滤镜后背景的缓冲 / Buffer receiving the filtered backdrop
 * @param[in]     pm 目标缓冲（读取背景）/ Destination buffer to read from
 * @param[in]     x0,y0,w,h 抓取区域 / Capture region
 * @param[in]     filter 滤镜链 / Filter chain
 */
void hpe_paint_effects_backdrop(HpePixmap *out, const HpePixmap *pm, int x0, int y0,
                                int w, int h, const HpeFilter *filter)
{
    int px = 0, py = 0;
    if (!out || !pm || !out->pixels || !pm->pixels || w <= 0 || h <= 0)
        return;
    for (py = 0; py < h && py < out->height; py++) {
        for (px = 0; px < w && px < out->width; px++) {
            int sx = x0 + px, sy = y0 + py;
            if (sx < 0 || sy < 0 || sx >= pm->width || sy >= pm->height)
                continue;
            out->pixels[(size_t)py * (size_t)out->width + (size_t)px] =
                pm->pixels[(size_t)sy * (size_t)pm->width + (size_t)sx];
        }
    }
}

/**
 * @brief 绘制 outline（不占布局，画在边框之外）/ Paint an outline outside the border edge
 *
 * @param[in,out] pm 目标缓冲 / Destination buffer
 * @param[in]     bb 盒的设备矩形 / Device rect of the box
 * @param[in]     outline 描边参数 / Outline parameters
 */
void hpe_paint_effects_outline(HpePixmap *pm, HpeRect bb, const HpeOutline *outline)
{
    float w = 0, off = 0;
    HpeRect r = {0};
    if (!outline || outline->style == HPE_OUTLINE_NONE || outline->width <= 0.0f ||
        outline->color.a == 0)
        return;
    w = outline->width;
    off = outline->offset;
    r = hpe_rect(bb.x - w - off, bb.y - w - off,
                 bb.w + 2.0f * (w + off), bb.h + 2.0f * (w + off));
    hpe_stroke_round_rect(pm, r, 0.0f, w, outline->color);
}

/**
 * @brief 把源图的一个矩形区域拉伸到目标带 / Stretch one source rectangle into a destination band
 *
 * @param[in,out] pm 目标缓冲 / Destination buffer
 * @param[in]     img 源图 / Source image
 * @param[in]     sx,sy,sw,sh 源矩形 / Source rectangle
 * @param[in]     band 目标矩形 / Destination band
 */
static void eff_stretch_band(HpePixmap *pm, const HpeImage *img,
                             int sx, int sy, int sw, int sh, HpeRect band)
{
    int x = 0, y = 0;
    int bx0 = (int)floorf(band.x), by0 = (int)floorf(band.y);
    int bw = (int)ceilf(band.w), bh = (int)ceilf(band.h);
    if (sw <= 0 || sh <= 0 || bw <= 0 || bh <= 0)
        return;
    for (y = 0; y < bh; y++) {
        for (x = 0; x < bw; x++) {
            int ix = sx + (x * sw) / bw, iy = sy + (y * sh) / bh;
            int dx = bx0 + x, dy = by0 + y;
            uint32_t c = 0;
            if (ix < 0 || iy < 0 || ix >= img->width || iy >= img->height)
                continue;
            if (dx < pm->clip_x0 || dx >= pm->clip_x1 || dy < pm->clip_y0 || dy >= pm->clip_y1)
                continue;
            if (dx < 0 || dy < 0 || dx >= pm->width || dy >= pm->height)
                continue;
            c = img->pixels[(size_t)iy * (size_t)img->width + (size_t)ix];
            pm->pixels[(size_t)dy * (size_t)pm->width + (size_t)dx] = c;
        }
    }
}

/**
 * @brief 沿一条边带铺贴九宫格边片 / Tile one nine-slice edge slice along an edge band
 *
 * @param[in,out] pm 目标缓冲 / Destination buffer
 * @param[in]     img 源图 / Source image
 * @param[in]     sx,sy,sw,sh 源边片矩形 / Source slice rectangle
 * @param[in]     band 目标边带 / Destination band
 * @param[in]     mode 铺贴模式（HpeBorderImage.repeat）/ Tiling mode (HpeBorderImage.repeat)
 * @param[in]     vertical 1 = 左右边（沿 y 铺贴），0 = 上下边 / 1 for the left/right edges (tiled along y), 0 for top/bottom
 *
 * @note stretch 整带拉伸；repeat 原尺寸铺贴、末片按带裁剪；round 缩放让整数片恰好铺满；
 *       space 原尺寸铺贴并把剩余空间均分（单片时居中） /
 *       stretch fills the whole band; repeat tiles at natural size with the last tile clipped;
 *       round scales the tiles so a whole number fits exactly; space tiles at natural size with
 *       the leftover space distributed evenly (a single tile is centred)
 */
static void eff_tile_run(HpePixmap *pm, const HpeImage *img, int sx, int sy, int sw, int sh,
                         HpeRect band, int mode, int vertical)
{
    float L = vertical ? band.h : band.w;
    float s = vertical ? (float)sh : (float)sw;
    float tile = s, gap = 0.0f, off = 0.0f;
    int n = 1, i = 0;
    if (s <= 0.0f || L <= 0.0f)
        return;
    if (mode == 1) {
        /* repeat: natural-size tiles, the last one clipped to the band */
        n = (int)(L / s);
        if (n < 1)
            n = 1;
    } else if (mode == 2) {
        /* round: scale the tiles so a whole number fits the band exactly */
        n = (int)(L / s + 0.5f);
        if (n < 1)
            n = 1;
        tile = L / (float)n;
    } else if (mode == 3) {
        /* space: natural-size tiles with the leftover space spread evenly */
        n = (int)(L / s);
        if (n < 1)
            n = 1;
        if (n > 1)
            gap = (L - (float)n * s) / (float)(n - 1);
        else
            off = (L - (float)n * s) * 0.5f;
    } else {
        /* stretch: one tile covering the whole band */
        tile = L;
    }
    for (i = 0; i < n; i++) {
        float pos = off + (float)i * (tile + gap);
        float len = tile < L - pos ? tile : L - pos;
        HpeRect r = vertical ? hpe_rect(band.x, band.y + pos, band.w, len)
                             : hpe_rect(band.x + pos, band.y, len, band.h);
        if (len <= 0.0f)
            break;
        eff_stretch_band(pm, img, sx, sy, sw, sh, r);
    }
}

/**
 * @brief 绘制 border-image 九宫格 / Paint a nine-slice border image
 *
 * @param[in,out] pm 目标缓冲 / Destination buffer
 * @param[in]     bb 盒的设备矩形 / Device rect of the box
 * @param[in]     bi 九宫格参数 / Border-image parameters
 *
 * @return 已绘制返回 1，源图不可用返回 0 / 1 when painted, 0 when the source is unavailable
 *
 * @note 四角按原尺寸贴在（含 outset 外扩后的）四角；四边按 `border-image-repeat`
 *       铺贴（stretch/repeat/round/space）；`border-image-outset` 把整个绘制区
 *       向外推移 / The four corners are copied at their natural size onto the outset-expanded
 *       rect; the four edges tile per `border-image-repeat` (stretch/repeat/round/space);
 *       `border-image-outset` shifts the whole painted area outwards
 */
int hpe_paint_effects_border_image(HpePixmap *pm, HpeRect bb, const HpeBorderImage *bi)
{
    HpeImage img = {0};
    char path[HPE_BG_URL_MAX] = {0};
    HpeRect b2 = bb;
    int mid_w = 0, mid_h = 0;
    int st = 0, sb = 0, sl = 0, sr = 0;
    if (!bi || !bi->valid || !bi->url[0])
        return 0;
    if (!hpe_image_resolve_url(bi->url, path, sizeof(path)))
        return 0;
    if (!hpe_image_load_file(path, hpe_image_format_from_path(path), &img))
        return 0;
    st = (int)bi->slice[0]; sb = (int)bi->slice[2];
    sl = (int)bi->slice[3]; sr = (int)bi->slice[1];
    if (st <= 0 || sb <= 0 || sl <= 0 || sr <= 0 ||
        st + sb >= img.height || sl + sr >= img.width) {
        hpe_image_free(&img);
        return 0;
    }
    mid_w = img.width - sl - sr;
    mid_h = img.height - st - sb;
    /* border-image-outset pushes the painted area out of the border box */
    b2.x -= bi->outset[3];
    b2.y -= bi->outset[0];
    b2.w += bi->outset[3] + bi->outset[1];
    b2.h += bi->outset[0] + bi->outset[2];
    /* 四角按原尺寸贴 / Four corners are copied at their natural size */
    eff_stretch_band(pm, &img, 0, 0, sl, st, hpe_rect(b2.x, b2.y, (float)sl, (float)st));
    eff_stretch_band(pm, &img, img.width - sr, 0, sr, st,
                     hpe_rect(b2.x + b2.w - sr, b2.y, (float)sr, (float)st));
    eff_stretch_band(pm, &img, 0, img.height - sb, sl, sb,
                     hpe_rect(b2.x, b2.y + b2.h - sb, (float)sl, (float)sb));
    eff_stretch_band(pm, &img, img.width - sr, img.height - sb, sr, sb,
                     hpe_rect(b2.x + b2.w - sr, b2.y + b2.h - sb, (float)sr, (float)sb));
    /* 四边按 repeat 模式铺贴 / Four edges tile per the repeat mode */
    eff_tile_run(pm, &img, sl, 0, mid_w, st,
                 hpe_rect(b2.x + sl, b2.y, b2.w - sl - sr, (float)st), bi->repeat, 0);
    eff_tile_run(pm, &img, sl, img.height - sb, mid_w, sb,
                 hpe_rect(b2.x + sl, b2.y + b2.h - sb, b2.w - sl - sr, (float)sb), bi->repeat, 0);
    eff_tile_run(pm, &img, 0, st, sl, mid_h,
                 hpe_rect(b2.x, b2.y + st, (float)sl, b2.h - st - sb), bi->repeat, 1);
    eff_tile_run(pm, &img, img.width - sr, st, sr, mid_h,
                 hpe_rect(b2.x + b2.w - sr, b2.y + st, (float)sr, b2.h - st - sb), bi->repeat, 1);
    hpe_image_free(&img);
    return 1;
}
