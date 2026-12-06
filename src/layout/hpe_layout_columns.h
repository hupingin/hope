/* Hope UI Engine - multi-column layout (v0.35) */
#ifndef HPE_LAYOUT_COLUMNS_H
#define HPE_LAYOUT_COLUMNS_H

#include "layout/hpe_layout.h"

/**
 * @brief 对一个已排版的块盒执行多栏重排 / Reflow an already-laid-out block box into columns
 *
 * @param[in,out] box 已排版的块盒 / The laid-out block box
 *
 * @return 重排后的内容高度 / Content height after reflow
 *
 * @note 仅在 `column-count > 1` 或 `column-width > 0` 时生效；否则原样返回 /
 *       Does nothing unless `column-count > 1` or `column-width > 0`
 */
float hpe_layout_columns(HpeBox *box);
/**
 * @brief 求多栏的栏数与栏宽 / Resolve the effective column count and width
 *
 * @param[in] st 样式 / Style
 * @param[in] inner_w 内容宽 / Content width
 * @param[out] out_count 栏数 / Column count
 * @param[out] out_w 栏宽 / Column width
 */
void hpe_layout_columns_resolve(const HpeStyle *st, float inner_w, int *out_count, float *out_w);


#endif /* HPE_LAYOUT_COLUMNS_H */
