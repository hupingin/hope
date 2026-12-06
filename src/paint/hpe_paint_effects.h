/* Hope UI Engine - CSS effect raster helpers (v0.35) */
#ifndef HPE_PAINT_EFFECTS_H
#define HPE_PAINT_EFFECTS_H

#include "css/hpe_css.h"
#include "render/hpe_pixmap.h"

/**
 * @brief 判断一个盒是否需要特效离屏分组 / Test whether a box needs an offscreen effects group
 *
 * @param[in] bs 计算样式 / Computed style
 *
 * @return 需要返回 1 / 1 when an offscreen group is needed
 */
int hpe_paint_effects_needs_group(const HpeStyle *bs);

/**
 * @brief 在离屏结果上应用 filter 链 / Apply a filter chain to an offscreen buffer
 *
 * @param[in,out] pm 离屏像素缓冲 / Offscreen pixel buffer
 */
void hpe_paint_effects_filter(HpePixmap *pm, const HpeFilter *filter);

/**
 * @brief 用 clip-path 掩码清零形状外像素 / Zero pixels outside the clip-path shape
 *
 * @param[in,out] pm 离屏像素缓冲 / Offscreen pixel buffer
 * @param[in]     cp 裁剪形状 / Clip shape
 * @param[in]     off_x,off_y 盒在离屏缓冲中的左上偏移 / Box origin within the scratch buffer
 * @param[in]     bw,bh 盒的宽高 / Box width and height
 */
void hpe_paint_effects_clip(HpePixmap *pm, const HpeClipPath *cp, int off_x, int off_y,
                            int bw, int bh);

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
                             float opacity, int mode);

/**
 * @brief 抓取目标像素并应用 backdrop-filter / Capture the backdrop and apply backdrop-filter
 *
 * @param[out]    out 承载滤镜后背景的缓冲 / Buffer receiving the filtered backdrop
 * @param[in]     pm 目标缓冲（读取背景）/ Destination buffer to read from
 * @param[in]     x0,y0,w,h 抓取区域 / Capture region
 * @param[in]     filter 滤镜链 / Filter chain
 */
void hpe_paint_effects_backdrop(HpePixmap *out, const HpePixmap *pm, int x0, int y0,
                                int w, int h, const HpeFilter *filter);

/**
 * @brief 绘制 outline（不占布局，画在边框之外）/ Paint an outline outside the border edge
 *
 * @param[in,out] pm 目标缓冲 / Destination buffer
 * @param[in]     bb 盒的设备矩形 / Device rect of the box
 * @param[in]     outline 描边参数 / Outline parameters
 */
void hpe_paint_effects_outline(HpePixmap *pm, HpeRect bb, const HpeOutline *outline);

/**
 * @brief 绘制 border-image 九宫格 / Paint a nine-slice border image
 *
 * @param[in,out] pm 目标缓冲 / Destination buffer
 * @param[in]     bb 盒的设备矩形 / Device rect of the box
 * @param[in]     bi 九宫格参数 / Border-image parameters
 *
 * @return 已绘制返回 1，源图不可用返回 0 / 1 when painted, 0 when the source is unavailable
 */
int hpe_paint_effects_border_image(HpePixmap *pm, HpeRect bb, const HpeBorderImage *bi);

#endif /* HPE_PAINT_EFFECTS_H */
