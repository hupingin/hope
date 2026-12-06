/* Hope UI Engine - <picture> / srcset candidate selection (v0.35) */
#ifndef HPE_HTML_PICTURE_H
#define HPE_HTML_PICTURE_H

#include "dom/hpe_dom.h"

/**
 * @brief 为一个 `<img>` 选择最终图片源 / Choose the final image source for an `<img>`
 *
 * @param[in] img `<img>` 节点 / The `<img>` node
 * @param[in] viewport_w 视口宽度（CSS 像素）/ Viewport width in CSS pixels
 * @param[in] dpr 设备像素比 / Device pixel ratio
 *
 * @return 选中的 URL（调用方持有节点字符串），无候选返回 NULL / The chosen URL, or NULL
 *
 * @note 依次检查 `<picture>` 的 `<source media/sizes/srcset>` 与 `<img srcset/sizes>`；
 *       描述符支持 `Ww` 与 `Xx`。`viewport_w <= 0` 时沿用 hpe_html_picture_set_viewport
 *       记录的值 / Checks picture sources first, then the img's own srcset; a non-positive
 *       `viewport_w` reuses the value recorded by hpe_html_picture_set_viewport
 */
const char *hpe_html_picture_src(const HpeDomNode *img, int viewport_w, float dpr);

/**
 * @brief 记录本轮排版的视口宽 / Record the viewport width for the current layout pass
 *
 * @param[in] w 视口宽（CSS 像素）/ Viewport width in CSS pixels
 */
void hpe_html_picture_set_viewport(int w);

#endif /* HPE_HTML_PICTURE_H */
