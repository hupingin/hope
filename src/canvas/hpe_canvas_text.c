/* Hope UI Engine - canvas text drawing (v0.34)
 *
 * Text on a canvas reuses the engine's GDI coverage masks: the run is shaped into
 * one `HpeTextMask`, then each covered pixel is blended with the fill/stroke paint
 * sampled at that device position, so gradients and patterns work on text too.
 */
#include "canvas/hpe_canvas_internal.h"

#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "base/hpe_util.h"
#include "render/hpe_font.h"

/* 悬挂基线相对升部的高度比例（近似 CSS `hanging`）/ Fraction of the ascent used for `hanging`. */
#define TEXT_HANGING_RATIO 0.8f
/* 表意基线相对降部的偏移比例（近似 `ideographic`）/ Fraction of the descent used for `ideographic`. */
#define TEXT_IDEOGRAPHIC_RATIO 0.2f
/* 描边文字膨胀半径上限，避免巨线宽拖垮光栅 / Cap on the dilation radius for `strokeText`. */
#define TEXT_DILATE_MAX 16
/* 横向压缩后的最小设备宽度：「压到 0 像素」没有意义，至少保留 1 列 /
 * Smallest device width a condensed run may occupy; condensing to zero pixels is meaningless. */
#define TEXT_CONDENSE_MIN 1.0f

/**
 * @brief 取当前状态对应的字体对象 / Resolve the font object for the current state
 *
 * @param[in] c 绘制表面 / The drawing surface
 *
 * @return 字体对象；参数非法时为 `NULL` / The font, or `NULL` when the state is invalid
 */
static HpeFont *text_font(const HpeCanvas *c)
{
    float size = c->font_size > 0.0f ? c->font_size : 10.0f;
    return hpe_font_get(size, c->font_weight, (HpeFontFamily)c->font_family);
}

/**
 * @brief 按 textBaseline 求基线相对锚点的纵向偏移 / Baseline offset from the anchor per `textBaseline`
 *
 * @param[in] c 绘制表面 / The drawing surface
 * @param[in] font 字体对象 / The font
 *
 * @return 基线相对锚点的位移（设备空间向下为正）/ Offset of the baseline from the anchor, downwards positive
 *
 * @note `alphabetic` 返回 0；其余按升部/降部近似 / `alphabetic` yields 0, the others approximate with the metrics
 */
static float baseline_shift(const HpeCanvas *c, HpeFont *font)
{
    float asc = hpe_font_ascent(font), desc = hpe_font_descent(font);
    switch (c->text_baseline) {
    case HPE_CANVAS_BASELINE_TOP:
        return asc;
    case HPE_CANVAS_BASELINE_MIDDLE:
        return 0.5f * (asc - desc);
    case HPE_CANVAS_BASELINE_BOTTOM:
        return -desc;
    case HPE_CANVAS_BASELINE_HANGING:
        return asc * TEXT_HANGING_RATIO;
    case HPE_CANVAS_BASELINE_IDEOGRAPHIC:
        return -desc * TEXT_IDEOGRAPHIC_RATIO;
    default:
        return 0.0f;
    }
}

/**
 * @brief 按 textAlign 求锚点的水平修正 / Horizontal anchor correction per `textAlign`
 *
 * @param[in] c 绘制表面 / The drawing surface
 * @param[in] width 文字宽度 / Text width
 *
 * @return 需要从锚点减去的量 / The amount subtracted from the anchor
 */
static float align_shift(const HpeCanvas *c, float width)
{
    if (c->text_align == HPE_CANVAS_ALIGN_CENTER)
        return 0.5f * width;
    if (c->text_align == HPE_CANVAS_ALIGN_RIGHT)
        return width;
    return 0.0f;
}

/**
 * @brief 求压缩后的目标宽度 / Compute the condensed destination width
 *
 * @param[in] mask 覆盖率掩码 / The coverage mask
 * @param[in] sx 横向压缩比（`<= 1`，1 表示不压缩）/ Horizontal ratio, at most 1
 *
 * @return 目标列数（至少 1）/ Destination column count, at least 1
 */
static int dest_width(const HpeTextMask *mask, float sx)
{
    int dw = (int)ceilf((float)mask->width * sx);
    return dw < 1 ? 1 : dw;
}

