/* Hope UI Engine - bidirectional text helpers (v0.35)
 *
 * 本模块实现双向文本的「视觉重排」子集：direction:rtl + bidi-override 时
 * 把段落按词逆序，行首对齐到右侧。不做完整 UBA 的嵌入_level 栈与中性字符
 * 解析（需求中的「行内 RTL 顺序」子集）。
 * This module implements the visual-reordering subset of bidi: under
 * `direction: rtl` with `bidi-override` a paragraph's words are reversed and
 * lines are right-aligned. The full UBA embedding-level stack is out of scope.
 */
#include "layout/hpe_layout_bidi.h"

#include <string.h>

#include "base/hpe_util.h"

/**
 * @brief 判断字符是否是单词分隔符 / Test whether a byte is a word separator
 *
 * @param[in] c 字节 / Byte
 *
 * @return 空格、制表或换行返回 1 / 1 for space, tab or newline
 */
static int bidi_is_space(unsigned char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

/**
 * @brief 判断样式是否要求 RTL 行内顺序 / Test whether a style requests RTL inline order
 *
 * @param[in] st 计算样式 / Computed style
 *
 * @return 需要 RTL 返回 1 / 1 when RTL order is required
 */
int hpe_bidi_is_rtl(const HpeStyle *st)
{
    if (!st || !st->direction_rtl)
        return 0;
    /* `unicode-bidi: plaintext` 按首个强字符决定方向，此处按源码顺序回退 LTR /
     * `plaintext` derives direction from the first strong character; we fall back to LTR */
    return st->unicode_bidi != 4;
}

/**
 * @brief 把文本按词为单位反转顺序 / Reverse word order while keeping each word intact
 *
 * @param[in] src 源文本 / Source text
 * @param[in] len 源字节数 / Source byte length
 * @param[out] out 目标缓冲 / Destination buffer
 * @param[in] cap 目标容量 / Destination capacity
 *
 * @return 写入的字节数 / Number of bytes written
 */
int hpe_bidi_reverse_words(const char *src, int len, char *out, int cap)
{
    int i = 0, n = 0, used = 0;
    int *starts = NULL, *lens = NULL;
    if (!src || !out || len <= 0 || cap <= 0)
        return 0;
    starts = (int *)hpe_alloc((size_t)len * sizeof(int));
    lens = (int *)hpe_alloc((size_t)len * sizeof(int));
    if (!starts || !lens) {
        if (starts) hpe_free(starts);
        if (lens) hpe_free(lens);
        if (len < cap) {
            memcpy(out, src, (size_t)len);
            return len;
        }
        return 0;
    }
    /* 记录每个词的起止 / Record each word's start and length */
    while (i < len) {
        while (i < len && bidi_is_space((unsigned char)src[i]))
            i++;
        if (i >= len)
            break;
        starts[n] = i;
        while (i < len && !bidi_is_space((unsigned char)src[i]))
            i++;
        lens[n] = i - starts[n];
        n++;
    }
    for (i = n - 1; i >= 0; i--) {
        int k = 0;
        if (used + lens[i] + 1 >= cap)
            break;
        if (used > 0)
            out[used++] = ' ';
        for (k = 0; k < lens[i]; k++)
            out[used++] = src[starts[i] + k];
    }
    hpe_free(starts);
    hpe_free(lens);
    out[used] = '\0';
    return used;
}
