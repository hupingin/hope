/* Hope UI Engine - internal helpers shared by the canvas modules (v0.34)
 *
 * hpe_canvas.c owns the surface state and the raster primitives; the paint,
 * text and image modules reuse those primitives through this header only.
 */
#ifndef HPE_CANVAS_INTERNAL_H
#define HPE_CANVAS_INTERNAL_H

#include "canvas/hpe_canvas.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 按 source-over 混合写入一个像素 / Blend and write one pixel with source-over
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 设备空间 X / X in device space
 * @param[in]     y 设备空间 Y / Y in device space
 * @param[in]     col 颜色 / Colour
 *
 * @note 越界坐标与 alpha 0 被忽略 / Out-of-bounds coordinates and alpha 0 are ignored
 */
void hpe_canvas_put_pixel(HpeCanvas *c, int x, int y, HpeColor col);

/**
 * @brief 用当前仿射矩阵变换一个点 / Transform one point by the current affine matrix
 *
 * @param[in]     c 绘制表面 / The drawing surface
 * @param[in]     x 用户空间 X / X in user space
 * @param[in]     y 用户空间 Y / Y in user space
 * @param[out]    ox 设备空间 X / X in device space
 * @param[out]    oy 设备空间 Y / Y in device space
 */
void hpe_canvas_tf(HpeCanvas *c, float x, float y, float *ox, float *oy);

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
 * @return 可逆返回 0，退化（行列式近 0）返回 -1 / 0 when invertible, -1 when degenerate
 */
int hpe_canvas_inverse(HpeCanvas *c, float *ia, float *ib, float *ic, float *id, float *ie,
                       float *iff);

/**
 * @brief 按 global_alpha 调制颜色 alpha / Scale a colour's alpha by global_alpha
 *
 * @param[in] c 绘制表面 / The drawing surface
 * @param[in] col 原色 / Source colour
 *
 * @return 调制后的颜色 / The modulated colour
 */
HpeColor hpe_canvas_modulate(const HpeCanvas *c, HpeColor col);

/**
 * @brief 在设备空间填充任意多边形（even-odd）/ Fill an arbitrary polygon in device space (even-odd)
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     xs 顶点 X 数组（设备空间）/ Vertex X array, device space
 * @param[in]     ys 顶点 Y 数组（设备空间）/ Vertex Y array, device space
 * @param[in]     n 顶点数 / Vertex count
 * @param[in]     paint 填充来源 / Paint source
 *
 * @note 少于 3 个顶点或无像素时不绘制 / Draws nothing for fewer than 3 vertices or a NULL pixel buffer
 */
void hpe_canvas_fill_poly(HpeCanvas *c, const float *xs, const float *ys, int n,
                          const HpeCanvasPaint *paint);

/**
 * @brief 在设备空间采样一次填充来源 / Sample a paint source once in device space
 *
 * @param[in] c 绘制表面 / The drawing surface
 * @param[in] paint 填充来源 / Paint source
 * @param[in] dx 设备空间 X / X in device space
 * @param[in] dy 设备空间 Y / Y in device space
 *
 * @return 该点的颜色（已按 global_alpha 调制）/ The colour at that point, already modulated
 */
HpeColor hpe_canvas_paint_at(HpeCanvas *c, const HpeCanvasPaint *paint, float dx, float dy);

/**
 * @brief 释放全部渐变与图案对象 / Release every gradient and pattern object
 *
 * @note 由 hpe_canvas_shutdown 调用 / Called from hpe_canvas_shutdown
 */
void hpe_canvas_paint_shutdown(void);

#ifdef __cplusplus
}
#endif

#endif /* HPE_CANVAS_INTERNAL_H */