/**
 * @brief 取目标列对应的覆盖率（压缩时对源列区间取最大值）/ Coverage of a destination column
 *
 * @param[in] mask 覆盖率掩码 / The coverage mask
 * @param[in] row 源行号 / Source row
 * @param[in] col 目标列号 / Destination column
 * @param[in] sx 横向压缩比 / Horizontal ratio
 *
 * @return 源列区间内的最大覆盖率 / The maximum coverage over the source span
 *
 * @note 用箱式取最大值而非抽样，避免压缩后笔画被整列抽掉 / A box maximum (not point sampling) keeps thin
 *       strokes from disappearing when columns are dropped
 */
static unsigned char cov_at(const HpeTextMask *mask, int row, int col, float sx)
{
    const unsigned char *line = mask->coverage + (size_t)row * (size_t)mask->width;
    int s0 = (int)floorf((float)col / sx), s1 = 0, k = 0;
    unsigned char best = 0;
    if (s0 < 0)
        s0 = 0;
    s1 = (int)ceilf((float)(col + 1) / sx);
    if (s1 > mask->width)
        s1 = mask->width;
    for (k = s0; k < s1; k++)
        if (line[k] > best)
            best = line[k];
    return best;
}

/**
 * @brief 把覆盖率掩码按填充来源混合到画布 / Blend a coverage mask onto the canvas with a paint source
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 掩码左边界（设备空间）/ Mask left edge in device space
 * @param[in]     base 基线行号（设备空间）/ Baseline row in device space
 * @param[in]     mask 覆盖率掩码 / The coverage mask
 * @param[in]     paint 填充来源 / Paint source
 * @param[in]     sx 横向压缩比（`<= 1`，1 表示不压缩）/ Horizontal ratio, at most 1
 *
 * @note 覆盖率为 0 的像素跳过；每个像素按该点的来源颜色混合 / Zero-coverage pixels are skipped; each covered
 *       pixel blends the source colour sampled at its own position
 */
static void blit_mask(HpeCanvas *c, int x, int base, const HpeTextMask *mask,
                      const HpeCanvasPaint *paint, float sx)
{
    int row = 0, col = 0, top = base - mask->baseline, dw = dest_width(mask, sx);
    for (row = 0; row < mask->height; row++) {
        for (col = 0; col < dw; col++) {
            HpeColor col_at = {0};
            unsigned char cov = cov_at(mask, row, col, sx);
            if (!cov)
                continue;
            col_at = hpe_canvas_paint_at(c, paint, (float)(x + col) + 0.5f,
                                         (float)(top + row) + 0.5f);
            col_at.a = (uint8_t)((unsigned)cov * (unsigned)col_at.a / HPE_CHANNEL_MAX);
            hpe_canvas_put_pixel(c, x + col, top + row, col_at);
        }
    }
}

/**
 * @brief 求 `maxWidth` 对应的横向压缩比 / Derive the horizontal ratio implied by `maxWidth`
 *
 * @param[in] c 绘制表面 / The drawing surface
 * @param[in] mask_w 文字掩码宽度（设备像素）/ Mask width in device pixels
 * @param[in] max_width 允许的最大宽度（用户空间），`<= 0` 表示不限制 / Max width in user space, `<= 0` for none
 *
 * @return 压缩比，`1.0` 表示不压缩 / The ratio, `1.0` meaning no condensation
 *
 * @note 用户空间宽度按矩阵的水平轴长 `sqrt(a²+b²)` 折算，与 `measureText` 的换算口径一致 /
 *       The user-space width is mapped through the matrix' horizontal axis length `sqrt(a²+b²)`, matching
 *       the conversion used by `measureText`
 */
static float condense_ratio(const HpeCanvas *c, int mask_w, float max_width)
{
    float scale = 1.0f, limit = 0.0f;
    if (max_width <= 0.0f || mask_w <= 0)
        return 1.0f;
    scale = sqrtf(c->a * c->a + c->b * c->b);
    if (scale < HPE_CANVAS_EPS)
        scale = 1.0f;
    limit = max_width * scale;
    if (limit < TEXT_CONDENSE_MIN)
        limit = TEXT_CONDENSE_MIN;
    if (limit >= (float)mask_w)
        return 1.0f;
    return limit / (float)mask_w;
}

/**
 * @brief 在设备空间量取文字宽度 / Measure a text run in device space
 *
 * @param[in] c 绘制表面 / The drawing surface
 * @param[in] text UTF-8 文本 / UTF-8 text
 * @param[in] len 字节数 / Byte count
 *
 * @return 前进宽度（设备像素）/ Advance width in device pixels
 */
static float text_width(HpeCanvas *c, const char *text, int len)
{
    HpeFont *font = text_font(c);
    if (!font)
        return 0.0f;
    return hpe_font_measure(font, text, len);
}

