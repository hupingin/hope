/* Hope UI Engine - client-side image map hit testing (v0.35) */
#ifndef HPE_HTML_IMAGE_MAP_H
#define HPE_HTML_IMAGE_MAP_H

#include "dom/hpe_dom.h"

/**
 * @brief 在 `<img usemap>` 中查找指定点命中的 `<area>` / Find the `<area>` under a point
 *
 * @param[in] img `<img>` 节点 / The `<img>` node
 * @param[in] x 相对图片左上角的横坐标（显示尺寸像素）/ X relative to the image's top-left, in laid-out pixels
 * @param[in] y 相对图片左上角的纵坐标（显示尺寸像素）/ Y relative to the image's top-left, in laid-out pixels
 * @param[in] disp_w 图片显示宽 / Laid-out image width
 * @param[in] disp_h 图片显示高 / Laid-out image height
 * @param[in] nat_w 图片固有宽 / Intrinsic image width
 * @param[in] nat_h 图片固有高 / Intrinsic image height
 *
 * @return 首个命中的 `<area>` 节点（含 `default`），未命中返回 NULL / The first matching `<area>` (including `default`), or NULL
 *
 * @note coords 使用固有像素，内部按显示尺寸/固有尺寸比例缩放；按文档序，先命中者胜出，
 *       `default` 仅在没有其他区域命中时生效 / coords are in intrinsic pixels and scaled by
 *       displayed/intrinsic size; document order wins and `default` is a fallback
 */
HpeDomNode *hpe_html_image_map_area(const HpeDomNode *img, float x, float y,
                                    float disp_w, float disp_h,
                                    float nat_w, float nat_h);

#endif /* HPE_HTML_IMAGE_MAP_H */
