/* Hope UI Engine - canvas drawImage (v0.34)
 *
 * The source is a 32bpp top-down bitmap (a decoded image or another canvas
 * surface). Destination pixels are mapped back through the inverse transform,
 * which makes rotation and scaling of the destination rect work for free.
 */
#include "canvas/hpe_canvas_internal.h"

#include <math.h>

#include "base/hpe_util.h"

/* 源采样在 u/v 上的夹取余量，避免右/下边界越界一格 / Margin keeping u/v inside the source. */
#define IMAGE_UV_EPS 1e-4f

/**
 * @brief 把一块像素区域缩放绘制进画布 / Draw a pixel region scaled into the canvas
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     src 源像素（0xAARRGGBB）/ Source pixels, 0xAARRGGBB
 * @param[in]     sw 源宽 / Source width
 * @param[in]     sh 源高 / Source height
 * @param[in]     sx 源区域左边界 / Source left
 * @param[in]     sy 源区域上边界 / Source top
 * @param[in]     sww 源区域宽 / Source region width
 * @param[in]     shh 源区域高 / Source region height
 * @param[in]     dx 目标左边界（用户空间）/ Destination left in user space
 * @param[in]     dy 目标上边界（用户空间）/ Destination top in user space
 * @param[in]     dw 目标宽 / Destination width
 * @param[in]     dh 目标高 / Destination height
 *
 * @note `src` 为空、区域非正或矩阵退化时不绘制 / Draws nothing for a NULL source, non-positive extents or a
 *       degenerate matrix
 */
void hpe_canvas_draw_pixels(HpeCanvas *c, const uint32_t *src, int sw, int sh,
                            float sx, float sy, float sww, float shh,
                            float dx, float dy, float dw, float dh)
{
    float xs[4] = {0}, ys[4] = {0};
    float ia = 0, ib = 0, ic = 0, id = 0, ie = 0, iff = 0;
    int minx = 0, maxx = 0, miny = 0, maxy = 0, py = 0, px = 0;
    if (!c || !src || sw <= 0 || sh <= 0 || sww <= 0.0f || shh <= 0.0f || dw <= 0.0f || dh <= 0.0f)
        return;
    if (hpe_canvas_inverse(c, &ia, &ib, &ic, &id, &ie, &iff) != 0)
        return;
    hpe_canvas_tf(c, dx, dy, &xs[0], &ys[0]);
    hpe_canvas_tf(c, dx + dw, dy, &xs[1], &ys[1]);
    hpe_canvas_tf(c, dx + dw, dy + dh, &xs[2], &ys[2]);
    hpe_canvas_tf(c, dx, dy + dh, &xs[3], &ys[3]);
    minx = (int)floorf(fminf(fminf(xs[0], xs[1]), fminf(xs[2], xs[3])));
    maxx = (int)ceilf(fmaxf(fmaxf(xs[0], xs[1]), fmaxf(xs[2], xs[3])));
    miny = (int)floorf(fminf(fminf(ys[0], ys[1]), fminf(ys[2], ys[3])));
    maxy = (int)ceilf(fmaxf(fmaxf(ys[0], ys[1]), fmaxf(ys[2], ys[3])));
    for (py = miny; py < maxy; py++) {
        for (px = minx; px < maxx; px++) {
            float dxp = (float)px + 0.5f, dyp = (float)py + 0.5f;
            float ux = ia * dxp + ic * dyp + ie;
            float uy = ib * dxp + id * dyp + iff;
            float u = (ux - dx) / dw, v = (uy - dy) / dh;
            int tx = 0, ty = 0;
            uint32_t pix = 0;
            HpeColor col = {0};
            if (u < 0.0f || u >= 1.0f || v < 0.0f || v >= 1.0f)
                continue;
            tx = (int)(sx + (u < 1.0f - IMAGE_UV_EPS ? u : 1.0f - IMAGE_UV_EPS) * sww);
            ty = (int)(sy + (v < 1.0f - IMAGE_UV_EPS ? v : 1.0f - IMAGE_UV_EPS) * shh);
            if (tx < 0 || ty < 0 || tx >= sw || ty >= sh)
                continue;
            pix = src[(size_t)ty * (size_t)sw + (size_t)tx];
            col.a = (uint8_t)((pix >> 24) & 0xff);
            col.r = (uint8_t)((pix >> 16) & 0xff);
            col.g = (uint8_t)((pix >> 8) & 0xff);
            col.b = (uint8_t)(pix & 0xff);
            hpe_canvas_put_pixel(c, px, py, hpe_canvas_modulate(c, col));
        }
    }
}