/**
 * @brief 把用户空间锚点换算成设备空间掩码原点 / Map the user-space anchor to the device mask origin
 *
 * @param[in]     c 绘制表面 / The drawing surface
 * @param[in]     x 锚点 X（用户空间）/ Anchor X in user space
 * @param[in]     y 锚点 Y（用户空间）/ Anchor Y in user space
 * @param[in]     width 文字宽度（设备像素）/ Text width in device pixels
 * @param[out]    ox 掩码左边界（设备空间）/ Mask left edge in device space
 * @param[out]    oy 基线行号（设备空间）/ Baseline row in device space
 */
static void text_origin(HpeCanvas *c, float x, float y, float width, int *ox, int *oy)
{
    float dx = 0, dy = 0;
    HpeFont *font = text_font(c);
    hpe_canvas_tf(c, x, y, &dx, &dy);
    dx -= align_shift(c, width);
    if (font)
        dy += baseline_shift(c, font);
    *ox = (int)floorf(dx);
    *oy = (int)floorf(dy);
}

/**
 * @brief 用当前字体与填充来源绘制一行文字 / Draw one text run with the current font and fill source
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     text UTF-8 文本 / UTF-8 text
 * @param[in]     x 锚点 X（用户空间）/ Anchor X in user space
 * @param[in]     y 锚点 Y（用户空间）/ Anchor Y in user space
 * @param[in]     max_width 允许的最大宽度（用户空间），`<= 0` 表示不限制 / Maximum width in user space; `<= 0` means unlimited
 *
 * @note 空串、`c` 为空或字体不可用时直接返回 / Returns for an empty string, a NULL surface or an unavailable font
 * @note 超宽时按 `maxWidth` 横向压缩，`text_align` 作用在压缩后的宽度上 /
 *       An over-wide run is condensed to `maxWidth`, and `text_align` applies to the condensed width
 */
void hpe_canvas_fill_text(HpeCanvas *c, const char *text, float x, float y, float max_width)
{
    const HpeTextMask *mask = NULL;
    HpeFont *font = NULL;
    float sx = 1.0f;
    int len = 0, ox = 0, oy = 0;
    if (!c || !text || !text[0])
        return;
    len = (int)strlen(text);
    if (len > HPE_CANVAS_TEXT_MAX)
        len = HPE_CANVAS_TEXT_MAX;
    font = text_font(c);
    mask = font ? hpe_font_mask(font, text, len) : NULL;
    if (!mask || !mask->coverage)
        return;
    sx = condense_ratio(c, mask->width, max_width);
    text_origin(c, x, y, (float)dest_width(mask, sx), &ox, &oy);
    blit_mask(c, ox, oy, mask, &c->fill_paint, sx);
}

/**
 * @brief 判断膨胀环内是否存在覆盖像素 / Test whether the dilation ring holds any covered pixel
 *
 * @param[in] mask 覆盖率掩码 / The coverage mask
 * @param[in] x 待测像素列 / Candidate column
 * @param[in] y 待测像素行 / Candidate row
 * @param[in] r 膨胀半径 / Dilation radius
 *
 * @return 存在覆盖像素返回 1 / 1 when a covered pixel is within the radius
 */
static int ring_hit(const HpeTextMask *mask, int x, int y, int r)
{
    int dy = 0, dx = 0;
    for (dy = -r; dy <= r; dy++) {
        int sy = y + dy;
        if (sy < 0 || sy >= mask->height)
            continue;
        for (dx = -r; dx <= r; dx++) {
            int sx = x + dx;
            if (sx < 0 || sx >= mask->width)
                continue;
            if (dx * dx + dy * dy > r * r)
                continue;
            if (mask->coverage[(size_t)sy * (size_t)mask->width + (size_t)sx])
                return 1;
        }
    }
    return 0;
}

/**
 * @brief 把压缩后的目标列映射回源列 / Map a condensed destination column back to a source column
 *
 * @param[in] col 目标列号（可为负，表示字形左侧的膨胀余量）/ Destination column, negative inside the left halo
 * @param[in] mask_w 掩码宽度 / Mask width
 * @param[in] sx 横向压缩比 / Horizontal ratio
 *
 * @return 源列号；越界值可能等于 `mask_w`，表示「落在字形之外」/ Source column; it may equal `mask_w`,
 *         meaning "outside the mask"
 */
static int stroke_src(int col, int mask_w, float sx)
{
    int s = col;
    if (col >= 0)
        s = (int)floorf((float)col / sx);
    return s > mask_w ? mask_w : s;
}

