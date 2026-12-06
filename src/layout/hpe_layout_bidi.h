/* Hope UI Engine - bidirectional text helpers (v0.35) */
#ifndef HPE_LAYOUT_BIDI_H
#define HPE_LAYOUT_BIDI_H

#include "css/hpe_css.h"

/**
 * @brief 判断一个样式是否要求 RTL 行内顺序 / Test whether a style requests RTL inline order
 *
 * @param[in] st 计算样式 / Computed style
 *
 * @return 需要 RTL 返回 1 / 1 when RTL order is required
 */
int hpe_bidi_is_rtl(const HpeStyle *st);

/**
 * @brief 把文本按「词」为单位反转顺序（词内字符顺序不变）/ Reverse word order while keeping each word intact
 *
 * @param[in] src 源文本 / Source text
 * @param[in] len 源字节数 / Source byte length
 * @param[out] out 目标缓冲 / Destination buffer
 * @param[in] cap 目标容量 / Destination capacity
 *
 * @return 写入的字节数 / Number of bytes written
 *
 * @note 仅用于 bidi-override 的视觉重排子集 / A visual reordering subset for `bidi-override`
 */
int hpe_bidi_reverse_words(const char *src, int len, char *out, int cap);

#endif /* HPE_LAYOUT_BIDI_H */