/**
 * @brief 判断某个目标像素是否落在描边环上 / Test whether a destination pixel lies on the outline ring
 *
 * @param[in] mask 覆盖率掩码 / The coverage mask
 * @param[in] col 目标列号 / Destination column
 * @param[in] row 目标行号 / Destination row
 * @param[in] r 膨胀半径 / Dilation radius
 * @param[in] sx 横向压缩比 / Horizontal ratio
 *
 * @return 需要描边返回 1 / 1 when the pixel must be stroked
 *
 * @note 字形内部的像素不描边；压缩后的内部判定走 `cov_at` 的箱式最大值 / Pixels inside the glyph are skipped,
 *       and the inside test uses the box maximum so condensation creates no holes
 */
static int stroke_hit(const HpeTextMask *mask, int col, int row, int r, float sx)
{
    if (row >= 0 && row < mask->height && col >= 0 && cov_at(mask, row, col, sx))
        return 0;
    return ring_hit(mask, stroke_src(col, mask->width, sx), row, r);
}

/**
 * @brief 沿描边环逐像素绘制 / Paint the outline ring pixel by pixel
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     ox 掩码左边界（设备空间）/ Mask left edge in device space
 * @param[in]     oy 基线行号（设备空间）/ Baseline row in device space
 * @param[in]     mask 覆盖率掩码 / The coverage mask
 * @param[in]     r 膨胀半径 / Dilation radius
 * @param[in]     sx 横向压缩比 / Horizontal ratio
 */
static void stroke_run(HpeCanvas *c, int ox, int oy, const HpeTextMask *mask, int r, float sx)
{
    int row = 0, col = 0, top = oy - mask->baseline, dw = dest_width(mask, sx);
    for (row = -r; row < mask->height + r; row++) {
        for (col = -r; col < dw + r; col++) {
            HpeColor col_at = {0};
            if (!stroke_hit(mask, col, row, r, sx))
                continue;
            col_at = hpe_canvas_paint_at(c, &c->stroke_paint, (float)(ox + col) + 0.5f,
                                         (float)(top + row) + 0.5f);
            hpe_canvas_put_pixel(c, ox + col, top + row, col_at);
        }
    }
}

/**
 * @brief 用当前字体与描边来源描边一行文字 / Stroke one text run with the current font and stroke source
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     text UTF-8 文本 / UTF-8 text
 * @param[in]     x 锚点 X（用户空间）/ Anchor X in user space
 * @param[in]     y 锚点 Y（用户空间）/ Anchor Y in user space
 * @param[in]     max_width 允许的最大宽度（用户空间），`<= 0` 表示不限制 / Maximum width in user space; `<= 0` means unlimited
 *
 * @note 轮廓取「掩码按半线宽膨胀后减去原掩码」，因此线宽被夹到 TEXT_DILATE_MAX / The outline is the mask
 *       dilated by half the line width minus the mask itself, so the radius is clamped to TEXT_DILATE_MAX
 * @note 压缩规则与 `hpe_canvas_fill_text` 相同 / Condensation follows the same rule as `hpe_canvas_fill_text`
 */
void hpe_canvas_stroke_text(HpeCanvas *c, const char *text, float x, float y, float max_width)
{
    const HpeTextMask *mask = NULL;
    HpeFont *font = NULL;
    float sx = 1.0f;
    int len = 0, ox = 0, oy = 0, r = 0;
    if (!c || !text || !text[0])
        return;
    len = (int)strlen(text);
    if (len > HPE_CANVAS_TEXT_MAX)
        len = HPE_CANVAS_TEXT_MAX;
    font = text_font(c);
    mask = font ? hpe_font_mask(font, text, len) : NULL;
    if (!mask || !mask->coverage)
        return;
    sx = condense_ratio(c, mask->width, max_width);
    text_origin(c, x, y, (float)dest_width(mask, sx), &ox, &oy);
    r = (int)ceilf(0.5f * c->line_width);
    if (r < 1) r = 1;
    if (r > TEXT_DILATE_MAX) r = TEXT_DILATE_MAX;
    stroke_run(c, ox, oy, mask, r, sx);
}

/**
 * @brief 量取一行文字的前进宽度 / Measure the advance width of one text run
 *
 * @param[in] c 绘制表面（可为 `NULL`）/ The surface, may be NULL
 * @param[in] text UTF-8 文本 / UTF-8 text
 *
 * @return 前进宽度（像素）；参数非法返回 0 / Advance width in pixels, 0 for invalid arguments
 *
 * @note 结果按当前矩阵的平均缩放折算回用户空间 / The result is converted back to user space by the average
 *       scale of the current matrix
 */
float hpe_canvas_measure_text(HpeCanvas *c, const char *text)
{
    float scale = 1.0f;
    int len = 0;
    if (!text)
        return 0.0f;
    len = (int)strlen(text);
    if (len > HPE_CANVAS_TEXT_MAX)
        len = HPE_CANVAS_TEXT_MAX;
    if (!c) {
        HpeFont *font = hpe_font_get(10.0f, HPE_CANVAS_NORMAL_WEIGHT, HPE_FONT_SANS);
        return font ? hpe_font_measure(font, text, len) : 0.0f;
    }
    scale = sqrtf(fabsf(c->a * c->d - c->b * c->c));
    if (scale < HPE_CANVAS_EPS)
        return 0.0f;
    return text_width(c, text, len) / scale;
}

/**
 * @brief 判断 `font` 简写里的字体族 / Classify the family named in a `font` shorthand
 *
 * @param[in] s 简写文本 / The shorthand text
 *
 * @return HpeFontFamily 取值 / An HpeFontFamily value
 *
 * @note 引擎只有三种字体族，具体字体名一律按 sans 处理 / The engine has three families; a concrete family
 *       name falls back to sans
 */
static int font_family_of(const char *s)
{
    if (strstr(s, "mono"))
        return HPE_FONT_MONO;
    if (strstr(s, "serif") && !strstr(s, "sans-serif"))
        return HPE_FONT_SERIF;
    return HPE_FONT_SANS;
}

/**
 * @brief 从 `font` 简写中解析像素字号 / Parse the pixel size out of a `font` shorthand
 *
 * @param[in] s 简写文本 / The shorthand text
 *
 * @return 字号；找不到 `px` 数值返回 0 / The size, or 0 when no `px` number is present
 *
 * @note 从 `px` 往前回扫数字与小数点 / Digits and a decimal point are scanned backwards from `px`
 */
static float font_size_of(const char *s)
{
    const char *hit = strstr(s, "px");
    const char *end = NULL, *start = NULL;
    if (!hit)
        return 0.0f;
    end = hit;
    start = end;
    while (start > s && (isdigit((unsigned char)start[-1]) || start[-1] == '.'))
        start--;
    if (start == end)
        return 0.0f;
    return (float)atof(start);
}

/**
 * @brief 设置 `font` 简写并解析出字号/字重/字体族 / Set the `font` shorthand
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     css `font` 简写文本 / The shorthand text
 *
 * @return 成功返回 0，缺少合法字号返回 -1（状态不变）/ 0 on success, -1 when the shorthand is invalid
 *
 * @note 只识别 `bold`/`700` 与三种字体族关键字 / Only `bold`/`700` and the three family keywords are recognised
 */
int hpe_canvas_set_font(HpeCanvas *c, const char *css)
{
    float size = 0.0f;
    if (!c || !css)
        return -1;
    size = font_size_of(css);
    if (size <= 0.0f)
        return -1;
    c->font_size = size;
    c->font_weight = (strstr(css, "bold") || strstr(css, "700")) ? HPE_CANVAS_BOLD_WEIGHT : HPE_CANVAS_NORMAL_WEIGHT;
    c->font_family = font_family_of(css);
    return 0;
}

/**
 * @brief 设置文本对齐与基线 / Set the text alignment and baseline
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     align 0 start/left、1 center、2 right/end / Alignment index
 * @param[in]     baseline 0..5 见 HPE_CANVAS_BASELINE_* / Baseline index
 *
 * @note 越界取值被夹到合法范围 / Out-of-range values are clamped
 */
void hpe_canvas_set_text_align(HpeCanvas *c, int align, int baseline)
{
    if (!c)
        return;
    if (align < HPE_CANVAS_ALIGN_START) align = HPE_CANVAS_ALIGN_START;
    if (align > HPE_CANVAS_ALIGN_RIGHT) align = HPE_CANVAS_ALIGN_RIGHT;
    if (baseline < HPE_CANVAS_BASELINE_ALPHABETIC) baseline = HPE_CANVAS_BASELINE_ALPHABETIC;
    if (baseline > HPE_CANVAS_BASELINE_IDEOGRAPHIC) baseline = HPE_CANVAS_BASELINE_IDEOGRAPHIC;
    c->text_align = align;
    c->text_baseline = baseline;
}
