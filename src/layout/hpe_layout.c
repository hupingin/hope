#include "layout/hpe_layout.h"
#include "layout/hpe_layout_columns.h"
#include "layout/hpe_layout_bidi.h"
#include "dom/hpe_dom_counter.h"
#include "html/hpe_html_picture.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/hpe_util.h"
#include "platform/hpe_platform.h"
#include "render/hpe_image.h"


typedef struct {
    float vw, vh;         /* viewport size; used as the initial containing block */
    float root_font_size; /* the root element's font size, for `rem` */
    /* abspos boxes are collected during the ordinary pass and positioned in a
     * deferred pass: a containing block ancestor's pad_box is only final once
     * its own subtree (which includes this abspos box) has been laid out */
    HpeBox **abspos;
    int abspos_count, abspos_cap;
    int abspos_fixup; /* 1 while the deferred pass runs: position immediately */
} LayoutCtx;

/**
 * @brief 初始化布局上下文 / Initialize a layout context
 *
 * @param[out]    ctx 布局上下文 / Layout context
 * @param[in]     vw 视口宽度 / Viewport width
 * @param[in]     vh 视口高度，非正时取 4*vw / Viewport height, 4*vw when not positive
 * @param[in]     root_font 根元素字号，非正时取 16 / Root font size, 16 when not positive
 */
static void layout_ctx_init(LayoutCtx *ctx, float vw, float vh, float root_font)
{
    ctx->vw = vw;
    ctx->vh = vh > 0.0f ? vh : vw * 4.0f;
    ctx->root_font_size = root_font > 0.0f ? root_font : HPE_DEFAULT_FONT_PX;
    ctx->abspos = NULL;
    ctx->abspos_count = 0;
    ctx->abspos_cap = 0;
    ctx->abspos_fixup = 0;
}

static void layout_abspos(LayoutCtx *ctx, HpeBox *box); /* defined below */

/**
 * @brief 执行延迟的绝对定位 pass 并释放收集缓冲 / Run the deferred abspos pass and release the collection buffer
 *
 * @param[in,out] ctx 布局上下文 / Layout context
 *
 * @note 收集序即文档序（外层先于内层），因此嵌套 abspos 的包含块在补算时已定稿；
 *       补算期间新发现的 abspos 直接就地定位 / Collection order is document order (outer before
 *       inner), so nested abspos containing blocks are final by fixup time; abspos found during
 *       the fixup itself is positioned immediately
 */
static void abspos_flush(LayoutCtx *ctx)
{
    int i = 0;
    ctx->abspos_fixup = 1;
    for (i = 0; i < ctx->abspos_count; i++)
        layout_abspos(ctx, ctx->abspos[i]);
    ctx->abspos_fixup = 0;
    free(ctx->abspos);
    ctx->abspos = NULL;
    ctx->abspos_count = 0;
    ctx->abspos_cap = 0;
}

/**
 * @brief 把一个 abspos 盒登记到延迟列表 / Queue an abspos box for the deferred pass
 *
 * @param[in,out] ctx 布局上下文 / Layout context
 * @param[in,out] box 待定位的流外盒 / The out-of-flow box to position later
 *
 * @note 缓冲扩容失败时退回立即定位，保证降级仍可见 / Falls back to immediate positioning when the buffer cannot grow
 */
static void abspos_queue(LayoutCtx *ctx, HpeBox *box)
{
    if (ctx->abspos_count == ctx->abspos_cap) {
        int ncap = ctx->abspos_cap ? ctx->abspos_cap * 2 : 16;
        HpeBox **ni = (HpeBox **)realloc(ctx->abspos, (size_t)ncap * sizeof(HpeBox *));
        if (!ni) {
            layout_abspos(ctx, box); /* degrade to the old immediate behaviour */
            return;
        }
        ctx->abspos = ni;
        ctx->abspos_cap = ncap;
    }
    ctx->abspos[ctx->abspos_count++] = box;
}

/**
 * @brief 取样式对应的字体对象 / Fetch the font object for a style
 *
 * @param[in]     st 计算样式 / Computed style
 *
 * @return 匹配字号/字重/字体族的字体 / Font matching the size, weight and family
 */

static HpeFont *font_for(const HpeStyle *st)
{
    const HpeFontFace *face = NULL;
    if (st->set3 & HPE_PROP3_FONT_FACE)
        face = hpe_font_face_match(st->font_face, st->font_weight, 0, 'A');
    if (face)
        return hpe_font_get_named(st->font_size, face->weight, face->face_name,
                                  face->ranges, face->range_count);
    return hpe_font_get(st->font_size, st->font_weight, st->family);
}

/**
 * @brief 解析长度值（含 em/rem/vw/vh/ch 等相对单位）/ Resolve a length value including relative units like `em`/`rem`/`vw`/`vh`/`ch`
 *
 * @param[in]     ctx 布局上下文，可为 NULL / Layout context, may be NULL
 * @param[in]     st 计算样式 / Computed style
 * @param[in]     len 待解析的长度 / Length to resolve
 * @param[in]     base 百分比等相对长度所依据的基准 / Basis for percentages and other relative lengths
 *
 * @return 解析后的像素长度 / Resolved length in pixels
 *
 * @note `ch` 需要元素自身字体中 `0` 字形的步进宽度 / `ch` needs the advance of the `0` glyph in the element's own font
 */
static float resolve_len(const LayoutCtx *ctx, const HpeStyle *st, HpeLength len, float base)
{
    float ch = 0.0f;
    if (len.unit == HPE_LEN_CH) {
        HpeFont *f = font_for(st);
        if (f)
            ch = hpe_font_advance(f, '0');
    }
    return hpe_len_resolve_full(len, base, st->font_size, ctx ? ctx->root_font_size : 0.0f,
                                ctx ? ctx->vw : 0.0f, ctx ? ctx->vh : 0.0f, ch);
}

/**
 * @brief 解析盒子边（padding/border/尺寸）长度并截断负值 / Resolve a box-side length, clamping negatives to zero
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in]     st 计算样式 / Computed style
 * @param[in]     len 待解析的长度 / Length to resolve
 * @param[in]     base 相对长度基准 / Basis for relative lengths
 *
 * @return 非负的像素长度 / Non-negative length in pixels
 */
static float side_px(const LayoutCtx *ctx, const HpeStyle *st, HpeLength len, float base)
{
    float v = resolve_len(ctx, st, len, base);
    return v < 0.0f ? 0.0f : v;
}

/**
 * @brief 解析外边距长度（可为负，`auto` 视为 0）/ Resolve a margin length, negative allowed, `auto` as 0
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in]     st 计算样式 / Computed style
 * @param[in]     len 外边距长度 / Margin length
 * @param[in]     base 相对长度基准 / Basis for relative lengths
 *
 * @return 像素外边距 / Margin in pixels
 *
 * @note `auto` 由块级/flex 流程自行分配后写回具体像素值 / The block and flex passes resolve `auto` themselves and write a concrete px length back
 */
static float margin_px(const LayoutCtx *ctx, const HpeStyle *st, HpeLength len, float base)
{
    if (len.unit == HPE_LEN_AUTO)
        return 0.0f;
    return resolve_len(ctx, st, len, base);
}

/**
 * @brief 求样式对应的行高 / Resolve the line height of a style
 *
 * @param[in]     st 计算样式 / Computed style
 * @param[in]     font 字体对象 / Font object
 *
 * @return 行高（像素）/ Line height in pixels
 *
 * @note `line-height` 为负时按字号比例换算，为 0 时回退到字体自身的行高 / A negative `line-height` is a factor of the font size; 0 falls back to the font's own line height
 */
static float style_line_height(const HpeStyle *st, HpeFont *font)
{
    if (st->line_height < 0.0f)
        return -st->line_height * st->font_size;
    if (st->line_height > 0.0f)
        return st->line_height;
    return hpe_font_line_height(font);
}

/**
 * @brief 判断码点是否落在 CJK 范围 / Test whether a code point lies in a CJK range
 *
 * @param[in]     cp Unicode 码点 / Unicode code point
 *
 * @return 属于 CJK 返回 1，否则 0 / 1 for a CJK code point, else 0
 */
static int is_cjk(uint32_t cp)
{
    return (cp >= HPE_UNI_HANGUL_JAMO_LO && cp <= HPE_UNI_HANGUL_JAMO_HI) || (cp >= HPE_UNI_CJK_RADICAL_LO && cp <= HPE_UNI_CJK_RADICAL_HI) ||
           (cp >= HPE_UNI_HANGUL_SYLLABLE_LO && cp <= HPE_UNI_HANGUL_SYLLABLE_HI) || (cp >= HPE_UNI_CJK_COMPAT_LO && cp <= HPE_UNI_CJK_COMPAT_HI) ||
           (cp >= HPE_UNI_CJK_STROKE_LO && cp <= HPE_UNI_CJK_STROKE_HI) || (cp >= HPE_UNI_HALFWIDTH_LO && cp <= HPE_UNI_HALFWIDTH_HI) ||
           (cp >= HPE_UNI_SUPPLEMENTAL_CJK_LO && cp <= HPE_UNI_SUPPLEMENTAL_CJK_HI);
}

/**
 * @brief 把四边外边距解析进数组 / Resolve the four margin sides into an array
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in]     st 计算样式 / Computed style
 * @param[in]     base 相对长度基准 / Basis for relative lengths
 * @param[out]    m 接收 top/right/bottom/left 外边距 / Receives margins in top/right/bottom/left order
 */
static void resolve_margins(const LayoutCtx *ctx, const HpeStyle *st, float base, float m[4])
{
    int i = 0;
    for (i = 0; i < 4; i++)
        m[i] = margin_px(ctx, st, st->margin[i], base);
}

/**
 * @brief 按 CSS 2.1 §8.3.1 折叠两个相邻垂直外边距 / Collapse two adjoining vertical margins per CSS 2.1 §8.3.1
 *
 * @param[in]     a 第一个外边距 / First margin
 * @param[in]     b 第二个外边距 / Second margin
 *
 * @return 折叠后的外边距 / Collapsed margin
 *
 * @note 同为正经取较大者，同为负取更负者，异号取和 / Both positive takes the larger, both negative the more negative, mixed signs their sum
 */
static float collapse_margins(float a, float b)
{
    if (a >= 0.0f && b >= 0.0f)
        return a > b ? a : b;
    if (a < 0.0f && b < 0.0f)
        return a < b ? a : b;
    return a + b;
}

/* spacing between two adjacent glyphs of a run; `sp` carries the resolved
 * letter/word spacing of the run's style (see LayoutCtx-adjacent helpers). */
typedef struct {
    float letter; /* letter-spacing: added after every glyph */
    float word;   /* word-spacing: added after every inter-word space */
} TextSpacing;

/**
 * @brief 解析 letter-spacing 与 word-spacing / Resolve `letter-spacing` and `word-spacing`
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in]     st 计算样式 / Computed style
 * @param[in]     base 相对长度基准 / Basis for relative lengths
 *
 * @return 字形间距参数 / Glyph spacing parameters
 *
 * @note 负 letter-spacing 不支持，按 0 处理 / Negative tracking is not modelled and is clamped to 0
 */
static TextSpacing text_spacing(const LayoutCtx *ctx, const HpeStyle *st, float base)
{
    TextSpacing sp = {0};
    sp.letter = resolve_len(ctx, st, st->letter_spacing, base);
    sp.word = resolve_len(ctx, st, st->word_spacing, base);
    if (sp.letter < 0.0f)
        sp.letter = 0.0f; /* negative tracking is not modelled */
    return sp;
}

/**
 * @brief 在文档坐标中平移一个盒及其整棵子树 / Translate a box and its whole subtree in document space
 *
 * @param[in,out] box 待平移的盒 / Box to translate
 * @param[in]     dx X 方向偏移 / Delta X
 * @param[in]     dy Y 方向偏移 / Delta Y
 *
 * @note 同时平移三个盒矩形与所有行的 y / Shifts all three box rects and every line's y as well
 */
static void box_shift(HpeBox *box, float dx, float dy)
{
    HpeBox *c = NULL;
    int i = 0;
    box->border_box.x += dx;
    box->border_box.y += dy;
    box->content_box.x += dx;
    box->content_box.y += dy;
    box->pad_box.x += dx;
    box->pad_box.y += dy;
    for (i = 0; i < box->line_count; i++)
        box->lines[i].y += dy;
    for (c = box->first_child; c; c = c->next)
        box_shift(c, dx, dy);
}

/**
 * @brief 新建一个零初始化的布局盒 / Create a zero-initialised layout box
 *
 * @param[in]     kind 盒类型 / Box kind
 *
 * @return 新分配的盒 / Newly allocated box
 */
static HpeBox *box_new(HpeBoxKind kind)
{
    HpeBox *box = (HpeBox *)hpe_calloc(1, sizeof(HpeBox));
    box->kind = kind;
    /* a negative sticky inset means "that longhand was `auto`", i.e. no clamp;
     * it cannot be the zero initialiser because `top: 0` is a legal clamp */
    box->sticky_inset_top = -1.0f;
    box->sticky_inset_bottom = -1.0f;
    return box;
}

/**
 * @brief 把一个盒追加为父盒的最后一个子盒 / Append a box as the parent's last child
 *
 * @param[in,out] parent 父盒 / Parent box
 * @param[in,out] child 待追加的子盒 / Child box to append
 */
static void box_append(HpeBox *parent, HpeBox *child)
{
    child->parent = parent;
    if (parent->last_child) {
        parent->last_child->next = child;
        parent->last_child = child;
    } else {
        parent->first_child = parent->last_child = child;
    }
}

/* forward declarations (functions are mutually recursive) */
static float layout_block(LayoutCtx *ctx, HpeBox *box, float x, float y, float avail_width,
                          float avail_height);
static void layout_inline_block(LayoutCtx *ctx, HpeBox *box, float parent_inner_w);
static float measure_preferred_w(LayoutCtx *ctx, HpeBox *box);
/* the grid pass sizes its `auto` columns from the items' max-content widths,
 * so it needs the table helper before the table section is defined */
static float table_cell_pref_w(LayoutCtx *ctx, HpeBox *cell);
/* ---------------- box tree ---------------- */



static HpeBox *build_element(HpeDomNode *node, HpeStylesheet *sheet,
                             const HpeStyle *parent_style);

/**
 * @brief 为 `<svg>` 元素构造替换块盒 / Build the replaced block box for an `<svg>` element
 *
 * @param[in]     node `<svg>` DOM 节点 / The `<svg>` DOM node
 * @param[in]     style 计算样式 / Computed style
 *
 * @return 对应的块盒 / The corresponding block box
 *
 * @note 固有尺寸取自 `width`/`height` 属性；子树由 hpe_svg_paint 直接从 DOM 绘制，不建盒 / Intrinsic size comes from the `width`/`height` attributes; the subtree is painted from the DOM by hpe_svg_paint instead of being turned into boxes
 */
static HpeBox *build_svg_box(HpeDomNode *node, HpeStyle style)
{
    const char *aw = hpe_dom_attr(node, "width");
    const char *ah = hpe_dom_attr(node, "height");
    float w = aw ? (float)atof(aw) : 0.0f;
    float h = ah ? (float)atof(ah) : 0.0f;
    HpeBox *box = NULL;
    if (w > 0.0f)
        style.width = hpe_len_px(w);
    if (h > 0.0f)
        style.height = hpe_len_px(h);
    box = box_new(HPE_BOX_BLOCK);
    box->node = node;
    box->style = style;
    return box;
}

/**
 * @brief 为 `<img>` 元素构造替换盒 / Build the replaced box for an `<img>` element
 *
 * @details 解码 `src` 取得固有像素尺寸，把它记在盒上供排版求解 used 尺寸；作者通过 CSS
 *          或 `width`/`height` 属性声明的尺寸优先，属性值只在样式未声明对应长属性时生效。
 *          The `src` is decoded to obtain the intrinsic pixel size, which the box records so
 *          layout can solve the used size; an author size from CSS or the `width`/`height`
 *          attributes wins, with the attributes applied only when the corresponding longhand
 *          was not declared by any style rule.
 *
 * @param[in]     node `<img>` DOM 节点 / The `<img>` DOM node
 * @param[in]     style 计算样式 / Computed style
 *
 * @return 对应的盒 / The corresponding box
 *
 * @note 解码失败时盒仍有固有尺寸 0×0，CSS 尺寸仍可让它占位 / On a decode failure the box still has a 0x0 intrinsic size and a CSS size can still give it a box
 *
 * @see build_svg_box build_element
 */
static HpeBox *build_img_box(HpeDomNode *node, HpeStyle style)
{
    const char *src = hpe_html_picture_src(node, 0, 1.0f);
    const char *aw = hpe_dom_attr(node, "width");
    const char *ah = hpe_dom_attr(node, "height");
    HpeBox *box = NULL;
    const HpeImage *img = NULL;
    char path[1024] = {0};

    /* an `<img>` is inline-level by default; an author `display: block` (or
     * `inline-block`) is honoured, and absolute/fixed positioning blockifies it
     * exactly like an ordinary element */
    if (style.position == HPE_POS_ABSOLUTE || style.position == HPE_POS_FIXED ||
        style.display == HPE_DISPLAY_BLOCK || style.display == HPE_DISPLAY_FLEX ||
        style.display == HPE_DISPLAY_GRID || style.display == HPE_DISPLAY_TABLE ||
        style.display == HPE_DISPLAY_FLOW_ROOT)
        box = box_new(HPE_BOX_BLOCK);
    else
        box = box_new(HPE_BOX_INLINE_BLOCK);

    box->node = node;
    box->is_replaced = 1;
    box->repl_css_w = style.width;
    box->repl_css_h = style.height;

    if (src && src[0] && hpe_image_resolve_url(src, path, sizeof(path)))
        img = hpe_image_cache_get(hpe_image_shared_cache(), path, HPE_IMG_UNKNOWN, -1, -1);
    if (img) {
        box->repl_w = img->width;
        box->repl_h = img->height;
    }

    /* the `width`/`height` attributes are presentational hints: they lose to any
     * authored CSS declaration, so only fill a longhand that is still `auto` */
    if (aw && aw[0] && style.width.unit == HPE_LEN_AUTO)
        box->repl_css_w = hpe_len_px((float)atof(aw));
    if (ah && ah[0] && style.height.unit == HPE_LEN_AUTO)
        box->repl_css_h = hpe_len_px((float)atof(ah));

    box->style = style;
    return box;
}

/**
 * @brief 判断一个元素是否按替换盒处理的表单控件 / Test whether an element is a replaced form control
 *
 * @details input 的 button 型（button/submit/reset）走普通盒（文本子节点排版）；
 *          其余 input 与 select / progress / meter 是替换盒。
 *          A button-type `input` (button/submit/reset) takes the ordinary box path
 *          (its label text is laid out); the other input types plus `select`,
 *          `progress` and `meter` are replaced boxes.
 *
 * @param[in] node 目标元素 / Target element
 *
 * @return 是替换型控件返回 1 / 1 when the element is a replaced control
 */
int form_is_replaced_control(const HpeDomNode *node)
{
    const char *tag = node && node->tag ? node->tag : NULL;
    const char *type = NULL;

    if (!tag)
        return 0;
    if (!strcmp(tag, "select") || !strcmp(tag, "progress") || !strcmp(tag, "meter"))
        return 1;
    if (strcmp(tag, "input"))
        return 0;
    type = hpe_dom_attr(node, "type");
    if (!type || !*type)
        return 1; /* the text default */
    return strcmp(type, "button") && strcmp(type, "submit") && strcmp(type, "reset") &&
           strcmp(type, "image") && strcmp(type, "hidden");
}

/**
 * @brief 求替换型控件的固有尺寸 / Solve a replaced control's intrinsic size
 *
 * @details 尺寸表对齐 Chrome 默认：文本类 170x22、勾选类 13x13、滑杆 130x16、
 *          颜色 44x23、文件 210x22、select 170x22、进度 160x16、度量 120x16；
 *          文本类还吃 `size` 属性提示。
 *          The table mirrors Chrome's defaults: 170x22 text-like, 13x13 checks,
 *          130x16 range, 44x23 colour, 210x22 file, 170x22 select, 160x16 progress
 *          and 120x16 meter; the `size` attribute is a hint for the text family.
 */
static void form_intrinsic_size(const HpeDomNode *node, int *w, int *h)
{
    const char *tag = node->tag;
    const char *type = hpe_dom_attr(node, "type");

    *w = HPE_FORM_DEFAULT_W;
    *h = HPE_FORM_DEFAULT_H;
    if (!strcmp(tag, "select"))
        return;
    if (!strcmp(tag, "progress")) {
        *w = HPE_FORM_PROGRESS_W;
        *h = HPE_FORM_BAR_H;
        return;
    }
    if (!strcmp(tag, "meter")) {
        *w = HPE_FORM_METER_W;
        *h = HPE_FORM_BAR_H;
        return;
    }
    if (!type || !*type)
        return;
    if (!strcmp(type, "checkbox") || !strcmp(type, "radio")) {
        *w = HPE_FORM_CHECK_PX;
        *h = HPE_FORM_CHECK_PX;
    } else if (!strcmp(type, "range")) {
        *w = HPE_FORM_RANGE_W;
        *h = HPE_FORM_RANGE_H;
    } else if (!strcmp(type, "color")) {
        *w = HPE_FORM_COLOR_W;
        *h = HPE_FORM_COLOR_H;
    } else if (!strcmp(type, "file")) {
        *w = HPE_FORM_FILE_W;
        *h = HPE_FORM_DEFAULT_H;
    } else {
        int size = atoi(hpe_dom_attr(node, "size") ? hpe_dom_attr(node, "size") : "");
        if (size > 0 && size < HPE_FORM_TEXT_SIZE_MAX)
            *w = size * HPE_FORM_CHAR_ADVANCE + HPE_FORM_TEXT_PADDING;
    }
}

/**
 * @brief 为替换型表单控件构建盒 / Build the box for a replaced form control
 *
 * @param[in]     node 控件元素 / The control element
 * @param[in]     style 计算样式 / The computed style
 *
 * @return 替换盒 / The replaced box
 *
 * @note 与 `<img>` 相同的替换盒机制：固有尺寸 + 作者 CSS 尺寸解算使用尺寸 /
 *       The same replaced-box mechanism as `<img>`: intrinsic size plus authored
 *       CSS size solve for the used size
 *
 * @see build_img_box form_intrinsic_size
 */
static HpeBox *build_form_box(HpeDomNode *node, HpeStyle style)
{
    HpeBox *box = NULL;
    int w = 0, h = 0;

    if (style.position == HPE_POS_ABSOLUTE || style.position == HPE_POS_FIXED ||
        style.display == HPE_DISPLAY_BLOCK || style.display == HPE_DISPLAY_FLEX ||
        style.display == HPE_DISPLAY_GRID || style.display == HPE_DISPLAY_TABLE ||
        style.display == HPE_DISPLAY_FLOW_ROOT)
        box = box_new(HPE_BOX_BLOCK);
    else
        box = box_new(HPE_BOX_INLINE_BLOCK);
    box->node = node;
    box->is_replaced = 1;
    box->repl_css_w = style.width;
    box->repl_css_h = style.height;
    form_intrinsic_size(node, &w, &h);
    box->repl_w = w;
    box->repl_h = h;
    box->style = style;
    return box;
}

/* 媒体元素缺省固有尺寸 / Default intrinsic sizes of media elements */
#define HPE_MEDIA_AUDIO_W 300
#define HPE_MEDIA_AUDIO_H 54
#define HPE_MEDIA_VIDEO_W 300
#define HPE_MEDIA_VIDEO_H 150

/**
 * @brief 为 `<audio>` / `<video>` 构造替换盒 / Build the replaced box for a media element
 *
 * @param[in]     node 媒体 DOM 节点 / The media DOM node
 * @param[in]     style 计算样式 / Computed style
 *
 * @return 替换盒 / The replaced box
 *
 * @note 缺省固有尺寸 audio 300×54、video 300×150，`width`/`height` 属性可覆盖；
 *       作者 CSS 尺寸优先 / Defaults are 300x54 for audio and 300x150 for video;
 *       width/height attributes override them and authored CSS wins
 */
static HpeBox *build_media_box(HpeDomNode *node, HpeStyle style)
{
    const char *aw = hpe_dom_attr(node, "width");
    const char *ah = hpe_dom_attr(node, "height");
    int is_video = node->tag && !strcmp(node->tag, "video");
    int w = is_video ? HPE_MEDIA_VIDEO_W : HPE_MEDIA_AUDIO_W;
    int h = is_video ? HPE_MEDIA_VIDEO_H : HPE_MEDIA_AUDIO_H;
    HpeBox *box = NULL;
    if (aw && aw[0])
        w = atoi(aw);
    if (ah && ah[0])
        h = atoi(ah);
    if (style.position == HPE_POS_ABSOLUTE || style.position == HPE_POS_FIXED ||
        style.display == HPE_DISPLAY_BLOCK || style.display == HPE_DISPLAY_FLEX ||
        style.display == HPE_DISPLAY_GRID || style.display == HPE_DISPLAY_TABLE ||
        style.display == HPE_DISPLAY_FLOW_ROOT)
        box = box_new(HPE_BOX_BLOCK);
    else
        box = box_new(HPE_BOX_INLINE_BLOCK);
    box->node = node;
    box->is_replaced = 1;
    box->repl_css_w = style.width;
    box->repl_css_h = style.height;
    box->repl_w = w;
    box->repl_h = h;
    box->style = style;
    return box;
}

/**
 * @brief 为 `<canvas>` 构造替换盒 / Build the replaced box for a `<canvas>`
 *
 * @param[in,out] node canvas DOM 节点 / The canvas DOM node
 * @param[in]     style 计算样式 / Computed style
 *
 * @return 替换盒 / The replaced box
 *
 * @note 固有尺寸取 width/height 属性（默认 300×150），作者 CSS 尺寸优先 / Intrinsic size comes from width/height attributes (default 300x150), authored CSS wins
 */
static HpeBox *build_canvas_box(HpeDomNode *node, HpeStyle style)
{
    const char *aw = hpe_dom_attr(node, "width");
    const char *ah = hpe_dom_attr(node, "height");
    HpeBox *box = NULL;
    int w = HPE_CANVAS_INTRINSIC_W, h = HPE_CANVAS_INTRINSIC_H;

    if (style.position == HPE_POS_ABSOLUTE || style.position == HPE_POS_FIXED ||
        style.display == HPE_DISPLAY_BLOCK || style.display == HPE_DISPLAY_FLEX ||
        style.display == HPE_DISPLAY_GRID || style.display == HPE_DISPLAY_TABLE ||
        style.display == HPE_DISPLAY_FLOW_ROOT)
        box = box_new(HPE_BOX_BLOCK);
    else
        box = box_new(HPE_BOX_INLINE_BLOCK);
    if (aw && aw[0] && atoi(aw) > 0) w = atoi(aw);
    if (ah && ah[0] && atoi(ah) > 0) h = atoi(ah);
    if (w > HPE_LAYOUT_DIM_CAP) w = HPE_LAYOUT_DIM_CAP;
    if (h > HPE_LAYOUT_DIM_CAP) h = HPE_LAYOUT_DIM_CAP;
    box->node = node;
    box->is_replaced = 1;
    box->repl_css_w = style.width;
    box->repl_css_h = style.height;
    box->repl_w = w;
    box->repl_h = h;
    box->style = style;
    return box;
}

/**
 * @brief 为一个元素的 `::before` / `::after` 生成内容盒 / Build the generated-content box for `::before` / `::after`
 *
 * @details 依次求值两份样式：先把父选择器链上的伪元素规则套用一次（`hpe_css_compute_pseudo`），仅当 `content` 非 `none` 时生成盒；`attr(name)` 形式的 `content` 在此时从节点属性解析为文本。
 *          Two styles are evaluated in turn: the pseudo-element rules matching the parent are applied via `hpe_css_compute_pseudo`, a box is only built when `content` is not `none`, and an `attr(name)` `content` is resolved to text from the node's attribute at this point.
 *
 * @param[in]     node 宿主元素 / Host element
 * @param[in]     sheet 样式表 / Stylesheet
 * @param[in]     parent_style 宿主元素的计算样式 / The host element's computed style
 * @param[in]     which `HPE_PE_BEFORE` 或 `HPE_PE_AFTER` / `HPE_PE_BEFORE` or `HPE_PE_AFTER`
 *
 * @return 生成盒；`content` 为 `none`/`normal` 或伪元素不可见时返回 `NULL` / The generated box, or `NULL` when `content` is `none`/`normal` or the pseudo-element is not visible
 *
 * @note 生成盒沿用宿主元素的 `display`（行内级或块级），文本来自 `content` / The generated box reuses the host's `display` (inline or block level) and its text comes from `content`
 *
 * @see build_children build_element
 */
/**
 * @brief 把 content 中的 @@N@@ 占位替换为 counter 当前值 / Substitute the @@N@@ placeholder with a counter value
 *
 * @param[in,out] style 伪元素样式 / Pseudo-element style
 * @param[in] node 宿主节点 / Host node
 */
static void pseudo_resolve_counter(HpeStyle *style, HpeDomNode *node)
{
    char joined[HPE_CONTENT_MAX] = {0};
    char val[32] = {0};
    const char *at = NULL;
    int v = 0;
    size_t pre = 0;
    if (!style->content_counter[0])
        return;
    v = hpe_dom_counter_value(node, style->content_counter);
    snprintf(val, sizeof(val), "%d", v);
    at = strstr(style->content, "@@N@@");
    if (!at)
        return;
    pre = (size_t)(at - style->content);
    snprintf(joined, sizeof(joined), "%.*s%s%s", (int)pre, style->content, val, at + 5);
    snprintf(style->content, sizeof(style->content), "%s", joined);
}

/**
 * @brief 为元素构造生成内容伪元素盒 / Build the box for a generated-content pseudo-element
 *
 * @param[in]     node 宿主元素 / Host element
 * @param[in]     sheet 样式表 / Stylesheet
 * @param[in]     parent_style 父元素计算样式 / Parent computed style
 * @param[in]     which 伪元素种类 / Pseudo-element kind
 *
 * @return 伪元素盒；无 `content` 返回 NULL / The pseudo box, or NULL when there is no `content`
 *
 * @see hpe_css_compute_pseudo pseudo_resolve_counter
 */
static HpeBox *build_pseudo_box(HpeDomNode *node, HpeStylesheet *sheet, const HpeStyle *parent_style,
                                int which)
{
    HpeStyle style = {0};
    HpeBox *box = NULL;
    const char *txt = NULL;

    hpe_css_compute_pseudo(sheet, node, parent_style, which, &style);
    if (!style.has_content)
        return NULL;
    txt = style.content;
    if (style.attr_content[0]) {
        const char *av = hpe_dom_attr(node, style.attr_content);
        char joined[HPE_CONTENT_MAX] = {0};
        snprintf(joined, sizeof(joined), "%s%s", txt, av ? av : "");
        snprintf(style.content, sizeof(style.content), "%s", joined);
        style.attr_content[0] = '\0';
        txt = style.content;
    }
    pseudo_resolve_counter(&style, node);
    txt = style.content;
    if (!txt[0])
        return NULL;
    /* A generated box carries text directly, so it has to be a text box: the
     * inline walker only turns HPE_BOX_TEXT into text runs, and letting an
     * anonymous inline carry the text would leak its style onto the siblings.
     * Block-level content is wrapped in a block box holding that text box. */
    if (style.display == HPE_DISPLAY_BLOCK || style.display == HPE_DISPLAY_FLEX ||
        style.display == HPE_DISPLAY_GRID || style.display == HPE_DISPLAY_TABLE ||
        style.display == HPE_DISPLAY_FLOW_ROOT) {
        HpeBox *outer = box_new(HPE_BOX_BLOCK);
        HpeBox *inner = box_new(HPE_BOX_TEXT);
        outer->node = node;
        outer->style = style;
        inner->node = node;
        inner->style = style;
        inner->text = hpe_strdup(txt);
        inner->text_len = (int)strlen(txt);
        inner->owns_text = 1;
        box_append(outer, inner);
        return outer;
    }
    box = box_new(HPE_BOX_TEXT);
    box->node = node;
    box->style = style;
    box->text = hpe_strdup(txt); /* owned; released by hpe_layout_free */
    box->text_len = (int)strlen(txt);
    box->owns_text = 1;
    return box;
}

/**
 * @brief 递归构建节点的子盒 / Recursively build the child boxes of a node
 *
 * @param[in,out] box 父盒 / Parent box
 * @param[in]     node 父 DOM 节点 / Parent DOM node
 * @param[in]     sheet 样式表 / Stylesheet
 * @param[in]     style 父元素样式 / Parent style
 *
 * @note 元素子节点递归建盒，文本子节点生成文本盒；首尾各尝试一次 `::before` / `::after` 生成盒 / Element children recurse, text children become text boxes, and a `::before` / `::after` generated box is attempted at the head and tail
 *
 * @see build_pseudo_box build_element
 */
/**
 * @brief 求盒树构建时应遍历的 DOM 子节点容器 / Resolve whose children a box should build
 *
 * @param[in] node 当前 DOM 节点 / Current DOM node
 *
 * @return shadow host 用 shadow root；`<slot>` 用宿主的 light children；其余用自身 /
 *         The shadow root for a host, the host's light children for `<slot>`, otherwise the node
 */
static HpeDomNode *build_child_source(const HpeDomNode *node)
{
    if (node->shadow_root)
        return node->shadow_root;
    if (node->tag && !strcmp(node->tag, "slot") && node->parent &&
        node->parent->type == HPE_NODE_FRAGMENT && node->parent->parent)
        return node->parent->parent;
    return (HpeDomNode *)node;
}

/**
 * @brief 递归构建节点的子盒 / Recursively build the child boxes of a node
 *
 * @param[in,out] box 父盒 / Parent box
 * @param[in]     node 父 DOM 节点 / Parent DOM node
 * @param[in]     sheet 样式表 / Stylesheet
 * @param[in]     style 父元素样式 / Parent style
 *
 * @note shadow host 用 shadow root 的内容、`<slot>` 用 light children；首尾各尝试一次
 *       `::before` / `::after` / A shadow host uses its shadow root and `<slot>` uses the light
 *       children; `::before` / `::after` are attempted at the head and tail
 *
 * @see build_child_source build_pseudo_box build_element
 */
static void build_children(HpeBox *box, HpeDomNode *node, HpeStylesheet *sheet,
                           const HpeStyle *style)
{
    HpeDomNode *child = NULL;
    HpeDomNode *src = build_child_source(node);
    HpeBox *gen = NULL;
    int closed_details = node->tag && !strcmp(node->tag, "details") &&
                         !hpe_dom_attr(node, "open");
    gen = build_pseudo_box(node, sheet, style, HPE_PE_BEFORE);
    if (gen)
        box_append(box, gen);
    for (child = src->first_child; child; child = child->next_sibling) {
        HpeBox *cb = NULL;
        /* a closed <details> exposes only its <summary> / 关闭的 details 只呈现 summary */
        if (closed_details && !(child->tag && !strcmp(child->tag, "summary")))
            continue;
        if (child->type == HPE_NODE_ELEMENT) {
            cb = build_element(child, sheet, style);
        } else if (child->type == HPE_NODE_TEXT) {
            if (child->text && child->text[0]) {
                HpeStyle tstyle = {0};
                hpe_css_compute(sheet, NULL, style, &tstyle);
                cb = box_new(HPE_BOX_TEXT);
                cb->node = child;
                cb->style = tstyle;
                cb->text = child->text;
                cb->text_len = (int)strlen(child->text);
            }
        }
        if (cb)
            box_append(box, cb);
    }
    gen = build_pseudo_box(node, sheet, style, HPE_PE_AFTER);
    if (gen)
        box_append(box, gen);
}

/**
 * @brief 为一个元素构建盒子树 / Build the box subtree for one element
 *
 * @param[in]     node 元素 DOM 节点 / Element DOM node
 * @param[in]     sheet 样式表 / Stylesheet
 * @param[in]     parent_style 父元素样式 / Parent style
 *
 * @return 根盒；`display:none` 时返回 `NULL` / The root box, or `NULL` for `display:none`
 *
 * @note 绝对/固定定位盒块化，浮动盒作为原子行内级（收缩适应）盒处理 / Absolutely and fixed positioned boxes blockify; floated boxes become atomic inline-level shrink-to-fit boxes
 */
static HpeBox *build_element(HpeDomNode *node, HpeStylesheet *sheet, const HpeStyle *parent_style)
{
    HpeStyle style = {0};
    HpeBox *box = NULL;

    hpe_css_compute(sheet, node, parent_style, &style);
    if (style.display == HPE_DISPLAY_NONE)
        return NULL;

    /* flex / grid items blockify: an inline child of a flex or grid container
     * is a block box (CSS Flexbox §4, CSS Grid §6), which is also what keeps
     * its text from being dropped by the flex/grid pass. */
    if (parent_style &&
        (parent_style->display == HPE_DISPLAY_FLEX || parent_style->display == HPE_DISPLAY_GRID) &&
        style.display == HPE_DISPLAY_INLINE)
        style.display = HPE_DISPLAY_BLOCK;

    if (!strcmp(node->tag, "svg"))
        return build_svg_box(node, style);
    if (!strcmp(node->tag, "img"))
        return build_img_box(node, style);
    if (!strcmp(node->tag, "audio") || !strcmp(node->tag, "video"))
        return build_media_box(node, style);
    if (!strcmp(node->tag, "canvas"))
        return build_canvas_box(node, style);
    if (form_is_replaced_control(node))
        return build_form_box(node, style);

    /* absolutely / fixed positioned boxes blockify their display;
     * floated boxes are laid out as atomic inline-level (shrink-to-fit) boxes.
     * Every table-internal display (table, row-group, row, cell, caption) is
     * block-level here: the table pass gives them their real geometry. */
    if (style.position == HPE_POS_ABSOLUTE || style.position == HPE_POS_FIXED)
        box = box_new(HPE_BOX_BLOCK);
    else if (style.float_side != HPE_FLOAT_NONE || style.display == HPE_DISPLAY_INLINE_BLOCK)
        box = box_new(HPE_BOX_INLINE_BLOCK);
    else if (style.display == HPE_DISPLAY_INLINE)
        box = box_new(HPE_BOX_INLINE);
    else
        box = box_new(HPE_BOX_BLOCK);

    box->node = node;
    box->style = style;
    build_children(box, node, sheet, &style);
    return box;
}


typedef struct {
    const char *text;
    int len;
    const HpeStyle *style;
    int hard_break;
    HpeBox *atomic_box; /* non-NULL => atomic inline-level (inline-block) box */
    HpeBox *inline_box; /* non-NULL => inline open/close marker (`open` flag) */
    int open;           /* 1 = inline box opens here, 0 = closes here */
} HpeSegment;

typedef struct {
    HpeSegment *items;
    int count;
    size_t cap;
} HpeParagraph;

/**
 * @brief 向段落追加一个文本片段 / Append a text segment to a paragraph
 *
 * @param[in,out] para 段落 / Paragraph
 * @param[in]     text 片段文本 / Segment text
 * @param[in]     len 文本字节长度 / Segment byte length
 * @param[in]     style 片段样式 / Segment style
 * @param[in]     br 硬换行标志 / Hard-break flag
 */
static void para_add(HpeParagraph *para, const char *text, int len, const HpeStyle *style, int br)
{
    HpeSegment *seg = NULL;
    para->items = (HpeSegment *)hpe_grow(para->items, &para->cap, (size_t)para->count + 1,
                                         sizeof(HpeSegment));
    seg = &para->items[para->count++];
    memset(seg, 0, sizeof(*seg));
    seg->text = text;
    seg->len = len;
    seg->style = style;
    seg->hard_break = br;
}

/**
 * @brief 向段落追加一个原子行内盒片段 / Append an atomic inline-level segment to a paragraph
 *
 * @param[in,out] para 段落 / Paragraph
 * @param[in]     box 原子行内块盒 / Atomic inline-block box
 */
static void para_add_atomic(HpeParagraph *para, HpeBox *box)
{
    HpeSegment *seg = NULL;
    para->items = (HpeSegment *)hpe_grow(para->items, &para->cap, (size_t)para->count + 1,
                                         sizeof(HpeSegment));
    seg = &para->items[para->count++];
    memset(seg, 0, sizeof(*seg));
    seg->atomic_box = box;
}

/**
 * @brief 向段落追加一个行内盒开/闭标记 / Append an inline open/close marker to a paragraph
 *
 * @param[in,out] para 段落 / Paragraph
 * @param[in]     box 行内盒 / The inline box
 * @param[in]     open 1=开始，0=结束 / 1 to open, 0 to close
 */
static void para_add_inline(HpeParagraph *para, HpeBox *box, int open)
{
    HpeSegment *seg = NULL;
    para->items = (HpeSegment *)hpe_grow(para->items, &para->cap, (size_t)para->count + 1,
                                         sizeof(HpeSegment));
    seg = &para->items[para->count++];
    memset(seg, 0, sizeof(*seg));
    seg->inline_box = box;
    seg->open = open;
}

/**
 * @brief 收集行内级内容到段落 / Collect inline-level content into a paragraph
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 待收集的盒 / Box to collect
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[out]    para 接收内容的段落 / Paragraph receiving the content
 *
 * @note 行内块盒在此先行排版以便行构建器得知其尺寸；浮动盒被跳过；行内盒发出
 *       开/闭标记供行内碎片记录 / Inline-block boxes are laid out here so the line
 *       builder knows their size; floated boxes are skipped; inline boxes emit
 *       open/close markers for inline fragment recording
 */
static void collect_inline(LayoutCtx *ctx, HpeBox *box, float inner_w, HpeParagraph *para)
{
    HpeBox *child = NULL;
    if (box->kind == HPE_BOX_TEXT) {
        para_add(para, box->text, box->text_len, &box->style, 0);
        return;
    }
    /* floated boxes are placed by the block container, not inlined */
    if (box->style.float_side != HPE_FLOAT_NONE)
        return;
    if (box->kind == HPE_BOX_INLINE_BLOCK) {
        layout_inline_block(ctx, box, inner_w);
        para_add_atomic(para, box);
        return;
    }
    if (box->node && strcmp(box->node->tag, "br") == 0) {
        para_add(para, NULL, 0, &box->style, 1);
        return;
    }
    if (box->kind == HPE_BOX_INLINE)
        para_add_inline(para, box, 1);
    for (child = box->first_child; child; child = child->next)
        collect_inline(ctx, child, inner_w, para);
    if (box->kind == HPE_BOX_INLINE)
        para_add_inline(para, box, 0);
}

/**
 * @brief 在块中开启一条新行 / Open a new line in a block
 *
 * @param[in,out] block 块盒 / Block box
 *
 * @return 新行的下标 / Index of the new line
 *
 * @note 必要时扩容行数组 / Grows the line array when needed
 */

static int line_begin(HpeBox *block)
{
    block->lines = (HpeLine *)hpe_grow(block->lines, &block->line_cap,
                                       (size_t)block->line_count + 1, sizeof(HpeLine));
    memset(&block->lines[block->line_count], 0, sizeof(HpeLine));
    return block->line_count++;
}

/**
 * @brief 向行追加一个文本 run / Append a text run to a line
 *
 * @param[in,out] block 块盒 / Block box
 * @param[in]     idx 行下标 / Line index
 * @param[in]     text run 文本 / Run text
 * @param[in]     len 文本长度 / Text length
 * @param[in]     st run 样式 / Run style
 * @param[in]     font 字体 / Font
 * @param[in]     x 相对内容盒的 X 位置 / X relative to the content box
 * @param[in]     width run 宽度 / Run width
 * @param[in]     ascent 上伸部 / Ascent
 * @param[in]     descent 下伸部 / Descent
 * @param[in]     line_height 行高 / Line height
 *
 * @note 颜色取自 run 样式 / The colour is taken from the run style
 */
static void line_add_run(HpeBox *block, int idx, const char *text, int len, const HpeStyle *st,
                         HpeFont *font, float x, float width, float ascent, float descent,
                         float line_height)
{
    HpeLine *line = &block->lines[idx];
    HpeTextRun *run = NULL;

    line->runs = (HpeTextRun *)hpe_grow(line->runs, &line->run_cap,
                                        (size_t)line->run_count + 1, sizeof(HpeTextRun));
    run = &line->runs[line->run_count++];
    memset(run, 0, sizeof(*run));
    run->text = text;
    run->len = len;
    run->font = font;
    run->color = st->color;
    run->x = x;
    run->width = width;
    run->ascent = ascent;
    run->descent = descent;
    run->line_height = line_height;
}
/* ---------------- float bands ---------------- */



/**
 * @brief 求区间内浮动态带留给行盒的水平范围 / Compute the horizontal span a float band leaves for line boxes in a y-range
 *
 * @param[in]     band 浮动态带 / Float band
 * @param[in]     cb_x 包含块内容区左边界 / Content-box left of the container
 * @param[in]     cb_w 包含块内容区宽度 / Content-box width of the container
 * @param[in]     y0 区间上边界 / Span top
 * @param[in]     y1 区间下边界 / Span bottom
 * @param[out]    out_left 可用左边界 / Available left edge
 * @param[out]    out_right 可用右边界 / Available right edge
 */
static void band_edges(HpeFloatBand *band, float cb_x, float cb_w, float y0, float y1,
                       float *out_left, float *out_right)
{
    float L = cb_x, R = cb_x + cb_w;
    int i = 0;
    for (i = 0; i < band->count; i++) {
        HpeFloatBox *f = &band->items[i];
        if (f->bottom <= y0 || f->top >= y1)
            continue;
        if (f->side == HPE_FLOAT_LEFT && f->right > L)
            L = f->right;
        if (f->side == HPE_FLOAT_RIGHT && f->left < R)
            R = f->left;
    }
    *out_left = L;
    *out_right = R;
}

/**
 * @brief 判定一个盒是否建立块格式化上下文（BFC）/ Test whether a box establishes a block formatting context
 *
 * @param[in] box 目标盒 / The box to test
 *
 * @return 建立返回 1，否则 0 / 1 when it establishes a BFC, otherwise 0
 *
 * @note 浮动、绝对/固定定位、行内块、表格单元、`display:flow-root`、`contain` 含
 *       `layout`/`size` 的盒与 `overflow` 非 `visible` 的块容器均建立 BFC
 *       / Floats, absolutely/fixed positioned boxes, inline-blocks, table cells,
 *       `display:flow-root` boxes, boxes whose `contain` includes `layout`/`size`
 *       and block containers with a non-visible `overflow` all establish one
 */
static int establishes_bfc(HpeBox *box)
{
    const HpeStyle *s = &box->style;
    if (s->float_side != HPE_FLOAT_NONE)
        return 1;
    if (s->position == HPE_POS_ABSOLUTE || s->position == HPE_POS_FIXED)
        return 1;
    if (box->kind == HPE_BOX_INLINE_BLOCK)
        return 1;
    if (s->display == HPE_DISPLAY_TABLE_CELL || s->display == HPE_DISPLAY_INLINE_BLOCK)
        return 1;
    /* `flow-root` is the author-facing way to ask for a fresh BFC; the size and
     * layout halves of `contain` force one too (CSS Containment §2) */
    if (s->display == HPE_DISPLAY_FLOW_ROOT)
        return 1;
    if (s->contain & (HPE_CONTAIN_LAYOUT | HPE_CONTAIN_SIZE))
        return 1;
    if (s->overflow_x != HPE_OVERFLOW_VISIBLE || s->overflow_y != HPE_OVERFLOW_VISIBLE)
        return 1;
    return 0;
}

/**
 * @brief 沿同一 BFC 的祖先链合并浮动态带范围 / Merge float band extents along the ancestor chain of the same BFC
 *
 * @param[in]     block 目标块盒 / Target block box
 * @param[in]     y0 区间上边界 / Span top
 * @param[in]     y1 区间下边界 / Span bottom
 * @param[out]    out_left 可用左边界 / Available left edge
 * @param[out]    out_right 可用右边界 / Available right edge
 *
 * @note 结果夹紧到块自身的内容盒；任何建立 BFC 的祖先（浮动、行内块、
 *       `overflow` 非 visible、定位、表格单元）都会终止避让继承 / The result is clamped to the block's own content box; any BFC-establishing ancestor (float, inline-block, non-visible overflow, positioned, table cell) stops the walk
 */
static void band_edges_inherited(HpeBox *block, float y0, float y1, float *out_left,
                                 float *out_right)
{
    HpeBox *b = NULL;
    float L = block->content_box.x;
    float R = block->content_box.x + block->content_box.w;
    /* a BFC root walls off floats that live outside it: its line boxes dodge
     * only the floats of its own band (handled by the paragraph state), never
     * the bands of ancestors */
    if (establishes_bfc(block)) {
        *out_left = L;
        *out_right = R;
        return;
    }
    b = block->parent;
    while (b) {
        if (b->floats.count > 0) {
            float l = 0, r = 0;
            band_edges(&b->floats, b->content_box.x, b->content_box.w, y0, y1, &l, &r);
            if (l > L)
                L = l;
            if (r < R)
                R = r;
        }
        if (establishes_bfc(b))
            break; /* any BFC boundary stops the inherited float avoidance */
        b = b->parent;
    }
    if (L < block->content_box.x)
        L = block->content_box.x;
    if (R > block->content_box.x + block->content_box.w)
        R = block->content_box.x + block->content_box.w;
    if (R < L)
        R = L;
    *out_left = L;
    *out_right = R;
}

/* computes one line's final metrics, applies text-align inside the float-aware
 * available span, positions atomic boxes, and advances *row_y */

/**
 * @brief 从行的 runs 度量行高、基线与右边界 / Measure a line's height, baseline and right edge from its runs
 *
 * @param[in]     line 行 / Line
 * @param[out]    out_h 行高 / Line height
 * @param[out]    out_base 基线深度 / Baseline depth
 * @param[out]    out_w 右边界 / Right edge
 *
 * @note 原子盒以盒底为基线；无字体的 run 被跳过 / Atomic boxes sit on their bottom edge; runs without a font are skipped
 */
static void line_measure(HpeLine *line, float *out_h, float *out_base, float *out_w)
{
    float height = 0.0f, baseline = 0.0f, width = 0.0f;
    int r = 0;
    for (r = 0; r < line->run_count; r++) {
        HpeTextRun *run = &line->runs[r];
        float run_base = 0;
        if (run->atomic) {
            run_base = run->ascent; /* baseline at the box bottom */
        } else {
            float extra;
            if (!run->font)
                continue;
            extra = run->line_height - (run->ascent + run->descent);
            if (extra < 0.0f)
                extra = 0.0f;
            run_base = run->ascent + extra * 0.5f;
        }
        if (run->line_height > height)
            height = run->line_height;
        if (run_base > baseline)
            baseline = run_base;
        if (run->x + run->width > width)
            width = run->x + run->width;
    }
    *out_h = height;
    *out_base = baseline;
    *out_w = width;
}

/**
 * @brief 按 vertical-align 放置行上的原子行内盒 / Position the line's atomic inline boxes per `vertical-align`
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] block 块盒 / Block box
 * @param[in,out] line 行 / Line
 * @param[in]     inner_w 内容区宽度 / Inner width
 *
 * @note 默认 `baseline` 使盒底对齐行基线，其余关键字相对行盒解析 / The default `baseline` drops the box so its bottom sits on the line baseline; other keywords resolve against the line box
 */
static void line_place_atomics(LayoutCtx *ctx, HpeBox *block, HpeLine *line, float inner_w)
{
    int r = 0;
    for (r = 0; r < line->run_count; r++) {
        HpeTextRun *run = &line->runs[r];
        HpeBox *ab = NULL;
        float bx = 0, by = 0;
        if (!run->atomic)
            continue;
        ab = run->atomic;
        bx = block->content_box.x + run->x + margin_px(ctx, &ab->style, ab->style.margin[3], inner_w);
        switch (ab->style.vertical_align) {
        case HPE_VALIGN_TOP:
        case HPE_VALIGN_TEXT_TOP:
            by = line->y;
            break;
        case HPE_VALIGN_BOTTOM:
        case HPE_VALIGN_TEXT_BOTTOM:
            by = line->y + line->height - ab->border_box.h;
            break;
        case HPE_VALIGN_MIDDLE:
            by = line->y + (line->height - ab->border_box.h) * 0.5f;
            break;
        default: /* baseline */
            by = line->y + line->baseline - ab->border_box.h;
            break;
        }
        box_shift(ab, bx - ab->border_box.x, by - ab->border_box.y);
    }
}

/**
 * @brief 确定一行的最终度量并应用 text-align / Finalise one line's metrics and apply `text-align`
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] block 块盒 / Block box
 * @param[in]     li 行下标 / Line index
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[in]     band 浮动态带 / Float band
 * @param[in,out] row_y 纵向游标，按行高推进 / Vertical cursor, advanced by the line height
 *
 * @note 空行使用块字体的行高、基线取行高的 0.8 / An empty line takes the block font's line height with a baseline at 0.8 of it
 */
static void finalize_line(LayoutCtx *ctx, HpeBox *block, int li, float inner_w, HpeFloatBand *band,
                          float *row_y)
{
    HpeLine *line = &block->lines[li];
    float height = 0, baseline = 0, width = 0;
    float line_x0 = 0, line_x1 = 0, offset = 0.0f;
    int r = 0;

    line_measure(line, &height, &baseline, &width);
    if (line->run_count == 0) {
        HpeFont *f = font_for(&block->style);
        height = style_line_height(&block->style, f);
        baseline = height * 0.8f;
    }

    line->width = width;
    line->height = height;
    line->baseline = baseline;
    line->y = *row_y;

    /* recompute the available span with the now-known line height */
    {
        float L, R;
        band_edges_inherited(block, *row_y, *row_y + height, &L, &R);
        line_x0 = L - block->content_box.x;
        line_x1 = R - block->content_box.x;
    }

    if (block->style.text_align == HPE_ALIGN_CENTER)
        offset = (line_x1 - line_x0 - width) * 0.5f;
    else if (block->style.text_align == HPE_ALIGN_RIGHT)
        offset = line_x1 - line_x0 - width;
    if (offset > 0.0f) {
        for (r = 0; r < line->run_count; r++)
            line->runs[r].x += offset;
        for (r = 0; r < line->frag_count; r++) {
            line->frags[r].x0 += offset;
            line->frags[r].x1 += offset;
        }
    }

    line_place_atomics(ctx, block, line, inner_w);
    *row_y += height;
}

/* running state while laying out one paragraph into a block's lines */
typedef struct {
    LayoutCtx *ctx;
    HpeBox *block;
    HpeFloatBand *band;
    float inner_w;
    float row_y;
    int line_idx;
    float x;              /* pen position relative to the content box */
    float line_x0, line_x1; /* float-aware available span of the open line */
    int pending_space;    /* a collapsed space waits to be emitted before the next word */
    float indent;
    int indent_pending;   /* text-indent shifts only the first line */
    /* ::first-line / ::first-letter wiring: `fl_eff` is the segment style with
     * the pseudo subset overlaid (reused scratch, valid until the next call);
     * `fl_letter_pending` marks the first glyph of the block's first line */
    HpeStyle fl_eff;
    int fl_letter_pending;
    /* stack of inline boxes currently open, for per-line fragment recording */
    HpeBox *open_b[HPE_INLINE_OPEN_MAX];
    float open_x0[HPE_INLINE_OPEN_MAX];    /* fragment left edge of the current line */
    float open_carry[HPE_INLINE_OPEN_MAX]; /* own left advance folded into pad_carry (no line yet) */
    int open_started[HPE_INLINE_OPEN_MAX]; /* 1 once the box has emitted its first fragment */
    int open_n;
    float pad_carry;      /* inline pad/border advances made while no line is open */
} ParaState;

/* ::first-line overlay resolver; defined right after the pseudo style helpers */
static const HpeStyle *para_first_line_style(ParaState *ps, const HpeStyle *seg);

/**
 * @brief 开启一条新行并固定其浮动感知的可用范围 / Open a new line and fix its float-aware available span
 *
 * @param[in,out] ps 段落排版状态 / Paragraph layout state
 * @param[in]     lh_est 估算行高 / Estimated line height
 *
 * @note 待应用的首行缩进在此前移笔位 / A pending first-line indent shifts the pen position here
 */
static void para_open_line(ParaState *ps, float lh_est)
{
    float L, R;
    int i = 0;
    band_edges_inherited(ps->block, ps->row_y, ps->row_y + lh_est, &L, &R);
    ps->line_x0 = L - ps->block->content_box.x;
    ps->line_x1 = R - ps->block->content_box.x;
    if (ps->line_x1 < ps->line_x0)
        ps->line_x1 = ps->line_x0;
    ps->x = ps->line_x0;
    if (ps->indent_pending) {
        ps->x += ps->indent;
        ps->indent_pending = 0;
    }
    /* inline pad/border shifts that happened before any line existed */
    ps->x += ps->pad_carry;
    ps->pad_carry = 0.0f;
    /* continuing inline boxes restart their fragment at the new line start;
     * boxes whose own left advance went into pad_carry back off that amount
     * so their fragment starts at the border-box edge */
    for (i = 0; i < ps->open_n; i++) {
        if (ps->open_started[i])
            ps->open_x0[i] = ps->x;
        else
            ps->open_x0[i] = ps->x - ps->open_carry[i];
    }
    ps->line_idx = line_begin(ps->block);
}

/**
 * @brief 判断当前放置位置是否落在块的首个格式化行上 / Whether the current placement lands on the block's first formatted line
 *
 * @param[in] ps 段落排版状态 / Paragraph layout state
 *
 * @return 在首行（或即将开启首行）返回 1 / 1 when on the first line (or about to open it)
 *
 * @note 行下标 0 是块的第一条行；行尚未开启且块还没有任何行时同样算首行 /
 *       Line index 0 is the block's first line; a pending line with no lines
 *       emitted yet counts as the first line too
 */
static int para_on_first_line(const ParaState *ps)
{
    return ps->line_idx == 0 || (ps->line_idx < 0 && ps->block->line_count == 0);
}

/**
 * @brief 把 `::first-line` / `::first-letter` 子集覆盖到片段样式上 / Overlay the `::first-line` / `::first-letter` subset onto a segment style
 *
 * @param[in,out] ps 段落排版状态（`fl_eff` 作暂存）/ Paragraph state (`fl_eff` as scratch)
 * @param[in]     seg 片段样式 / Segment style
 * @param[in]     pt 伪元素文本子集 / The pseudo-element's text subset
 *
 * @return 覆盖后的样式指针（下次调用前有效）/ The overlaid style (valid until the next call)
 *
 * @note 只覆盖声明过的字段，未声明的字段保持片段自己的层叠值；片段自身的装饰线
 *       优先于首行装饰线 /
 *       Only declared fields are overlaid; undeclared ones keep the segment's own
 *       cascaded values. The segment's own decoration wins over the first-line one
 */
static const HpeStyle *para_pseudo_style(ParaState *ps, const HpeStyle *seg,
                                         const HpePseudoText *pt)
{
    if (!pt->set)
        return seg;
    ps->fl_eff = *seg;
    if (pt->set & HPE_PSET_COLOR)
        ps->fl_eff.color = pt->color;
    if (pt->set & HPE_PSET_FONT_SIZE)
        ps->fl_eff.font_size = pt->font_size;
    if (pt->set & HPE_PSET_FONT_WEIGHT)
        ps->fl_eff.font_weight = pt->font_weight;
    if ((pt->set & HPE_PSET_DECORATION) && ps->fl_eff.text_decoration == HPE_TD_NONE)
        ps->fl_eff.text_decoration = pt->text_decoration;
    return &ps->fl_eff;
}

/**
 * @brief 为行内盒在当前行记录一个碎片 / Record one inline-box fragment on the open line
 *
 * @param[in,out] ps 段落排版状态 / Paragraph layout state
 * @param[in]     box 行内盒 / The inline box
 * @param[in]     x0 碎片内容左缘 / Fragment content left edge
 * @param[in]     x1 碎片内容右缘 / Fragment content right edge
 * @param[in]     flags 1=盒从此行开始，2=盒在此行结束 / 1 = box starts on this line, 2 = box ends here
 */
static void para_frag_push(ParaState *ps, HpeBox *box, float x0, float x1, int flags)
{
    HpeLine *line = &ps->block->lines[ps->line_idx];
    HpeInlineFrag *fr = NULL;
    HpeFont *f = NULL;
    if (x1 <= x0 + 0.01f)
        return;
    line->frags = (HpeInlineFrag *)hpe_grow(line->frags, &line->frag_cap,
                                            (size_t)line->frag_count + 1,
                                            sizeof(HpeInlineFrag));
    fr = &line->frags[line->frag_count++];
    fr->box = box;
    fr->x0 = x0;
    fr->x1 = x1;
    fr->flags = flags;
    f = font_for(&box->style);
    fr->ascent = hpe_font_ascent(f);
    fr->descent = hpe_font_descent(f);
}

/**
 * @brief 处理一个行内盒开标记：入栈并推进左内边距/边框 / Handle an inline open marker: push and advance the left pad/border
 *
 * @param[in,out] ps 段落排版状态 / Paragraph layout state
 * @param[in]     box 行内盒 / The inline box
 */
static void para_inline_open(ParaState *ps, HpeBox *box)
{
    const HpeStyle *st = &box->style;
    float adv = 0;
    if (ps->open_n >= HPE_INLINE_OPEN_MAX)
        return;
    ps->open_b[ps->open_n] = box;
    ps->open_x0[ps->open_n] = ps->x;
    ps->open_started[ps->open_n] = 0;
    adv = margin_px(ps->ctx, st, st->margin[3], ps->inner_w) +
          side_px(ps->ctx, st, st->padding[3], ps->inner_w) +
          (st->border_w[3] > 0.0f ? st->border_w[3] : 0.0f);
    if (ps->line_idx >= 0) {
        ps->open_carry[ps->open_n] = 0.0f;
        ps->x += adv;
    } else {
        ps->open_carry[ps->open_n] = adv;
        ps->pad_carry += adv;
    }
    ps->open_n++;
}

/**
 * @brief 处理一个行内盒闭标记：记录碎片、弹出并推进右内边距/边框 / Handle an inline close marker: emit the fragment, pop and advance the right pad/border
 *
 * @param[in,out] ps 段落排版状态 / Paragraph layout state
 * @param[in]     box 行内盒 / The inline box
 */
static void para_inline_close(ParaState *ps, HpeBox *box)
{
    const HpeStyle *st = NULL;
    float adv = 0;
    int i = ps->open_n - 1, k = 0;
    while (i >= 0 && ps->open_b[i] != box)
        i--;
    if (i < 0)
        return;
    if (ps->line_idx >= 0)
        para_frag_push(ps, box, ps->open_x0[i], ps->x, ps->open_started[i] ? 2 : 3);
    st = &box->style;
    adv = side_px(ps->ctx, st, st->padding[1], ps->inner_w) +
          (st->border_w[1] > 0.0f ? st->border_w[1] : 0.0f) +
          margin_px(ps->ctx, st, st->margin[1], ps->inner_w);
    if (ps->line_idx >= 0)
        ps->x += adv;
    else
        ps->pad_carry += adv;
    for (k = i; k < ps->open_n - 1; k++) {
        ps->open_b[k] = ps->open_b[k + 1];
        ps->open_x0[k] = ps->open_x0[k + 1];
        ps->open_started[k] = ps->open_started[k + 1];
    }
    ps->open_n--;
}

/**
 * @brief 关闭当前行并推进纵向游标 / Close the current line and advance the vertical cursor
 *
 * @param[in,out] ps 段落排版状态 / Paragraph layout state
 */
static void para_close_line(ParaState *ps)
{
    int i = 0;
    /* every still-open inline box gets a fragment for the line being closed */
    for (i = 0; i < ps->open_n; i++) {
        para_frag_push(ps, ps->open_b[i], ps->open_x0[i], ps->x,
                       ps->open_started[i] ? 0 : 1);
        ps->open_started[i] = 1;
    }
    finalize_line(ps->ctx, ps->block, ps->line_idx, ps->inner_w, ps->band, &ps->row_y);
    ps->line_idx = -1;
}

/**
 * @brief 放置一个原子行内盒，必要时换行 / Place one atomic inline box, wrapping when it does not fit
 *
 * @param[in,out] ps 段落排版状态 / Paragraph layout state
 * @param[in,out] ab 原子行内块盒 / Atomic inline-block box
 *
 * @note 为其预留左边距 + 边框盒宽 + 右边距 / Reserves its left margin plus border-box width plus right margin
 */
static void para_place_atomic(ParaState *ps, HpeBox *ab)
{
    float mL = margin_px(ps->ctx, &ab->style, ab->style.margin[3], ps->inner_w);
    float mR = margin_px(ps->ctx, &ab->style, ab->style.margin[1], ps->inner_w);
    float bh = ab->border_box.h;
    float total = mL + ab->border_box.w + mR;
    int rc = 0;

    if (ps->x > ps->line_x0 + 0.01f && ps->x + total > ps->line_x1 + 0.5f) {
        para_close_line(ps);
        ps->pending_space = 0;
    }
    if (ps->line_idx < 0)
        para_open_line(ps, bh);
    line_add_run(ps->block, ps->line_idx, NULL, 0, &ab->style, NULL, ps->x, total, bh, 0.0f, bh);
    rc = ps->block->lines[ps->line_idx].run_count - 1;
    ps->block->lines[ps->line_idx].runs[rc].atomic = ab;
    ps->x += total;
}

/**
 * @brief 以一个硬换行结束当前行 / End the current line with a hard break
 *
 * @param[in,out] ps 段落排版状态 / Paragraph layout state
 * @param[in]     style 换行所在样式（用于空行行高）/ Style of the break, used for an empty line's height
 */
static void para_hard_break(ParaState *ps, const HpeStyle *style)
{
    if (ps->line_idx < 0)
        para_open_line(ps, style_line_height(style, font_for(style)));
    para_close_line(ps);
    ps->pending_space = 0;
}

/**
 * @brief 放置一个空白字形 / Place one whitespace glyph
 *
 * @param[in,out] ps 段落排版状态 / Paragraph layout state
 * @param[in]     seg 所属片段 / Owning segment
 * @param[in]     font 字体 / Font
 * @param[in]     preserve 保留空白模式为 1 / 1 in a preserve-whitespace mode
 * @param[in]     lh 行高 / Line height
 * @param[in]     asc 上伸部 / Ascent
 * @param[in]     desc 下伸部 / Descent
 * @param[in]     sp 字形间距 / Glyph spacing
 * @param[in]     cp 空白码点 / Whitespace code point
 *
 * @note 非保留模式下折叠为 pending_space，由下一个单词输出 / In non-preserve modes the space collapses into `pending_space`, emitted by the next word
 */
static void para_place_space(ParaState *ps, const HpeSegment *seg, HpeFont *font, int preserve,
                             float lh, float asc, float desc, TextSpacing sp, uint32_t cp)
{
    float space_w = 0;
    if (!preserve) {
        ps->pending_space = 1;
        return;
    }
    if (ps->line_idx < 0)
        para_open_line(ps, lh);
    space_w = hpe_font_advance(font, ' ') + (cp == ' ' ? sp.word : 0.0f) + sp.letter;
    line_add_run(ps->block, ps->line_idx, " ", 1, seg->style, font, ps->x, space_w, asc, desc, lh);
    ps->x += space_w;
}

/**
 * @brief 度量一个非空白文本簇（单个 CJK 字或一段非空白非 CJK 字符）/ Measure one non-space cluster: a lone CJK char or a run of non-space non-CJK chars
 *
 * @param[in]     font 字体 / Font
 * @param[in]     p 起始指针 / Start pointer
 * @param[in]     end 文本结束指针 / Text end pointer
 * @param[in]     letter_spacing 字间距 / Letter spacing
 * @param[out]    out_w 簇宽度 / Cluster width
 *
 * @return 指向簇后一字节的指针 / Pointer just past the cluster
 *
 * @note 遇到空白、换行或 CJK 字符即停止 / Stops at whitespace, newline or a CJK character
 */
static const char *text_measure_cluster(HpeFont *font, const char *p, const char *end,
                                        float letter_spacing, float *out_w)
{
    uint32_t cp = 0;
    int n = hpe_utf8_next(p, &cp);
    float w = 0.0f;

    if (n <= 0) {
        *out_w = 0.0f;
        return p;
    }
    if (is_cjk(cp)) {
        *out_w = hpe_font_advance(font, cp) + letter_spacing;
        return p + n;
    }
    while (p < end) {
        uint32_t c2 = 0;
        int n2 = hpe_utf8_next(p, &c2);
        if (n2 <= 0)
            break;
        if (c2 == ' ' || c2 == '\n' || c2 == '\r' || c2 == '\t' || c2 == HPE_UNI_NO_BREAK_SPACE || is_cjk(c2))
            break;
        w += hpe_font_advance(font, c2) + letter_spacing;
        p += n2;
    }
    *out_w = w;
    return p;
}

/**
 * @brief 输出一个已度量的文本簇，应用待处理空格并在放不下时换行 / Emit one measured cluster, applying a pending collapsed space and wrapping when it no longer fits
 *
 * @param[in,out] ps 段落排版状态 / Paragraph layout state
 * @param[in]     seg 所属片段 / Owning segment
 * @param[in]     font 字体 / Font
 * @param[in]     asc 上伸部 / Ascent
 * @param[in]     desc 下伸部 / Descent
 * @param[in]     lh 行高 / Line height
 * @param[in]     preserve 保留空白模式为 1 / 1 in a preserve-whitespace mode
 * @param[in]     wrap 允许换行为 1 / 1 to allow wrapping
 * @param[in]     sp 字形间距 / Glyph spacing
 * @param[in]     chunk 簇文本 / Cluster text
 * @param[in]     chunk_len 簇字节长度 / Cluster byte length
 * @param[in]     chunk_w 簇宽度 / Cluster width
 */
static void para_emit_word(ParaState *ps, const HpeStyle *seg_st, const HpeStyle *st, HpeFont *font,
                           float asc, float desc, float lh, int preserve, int wrap, TextSpacing sp,
                           const char *chunk, int chunk_len, float chunk_w)
{
    float space_w = (!preserve && ps->pending_space && ps->x > ps->line_x0 + 0.01f)
                        ? hpe_font_advance(font, ' ') + sp.word + sp.letter
                        : 0.0f;
    int wrapped = 0;

    if (wrap && ps->x > ps->line_x0 + 0.01f && ps->x + space_w + chunk_w > ps->line_x1 + 0.5f) {
        para_close_line(ps);
        space_w = 0.0f;
        ps->pending_space = 0;
        wrapped = 1;
    }
    if (wrapped) {
        /* the cluster was measured and styled for the first line, but it now
         * opens the next one: re-resolve the style (the ::first-line overlay
         * no longer applies) and re-measure in the resulting font */
        st = para_first_line_style(ps, seg_st);
        font = font_for(st);
        asc = hpe_font_ascent(font);
        desc = hpe_font_descent(font);
        lh = style_line_height(st, font);
        text_measure_cluster(font, chunk, chunk + chunk_len, sp.letter, &chunk_w);
    }
    if (ps->line_idx < 0)
        para_open_line(ps, lh);
    if (space_w > 0.0f) {
        line_add_run(ps->block, ps->line_idx, " ", 1, st, font, ps->x, space_w, asc,
                     desc, lh);
        ps->x += space_w;
    }
    line_add_run(ps->block, ps->line_idx, chunk, chunk_len, st, font, ps->x, chunk_w,
                 asc, desc, lh);
    ps->x += chunk_w;
    ps->pending_space = 0;
}

/**
 * @brief 按 white-space 模式排版一个文本片段 / Lay out one text segment per its `white-space` mode
 *
 * @param[in,out] ps 段落排版状态 / Paragraph layout state
 * @param[in]     seg 待排版片段 / Segment to lay out
 *
 * @note 源文本中的换行在 pre/pre-wrap/pre-line 下断行 / Source newlines break the line under pre, pre-wrap and pre-line
 */
/**
 * @brief 处理段落中的空白与换行 / Handle whitespace and newlines in a paragraph
 *
 * @param[in,out] ps 段落状态 / Paragraph state
 * @param[in] use 实际段 / Effective segment
 * @param[in] cp 码点 / Code point
 * @param[in] n 字节数 / Byte length
 * @param[in,out] p 读指针 / Read pointer
 * @param[in] font 字体 / Font
 * @param[in] lh,asc,desc 行度量 / Line metrics
 * @param[in] sp 字距 / Text spacing
 * @param[in] preserve 保留空白 / Preserve whitespace
 * @param[in] break_nl 换行断行 / Newline breaks the line
 *
 * @return 已消费返回 1 / 1 when consumed
 */
/**
 * @brief 为 RTL 段准备视觉重排文本 / Prepare visually reordered text for RTL
 *
 * @param[in] seg 原段 / Original segment
 * @param[out] buf 缓冲 / Buffer
 * @param[in] cap 容量 / Capacity
 * @param[out] bidi_seg 替换段 / Substituted segment
 *
 * @return 替换段指针，或原段 / The substituted or original segment
 */
static const HpeSegment *para_bidi_prepare(const HpeSegment *seg, char *buf, int cap,
                                          HpeSegment *bidi_seg)
{
    int n = 0;
    if (!hpe_bidi_is_rtl(seg->style) || seg->len >= cap)
        return seg;
    n = hpe_bidi_reverse_words(seg->text, seg->len, buf, cap - 1);
    if (n <= 0)
        return seg;
    *bidi_seg = *seg;
    bidi_seg->text = buf;
    bidi_seg->len = n;
    return bidi_seg;
}

/**
 * @brief 放置一个空白码点（含换行）/ Place one whitespace code point, including newlines
 *
 * @param[in,out] ps 段落排版状态 / Paragraph layout state
 * @param[in]     use 实际使用的文本段 / The effective text segment
 * @param[in]     cp 码点 / Code point
 * @param[in]     n 码点的 UTF-8 字节数 / UTF-8 byte length of the code point
 * @param[in,out] p 当前读取位置 / Current read cursor
 * @param[in]     font 当前字体 / Current font
 * @param[in]     lh 行高 / Line height
 * @param[in]     asc  ascent 高度 / Ascent
 * @param[in]     desc descent 高度 / Descent
 * @param[in]     sp 字距/词距参数 / Letter and word spacing
 * @param[in]     preserve 是否保留空白 / Whether whitespace is preserved
 * @param[in]     break_nl 换行是否断行 / Whether a newline breaks the line
 *
 * @return 已处理返回 1，非空白返回 0 / 1 when handled, 0 for a non-whitespace code point
 */
static int para_place_blank(ParaState *ps, const HpeSegment *use, uint32_t cp, int n,
                            const char **p, HpeFont *font, float lh, float asc, float desc,
                            TextSpacing sp, int preserve, int break_nl)
{
    int is_ws = (cp == ' ' || cp == '\t' || cp == '\r' || cp == HPE_UNI_NO_BREAK_SPACE);
    int is_nl = (cp == '\n');
    if (is_nl && break_nl) {
        if (ps->line_idx < 0)
            para_open_line(ps, lh);
        para_close_line(ps);
        ps->x = 0.0f;
        ps->pending_space = 0;
        *p += n;
        return 1;
    }
    if (is_ws || (is_nl && !break_nl)) {
        para_place_space(ps, use, font, preserve, lh, asc, desc, sp, cp);
        *p += n;
        return 1;
    }
    return 0;
}

/**
 * @brief 求当前放置位置应采用的片段样式（含 ::first-line 覆盖）/ Resolve the style for the current placement, including the ::first-line overlay
 *
 * @param[in,out] ps 段落排版状态 / Paragraph state
 * @param[in]     seg 片段样式 / Segment style
 *
 * @return 生效样式指针（`fl_eff` 暂存，下次调用前有效）/ The effective style (scratch, valid until the next call)
 */
static const HpeStyle *para_first_line_style(ParaState *ps, const HpeStyle *seg)
{
    if (!(ps->block->style.set3 & HPE_PROP3_FIRST_LINE) || !para_on_first_line(ps))
        return seg;
    return para_pseudo_style(ps, seg, &ps->block->style.first_line);
}

/**
 * @brief 把簇的首字母拆出来用 ::first-letter 样式先行输出 / Split a cluster's first letter off and emit it with the ::first-letter style
 *
 * @param[in,out] ps 段落排版状态 / Paragraph state
 * @param[in]     seg 片段原始样式（换行重解算用）/ Original segment style (wrap re-resolution)
 * @param[in]     eff 首行生效样式 / Effective first-line style
 * @param[in]     sp 字距 / Spacing
 * @param[in]     preserve 保留空白为 1 / 1 in whitespace-preserve mode
 * @param[in]     wrap 允许换行为 1 / 1 to allow wrapping
 * @param[in,out] chunk 簇起点，拆分后推进过首字母 / Cluster start, advanced past the letter
 * @param[in]     cluster_end 簇终点 / Cluster end
 * @param[out]    rest_w 剩余部分按首行字体量出的宽度 / Remainder width in the first-line font
 *
 * @return 拆出了首字母返回 1，否则 0（`chunk` 不动）/ 1 when a letter was split off, otherwise 0 (`chunk` untouched)
 *
 * @note 每个块只在首个格式化行拆一次；`::first-letter` 覆盖在 `::first-line`
 *       之上（首字母同时拿到两组样式，字母侧声明的字段获胜）；
 *       引号/破折号等前置标点不并入首字母（已知子集） /
 *       The split happens once per block, on its first formatted line only. The
 *       `::first-letter` overlay sits on top of `::first-line` (the letter sees
 *       both subsets; letter-side fields win). Leading quotes/dashes are not
 *       merged into the letter (known subset)
 */
static int para_split_first_letter(ParaState *ps, const HpeStyle *seg, const HpeStyle *eff,
                                   TextSpacing sp, int preserve, int wrap, const char **chunk,
                                   const char *cluster_end, float *rest_w)
{
    const HpeStyle *leff = NULL;
    HpeFont *lfont = NULL;
    uint32_t lcp = 0;
    int ln = 0;
    float lw = 0.0f;

    if (!ps->fl_letter_pending || !para_on_first_line(ps))
        return 0;
    ps->fl_letter_pending = 0;
    ln = hpe_utf8_next(*chunk, &lcp);
    if (ln <= 0)
        return 0;
    leff = para_pseudo_style(ps, eff, &ps->block->style.first_letter);
    lfont = font_for(leff);
    lw = hpe_font_advance(lfont, lcp) + sp.letter;
    para_emit_word(ps, seg, leff, lfont, hpe_font_ascent(lfont), hpe_font_descent(lfont),
                   style_line_height(leff, lfont), preserve, wrap, sp, *chunk, ln, lw);
    if (*chunk + ln >= cluster_end) {
        *chunk = cluster_end;
        *rest_w = 0.0f;
        return 1;
    }
    *chunk += ln;
    /* the pre-split measurement counted the letter in the unsplit font, so the
     * remainder is re-measured in the first-line font */
    text_measure_cluster(font_for(eff), *chunk, cluster_end, sp.letter, rest_w);
    return 1;
}

/**
 * @brief 度量并输出一个非空白文本簇（含首行样式与首字母拆分）/ Measure and emit one non-space cluster (first-line style and first-letter split included)
 *
 * @param[in,out] ps 段落排版状态 / Paragraph state
 * @param[in]     use 所属文本段 / Owning text segment
 * @param[in]     sp 字距 / Spacing
 * @param[in]     preserve 保留空白为 1 / 1 in whitespace-preserve mode
 * @param[in]     wrap 允许换行为 1 / 1 to allow wrapping
 * @param[in,out] pp 读指针，推进过整个簇 / Read cursor, advanced past the cluster
 * @param[in]     end 文本结束指针 / Text end pointer
 */
static void para_place_word(ParaState *ps, const HpeSegment *use, TextSpacing sp, int preserve,
                            int wrap, const char **pp, const char *end)
{
    const HpeStyle *eff = para_first_line_style(ps, use->style);
    HpeFont *eff_font = font_for(eff);
    float eff_asc = hpe_font_ascent(eff_font);
    float eff_desc = hpe_font_descent(eff_font);
    float eff_lh = style_line_height(eff, eff_font);
    const char *chunk = *pp;
    float chunk_w = 0.0f;
    float rest_w = 0.0f;

    *pp = text_measure_cluster(eff_font, *pp, end, sp.letter, &chunk_w);
    if (para_split_first_letter(ps, use->style, eff, sp, preserve, wrap, &chunk, *pp, &rest_w)) {
        chunk_w = rest_w;
        /* the split overwrote the `fl_eff` scratch with the letter style;
         * re-derive the pointer so the remainder keeps the first-line one */
        eff = para_first_line_style(ps, use->style);
        eff_font = font_for(eff);
    }
    if (*pp > chunk)
        para_emit_word(ps, use->style, eff, eff_font, eff_asc, eff_desc, eff_lh, preserve, wrap,
                       sp, chunk, (int)(*pp - chunk), chunk_w);
}

/**
 * @brief 把一个文本段逐码点排入行盒 / Place one text segment into line boxes code point by code point
 *
 * @param[in,out] ps 段落排版状态 / Paragraph layout state
 * @param[in]     seg 文本段 / Text segment
 *
 * @note RTL 段先经 para_bidi_prepare 换成视觉顺序；首行内的词使用
 *       `::first-line` 覆盖后的样式与字体度量，首字母按 `::first-letter` 拆分 /
 *       RTL segments are first reordered by para_bidi_prepare; words on the first
 *       line take the `::first-line`-overlaid style and font metrics, and the
 *       first letter is split off per `::first-letter`
 *
 * @see para_place_blank para_bidi_prepare
 */
static void para_place_text(ParaState *ps, const HpeSegment *seg)
{
    char bidi_buf[1024] = {0};
    HpeSegment bidi_seg = {0};
    const HpeSegment *use = seg;
    HpeFont *font = NULL;
    float lh = 0;
    use = para_bidi_prepare(seg, bidi_buf, (int)sizeof(bidi_buf), &bidi_seg);
    font = font_for(use->style);
    lh = style_line_height(use->style, font);
    float asc = hpe_font_ascent(font);
    float desc = hpe_font_descent(font);
    HpeWhiteSpace ws = use->style->white_space;
    TextSpacing sp = text_spacing(ps->ctx, use->style, ps->inner_w);
    int preserve = (ws == HPE_WS_PRE || ws == HPE_WS_PRE_WRAP);
    int wrap = (ws == HPE_WS_NORMAL || ws == HPE_WS_PRE_WRAP || ws == HPE_WS_PRE_LINE);
    int break_nl = (ws == HPE_WS_PRE || ws == HPE_WS_PRE_WRAP || ws == HPE_WS_PRE_LINE);
    const char *p = use->text;
    const char *end = use->text + use->len;

    while (p < end) {
        uint32_t cp = 0;
        int n = hpe_utf8_next(p, &cp);
        int is_ws = (cp == ' ' || cp == '\t' || cp == '\r' || cp == HPE_UNI_NO_BREAK_SPACE);
        int is_nl = (cp == '\n');

        if (n <= 0)
            break;

        if (para_place_blank(ps, use, cp, n, &p, font, lh, asc, desc, sp,
                             preserve, break_nl))
            continue;

        if (is_ws || (is_nl && !break_nl)) {
            para_place_space(ps, use, font, preserve, lh, asc, desc, sp, cp);
            p += n;
            continue;
        }

        para_place_word(ps, use, sp, preserve, wrap, &p, end);
    }
}

/**
 * @brief 把累积的段落排版成行 / Lay the accumulated paragraph out into lines
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] block 块盒 / Block box
 * @param[in,out] para 段落，排完后清空 / Paragraph, emptied afterwards
 * @param[in,out] cur_y 纵向游标 / Vertical cursor
 * @param[in]     inner_w 内容区宽度 / Inner width
 *
 * @note 段落为空时直接返回 / Returns immediately when the paragraph is empty
 */
static void flush_paragraph(LayoutCtx *ctx, HpeBox *block, HpeParagraph *para, float *cur_y,
                            float inner_w)
{
    ParaState ps = {0};
    int i = 0;

    if (para->count == 0)
        return;

    memset(&ps, 0, sizeof(ps));
    ps.ctx = ctx;
    ps.block = block;
    ps.band = &block->floats;
    ps.inner_w = inner_w;
    ps.row_y = *cur_y;
    ps.line_idx = -1;
    ps.line_x0 = 0.0f;
    ps.line_x1 = inner_w;
    ps.indent = resolve_len(ctx, &block->style, block->style.text_indent, inner_w);
    ps.indent_pending = (ps.indent != 0.0f);
    /* `::first-letter` styles the first glyph of the block's first formatted
     * line; pending only while that line has not been emitted yet */
    ps.fl_letter_pending = (block->style.set3 & HPE_PROP3_FIRST_LETTER) != 0 &&
                           block->style.first_letter.set != 0 && block->line_count == 0;

    for (i = 0; i < para->count; i++) {
        HpeSegment *seg = &para->items[i];
        if (seg->atomic_box)
            para_place_atomic(&ps, seg->atomic_box);
        else if (seg->inline_box)
            seg->open ? para_inline_open(&ps, seg->inline_box)
                      : para_inline_close(&ps, seg->inline_box);
        else if (seg->hard_break)
            para_hard_break(&ps, seg->style);
        else
            para_place_text(&ps, seg);
    }

    if (ps.line_idx >= 0)
        finalize_line(ctx, block, ps.line_idx, inner_w, ps.band, &ps.row_y);
    *cur_y = ps.row_y;
    para->count = 0;
}

/* ---------------- vertical writing mode ----------------
 * `writing-mode: vertical-rl / vertical-lr` re-runs the block flow with the
 * inline axis pointing down and the block axis pointing across: text becomes
 * columns of upright CJK glyphs and clockwise-rotated Latin glyphs, and the
 * columns (plus any block-level children) stack right-to-left (`vertical-rl`)
 * or left-to-right (`vertical-lr`). Column geometry lives in HpeLine.col_x /
 * HpeLine.width with each run's x/width reinterpreted as the vertical start
 * offset and vertical length; paint has the matching reader. */

/* One in-flow block child measured during the first vertical pass. */
typedef struct {
    HpeBox *child;
    float prefix; /* block-axis offset where the child's margin box starts / 子盒外边距盒的块轴起点 */
    float extent; /* margin-box width along the block axis / 块轴方向的外边距盒宽度 */
} VertChild;

/* block-layout helpers defined further below / 下方块布局一节定义的辅助函数 */
static float solve_content_width(const LayoutCtx *ctx, HpeStyle *st, float cb_width,
                                 float avail_width, const float p[4], const float b[4]);
static void block_resolve_edges(LayoutCtx *ctx, HpeStyle *st, float avail_width, float m[4],
                                float p[4], float b[4], int *no_top_sep, int *no_bottom_sep);
static void block_auto_margins(LayoutCtx *ctx, HpeStyle *st, float avail_width, float m[4],
                               const float p[4], const float b[4]);
static void block_apply_relative_offset(LayoutCtx *ctx, HpeBox *box, float avail_width);
static void block_position_abspos_children(LayoutCtx *ctx, HpeBox *box);
static void block_box_rects(HpeBox *box, float inner_w, float inner_h, const float p[4],
                            const float b[4]);

/* Paragraph walker state for one vertical flush (columns are not shared
 * across flushes: every contiguous inline run starts a fresh column). */
typedef struct {
    LayoutCtx *ctx;
    HpeBox *block;
    float inner_h;
    float col_w;
    float used;          /* block-axis extent consumed so far / 已消耗的块轴长度 */
    float pen_y;         /* vertical pen inside the current column / 当前列内的竖直笔位 */
    int col_idx;         /* current column line index, -1 = none / 当前列行下标，-1 表示无 */
    int pending_space;   /* collapsed space waiting for the next chunk / 待输出的折叠空格 */
} VertState;

/**
 * @brief 求竖排的列宽（行高充当列宽）/ Resolve the column width (the line height acts as the column width)
 *
 * @param[in] st 计算样式 / Computed style
 *
 * @return 非负列宽（像素）/ Non-negative column width in pixels
 */
static float vert_col_width(const HpeStyle *st)
{
    float lh = style_line_height(st, font_for(st));
    return lh > 1.0f ? lh : 1.0f;
}

/**
 * @brief 求竖排盒的竖直内容高度 / Resolve the vertical extent (content height) of a vertical box
 *
 * @details 显式 `height` 优先；`auto` 时填满包含块的可用高度（扣除本盒的
 *          外边距/边框/内边距），与横排下块盒自动填满宽度同理。
 *          A declared `height` wins; `auto` fills the containing block's
 *          available height minus this box's own margins, border and padding,
 *          mirroring how a horizontal block fills its width.
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in]     st 计算样式 / Computed style
 * @param[in]     avail_height 可用高度基准 / Available height basis
 * @param[in]     m 四边外边距 / Four margin sides
 * @param[in]     p 四边内边距 / Four padding sides
 * @param[in]     b 四边边框宽度 / Four border widths
 *
 * @return 非负内容高度 / Non-negative content height
 */
static float vert_inner_height(LayoutCtx *ctx, const HpeStyle *st, float avail_height,
                               const float m[4], const float p[4], const float b[4])
{
    float h = 0;
    if (st->height.unit != HPE_LEN_AUTO)
        h = resolve_len(ctx, st, st->height, avail_height);
    else
        h = avail_height - m[0] - m[2] - b[0] - b[2] - p[0] - p[2];
    return h > 0.0f ? h : 0.0f;
}

/**
 * @brief 开启一个新列（必要时）/ Open a new column when none is open
 *
 * @param[in,out] vs 竖排状态 / Vertical state
 *
 * @return 当前列的行下标 / Index of the current column's line
 *
 * @note 行的 `col_x` 先暂存列的块轴前缀，最终位置在 finalize 统一换算 / The line's `col_x` temporarily holds the column's block-axis prefix, converted once at finalisation
 */
static int vert_col_open(VertState *vs)
{
    HpeLine *ln = NULL;
    int idx = 0;
    if (vs->col_idx >= 0)
        return vs->col_idx;
    idx = line_begin(vs->block);
    ln = &vs->block->lines[idx];
    ln->col_x = vs->used; /* provisional: block-axis prefix / 暂存块轴前缀 */
    ln->width = vs->col_w;
    vs->used += vs->col_w;
    vs->pen_y = 0.0f;
    vs->col_idx = idx;
    return idx;
}

/**
 * @brief 结束当前列 / Close the current column
 *
 * @param[in,out] vs 竖排状态 / Vertical state
 */
static void vert_col_close(VertState *vs)
{
    vs->col_idx = -1;
    vs->pending_space = 0;
}

/**
 * @brief 放置一个原子行内盒（竖排）/ Place one atomic inline box vertically
 *
 * @param[in,out] vs 竖排状态 / Vertical state
 * @param[in]     ab 原子行内块盒 / Atomic inline-block box
 *
 * @note 原子盒在列内水平居中，最终定位在 finalize 阶段统一回填 / Atomics are centred horizontally inside the column and finally positioned at finalisation
 */
static void vert_place_atomic(VertState *vs, HpeBox *ab)
{
    float e = ab->border_box.h;
    int idx = 0, rc = 0;
    if (vs->col_idx >= 0 && vs->pen_y + e > vs->inner_h + 0.5f)
        vert_col_close(vs);
    idx = vert_col_open(vs);
    line_add_run(vs->block, idx, NULL, 0, &ab->style, NULL, vs->pen_y, e, e, 0.0f, vs->col_w);
    rc = vs->block->lines[idx].run_count - 1;
    vs->block->lines[idx].runs[rc].atomic = ab;
    vs->pen_y += e;
}

/**
 * @brief 把一段文本放入竖排列（按簇折列）/ Place one text segment into vertical columns, wrapping per cluster
 *
 * @param[in,out] vs 竖排状态 / Vertical state
 * @param[in]     seg 文本片段 / Text segment
 *
 * @note 簇沿用横排的 text_measure_cluster（CJK 单字、拉丁整词）；空格折叠为
 *       列内竖直间距 / Clusters reuse the horizontal text_measure_cluster (one CJK
 *       char or one Latin word); spaces collapse into vertical gaps
 */
static void vert_place_text(VertState *vs, const HpeSegment *seg)
{
    HpeFont *font = font_for(seg->style);
    const char *p = seg->text, *end = seg->text + seg->len;
    float letter = resolve_len(vs->ctx, seg->style, seg->style->letter_spacing, 0.0f);
    float space_adv = font ? hpe_font_advance(font, ' ') + letter : 0.0f;
    if (!font || !seg->text)
        return;
    while (p < end) {
        uint32_t cp = 0;
        const char *q = NULL;
        float w = 0.0f;
        int n = hpe_utf8_next(p, &cp);
        if (n <= 0)
            break;
        if (cp == ' ' || cp == '\n' || cp == '\r' || cp == '\t' || cp == HPE_UNI_NO_BREAK_SPACE_U) {
            vs->pending_space = 1;
            p += n;
            continue;
        }
        q = text_measure_cluster(font, p, end, letter, &w);
        if (vs->col_idx >= 0 && vs->pen_y + w > vs->inner_h + 0.5f)
            vert_col_close(vs);
        if (vs->pending_space && vs->pen_y > 0.0f)
            vs->pen_y += space_adv;
        vs->pending_space = 0;
        line_add_run(vs->block, vert_col_open(vs), p, (int)(q - p), seg->style, font, vs->pen_y,
                     w, 0.0f, 0.0f, vs->col_w);
        vs->pen_y += w;
        p = q;
    }
}

/**
 * @brief 把段落排进竖排列 / Flush a paragraph into vertical columns
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] block 所属块盒 / Owning block box
 * @param[in,out] para 段落，排完后清空 / Paragraph, emptied afterwards
 * @param[in]     inner_h 竖直内容高度 / Vertical content height
 * @param[in]     col_w 列宽 / Column width
 * @param[in,out] used 块轴游标，按列宽推进 / Block-axis cursor, advanced by column widths
 *
 * @note 行内盒开/闭标记被跳过（竖排暂不绘制行内背景边框） / Inline open/close markers are skipped (vertical text paints no inline backgrounds yet)
 */
static void vert_flush(LayoutCtx *ctx, HpeBox *block, HpeParagraph *para, float inner_h,
                       float col_w, float *used)
{
    VertState vs = {0};
    int i = 0;
    if (para->count == 0)
        return;
    memset(&vs, 0, sizeof(vs));
    vs.ctx = ctx;
    vs.block = block;
    vs.inner_h = inner_h;
    vs.col_w = col_w;
    vs.used = *used;
    vs.col_idx = -1;
    for (i = 0; i < para->count; i++) {
        HpeSegment *seg = &para->items[i];
        if (seg->atomic_box)
            vert_place_atomic(&vs, seg->atomic_box);
        else if (seg->inline_box)
            continue; /* inline backgrounds unsupported in vertical text */
        else if (seg->hard_break)
            vert_col_close(&vs);
        else
            vert_place_text(&vs, seg);
    }
    *used = vs.used;
    para->count = 0;
}

/**
 * @brief 度量一个块级子盒在块轴上的占位 / Measure one block child's block-axis extent
 *
 * @param[in,out] ctx 布局上下文 / Layout context
 * @param[in]     child 块级子盒 / Block child
 * @param[in]     inner_w 宽度基准 / Width basis
 * @param[in]     inner_h 竖直高度基准 / Vertical height basis
 * @param[in,out] used 块轴游标 / Block-axis cursor
 * @param[in,out] kids 子盒记录数组 / Child record array
 * @param[in,out] count 记录个数 / Record count
 * @param[in,out] cap 数组容量 / Array capacity
 *
 * @note 先在临时原点跑一遍布局量出宽度，最终位置在第二趟统一排布 / One scratch pass measures the width; the second pass places every child at its final position
 */
static void vert_child_measure(LayoutCtx *ctx, HpeBox *child, float inner_w, float inner_h,
                               float *used, VertChild **kids, int *count, size_t *cap)
{
    VertChild *arr = NULL;
    float mL = margin_px(ctx, &child->style, child->style.margin[3], inner_w);
    float mR = margin_px(ctx, &child->style, child->style.margin[1], inner_w);
    layout_block(ctx, child, 0.0f, 0.0f, inner_w, inner_h);
    arr = (VertChild *)hpe_grow(*kids, cap, (size_t)*count + 1, sizeof(VertChild));
    if (!arr)
        return;
    *kids = arr;
    (*kids)[*count].child = child;
    (*kids)[*count].prefix = *used;
    (*kids)[*count].extent = mL + child->border_box.w + mR;
    (*count)++;
    *used += mL + child->border_box.w + mR;
}

/**
 * @brief 把列与块级子盒换算到最终位置 / Convert columns and block children to their final positions
 *
 * @param[in,out] box 竖排块盒 / Vertical block box
 * @param[in]     base 块轴总长（声明宽度或内容累计）/ Block-axis total (declared width or accumulated content)
 * @param[in]     rl 从右向左为 1 / 1 for right-to-left column progression
 */
static void vert_columns_finalize(HpeBox *box, float base, int rl)
{
    int i = 0, r = 0;
    for (i = 0; i < box->line_count; i++) {
        HpeLine *ln = &box->lines[i];
        ln->col_x = rl ? base - ln->col_x - ln->width : ln->col_x;
        for (r = 0; r < ln->run_count; r++) {
            HpeTextRun *run = &ln->runs[r];
            HpeBox *ab = NULL;
            float bx = 0, by = 0;
            if (!run->atomic)
                continue;
            ab = run->atomic;
            bx = box->content_box.x + ln->col_x + (ln->width - ab->border_box.w) * 0.5f;
            by = box->content_box.y + run->x;
            box_shift(ab, bx - ab->border_box.x, by - ab->border_box.y);
        }
    }
}

/**
 * @brief 把块级子盒放到最终位置（第二趟）/ Place block children at their final positions (second pass)
 *
 * @param[in,out] ctx 布局上下文 / Layout context
 * @param[in,out] box 竖排块盒 / Vertical block box
 * @param[in,out] kids 子盒记录数组 / Child record array
 * @param[in]     count 记录个数 / Record count
 * @param[in]     base 块轴总长 / Block-axis total
 * @param[in]     inner_w 宽度基准 / Width basis
 * @param[in]     inner_h 竖直高度基准 / Vertical height basis
 * @param[in]     rl 从右向左为 1 / 1 for right-to-left progression
 */
static void vert_children_place(LayoutCtx *ctx, HpeBox *box, VertChild *kids, int count,
                                float base, float inner_w, float inner_h, int rl)
{
    int i = 0;
    for (i = 0; i < count; i++) {
        float left = rl ? base - kids[i].prefix - kids[i].extent : kids[i].prefix;
        layout_block(ctx, kids[i].child, box->content_box.x + left, box->content_box.y, inner_w,
                     inner_h);
    }
    hpe_free(kids);
}

/**
 * @brief 以竖排模式排版一个块盒 / Lay out one block box in vertical writing mode
 *
 * @param[in,out] ctx 布局上下文 / Layout context
 * @param[in,out] box 目标块盒 / The block box
 * @param[in]     x 外边距盒左缘 / Margin-box left edge
 * @param[in]     y 外边距盒上缘 / Margin-box top edge
 * @param[in]     avail_width 可用宽度（百分比基准）/ Available width, the percentage basis
 * @param[in]     avail_height 可用高度（竖直基准）/ Available height, the vertical basis
 *
 * @return 外边距盒总高度 / The margin-box height
 *
 * @note 行内内容按列折行（CJK 直立、拉丁顺时针旋转 90°），块级子盒沿块轴
 *       （水平方向）排布；`vertical-rl` 首列在最右。竖排暂不支持浮动、
 *       行内背景边框与滚动容器 / Inline content wraps into columns (upright CJK,
 *       clockwise-rotated Latin) while block children flow along the horizontal
 *       block axis; `vertical-rl` starts at the rightmost column. Floats, inline
 *       backgrounds and scroll containers are unsupported in vertical text
 */
static float layout_vertical_block(LayoutCtx *ctx, HpeBox *box, float x, float y,
                                   float avail_width, float avail_height)
{
    HpeStyle *st = &box->style;
    float m[4] = {0}, p[4] = {0}, b[4] = {0}, inner_w = 0, inner_h = 0, col_w = 0, base = 0, used = 0.0f;
    int no_top_sep = 0, no_bottom_sep = 0, kid_count = 0, rl = 0;
    size_t kid_cap = 0;
    VertChild *kids = NULL;
    HpeParagraph para = {0};
    HpeBox *child = NULL;

    block_resolve_edges(ctx, st, avail_width, m, p, b, &no_top_sep, &no_bottom_sep);
    block_auto_margins(ctx, st, avail_width, m, p, b);
    inner_w = solve_content_width(ctx, st, avail_width, avail_width - m[3] - m[1], p, b);
    inner_h = vert_inner_height(ctx, st, avail_height, m, p, b);
    col_w = vert_col_width(st);
    rl = (st->writing_mode == 1);
    box->content_box.x = x + m[3] + b[3] + p[3];
    box->content_box.y = y + m[0] + b[0] + p[0];
    box->content_box.w = inner_w;
    box->content_box.h = inner_h;
    memset(&para, 0, sizeof(para));
    for (child = box->first_child; child; child = child->next) {
        if (child->style.float_side != HPE_FLOAT_NONE || child->style.position == HPE_POS_ABSOLUTE ||
            child->style.position == HPE_POS_FIXED)
            continue;
        if (child->kind == HPE_BOX_BLOCK) {
            vert_flush(ctx, box, &para, inner_h, col_w, &used);
            vert_child_measure(ctx, child, inner_w, inner_h, &used, &kids, &kid_count, &kid_cap);
        } else {
            collect_inline(ctx, child, inner_w, &para);
        }
    }
    vert_flush(ctx, box, &para, inner_h, col_w, &used);
    if (para.items)
        hpe_free(para.items);
    base = (st->width.unit != HPE_LEN_AUTO) ? inner_w : used;
    vert_columns_finalize(box, base, rl);
    vert_children_place(ctx, box, kids, kid_count, base, inner_w, inner_h, rl);
    box->content_box.w = base;
    box->scroll_content_h = inner_h;
    block_box_rects(box, base, inner_h, p, b);
    block_apply_relative_offset(ctx, box, avail_width);
    block_position_abspos_children(ctx, box);
    return m[0] + box->border_box.h + m[2];
}
/* ---------------- block layout ---------------- */



/**
 * @brief 求解替换元素的 used 内容尺寸并写回样式 / Solve a replaced element's used content size and write it back into the style
 *
 * @details 按 CSS 替换元素尺寸规则求解：两个轴都 `auto` 时用固有尺寸；只有一个轴有声明值时另一轴按
 *          固有宽高比缩放；两个轴都有声明值时原样使用。声明值按元素自身的 `box-sizing` 换算到内容盒，
 *          固有尺寸天然就是内容盒尺寸。求解结果写回 `style.width`/`style.height`（px 内容盒值）并把
 *          `box-sizing` 归一为 `content-box`，使后续的 `solve_content_width` / `block_resolve_height`
 *          直接采用；原始声明保存在 `repl_css_*`，因此每次排版重算都幂等。
 *          The CSS replaced-element sizing rules apply: with both axes `auto` the intrinsic size is
 *          used, with one axis declared the other scales by the intrinsic ratio, and with both
 *          declared they are used verbatim. A declared value is converted to the content box per the
 *          element's own `box-sizing`, while the intrinsic size already is a content-box size. The
 *          result is written into `style.width`/`style.height` as px content-box values with
 *          `box-sizing` normalised to `content-box`, so `solve_content_width` and
 *          `block_resolve_height` adopt it directly; the original declaration lives on in
 *          `repl_css_*`, which keeps a re-run idempotent.
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 替换元素盒 / The replaced-element box
 * @param[in]     cb_w 包含块宽度（解析百分比宽度）/ Containing-block width, the basis for percentage widths
 * @param[in]     cb_h 包含块高度（解析百分比高度）/ Containing-block height, the basis for percentage heights
 *
 * @note 固有尺寸为 0 时视为不会有固有宽高比，缺少声明的轴取 0 / A zero intrinsic size means no usable ratio, so an undeclared axis becomes 0
 *
 * @see layout_inline_block layout_block
 */
/**
 * @brief 求替换元素的可用内容尺寸（已扣除盒模型外扩）/ Resolve a replaced element's available content size (border-box padding removed)
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in]     st 样式 / Style
 * @param[in]     bw 声明的 width（-1 表示 auto）/ Declared width, -1 for auto
 * @param[in]     bh 声明的 height（-1 表示 auto）/ Declared height, -1 for auto
 * @param[in]     cb_w 包含块宽度 / Containing-block width
 * @param[in]     cb_h 包含块高度 / Containing-block height
 * @param[in,out] w 输入声明的 width，输出 content-box width / In: declared width; out: content-box width
 * @param[in,out] h 输入声明的 height，输出 content-box height / In: declared height; out: content-box height
 *
 * @note `box-sizing: border-box` 时从声明值里减去外扩 / Under `box-sizing: border-box` the padding+border is subtracted from the declared value
 *
 * @see replaced_used_size
 */
static void repl_resolve_declared(LayoutCtx *ctx, HpeStyle *st, float bw, float bh, float cb_w,
                                  float cb_h, float *w, float *h)
{
    float extra_w =
        side_px(ctx, st, st->padding[3], cb_w) + side_px(ctx, st, st->padding[1], cb_w) +
        (st->border_w[3] > 0.0f ? st->border_w[3] : 0.0f) +
        (st->border_w[1] > 0.0f ? st->border_w[1] : 0.0f);
    float extra_h =
        side_px(ctx, st, st->padding[0], cb_h) + side_px(ctx, st, st->padding[2], cb_h) +
        (st->border_w[0] > 0.0f ? st->border_w[0] : 0.0f) +
        (st->border_w[2] > 0.0f ? st->border_w[2] : 0.0f);
    if (st->box_sizing == HPE_BOX_SIZING_BORDER) {
        if (bw >= 0.0f)
            bw -= extra_w;
        if (bh >= 0.0f)
            bh -= extra_h;
    }
    *w = bw;
    *h = bh;
}

/**
 * @brief 按固有宽高比补齐缺失的那一维 / Fill the missing dimension from the intrinsic aspect ratio
 *
 * @param[in]  iw 固有宽 / Intrinsic width
 * @param[in]  ih 固有高 / Intrinsic height
 * @param[in]  bw 声明的 width（-1 表示 auto）/ Declared width, -1 for auto
 * @param[in]  bh 声明的 height（-1 表示 auto）/ Declared height, -1 for auto
 * @param[out] w 求得的使用宽 / Resolved used width
 * @param[out] h 求得的使用高 / Resolved used height
 *
 * @note 两维都为 auto 时直接用固有尺寸 / With both dimensions auto the intrinsic size is used
 *
 * @see replaced_used_size
 */
static void repl_solve_size(float iw, float ih, float bw, float bh, float *w, float *h)
{
    if (bw < 0.0f && bh < 0.0f) {
        *w = iw;
        *h = ih;
    } else if (bw < 0.0f) {
        *h = bh;
        *w = (ih > 0.0f) ? bh * (iw / ih) : iw;
    } else if (bh < 0.0f) {
        *w = bw;
        *h = (iw > 0.0f) ? bw * (ih / iw) : ih;
    } else {
        *w = bw;
        *h = bh;
    }
}

/**
 * @brief 求解替换元素的 used 内容尺寸 / Solve a replaced element's used content size
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 替换盒 / Replaced box
 * @param[in]     cb_w 包含块宽度，解析百分比 / Containing block width, used to resolve percentages
 * @param[in]     cb_h 包含块高度，解析百分比 / Containing block height, used to resolve percentages
 *
 * @note 由固有尺寸与作者的 width/height 声明推出 used 尺寸，再受 min/max 夹紧；box-sizing 在此被归一化掉，结果以 px 写回 style 并存入 `repl_used_w`/`repl_used_h` / The used size comes from the intrinsic size and the author's width/height declaration, then clamped by min/max; box-sizing has been normalised away here, so the result is written back to the style in px and stored in `repl_used_w`/`repl_used_h`
 */
static void replaced_used_size(LayoutCtx *ctx, HpeBox *box, float cb_w, float cb_h)
{
    HpeStyle *st = &box->style;
    float iw = (float)box->repl_w;
    float ih = (float)box->repl_h;
    float bw = resolve_len(ctx, st, box->repl_css_w, cb_w); /* -1 = auto */
    float bh = resolve_len(ctx, st, box->repl_css_h, cb_h);
    float min_w = 0, max_w = 0, min_h = 0, max_h = 0, w = 0, h = 0;

    repl_resolve_declared(ctx, st, bw, bh, cb_w, cb_h, &bw, &bh);
    repl_solve_size(iw, ih, bw, bh, &w, &h);

    /* min/max describe the content box here (box-sizing was normalised away) */
    min_w = resolve_len(ctx, st, st->min_width, cb_w);
    max_w = resolve_len(ctx, st, st->max_width, cb_w);
    min_h = resolve_len(ctx, st, st->min_height, cb_h);
    max_h = resolve_len(ctx, st, st->max_height, cb_h);
    if (min_w > 0.0f && w < min_w)
        w = min_w;
    if (max_w > 0.0f && w > max_w)
        w = max_w;
    if (min_h > 0.0f && h < min_h)
        h = min_h;
    if (max_h > 0.0f && h > max_h)
        h = max_h;
    if (w < 0.0f)
        w = 0.0f;
    if (h < 0.0f)
        h = 0.0f;

    st->width = hpe_len_px(w);
    st->height = hpe_len_px(h);
    st->box_sizing = HPE_BOX_SIZING_CONTENT;
    box->repl_used_w = w;
    box->repl_used_h = h;
}

/**
 * @brief 排版一个行内块盒 / Lay out an inline-block box
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 行内块盒 / Inline-block box
 * @param[in]     parent_inner_w 父内容区宽度 / Parent inner width
 *
 * @note 有显式宽度时按该宽度排版，否则收缩适应；替换元素用固有尺寸 / Uses an explicit width when present, otherwise shrink-to-fit; a replaced element uses its intrinsic size
 */
static void layout_inline_block(LayoutCtx *ctx, HpeBox *box, float parent_inner_w)
{
    HpeStyle *st = &box->style;
    float extra = side_px(ctx, st, st->padding[3], parent_inner_w) +
                  side_px(ctx, st, st->padding[1], parent_inner_w) +
                  (st->border_w[3] > 0.0f ? st->border_w[3] : 0.0f) +
                  (st->border_w[1] > 0.0f ? st->border_w[1] : 0.0f);

    /* A replaced element (an `<img>`) takes its used size from the intrinsic
     * size and the author's declaration, so solve it before the ordinary
     * width / shrink-to-fit paths (which would measure an empty content box).
     * `layout_block` also runs the same solver, keeping both entry points
     * consistent. */
    if (box->is_replaced) {
        layout_block(ctx, box, 0.0f, 0.0f, parent_inner_w, -1.0f);
        return;
    }

    if (st->width.unit != HPE_LEN_AUTO) {
        /* `width` is the content box for content-box sizing and the border box
         * for border-box; layout_block applies that interpretation itself.
         * Convert to px first: layout_block would otherwise resolve the same
         * percentage a second time against this already-resolved width. */
        float w = resolve_len(ctx, st, st->width, parent_inner_w);
        HpeLength saved_w = st->width;
        if (w < 0.0f)
            w = 0.0f;
        st->width = hpe_len_px(w);
        layout_block(ctx, box, 0.0f, 0.0f, w, -1.0f);
        st->width = saved_w;
        return;
    }

    {
        float pref = measure_preferred_w(ctx, box);
        float mL = margin_px(ctx, st, st->margin[3], parent_inner_w);
        float mR = margin_px(ctx, st, st->margin[1], parent_inner_w);
        /* layout_block subtracts the horizontal margins from `avail`; add them
         * back so the shrink-to-fit content keeps its measured natural width */
        float w = pref + mL + mR;
        float mn = resolve_len(ctx, st, st->min_width, parent_inner_w);
        float mx = resolve_len(ctx, st, st->max_width, parent_inner_w);
        if (w > parent_inner_w)
            w = parent_inner_w;
        if (mx > 0.0f && w > mx)
            w = mx;
        if (mn > 0.0f && w < mn)
            w = mn;
        if (w < 0.0f)
            w = 0.0f;
        (void)extra;
        layout_block(ctx, box, 0.0f, 0.0f, w, -1.0f);
    }
}

/**
 * @brief 测量内在（收缩适应）边框盒宽度 / Measure the natural shrink-to-fit border-box width
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 待测量的盒 / Box to measure
 *
 * @return 内在边框盒宽度 / Intrinsic border-box width
 *
 * @note 以极大可用宽度排版以免折行，再取真实内容范围 / Lays out with a huge available width so text does not wrap, then takes the real content extent
 */
static float measure_preferred_w(LayoutCtx *ctx, HpeBox *box)
{
    layout_block(ctx, box, 0.0f, 0.0f, HPE_LAYOUT_AVAIL_HUGE, -1.0f);
    /* the block pass clamps to the huge avail; take the real content extent instead */
    {
        float content_w = 0.0f;
        int i;
        for (i = 0; i < box->line_count; i++)
            if (box->lines[i].width > content_w)
                content_w = box->lines[i].width;
        {
            HpeBox *c;
            for (c = box->first_child; c; c = c->next) {
                if (c->kind == HPE_BOX_BLOCK || c->kind == HPE_BOX_INLINE_BLOCK) {
                    float cw = c->border_box.x + c->border_box.w - box->content_box.x;
                    if (cw > content_w)
                        content_w = cw;
                }
            }
        }
        box->content_box.w = content_w;
        box->border_box.w = content_w + side_px(ctx, &box->style, box->style.padding[3], content_w) +
                            side_px(ctx, &box->style, box->style.padding[1], content_w) +
                            box->style.border_w[3] + box->style.border_w[1];
    }
    return box->border_box.w;
}

/**
 * @brief 求最近定位祖先的 padding 盒 / Find the nearest positioned ancestor's padding box
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in]     box 目标盒 / Target box
 *
 * @return 包含块矩形；无定位祖先时返回视口矩形 / The containing block rect, or the viewport when no positioned ancestor exists
 */
static HpeRect find_containing_block(LayoutCtx *ctx, HpeBox *box)
{
    HpeBox *p = box->parent;
    while (p) {
        if (p->style.position != HPE_POS_STATIC)
            return p->pad_box;
        p = p->parent;
    }
    return hpe_rect(0.0f, 0.0f, ctx->vw, ctx->vh);
}

/* positions an absolutely/fixed positioned box relative to its containing block */
/**
 * @brief 解析一条定位 inset 边，`auto` 返回 0 / Resolve one positioning inset edge, returning 0 for `auto`
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in]     st 计算样式 / Computed style
 * @param[in]     side 边序号 / Side index
 * @param[in]     ref 解析基准长度 / Reference length
 *
 * @return 该边的像素偏移，`auto` 时为 0 / Pixel offset of the edge, 0 when `auto`
 */
static float abspos_inset(LayoutCtx *ctx, HpeStyle *st, int side, float ref)
{
    if (st->inset[side].unit == HPE_LEN_AUTO)
        return 0.0f;
    return resolve_len(ctx, st, st->inset[side], ref);
}

/**
 * @brief 求绝对定位盒的 used 宽度 / Compute the used width of an absolutely positioned box
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 定位盒 / Positioned box
 * @param[in]     cb 包含块矩形 / Containing block rect
 * @param[in]     mL 左边距 / Left margin
 * @param[in]     mR 右边距 / Right margin
 * @param[in]     hasL 左侧 inset 非 auto 为 1 / 1 when the left inset is not `auto`
 * @param[in]     L 左侧 inset / Left inset
 * @param[in]     hasR 右侧 inset 非 auto 为 1 / 1 when the right inset is not `auto`
 * @param[in]     R 右侧 inset / Right inset
 *
 * @return used 宽度（非负）/ Used width, clamped to non-negative
 *
 * @note 依次取显式宽度、两侧 inset 拉伸、收缩适应 / Prefers an explicit width, then stretching between both insets, then shrink-to-fit
 */
static float abspos_width(LayoutCtx *ctx, HpeBox *box, HpeRect cb, float mL, float mR,
                          int hasL, float L, int hasR, float R)
{
    HpeStyle *st = &box->style;
    float w = 0;
    if (st->width.unit != HPE_LEN_AUTO) {
        w = resolve_len(ctx, st, st->width, cb.w);
    } else if (hasL && hasR) {
        w = cb.w - L - R - mL - mR;
    } else {
        float avail = cb.w;
        if (hasL)
            avail = cb.w - L - mL - mR;
        else if (hasR)
            avail = cb.w - R - mL - mR;
        w = measure_preferred_w(ctx, box);
        if (w > avail)
            w = avail;
    }
    return w < 0.0f ? 0.0f : w;
}

/**
 * @brief 求绝对定位盒的 margin 盒左缘 / Compute the margin-box left edge of an absolutely positioned box
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in]     st 计算样式 / Computed style
 * @param[in]     cb 包含块矩形 / Containing block rect
 * @param[in]     mL 左外边距 / Left margin
 * @param[in]     mR 右外边距 / Right margin
 * @param[in]     hasL 左 inset 非 auto 为 1 / 1 when the left inset is not auto
 * @param[in]     L 左 inset / Left inset
 * @param[in]     hasR 右 inset 非 auto 为 1 / 1 when the right inset is not auto
 * @param[in]     R 右 inset / Right inset
 * @param[in]     w used 内容宽 / Used content width
 *
 * @return margin 盒左缘（layout_block 的 x 语义）/ The margin-box left edge (layout_block's x)
 *
 * @note 右锚定按规范从 margin 盒右缘推算：须扣除外边距、水平内边距与边框，
 *       否则 border 盒会越过 inset 位置 / The right anchor derives from the margin-box
 *       right edge: horizontal margins, padding and border are subtracted, or the border
 *       box would overrun the inset position
 */
static float abspos_anchor_x(LayoutCtx *ctx, HpeStyle *st, HpeRect cb, float mL, float mR,
                             int hasL, float L, int hasR, float R, float w)
{
    float pad_lr = side_px(ctx, st, st->padding[3], cb.w) +
                   side_px(ctx, st, st->padding[1], cb.w);
    float bor_lr = st->border_w[3] + st->border_w[1];
    if (hasL)
        return cb.x + L;
    if (hasR)
        return cb.x + cb.w - R - mR - pad_lr - bor_lr - w;
    return cb.x + mL;
}

/**
 * @brief 相对包含块放置一个绝对/固定定位盒 / Position an absolutely/fixed positioned box against its containing block
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 定位盒 / Positioned box
 *
 * @note 固定定位以视口为包含块；同时给出上下 inset 且高度 auto 时拉伸到包含块；
 *       宽度在此一次性解算后换算成 px，避免 layout_block 的百分比路径把
 *       `width:50%` 以 used 宽度为基准再解一次 / Fixed positioning uses the viewport as
 *       containing block; with both vertical insets and an auto height the box stretches.
 *       The width is resolved once here and converted to px so layout_block's percentage
 *       path cannot resolve `width: 50%` against the used width a second time
 */
static void layout_abspos(LayoutCtx *ctx, HpeBox *box)
{
    HpeStyle *st = &box->style;
    HpeRect cb = (st->position == HPE_POS_FIXED) ? hpe_rect(0.0f, 0.0f, ctx->vw, ctx->vh)
                                                : find_containing_block(ctx, box);
    float mL = margin_px(ctx, st, st->margin[3], cb.w);
    float mR = margin_px(ctx, st, st->margin[1], cb.w);
    float mT = margin_px(ctx, st, st->margin[0], cb.h);
    float mB = margin_px(ctx, st, st->margin[2], cb.h);
    int hasL = (st->inset[3].unit != HPE_LEN_AUTO);
    int hasR = (st->inset[1].unit != HPE_LEN_AUTO);
    int hasT = (st->inset[0].unit != HPE_LEN_AUTO);
    int hasB = (st->inset[2].unit != HPE_LEN_AUTO);
    float L = abspos_inset(ctx, st, 3, cb.w);
    float R = abspos_inset(ctx, st, 1, cb.w);
    float T = abspos_inset(ctx, st, 0, cb.h);
    float B = abspos_inset(ctx, st, 2, cb.h);
    float w = abspos_width(ctx, box, cb, mL, mR, hasL, L, hasR, R);
    float x = abspos_anchor_x(ctx, st, cb, mL, mR, hasL, L, hasR, R, w);
    float ypass = hasT ? cb.y + T
                       : (hasB ? cb.y : cb.y + mT); /* hasB: fixed up after measuring */
    int forced_h = 0;

    /* `inset: T ... B` with an auto height stretches to the containing block */
    if (hasT && hasB && st->height.unit == HPE_LEN_AUTO) {
        float h = cb.h - T - B - mT - mB - side_px(ctx, st, st->padding[0], cb.w) -
                  side_px(ctx, st, st->padding[2], cb.w) - st->border_w[0] - st->border_w[2];
        st->height = hpe_len_px(h > 0.0f ? h : 0.0f);
        forced_h = 1;
    }

    {
        HpeLength saved_w = st->width;
        st->width = hpe_len_px(w);
        layout_block(ctx, box, x, ypass, w, cb.h);
        st->width = saved_w;
    }

    if (hasB && !hasT) {
        float margin_h = mT + box->border_box.h + mB;
        float target_top = cb.y + cb.h - B - margin_h; /* margin-box top */
        box_shift(box, 0.0f, target_top - (box->border_box.y - mT));
    }
    if (forced_h)
        st->height = hpe_len_auto();
}

/* places a floated box into its container's float band: sizes it, dodges
 * existing floats downward (honouring `clear`), then records the band extent. */

/**
 * @brief 向浮动态带追加一段浮动态记录 / Append one float extent to the band
 *
 * @param[in,out] band 浮动态带 / Float band
 * @param[in]     fbox 浮动盒 / Float box
 * @param[in]     top 上边界（文档坐标）/ Top edge in document coordinates
 * @param[in]     bottom 下边界（文档坐标）/ Bottom edge in document coordinates
 * @param[in]     left 左边界（文档坐标）/ Left edge in document coordinates
 * @param[in]     right 右边界（文档坐标）/ Right edge in document coordinates
 * @param[in]     side 浮动侧 / Float side
 */
static void float_band_push(HpeFloatBand *band, HpeBox *fbox, float top, float bottom,
                            float left, float right, int side)
{
    band->items = (HpeFloatBox *)hpe_grow(band->items, &band->cap, (size_t)band->count + 1,
                                          sizeof(HpeFloatBox));
    band->items[band->count].box = fbox;
    band->items[band->count].top = top;
    band->items[band->count].bottom = bottom;
    band->items[band->count].left = left;
    band->items[band->count].right = right;
    band->items[band->count].side = side;
    band->count++;
}

/**
 * @brief 按 clear 把 y 推到既有浮动之下 / Push y below every same-side float already present, per `clear`
 *
 * @param[in]     band 浮动态带 / Float band
 * @param[in]     clear_side 清除侧 / Clear side
 * @param[in]     y 初始 y / Initial y
 *
 * @return 清除后的 y / Adjusted y
 */
static float float_clear_offset(HpeFloatBand *band, int clear_side, float y)
{
    int i = 0;
    for (i = 0; i < band->count; i++) {
        HpeFloatBox *f = &band->items[i];
        int hit = (clear_side == HPE_CLEAR_BOTH) ||
                  (clear_side == HPE_CLEAR_LEFT && f->side == HPE_FLOAT_LEFT) ||
                  (clear_side == HPE_CLEAR_RIGHT && f->side == HPE_FLOAT_RIGHT);
        if (hit && f->bottom > y)
            y = f->bottom;
    }
    return y;
}

/**
 * @brief 求与区间重叠浮动的最低底边 / Lowest bottom of the floats overlapping a vertical span
 *
 * @param[in]     band 浮动态带 / Float band
 * @param[in]     y 区间上边界 / Span top
 * @param[in]     h 区间高度 / Span height
 *
 * @return 重叠浮动的最低底边；无重叠时为 -1 / Lowest overlapping bottom, or -1 when none overlap
 */
static float float_dodge_below(HpeFloatBand *band, float y, float h)
{
    float next = -1.0f;
    int i = 0;
    for (i = 0; i < band->count; i++) {
        HpeFloatBox *f = &band->items[i];
        if (f->bottom > y && f->top < y + h && f->bottom > next)
            next = f->bottom;
    }
    return next;
}

/**
 * @brief 把浮动盒放入容器的浮动态带 / Place a floated box into its container's float band
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] container 容器盒 / Container box
 * @param[in,out] fbox 浮动盒 / Float box
 * @param[in,out] cur_y 容器纵向游标 / Container vertical cursor
 *
 * @note 先定尺寸并遵守 `clear`，必要时下移到既有浮动之下，再记录浮动范围 / Sizes the box honouring `clear`, dodges downward past existing floats when it does not fit, then records the band extent
 */
static void place_float(LayoutCtx *ctx, HpeBox *container, HpeBox *fbox, float *cur_y)
{
    HpeStyle *st = &fbox->style;
    HpeFloatBand *band = &container->floats;
    float inner_w = container->content_box.w;
    float mL = margin_px(ctx, st, st->margin[3], inner_w);
    float mR = margin_px(ctx, st, st->margin[1], inner_w);
    float mT = margin_px(ctx, st, st->margin[0], inner_w);
    float mB = margin_px(ctx, st, st->margin[2], inner_w);
    float y = float_clear_offset(band, st->clear_side, *cur_y);
    float w = 0, h = 0;

    layout_inline_block(ctx, fbox, inner_w); /* shrink-to-fit or explicit width */
    w = fbox->border_box.w + mL + mR;
    h = fbox->border_box.h + mT + mB;
    if (w > inner_w)
        w = inner_w; /* a float never exceeds its container */

    for (;;) {
        float L = 0, R = 0, x = 0, next = 0;
        band_edges_inherited(container, y, y + h, &L, &R);
        if (R - L >= w - 0.5f || band->count == 0) {
            x = (st->float_side == HPE_FLOAT_RIGHT) ? R - w : L;
            if (x < container->content_box.x)
                x = container->content_box.x;
            float_band_push(band, fbox, y, y + h, x, x + w, st->float_side);
            box_shift(fbox, x + mL - fbox->border_box.x, y + mT - fbox->border_box.y);
            return;
        }
        /* does not fit beside the current floats: retry below the lowest one */
        next = float_dodge_below(band, y, h);
        if (next < 0.0f) {
            /* floats ended above: nothing more to dodge (container-wide box) */
            float_band_push(band, fbox, y, y + h, L, L + w, st->float_side);
            box_shift(fbox, L + mL - fbox->border_box.x, y + mT - fbox->border_box.y);
            return;
        }
        y = next;
    }
}


/* ---------------- flex containers ----------------
 *
 * Flexbox layout on both main axes, with multi-line wrapping.
 * Implemented: `row` / `row-reverse` / `column` / `column-reverse`,
 * `flex-wrap` (nowrap / wrap / wrap-reverse), `order`-sorted items,
 * `flex-basis` / `flex-grow` / `flex-shrink` resolution, `gap`,
 * `justify-content` (start / center / end / space-between / space-around),
 * `align-items` / `align-self` (stretch / flex-start / center / flex-end /
 * baseline) and auto margins (the `margin-left:auto` push idiom).
 * Anonymous flex items are not modelled by the box tree, so inline and text
 * children are skipped. */

typedef struct {
    HpeBox *box;
    float m[4];        /* resolved margins (auto sides are distributed later) */
    float w;           /* resolved border-box main size on a row */
    float basis;       /* flex base size used for shrink scaling */
    float outer_main;  /* margin-box main size, drives wrapping */
    float outer_h;     /* margin-box height once the item is laid out */
    float grow, shrink;
    int order;
    int auto_ml, auto_mr;
} FlexItem;

/* one flex line: a contiguous item range plus its resolved extents */
typedef struct {
    int start;  /* index of the line's first item */
    int count;  /* number of items on the line */
    float main; /* summed outer main sizes including gaps */
    float cross;/* resolved cross size */
    float lead; /* justify-content leading offset on the main axis */
    float extra;/* justify-content extra spacing between items */
} FlexLine;

/**
 * @brief 求单个 flex item 的交叉轴偏移 / Cross-axis offset for one flex item
 *
 * @param[in]     align 对齐方式 / Alignment
 * @param[in]     cross 交叉轴尺寸 / Cross-axis size
 * @param[in]     outer item 的外尺寸 / Item outer size
 *
 * @return 交叉轴偏移 / Cross-axis offset
 *
 * @note `stretch`/`baseline` 的数值偏移由调用方先行处理，此处退化为 `flex-start` / `stretch` and `baseline` offsets are handled by the caller, so they degrade to `flex-start` here
 */
static float flex_cross_offset(int align, float cross, float outer)
{
    if (align == HPE_ALIGN_ITEMS_CENTER)
        return (cross - outer) * 0.5f;
    if (align == HPE_ALIGN_ITEMS_FLEX_END)
        return cross - outer;
    return 0.0f; /* flex-start, stretch and the unsupported baseline */
}

/**
 * @brief 取容器给某个 item 生效的 `align-self` / Resolve the effective `align-self` for one item
 *
 * @param[in]     st 容器样式 / Container style
 * @param[in]     cs item 样式 / Item style
 *
 * @return 生效的对齐方式 / The alignment in effect
 *
 * @note item 的 `align-self != auto` 优先，否则回落容器的 `align-items` / A non-`auto` item `align-self` wins, otherwise the container `align-items` applies
 */
static int flex_effective_align(const HpeStyle *st, const HpeStyle *cs)
{
    return cs->align_self != HPE_ALIGN_ITEMS_AUTO ? cs->align_self : st->align_items;
}

/**
 * @brief 按 `order` 稳定排序 flex item / Stably sort flex items by `order`
 *
 * @param[in,out] items flex item 数组 / Flex item array
 * @param[in]     n item 个数 / Number of items
 *
 * @note 插入排序天然稳定，同 `order` 的项保持文档顺序 / Insertion sort is stable, so equal `order` values keep their document order
 */
static void flex_sort_items(FlexItem *items, int n)
{
    int i = 0, j = 0;
    for (i = 1; i < n; i++) {
        FlexItem key = items[i];
        j = i - 1;
        while (j >= 0 && items[j].order > key.order) {
            items[j + 1] = items[j];
            j--;
        }
        items[j + 1] = key;
    }
}

/**
 * @brief 求一个 flex item 的主轴（边框盒）尺寸 / Resolve one flex item's main-axis (border-box) size
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] child item 对应的子盒 / Child box of the item
 * @param[in]     inner_w 容器内容区宽度 / Container inner width
 *
 * @return 主轴尺寸（非负，夹紧到 min/max 与容器宽度）/ Main-axis size, non-negative, clamped to min/max and the container width
 *
 * @note 显式宽度按 box-sizing 加内边距/边框，否则收缩适应 / An explicit width adds padding/border for content-box sizing, otherwise shrink-to-fit
 */
static float flex_item_width(LayoutCtx *ctx, HpeBox *child, float inner_w)
{
    HpeStyle *cs = &child->style;
    float w = 0;
    if (cs->width.unit != HPE_LEN_AUTO) {
        float extra = side_px(ctx, cs, cs->padding[3], inner_w) +
                      side_px(ctx, cs, cs->padding[1], inner_w) +
                      (cs->border_w[3] > 0.0f ? cs->border_w[3] : 0.0f) +
                      (cs->border_w[1] > 0.0f ? cs->border_w[1] : 0.0f);
        w = resolve_len(ctx, cs, cs->width, inner_w);
        if (cs->box_sizing != HPE_BOX_SIZING_BORDER)
            w += extra;
    } else {
        w = measure_preferred_w(ctx, child);
    }
    if (cs->min_width.unit != HPE_LEN_AUTO) {
        float mw = resolve_len(ctx, cs, cs->min_width, inner_w);
        if (mw > w)
            w = mw;
    }
    if (cs->max_width.unit != HPE_LEN_AUTO) {
        float mw = resolve_len(ctx, cs, cs->max_width, inner_w);
        if (mw > 0.0f && w > mw)
            w = mw;
    }
    if (w > inner_w)
        w = inner_w;
    return w < 0.0f ? 0.0f : w;
}

/**
 * @brief 求一个 flex item 的 `flex-basis` 解析后的主轴尺寸 / Resolve one flex item's `flex-basis` main size
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] child item 对应的子盒 / Child box of the item
 * @param[in]     inner_w 容器内容区宽度 / Container inner width
 *
 * @return 主轴基础尺寸（`flex-basis:auto` 时回落收缩适应宽度）/ The base main size, falling back to the shrink-to-fit width for `flex-basis:auto`
 *
 * @note 非 `auto` 的 `flex-basis` 覆盖 `width` / A non-`auto` `flex-basis` overrides `width`
 */
static float flex_item_basis(LayoutCtx *ctx, HpeBox *child, float inner_w)
{
    HpeStyle *cs = &child->style;
    float w = 0;
    if (cs->flex_basis.unit == HPE_LEN_AUTO)
        return flex_item_width(ctx, child, inner_w);
    w = resolve_len(ctx, cs, cs->flex_basis, inner_w);
    if (cs->box_sizing != HPE_BOX_SIZING_BORDER) {
        w += side_px(ctx, cs, cs->padding[3], inner_w) +
             side_px(ctx, cs, cs->padding[1], inner_w) +
             (cs->border_w[3] > 0.0f ? cs->border_w[3] : 0.0f) +
             (cs->border_w[1] > 0.0f ? cs->border_w[1] : 0.0f);
    }
    if (w < 0.0f)
        w = 0.0f;
    return w > inner_w ? inner_w : w;
}

/**
 * @brief 收集流内块级/行内块子盒为 flex items / Collect the in-flow block and inline-block children as flex items
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in]     box flex 容器盒 / Flex container box
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[out]    out_n 收集到的 item 个数 / Number of collected items
 *
 * @return 新分配的 item 数组，调用方负责释放 / Newly allocated item array owned by the caller
 *
 * @note 跳过流外（绝对/固定）与行内/文本子盒 / Out-of-flow boxes and inline/text children are skipped
 */
static FlexItem *flex_collect_items(LayoutCtx *ctx, HpeBox *box, float inner_w, int *out_n)
{
    FlexItem *items = NULL;
    size_t cap = 0;
    int n = 0;
    HpeBox *child = NULL;

    for (child = box->first_child; child; child = child->next) {
        HpeStyle *cs = &child->style;
        FlexItem *it = NULL;
        if (cs->position == HPE_POS_ABSOLUTE || cs->position == HPE_POS_FIXED)
            continue; /* out of flow: positioned against the containing block later */
        if (child->kind != HPE_BOX_BLOCK && child->kind != HPE_BOX_INLINE_BLOCK)
            continue; /* inline/text children would need anonymous flex items */
        items = (FlexItem *)hpe_grow(items, &cap, (size_t)n + 1, sizeof(FlexItem));
        it = &items[n++];
        memset(it, 0, sizeof(*it));
        it->box = child;
        it->auto_ml = cs->margin[3].unit == HPE_LEN_AUTO;
        it->auto_mr = cs->margin[1].unit == HPE_LEN_AUTO;
        it->m[0] = margin_px(ctx, cs, cs->margin[0], inner_w);
        it->m[1] = margin_px(ctx, cs, cs->margin[1], inner_w);
        it->m[2] = margin_px(ctx, cs, cs->margin[2], inner_w);
        it->m[3] = margin_px(ctx, cs, cs->margin[3], inner_w);
        it->grow = cs->flex_grow > 0.0f ? cs->flex_grow : 0.0f;
        it->shrink = cs->flex_shrink;
        it->order = cs->order;
        it->basis = flex_item_basis(ctx, child, inner_w);
        it->w = it->basis;
        it->outer_main = it->w + it->m[1] + it->m[3];
    }
    flex_sort_items(items, n);
    *out_n = n;
    return items;
}

/**
 * @brief 用正剩余空间填充 auto 外边距 / Soak up free space with a row's auto margins
 *
 * @param[in,out] items flex item 数组 / Flex item array
 * @param[in]     n item 个数 / Number of items
 * @param[in]     free_space 剩余空间 / Free space
 * @param[in]     autos auto 外边距个数 / Number of auto margins
 *
 * @note 解析后的值要写回 item 自身样式，因为它的排版趟会把 `auto` 外边距自行解析为 0 / The resolved value must reach the item's own layout pass, which resolves `auto` margins to zero on its own
 */
static void flex_row_absorb_automargins(FlexItem *items, int n, float free_space, int autos)
{
    float share = free_space / (float)autos;
    int i = 0;
    for (i = 0; i < n; i++) {
        /* the resolved value has to reach the item's own layout pass, which
         * resolves `auto` margins to zero on its own */
        if (items[i].auto_ml) {
            items[i].m[3] = share;
            items[i].box->style.margin[3] = hpe_len_px(share);
        }
        if (items[i].auto_mr) {
            items[i].m[1] = share;
            items[i].box->style.margin[1] = hpe_len_px(share);
        }
    }
}

/**
 * @brief 按 shrink×basis 比例回收负剩余空间 / Take back negative free space in proportion to shrink times basis
 *
 * @param[in,out] items flex item 数组 / Flex item array
 * @param[in]     n item 个数 / Number of items
 * @param[in]     free_space 负剩余空间 / Negative free space
 * @param[in]     shrink_sum flex-shrink×basis 之和 / Sum of flex-shrink times basis
 *
 * @note `shrink×basis` 为 0 的项不参与回收 / Items whose shrink times basis is 0 are left untouched
 */
static void flex_row_apply_shrink(FlexItem *items, int n, float free_space, float shrink_sum)
{
    int i = 0;
    for (i = 0; i < n; i++) {
        float scaled = items[i].shrink * items[i].basis;
        if (scaled > 0.0f) {
            items[i].w += free_space * scaled / shrink_sum;
            if (items[i].w < 0.0f)
                items[i].w = 0.0f;
        }
    }
}

/**
 * @brief 分配 flex 行主轴上的正剩余空间 / Distribute positive free space on a flex row's main axis
 *
 * @param[in]     st 容器样式 / Container style
 * @param[in,out] items flex item 数组 / Flex item array
 * @param[in]     n item 个数 / Number of items
 * @param[in]     free_space 剩余空间 / Free space
 * @param[in]     grow_sum flex-grow 之和 / Sum of flex-grow factors
 * @param[in]     shrink_sum flex-shrink 之和（负剩余空间按 shrink×basis 比例回收）/ Sum of flex-shrink factors (negative free space is taken back in proportion to shrink times basis)
 * @param[in]     autos auto 外边距个数 / Number of auto margins
 * @param[out]    out_lead 主轴前导偏移 / Leading offset on the main axis
 * @param[out]    out_extra item 间额外间距 / Extra spacing between items
 *
 * @note 顺序为 auto 外边距、flex-grow、justify-content / The order is auto margins, then flex-grow, then `justify-content`
 */
static void flex_row_free_space(HpeStyle *st, FlexItem *items, int n, float free_space,
                                float grow_sum, float shrink_sum, int autos, float *out_lead,
                                float *out_extra)
{
    int i = 0;
    *out_lead = 0.0f;
    *out_extra = 0.0f;
    if (free_space > 0.0f && autos > 0) {
        flex_row_absorb_automargins(items, n, free_space, autos);
        return;
    }
    if (free_space > 0.0f && grow_sum > 0.0f) {
        for (i = 0; i < n; i++) {
            if (items[i].grow > 0.0f)
                items[i].w += free_space * items[i].grow / grow_sum;
        }
        return;
    }
    if (free_space < 0.0f && shrink_sum > 0.0f) {
        flex_row_apply_shrink(items, n, free_space, shrink_sum);
        return;
    }
    if (st->justify == HPE_JUSTIFY_CENTER)
        *out_lead = free_space * 0.5f;
    else if (st->justify == HPE_JUSTIFY_END)
        *out_lead = free_space;
    else if (st->justify == HPE_JUSTIFY_SPACE_BETWEEN && n > 1)
        *out_extra = free_space / (float)(n - 1);
    else if (st->justify == HPE_JUSTIFY_SPACE_AROUND && n > 0) {
        *out_lead = free_space / (float)(n * 2);
        *out_extra = free_space / (float)n;
    }
}

/**
 * @brief 把 item 序列切成若干 flex 行 / Split the item sequence into flex lines
 *
 * @param[in]     items flex item 数组 / Flex item array
 * @param[in]     n item 个数 / Number of items
 * @param[in]     limit 主轴可用尺寸 / Available main-axis size
 * @param[in]     gap item 间距 / Gap between items
 * @param[in]     wrap 是否允许换行 / Whether wrapping is allowed
 * @param[out]    out_nl 切出的行数 / Number of resulting lines
 *
 * @return 新分配的行数组，调用方负责释放 / Newly allocated line array owned by the caller
 *
 * @note `wrap` 为 0（nowrap）时全部 item 落在唯一一行 / With `wrap` 0 (nowrap) every item lands on a single line
 */
static FlexLine *flex_build_lines(const FlexItem *items, int n, float limit, float gap, int wrap,
                                  int *out_nl)
{
    FlexLine *lines = NULL;
    size_t cap = 0;
    int nl = 0, i = 0;

    if (!wrap)
        limit = 0.0f; /* no break: everything stays on line 0 */
    while (i < n) {
        int j = i;
        float sum = 0.0f;
        while (j < n) {
            float cand = (j == i) ? items[j].outer_main : sum + gap + items[j].outer_main;
            if (wrap && j > i && limit > 0.0f && cand > limit)
                break;
            sum = cand;
            j++;
        }
        lines = (FlexLine *)hpe_grow(lines, &cap, (size_t)nl + 1, sizeof(FlexLine));
        lines[nl].start = i;
        lines[nl].count = j - i;
        lines[nl].main = sum;
        lines[nl].cross = 0.0f;
        lines[nl].lead = 0.0f;
        lines[nl].extra = 0.0f;
        nl++;
        i = j;
    }
    *out_nl = nl;
    return lines;
}

/**
 * @brief 求一个 item 的首行基线相对其外边距盒顶部的距离 / Baseline offset of an item's first line from its margin-box top
 *
 * @param[in]     it flex item / Flex item
 *
 * @return 基线偏移；无文本行时回落为外边距盒高度 / The baseline offset, falling back to the margin-box height when the item has no text lines
 */
static float flex_item_baseline(const FlexItem *it)
{
    HpeBox *b = it->box;
    if (b->line_count > 0)
        return (b->lines[0].y + b->lines[0].baseline) - (b->border_box.y - it->m[0]);
    return it->outer_h;
}

/**
 * @brief 按交叉轴对齐规则平移单个 flex item / Translate one flex item according to its cross-axis alignment
 *
 * @param[in]     st 容器样式 / Container style
 * @param[in,out] it flex item / Flex item
 * @param[in]     cross 行交叉轴尺寸 / The line's cross size
 * @param[in]     baseline 行内最高基线 / The line's highest baseline
 *
 * @note 仅做整体平移，不触发二次排版 / It only translates the whole box, never re-laying it out
 */
static void flex_place_item(const HpeStyle *st, FlexItem *it, float cross, float baseline)
{
    int align = flex_effective_align(st, &it->box->style);
    float dy = 0;
    if (align == HPE_ALIGN_ITEMS_BASELINE)
        dy = baseline - flex_item_baseline(it);
    else
        dy = flex_cross_offset(align, cross, it->outer_h);
    if (dy != 0.0f)
        box_shift(it->box, 0.0f, dy);
}

/**
 * @brief 求一行内所有基线对齐项的基准 / Resolve the baseline shared by a line's baseline-aligned items
 *
 * @param[in]     st 容器样式 / Container style
 * @param[in]     items flex item 数组 / Flex item array
 * @param[in]     line 当前行 / Current line
 *
 * @return 行内最高基线 / The highest baseline on the line
 */
static float flex_line_baseline(const HpeStyle *st, const FlexItem *items, const FlexLine *line)
{
    float max_baseline = 0.0f;
    int i = 0;
    for (i = 0; i < line->count; i++) {
        const FlexItem *it = &items[line->start + i];
        if (flex_effective_align(st, &it->box->style) == HPE_ALIGN_ITEMS_BASELINE) {
            float bl = flex_item_baseline(it);
            if (bl > max_baseline)
                max_baseline = bl;
        }
    }
    return max_baseline;
}

/**
 * @brief 排版一个横向（row/row-reverse）flex 容器 / Lay out a horizontal (row / row-reverse) flex container
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box flex 容器盒 / Flex container box
 * @param[in,out] items flex item 数组 / Flex item array
 * @param[in]     n item 个数 / Number of items
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[in]     inner_h 内容区高度基准 / Inner height basis
 * @param[in]     own_h 容器自身高度，未定为负 / Container's own height, negative when unset
 *
 * @return 容器的交叉轴（高度）尺寸 / The container's cross-axis (height) size
 *
 * @note 两趟：先测量各行交叉轴尺寸，再落位并对齐 / Two passes: measure each line's cross size, then place and align
 */
/**
 * @brief 把无显式高度的 stretch 项拉伸到行交叉尺寸 / Stretch auto-height stretch items to the line's cross size
 *
 * @param[in]     st 容器样式 / Container style
 * @param[in,out] ln flex 行 / Flex line
 * @param[in,out] items flex item 数组 / Flex item array
 *
 * @note 只有 `height:auto` 且交叉轴对齐为 `stretch` 的项被拉伸，相当于 `height:auto` 的块填满包含块 / Only items with `height:auto` and `stretch` cross-axis alignment grow, just as a `height:auto` block fills its containing block
 */
static void flex_row_stretch_line(HpeStyle *st, FlexLine *ln, FlexItem *items)
{
    int k = 0;
    for (k = 0; k < ln->count; k++) {
        FlexItem *it = &items[ln->start + k];
        int align = flex_effective_align(st, &it->box->style);
        if (it->box->style.height.unit == HPE_LEN_AUTO && align == HPE_ALIGN_ITEMS_STRETCH) {
            float target = ln->cross - it->m[0] - it->m[2];
            if (target > it->box->border_box.h) {
                it->box->border_box.h = target;
                it->box->content_box.h = target;
                it->box->pad_box.h = target;
            }
            it->outer_h = ln->cross;
        }
    }
}

/**
 * @brief row 测量趟：确定主轴尺寸、justify 偏移与行交叉范围 / Row measure pass: settle the line's main sizes, justify offsets and cross extent
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box flex 容器盒 / Flex container box
 * @param[in,out] ln flex 行 / Flex line
 * @param[in,out] items flex item 数组 / Flex item array
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[in]     inner_h 内容区高度基准 / Inner height basis
 * @param[in]     own_h 容器自身高度，未定为负 / Container's own height, negative when unset
 * @param[in]     nl 容器的行数 / Number of lines in the container
 *
 * @note 先按 auto 外边距/grow/shrink/justify 定主轴位置，把每项排一遍以求得行交叉范围；显式容器高度且只有一行时，行交叉尺寸取该高度，使 stretch 生效 / Main-axis positions come from auto margins, grow, shrink and justify; each item is laid out once to learn the line's cross extent; a definite container height sets a single line's cross size so stretch can fill it
 */
static void flex_row_measure_line(LayoutCtx *ctx, HpeBox *box, FlexLine *ln, FlexItem *items,
                                  float inner_w, float inner_h, float own_h, int nl)
{
    HpeStyle *st = &box->style;
    int reverse = st->row_reverse;
    float grow_sum = 0.0f, shrink_sum = 0.0f, free_space = 0;
    int autos = 0, k = 0;
    float cursor = 0;

    for (k = 0; k < ln->count; k++) {
        int id = ln->start + k;
        grow_sum += items[id].grow;
        shrink_sum += items[id].shrink * items[id].basis;
        autos += items[id].auto_ml + items[id].auto_mr;
    }
    free_space = inner_w - ln->main;
    flex_row_free_space(st, &items[ln->start], ln->count, free_space, grow_sum, shrink_sum, autos,
                        &ln->lead, &ln->extra);
    cursor = reverse ? (box->content_box.x + inner_w - ln->lead)
                     : (box->content_box.x + ln->lead);
    for (k = 0; k < ln->count; k++) {
        FlexItem *it = &items[ln->start + k];
        float x = 0;
        it->outer_main = it->w + it->m[1] + it->m[3];
        if (reverse) {
            /* `-reverse` only flips where main-start sits; the items still run
             * in DOM order, so the first item hugs the right edge */
            cursor -= it->outer_main;
            x = cursor;
            cursor -= st->gap + ln->extra;
        } else {
            x = cursor;
            cursor += it->outer_main + st->gap + ln->extra;
        }
        layout_block(ctx, it->box, x, box->content_box.y, it->outer_main, inner_h);
        it->outer_h = it->m[0] + it->box->border_box.h + it->m[2];
        if (it->outer_h > ln->cross)
            ln->cross = it->outer_h;
    }
    /* a definite container height sets the line's cross size for a single line,
     * which is what lets `align-items:stretch` fill it */
    if (own_h > 0.0f && nl == 1 && own_h > ln->cross)
        ln->cross = own_h;
    flex_row_stretch_line(st, ln, items);
}

/**
 * @brief row 落位趟：把各行平移到最终交叉偏移并对其项 / Row placement pass: translate each line to its final cross offset and align its items
 *
 * @param[in,out] box flex 容器盒 / Flex container box
 * @param[in]     lines flex 行数组 / Flex line array
 * @param[in]     nl 行数 / Number of lines
 * @param[in,out] items flex item 数组 / Flex item array
 * @param[in]     wrap_reverse wrap-reverse 为 1（行序反转）/ 1 for wrap-reverse, reversing the line order
 *
 * @note 逐行按交叉尺寸与 gap 推进游标，再对每项做基线或交叉轴对齐 / The cursor advances by each line's cross size plus the gap, then every item is aligned by baseline or cross axis
 */
static void flex_row_place_lines(HpeBox *box, FlexLine *lines, int nl, FlexItem *items,
                                 int wrap_reverse)
{
    HpeStyle *st = &box->style;
    float cursor_y = box->content_box.y;
    int li = 0, k = 0;
    for (li = 0; li < nl; li++) {
        int idx = wrap_reverse ? (nl - 1 - li) : li;
        FlexLine *ln = &lines[idx];
        float base = box->content_box.y;
        float dyl = cursor_y - base;
        float bl = flex_line_baseline(st, items, ln);
        for (k = 0; k < ln->count; k++) {
            if (dyl != 0.0f)
                box_shift(items[ln->start + k].box, 0.0f, dyl);
            flex_place_item(st, &items[ln->start + k], ln->cross, bl);
        }
        cursor_y += ln->cross + st->gap;
    }
}

/**
 * @brief 排版一个横向 flex 容器 / Lay out a horizontal (row / row-reverse) flex container
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box flex 容器盒 / Flex container box
 * @param[in,out] items flex item 数组 / Flex item array
 * @param[in]     n item 个数 / Number of items
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[in]     inner_h 内容区高度基准 / Inner height basis
 * @param[in]     own_h 容器自身高度，未定为负 / Container's own height, negative when unset
 *
 * @return 交叉轴高度：各行交叉之和与自身高度取较大者 / Cross-axis height, the larger of the summed line cross sizes and the own height
 *
 * @note 先把 item 切成行，再逐行测量、累计交叉尺寸、最后落位 / Items are split into lines first, then measured line by line, summed and finally placed
 */
static float flex_layout_row(LayoutCtx *ctx, HpeBox *box, FlexItem *items, int n, float inner_w,
                             float inner_h, float own_h)
{
    HpeStyle *st = &box->style;
    FlexLine *lines = NULL;
    int nl = 0, li = 0;
    float total_cross = 0.0f;

    lines = flex_build_lines(items, n, inner_w, st->gap, st->flex_wrap != 0, &nl);
    for (li = 0; li < nl; li++)
        flex_row_measure_line(ctx, box, &lines[li], items, inner_w, inner_h, own_h, nl);
    for (li = 0; li < nl; li++)
        total_cross += lines[li].cross;
    if (nl > 1)
        total_cross += st->gap * (float)(nl - 1);

    flex_row_place_lines(box, lines, nl, items, st->flex_wrap == 2);

    hpe_free(lines);
    return own_h > total_cross ? own_h : total_cross;
}

/**
 * @brief 排版一个纵向（column/column-reverse）flex 容器 / Lay out a vertical (column / column-reverse) flex container
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box flex 容器盒 / Flex container box
 * @param[in,out] items flex item 数组 / Flex item array
 * @param[in]     n item 个数 / Number of items
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[in]     inner_h 内容区高度基准 / Inner height basis
 * @param[in]     own_h 容器自身高度，未定为负 / Container's own height, negative when unset
 *
 * @return 容器的交叉轴（宽度、按列累计）尺寸 / The container's cross-axis extent
 *
 * @note 主轴为纵向，故先横向量出每个 item 的高度再按 `own_h` 分行 / The main axis is vertical, so each item is measured first and then split into lines against `own_h`
 */
/**
 * @brief 求解 column 项的交叉轴宽度 / Resolve the cross-axis widths of a column's items
 *
 * @param[in]     st 容器样式 / Container style
 * @param[in,out] items flex item 数组 / Flex item array
 * @param[in]     n item 个数 / Number of items
 * @param[in]     inner_w 内容区宽度 / Inner width
 *
 * @note `stretch` 且宽度为 auto 的项填满容器，其余超过可用宽度时被截到可用宽度 / A `stretch` item with an auto width fills the container; any other item wider than the available width is capped
 */
static void flex_col_resolve_widths(HpeStyle *st, FlexItem *items, int n, float inner_w)
{
    int i = 0;
    for (i = 0; i < n; i++) {
        FlexItem *it = &items[i];
        int align = flex_effective_align(st, &it->box->style);
        float avail = inner_w - it->m[1] - it->m[3];
        if (avail < 0.0f)
            avail = 0.0f;
        if (align == HPE_ALIGN_ITEMS_STRETCH && it->box->style.width.unit == HPE_LEN_AUTO)
            it->w = avail;
        else if (it->w > avail)
            it->w = avail;
    }
}

/**
 * @brief 度量每个 column 项的主轴高度 / Measure each column item's main-axis height
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box flex 容器盒 / Flex container box
 * @param[in,out] items flex item 数组 / Flex item array
 * @param[in]     n item 个数 / Number of items
 * @param[in]     inner_h 内容区高度基准 / Inner height basis
 *
 * @note 按已定的宽度把每项排一遍，取其边框盒高加垂直外边距作为主轴尺寸 / Each item is laid out at its resolved width; the border-box height plus the vertical margins becomes the main size
 */
static void flex_col_measure_items(LayoutCtx *ctx, HpeBox *box, FlexItem *items, int n,
                                   float inner_h)
{
    int i = 0;
    for (i = 0; i < n; i++) {
        FlexItem *it = &items[i];
        layout_block(ctx, it->box, box->content_box.x + it->m[3], box->content_box.y,
                     it->w + it->m[1] + it->m[3], inner_h);
        it->outer_h = it->m[0] + it->box->border_box.h + it->m[2];
        it->outer_main = it->outer_h;
    }
}

/**
 * @brief 在确定容器高度下伸缩 column 项的主轴尺寸 / Grow or shrink column items' main sizes against a definite container height
 *
 * @param[in]     st 容器样式 / Container style
 * @param[in,out] items flex item 数组 / Flex item array
 * @param[in]     n item 个数 / Number of items
 * @param[in]     own_h 容器自身高度；非正时不做处理 / Container's own height; nothing happens when it is not positive
 *
 * @note 按 grow/shrink×basis 分配正负剩余空间，并把增量写进三个盒矩形 / Positive and negative free space is shared by grow or shrink times basis, and the delta is applied to all three box rects
 */
static void flex_col_flex_main(HpeStyle *st, FlexItem *items, int n, float own_h)
{
    float total = 0.0f, grow_sum = 0.0f, shrink_sum = 0.0f, free_space = 0;
    int i = 0;
    if (own_h <= 0.0f)
        return;
    for (i = 0; i < n; i++) {
        total += items[i].outer_main;
        grow_sum += items[i].grow;
        shrink_sum += items[i].shrink * items[i].basis;
    }
    if (n > 1)
        total += st->gap * (float)(n - 1);
    free_space = own_h - total;
    for (i = 0; i < n; i++) {
        FlexItem *it = &items[i];
        float delta = 0.0f;
        if (free_space > 0.0f && grow_sum > 0.0f && it->grow > 0.0f)
            delta = free_space * it->grow / grow_sum;
        else if (free_space < 0.0f && shrink_sum > 0.0f && it->shrink > 0.0f)
            delta = free_space * (it->shrink * it->basis) / shrink_sum;
        if (delta == 0.0f)
            continue;
        it->box->border_box.h += delta;
        it->box->content_box.h += delta;
        it->box->pad_box.h += delta;
        it->outer_h += delta;
        it->outer_main = it->outer_h;
    }
}

/**
 * @brief 确定各 column 行的交叉尺寸 / Settle each column line's cross size
 *
 * @param[in,out] lines flex 行数组 / Flex line array
 * @param[in]     nl 行数 / Number of lines
 * @param[in]     items flex item 数组 / Flex item array
 * @param[in]     inner_w 内容区宽度 / Inner width
 *
 * @note 确定容器宽度且只有一行时取该宽度，否则取行内最宽项的外宽 / A definite container width sets a single line, otherwise the widest item's outer width does
 */
static void flex_col_line_cross(FlexLine *lines, int nl, FlexItem *items, float inner_w)
{
    int li = 0;
    for (li = 0; li < nl; li++) {
        FlexLine *ln = &lines[li];
        float max_w = 0.0f;
        int k = 0;
        if (inner_w > 0.0f && nl == 1)
            ln->cross = inner_w;
        for (k = 0; k < ln->count; k++) {
            FlexItem *it = &items[ln->start + k];
            float ow = it->w + it->m[1] + it->m[3];
            if (ow > max_w)
                max_w = ow;
        }
        if (max_w > ln->cross)
            ln->cross = max_w;
    }
}

/**
 * @brief 把无显式宽度的 stretch 项拉伸到行交叉尺寸 / Stretch auto-width stretch items to the line's cross size
 *
 * @param[in]     st 容器样式 / Container style
 * @param[in,out] ln flex 行 / Flex line
 * @param[in,out] items flex item 数组 / Flex item array
 *
 * @note 仅当项的 align-self 或被继承的 align-items 为 `stretch` 且宽度 auto 时才拉伸 / Only items whose `align-self` or the inherited `align-items` is `stretch` and whose width is auto grow
 */
static void flex_col_stretch_line(HpeStyle *st, FlexLine *ln, FlexItem *items)
{
    int k = 0;
    for (k = 0; k < ln->count; k++) {
        FlexItem *it = &items[ln->start + k];
        if (it->box->style.align_self != HPE_ALIGN_ITEMS_AUTO &&
            st->align_items != HPE_ALIGN_ITEMS_STRETCH)
            continue;
        if (flex_effective_align(st, &it->box->style) == HPE_ALIGN_ITEMS_STRETCH &&
            it->box->style.width.unit == HPE_LEN_AUTO) {
            it->w = ln->cross - it->m[1] - it->m[3];
            if (it->w < 0.0f)
                it->w = 0.0f;
        }
    }
}

/**
 * @brief 排版一个纵向 flex 容器 / Lay out a vertical (column / column-reverse) flex container
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box flex 容器盒 / Flex container box
 * @param[in,out] items flex item 数组 / Flex item array
 * @param[in]     n item 个数 / Number of items
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[in]     inner_h 内容区高度基准 / Inner height basis
 * @param[in]     own_h 容器自身高度，未定为负 / Container's own height, negative when unset
 *
 * @return 交叉轴（宽度）总尺寸，不含末尾 gap / Total cross-axis (width) extent, without a trailing gap
 *
 * @note 主轴为纵向：先定各 item 宽度、度量高度、按 `own_h` 分行，再逐行沿横向推进游标落位 / The main axis is vertical: widths are settled, heights measured and lines split against `own_h`, then placement advances a horizontal cursor line by line
 */
static float flex_layout_column(LayoutCtx *ctx, HpeBox *box, FlexItem *items, int n, float inner_w,
                                float inner_h, float own_h)
{
    HpeStyle *st = &box->style;
    FlexLine *lines = NULL;
    int nl = 0, i = 0, k = 0;
    float cross_total = 0.0f, cursor_x = 0;
    int wrap_reverse = st->flex_wrap == 2;
    int reverse = st->row_reverse;

    flex_col_resolve_widths(st, items, n, inner_w);
    flex_col_measure_items(ctx, box, items, n, inner_h);
    flex_col_flex_main(st, items, n, own_h);

    lines = flex_build_lines(items, n, own_h > 0.0f ? own_h : 0.0f, st->gap, st->flex_wrap != 0,
                             &nl);
    flex_col_line_cross(lines, nl, items, inner_w);

    cursor_x = box->content_box.x;
    for (i = 0; i < nl; i++) {
        int idx = wrap_reverse ? (nl - 1 - i) : i;
        FlexLine *ln = &lines[idx];
        float cursor_y = reverse ? (box->content_box.y + (own_h > 0.0f ? own_h : ln->main))
                                 : box->content_box.y;
        flex_col_stretch_line(st, ln, items);
        for (k = 0; k < ln->count; k++) {
            FlexItem *it = &items[ln->start + k];
            int align = flex_effective_align(st, &it->box->style);
            float dx = flex_cross_offset(align, ln->cross, it->w + it->m[1] + it->m[3]);
            float y = 0;
            if (reverse) {
                cursor_y -= it->outer_main;
                y = cursor_y;
                cursor_y -= st->gap;
            } else {
                y = cursor_y;
                cursor_y += it->outer_main + st->gap;
            }
            layout_block(ctx, it->box, cursor_x + dx, y, it->w + it->m[1] + it->m[3], inner_h);
            it->outer_h = it->m[0] + it->box->border_box.h + it->m[2];
        }
        cursor_x += ln->cross + st->gap;
        cross_total += ln->cross + st->gap;
    }
    if (cross_total > 0.0f)
        cross_total -= st->gap;

    hpe_free(lines);
    return cross_total;
}

/**
 * @brief 排版一个 flex 容器 / Lay out a flex container
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box flex 容器盒 / Flex container box
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[in]     inner_h 内容区高度基准 / Inner height basis
 *
 * @return 容器的高度 / The container's height
 *
 * @note 无 flex item 时仅返回自身高度；主轴方向取自 `flex-direction` / Returns just the own height when there are no items; the main axis comes from `flex-direction`
 */
static float layout_flex(LayoutCtx *ctx, HpeBox *box, float inner_w, float inner_h)
{
    HpeStyle *st = &box->style;
    FlexItem *items = NULL;
    int n = 0;
    float own_h = -1.0f, result = 0;

    if (st->height.unit != HPE_LEN_AUTO) {
        float h = resolve_len(ctx, st, st->height, inner_w);
        if (st->height.unit == HPE_LEN_PCT && inner_h > 0.0f)
            h = resolve_len(ctx, st, st->height, inner_h);
        if (h >= 0.0f)
            own_h = h;
    }

    items = flex_collect_items(ctx, box, inner_w, &n);
    if (n == 0) {
        if (items)
            hpe_free(items);
        return own_h > 0.0f ? own_h : 0.0f;
    }
    if (st->flex_dir == HPE_FLEX_COLUMN)
        result = flex_layout_column(ctx, box, items, n, inner_w, inner_h, own_h);
    else
        result = flex_layout_row(ctx, box, items, n, inner_w, inner_h, own_h);
    if (items)
        hpe_free(items);
    return result;
}

/* ---------------- grid ----------------
 *
 * A grid container has an explicit track list for the columns (and optionally
 * the rows). Items are placed either explicitly (`grid-column` / `grid-row`)
 * or by the auto-placement cursor, which walks the grid in row-major order and
 * takes the next free slot wide enough for the item. Track sizing first gives
 * every `px` / `%` track its resolved size and every `auto` track the largest
 * preferred width of the items in it; the remaining space is then shared among
 * the `fr` tracks in proportion to their factors. Rows are sized from their
 * items' heights, so an implicit row (`grid-auto-rows`) simply wraps its
 * content. */

#define HPE_GRID_MAX_ITEMS 256
/* the row dimension has to be bounded separately: a grid may have far more
 * implicit rows than its column template has tracks */
#define HPE_GRID_MAX_ROWS 64

typedef struct {
    HpeBox *box;
    int col, row;         /* 0-based start cell */
    int colspan, rowspan; /* at least 1 */
} GridItem;

/**
 * @brief 取一个网格 item 的跨列/跨行数 / Resolve a grid item's column/row span
 *
 * @details 按 `grid-column` / `grid-row` 的「起始线 + 结束线」求跨数；任一端缺失时按 1 计。
 *          The span comes from the `grid-column` / `grid-row` start and end lines; a missing end means one track.
 *
 * @param[in] start 起始线（1 基线，0 = auto，负值 = `span N`）/ Start line, 1-based (0 = auto, negative = `span N`)
 * @param[in] end 结束线（同上）/ End line, same encoding
 *
 * @return 跨数（至少 1）/ The span, at least 1
 *
 * @note 负值把 `span N` 直接作为跨数 / A negative value is taken as the `span N` length
 */
static int grid_span_from_lines(int start, int end)
{
    if (end < 0)
        return -end;
    if (start < 0)
        return -start;
    if (start > 0 && end > start)
        return end - start;
    return 1;
}

/**
 * @brief 取一个网格 item 的起始线 / Resolve a grid item's start line
 *
 * @param[in] start 声明值 / Declared value
 *
 * @return 0 基线的起始格；`auto` 或 `span` 时返回 -1 表示「交给自动放置」/ The 0-based start cell, or -1 for "let auto-placement decide"
 */
static int grid_start_cell(int start)
{
    if (start <= 0)
        return -1;
    return start - 1;
}

/**
 * @brief 解算网格轨道尺寸 / Resolve the grid track sizes
 *
 * @details 第一遍给每个 `px` / `%` 轨道定值、`auto` 轨道取内容首选宽度；随后把
 *           `avail - 已用 - 间距` 按 `fr` 因子分配给弹性轨道。`fr` 轨道为 0 时退化为 `auto`。
 *          Pass one fixes the `px` / `%` tracks and gives every `auto` track its content's preferred width; the leftover after gaps is then distributed among the `fr` tracks by factor.
 *
 * @param[in,out] spec 轨道表 / Track list
 * @param[in]     avail 可用主轴尺寸 / Available main-axis size
 * @param[in]     gap 轨道间距 / Track gap
 * @param[in]     auto_hint 每个 `auto` 轨道的提示宽度（内容首选宽）/ Hint width for each `auto` track
 * @param[out]    out 每个轨道的最终尺寸 / Final size of every track
 *
 * @return 轨道总数 / The number of tracks
 */
static int grid_resolve_tracks(const HpeGridSpec *spec, float avail, float gap,
                               const float *auto_hint, float *out)
{
    float used = 0.0f, fr_sum = 0.0f;
    float gaps = 0;
    int i = 0, n = spec->count;

    for (i = 0; i < n; i++) {
        const HpeGridTrack *t = &spec->tracks[i];
        float w = 0.0f;
        if (t->kind == 0) /* px */
            w = t->value;
        else if (t->kind == 3) /* % */
            w = avail * t->value / 100.0f;
        else if (t->kind == 2) /* auto */
            w = auto_hint ? auto_hint[i] : 0.0f;
        else /* fr */
            fr_sum += t->value > 0.0f ? t->value : 1.0f;
        out[i] = w;
        used += w;
    }
    gaps = n > 1 ? gap * (float)(n - 1) : 0.0f;
    if (fr_sum > 0.0f) {
        float free_w = avail - used - gaps;
        if (free_w < 0.0f)
            free_w = 0.0f;
        for (i = 0; i < n; i++) {
            if (spec->tracks[i].kind == 1)
                out[i] = free_w * (spec->tracks[i].value > 0.0f ? spec->tracks[i].value : 1.0f) /
                         fr_sum;
        }
    }
    return n;
}

/**
 * @brief 布局一个网格容器 / Lay out a grid container
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 网格容器盒 / Grid container box
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[in]     inner_h 内容区高度基准 / Inner height basis
 *
 * @return 网格内容区高度 / The grid's content height
 *
 * @note 未显式指定列时按「有多少 item 就排多少列」单行铺开 / With no explicit `grid-template-columns` the items are laid out in a single row
 */
/* Everything layout_grid accumulates across its passes. */
typedef struct {
    GridItem items[HPE_GRID_MAX_ITEMS];
    float col_w[HPE_GRID_MAX_TRACKS];
    float row_h[HPE_GRID_MAX_ROWS];
    float row_top[HPE_GRID_MAX_ROWS + 1];
    float auto_hint[HPE_GRID_MAX_TRACKS];
    int n, ncols, nrows;
    float gap, x0, y0, inner_w, inner_h;
} GridState;

/**
 * @brief 收集流内块级子盒为 grid item / Collect the in-flow block-level children as grid items
 *
 * @param[in]     box grid 容器盒 / Grid container box
 * @param[out]    g grid 状态，接收 item 数组 / Grid state receiving the item array
 *
 * @return 有 item 返回 1，否则 0 / 1 when there is something to lay out, else 0
 *
 * @note 跳过流外（绝对/固定）子盒；行内/文本子盒不参与（标签间的空白不算 item）；跨度由 grid-column/row 的行号推出并夹紧到上限 / Out-of-flow boxes are skipped; inline and text children do not participate (whitespace between tags is not an item); spans come from the grid-column/row lines and are clamped to the maximum
 */
static int grid_collect_items(HpeBox *box, GridState *g)
{
    HpeBox *child = NULL;
    g->n = 0;
    for (child = box->first_child; child && g->n < HPE_GRID_MAX_ITEMS; child = child->next) {
        HpeStyle *cs = &child->style;
        GridItem *it = NULL;
        if (cs->position == HPE_POS_ABSOLUTE || cs->position == HPE_POS_FIXED)
            continue;
        /* only block-level children participate; stray inline/text nodes (the
         * whitespace between the tags) are not grid items */
        if (child->kind != HPE_BOX_BLOCK && child->kind != HPE_BOX_INLINE_BLOCK)
            continue;
        it = &g->items[g->n];
        it->box = child;
        it->col = -1;
        it->row = -1;
        it->colspan = grid_span_from_lines(cs->grid_col_start, cs->grid_col_end);
        it->rowspan = grid_span_from_lines(cs->grid_row_start, cs->grid_row_end);
        if (it->colspan > HPE_GRID_MAX_TRACKS)
            it->colspan = HPE_GRID_MAX_TRACKS;
        if (it->rowspan > HPE_GRID_MAX_TRACKS)
            it->rowspan = HPE_GRID_MAX_TRACKS;
        g->n++;
    }
    return g->n > 0;
}

/**
 * @brief 确定网格列数 / Resolve the grid's column count
 *
 * @param[in]     st 计算样式 / Computed style
 * @param[in,out] g grid 状态 / Grid state
 *
 * @note 有显式列模板时取其轨道数；否则取各 item 跨度之和，夹紧到 [1, `HPE_GRID_MAX_TRACKS`] / An explicit column template contributes its track count; otherwise the sum of the items' spans is clamped to `[1, HPE_GRID_MAX_TRACKS]`
 */
static void grid_resolve_ncols(HpeStyle *st, GridState *g)
{
    int i = 0;
    if (st->grid_cols.present) {
        g->ncols = st->grid_cols.count;
        return;
    }
    g->ncols = 0;
    for (i = 0; i < g->n; i++)
        g->ncols += g->items[i].colspan;
    if (g->ncols > HPE_GRID_MAX_TRACKS)
        g->ncols = HPE_GRID_MAX_TRACKS;
    if (g->ncols < 1)
        g->ncols = 1;
}

/* Auto-placement: honour explicit positions, then fill the gaps.
 * `taken[r][c]` records occupancy; the row dimension is bounded by
 * HPE_GRID_MAX_ROWS so an over-long column template cannot overflow. Returns 0
 * when placement hit a wall (the caller then just stops adding rows). */

/**
 * @brief 在占位网格中标记 item 覆盖的单元 / Mark the cells an item occupies in the occupancy grid
 *
 * @param[in]     col 起始列 / Starting column
 * @param[in]     row 起始行 / Starting row
 * @param[in]     colspan 列跨度 / Column span
 * @param[in]     rowspan 行跨度 / Row span
 *
 * @note 超出列/行上限的部分被忽略 / Cells beyond the column or row limit are ignored
 */
static void grid_mark_taken(unsigned char taken[][HPE_GRID_MAX_TRACKS], int col, int row,
                            int colspan, int rowspan)
{
    int r = 0, c = 0;
    for (r = row; r < row + rowspan && r < HPE_GRID_MAX_ROWS; r++)
        for (c = col; c < col + colspan && c < HPE_GRID_MAX_TRACKS; c++)
            taken[r][c] = 1;
}

/* One axis fixed, the other auto: scan that axis for a free run, advancing the
 * auto cursors, and report the chosen cell in *out_c / *out_r. On a no-room
 * break the item still lands on the last tried cell, as the reference does. */

/**
 * @brief 沿空闲轴推进自动放置游标一步 / Advance the auto-placement cursor one step along the free axis
 *
 * @param[in]     g grid 状态 / Grid state
 * @param[in]     it grid item / Grid item
 * @param[in]     col_flow grid-auto-flow:column 为 1 / 1 for `grid-auto-flow:column`
 * @param[in]     flow_rows 列流下的行数 / Row count under column flow
 * @param[in]     cc 当前列 / Current column
 * @param[in]     rr 当前行 / Current row
 * @param[out]    cursor_c 游标列 / Cursor column
 * @param[out]    cursor_r 游标行 / Cursor row
 *
 * @return 轴已穷尽返回 1（调用方应停止探测）/ 1 when the scan has exhausted every axis and the caller should stop probing
 */
static int grid_slide_cursor(const GridState *g, const GridItem *it, int col_flow, int flow_rows,
                             int cc, int rr, int *cursor_c, int *cursor_r)
{
    if (it->row >= 0) {
        /* row pinned: slide along the columns */
        if (cc + 1 + it->colspan > g->ncols)
            return 1;
        *cursor_c = cc + 1;
    } else if (it->col >= 0) {
        /* column pinned: slide down the rows */
        if (rr + 1 + it->rowspan > HPE_GRID_MAX_ROWS)
            return 1;
        *cursor_r = rr + 1;
    } else if (col_flow) {
        /* fully auto, column flow: walk down then wrap right */
        if (rr + 1 + it->rowspan > flow_rows) {
            *cursor_r = 0;
            if (cc + 1 + it->colspan > HPE_GRID_MAX_TRACKS)
                return 1;
            *cursor_c = cc + 1;
        } else {
            *cursor_r = rr + 1;
        }
    } else {
        /* fully auto: row-major walk */
        if (cc + 1 + it->colspan > g->ncols) {
            *cursor_c = 0;
            if (rr + 1 + it->rowspan > HPE_GRID_MAX_ROWS)
                return 1;
            *cursor_r = rr + 1;
        } else {
            *cursor_c = cc + 1;
        }
    }
    return 0;
}

/**
 * @brief 为 item 找到第一个放得下的空闲槽位 / Find the first free slot that fits the item
 *
 * @param[in]     g grid 状态 / Grid state
 * @param[in]     it grid item / Grid item
 * @param[in]     col_flow grid-auto-flow:column 为 1 / 1 for `grid-auto-flow:column`
 * @param[in]     flow_rows 列流下的行数 / Row count under column flow
 * @param[in,out] cursor_c 游标列 / Cursor column
 * @param[in,out] cursor_r 游标行 / Cursor row
 * @param[out]    out_c 选中列 / Chosen column
 * @param[out]    out_r 选中行 / Chosen row
 *
 * @note 某轴已显式定位时该轴固定只扫另一轴；无空位被迫停止时 item 仍落在最后尝试的单元 / An explicitly positioned axis is pinned while the other is scanned; when the scan runs out of room the item still lands on the last tried cell
 */
static void grid_find_slot(const GridState *g, const GridItem *it,
                           unsigned char taken[][HPE_GRID_MAX_TRACKS], int col_flow, int flow_rows,
                           int *cursor_c, int *cursor_r, int *out_c, int *out_r)
{
    int cc = 0, rr = 0;
    for (;;) {
        int r = 0, c = 0, ok = 1;
        cc = it->col >= 0 ? it->col : *cursor_c;
        rr = it->row >= 0 ? it->row : *cursor_r;
        if (cc < 0)
            cc = 0;
        if (rr < 0)
            rr = 0;
        if (cc + it->colspan > g->ncols)
            ok = 0;
        if (rr + it->rowspan > HPE_GRID_MAX_ROWS)
            ok = 0;
        if (ok) {
            for (r = rr; r < rr + it->rowspan; r++)
                for (c = cc; c < cc + it->colspan; c++)
                    if (taken[r][c])
                        ok = 0;
        }
        if (ok)
            break;
        if (grid_slide_cursor(g, it, col_flow, flow_rows, cc, rr, cursor_c, cursor_r))
            break;
    }
    *out_c = cc;
    *out_r = rr;
}

/**
 * @brief 越过刚放置的 item 推进自动游标 / Advance the auto cursor past the item just placed
 *
 * @param[in]     g grid 状态 / Grid state
 * @param[in]     it grid item / Grid item
 * @param[in]     col_flow grid-auto-flow:column 为 1 / 1 for `grid-auto-flow:column`
 * @param[in]     flow_rows 列流下的行数 / Row count under column flow
 * @param[in]     cc 刚放置的列 / Column just placed
 * @param[in]     rr 刚放置的行 / Row just placed
 * @param[out]    cursor_c 新游标列 / New cursor column
 * @param[out]    cursor_r 新游标行 / New cursor row
 *
 * @note 行流越过末列则回绕到下一行，列流越过底行则回绕到右一列 / Row flow wraps to the next row past the last column, column flow wraps right past the bottom row
 */
static void grid_advance_cursor(const GridState *g, const GridItem *it, int col_flow, int flow_rows,
                                int cc, int rr, int *cursor_c, int *cursor_r)
{
    if (col_flow) {
        *cursor_r = rr + it->rowspan;
        *cursor_c = cc;
        if (*cursor_r >= flow_rows) {
            *cursor_r = 0;
            *cursor_c = cc + it->colspan;
        }
    } else {
        *cursor_c = cc + it->colspan;
        if (*cursor_c >= g->ncols) {
            *cursor_c = 0;
            *cursor_r = rr + it->rowspan;
        } else {
            *cursor_r = rr;
        }
    }
}

/**
 * @brief 自动放置所有 grid item / Auto-place every grid item
 *
 * @param[in,out] g grid 状态 / Grid state
 * @param[in]     st 计算样式 / Computed style
 *
 * @return 成功返回 1 / 1 on success
 *
 * @note 显式给出两轴位置的 item 无需扫描直接占位，其余按 auto-flow 游标填空隙 / An item positioned on both axes occupies its cell directly; the rest fill gaps through the auto-flow cursor
 */
static int grid_autoplace(GridState *g, HpeStyle *st)
{
    unsigned char taken[HPE_GRID_MAX_ROWS][HPE_GRID_MAX_TRACKS] = {0};
    int cursor_c = 0, cursor_r = 0;
    /* `grid-auto-flow: column` walks down a column before moving right, so the
     * row count comes from the row template (an implicit row is added only when
     * no template is given). */
    int col_flow = st->grid_auto_flow == 1;
    int flow_rows = st->grid_rows.present ? st->grid_rows.count : 1;
    int i = 0;
    if (flow_rows < 1)
        flow_rows = 1;
    if (flow_rows > HPE_GRID_MAX_ROWS)
        flow_rows = HPE_GRID_MAX_ROWS;
    memset(taken, 0, sizeof(taken));
    for (i = 0; i < g->n; i++) {
        HpeStyle *cs = &g->items[i].box->style;
        int sc = grid_start_cell(cs->grid_col_start);
        int sr = grid_start_cell(cs->grid_row_start);
        int cc = 0, rr = 0;
        if (sc >= 0)
            g->items[i].col = sc;
        if (sr >= 0)
            g->items[i].row = sr;
        /* an explicit position on both axes needs no scanning */
        if (g->items[i].col >= 0 && g->items[i].row >= 0) {
            grid_mark_taken(taken, g->items[i].col, g->items[i].row, g->items[i].colspan,
                            g->items[i].rowspan);
            continue;
        }
        grid_find_slot(g, &g->items[i], taken, col_flow, flow_rows, &cursor_c, &cursor_r, &cc, &rr);
        g->items[i].col = cc;
        g->items[i].row = rr;
        grid_mark_taken(taken, cc, rr, g->items[i].colspan, g->items[i].rowspan);
        grid_advance_cursor(g, &g->items[i], col_flow, flow_rows, cc, rr, &cursor_c, &cursor_r);
    }
    return 1;
}

/**
 * @brief 由行模板求行轨道尺寸并确定行数 / Resolve row track sizes from the row template and settle the row count
 *
 * @param[in]     st 计算样式 / Computed style
 * @param[in,out] g grid 状态 / Grid state
 *
 * @note 行数由已放置 item 的行跨度推出；px 轨道取值、百分比轨道取内容高比例，`auto`/`fr` 轨道先置 0 稍后按其 item 撑高 / The row count comes from the placed items' row spans; px tracks take their value and percentage tracks a fraction of the inner height, while `auto`/`fr` tracks start at 0 and grow to fit their items later
 */
static void grid_row_tracks(HpeStyle *st, GridState *g)
{
    int i = 0, r = 0;
    g->nrows = 1;
    for (i = 0; i < g->n; i++) {
        int end = g->items[i].row + g->items[i].rowspan;
        if (end > g->nrows)
            g->nrows = end;
    }
    if (g->nrows > HPE_GRID_MAX_ROWS)
        g->nrows = HPE_GRID_MAX_ROWS;
    memset(g->row_h, 0, sizeof(g->row_h));
    if (st->grid_rows.present) {
        int given = st->grid_rows.count < g->nrows ? st->grid_rows.count : g->nrows;
        for (r = 0; r < given; r++) {
            const HpeGridTrack *t = &st->grid_rows.tracks[r];
            if (t->kind == 0)
                g->row_h[r] = t->value;
            else if (t->kind == 3)
                g->row_h[r] = g->inner_h * t->value / 100.0f;
        }
    }
}

/**
 * @brief 提示 auto 列宽并求解列轨道 / Hint the auto columns and resolve the column tracks
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in]     st 计算样式 / Computed style
 * @param[in,out] g grid 状态 / Grid state
 *
 * @note 先用单跨 item 的优先宽度提示各 auto 列；有列模板时交 grid_resolve_tracks，否则列间均分宽度；超出模板的隐式列取剩余均分 / Single-column items hint the auto columns with their preferred width first; an explicit template goes through grid_resolve_tracks, otherwise the width is shared equally, with implicit columns past the template taking the leftover share
 */
static void grid_col_tracks(LayoutCtx *ctx, HpeStyle *st, GridState *g)
{
    int i = 0, c = 0;
    for (c = 0; c < g->ncols; c++)
        g->auto_hint[c] = 0.0f;
    for (i = 0; i < g->n; i++) {
        float pw = 0;
        if (g->items[i].col < 0 || g->items[i].colspan != 1)
            continue;
        pw = table_cell_pref_w(ctx, g->items[i].box);
        if (g->items[i].col < HPE_GRID_MAX_TRACKS && pw > g->auto_hint[g->items[i].col])
            g->auto_hint[g->items[i].col] = pw;
    }
    if (st->grid_cols.present) {
        grid_resolve_tracks(&st->grid_cols, g->inner_w, g->gap, g->auto_hint, g->col_w);
    } else {
        /* no explicit template: share the width equally between the columns */
        float share =
            (g->inner_w - (g->ncols > 1 ? g->gap * (float)(g->ncols - 1) : 0.0f)) / (float)g->ncols;
        for (c = 0; c < g->ncols; c++)
            g->col_w[c] = share > 0.0f ? share : 0.0f;
    }
    if (st->grid_cols.present && g->ncols > st->grid_cols.count) {
        /* implicit columns beyond the template get the leftover share */
        float extra = g->inner_w / (float)g->ncols;
        for (c = st->grid_cols.count; c < g->ncols; c++)
            g->col_w[c] = extra > 0.0f ? extra : 0.0f;
    }
}

/**
 * @brief 求每行的行高 / Measure the height of every grid row
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] g grid 状态 / Grid state
 *
 * @note 单行 item 取该行最高的边框盒高；跨行 item 需要更多空间时把增量平均加到它覆盖的各行 / A single-row item sets the row to the tallest border-box height; a spanning item that needs more room has its extra shared equally across the rows it covers
 */
static void grid_measure_rows(LayoutCtx *ctx, GridState *g)
{
    int i = 0, r = 0, k = 0;
    for (r = 0; r < g->nrows; r++) {
        for (i = 0; i < g->n; i++) {
            float cw = 0.0f, h = 0;
            if (g->items[i].row != r || g->items[i].rowspan != 1)
                continue;
            for (k = 0; k < g->items[i].colspan && g->items[i].col + k < g->ncols; k++)
                cw += g->col_w[g->items[i].col + k] + (k ? g->gap : 0.0f);
            layout_block(ctx, g->items[i].box, g->x0, g->y0, cw > 0.0f ? cw : g->inner_w,
                         g->inner_h);
            h = g->items[i].box->border_box.h;
            if (h > g->row_h[r])
                g->row_h[r] = h;
        }
    }
    for (i = 0; i < g->n; i++) {
        float cw = 0.0f, have = 0.0f, need = 0;
        int last = g->items[i].row + g->items[i].rowspan - 1;
        if (g->items[i].rowspan <= 1)
            continue;
        if (last >= g->nrows)
            last = g->nrows - 1;
        for (k = 0; k < g->items[i].colspan && g->items[i].col + k < g->ncols; k++)
            cw += g->col_w[g->items[i].col + k] + (k ? g->gap : 0.0f);
        layout_block(ctx, g->items[i].box, g->x0, g->y0, cw > 0.0f ? cw : g->inner_w, g->inner_h);
        need = g->items[i].box->border_box.h;
        for (k = g->items[i].row; k <= last; k++)
            have += g->row_h[k] + (k > g->items[i].row ? g->gap : 0.0f);
        if (need > have) {
            float add = (need - have) / (float)(last - g->items[i].row + 1);
            for (k = g->items[i].row; k <= last; k++)
                g->row_h[k] += add;
        }
    }
}

/**
 * @brief 按 align-content 在容器内平移/分布整个网格 / Shift or spread the whole grid inside the container per `align-content`
 *
 * @param[in]     st 计算样式 / Computed style
 * @param[in,out] g grid 状态 / Grid state
 *
 * @note 先算出各行顶边，再用富余空间按 center/end/space-between/space-around 调整；无富余空间时直接返回 / Row top edges are computed first, then adjusted by the extra space per center/end/space-between/space-around; it returns immediately when there is no extra space
 */
static void grid_align_content(HpeStyle *st, GridState *g)
{
    float total_h = 0, extra = 0;
    int r = 0;
    g->row_top[0] = g->y0;
    for (r = 1; r < g->nrows; r++)
        g->row_top[r] = g->row_top[r - 1] + g->row_h[r - 1] + g->gap;
    total_h = g->row_top[g->nrows - 1] + g->row_h[g->nrows - 1] - g->y0;
    extra = g->inner_h - total_h;
    if (extra <= 0.0f)
        return;
    if (st->align_content == HPE_JUSTIFY_CENTER) {
        for (r = 0; r < g->nrows; r++)
            g->row_top[r] += extra * 0.5f;
    } else if (st->align_content == HPE_JUSTIFY_END) {
        for (r = 0; r < g->nrows; r++)
            g->row_top[r] += extra;
    } else if (st->align_content == HPE_JUSTIFY_SPACE_BETWEEN && g->nrows > 1) {
        float add = extra / (float)(g->nrows - 1);
        for (r = 0; r < g->nrows; r++)
            g->row_top[r] += add * (float)r;
    } else if (st->align_content == HPE_JUSTIFY_SPACE_AROUND && g->nrows > 0) {
        float unit = extra / (float)g->nrows;
        for (r = 0; r < g->nrows; r++)
            g->row_top[r] += unit * ((float)r + 0.5f);
    }
}

/**
 * @brief 把每个 item 排进其单元格并应用 justify-items / Lay out each item in its cell and apply `justify-items`
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in]     st 计算样式 / Computed style
 * @param[in,out] g grid 状态 / Grid state
 *
 * @note 先由列宽与 gap 算出各列 x；`justify-items` 默认 stretch（拉宽 auto 宽度的 item），center 与 flex-end 平移盒 / Column x positions come from the track widths and gaps; `justify-items` defaults to stretch (widening an auto-width item), while center and flex-end translate the box
 */
static void grid_place_items(LayoutCtx *ctx, HpeStyle *st, GridState *g)
{
    float col_x[HPE_GRID_MAX_TRACKS] = {0};
    float x = g->x0;
    int i = 0, c = 0;
    for (c = 0; c < g->ncols; c++) {
        col_x[c] = x;
        x += g->col_w[c] + g->gap;
    }
    for (i = 0; i < g->n; i++) {
        float cx = 0, cw = 0.0f, ch = 0;
        int k = 0, last = g->items[i].row + g->items[i].rowspan - 1;
        if (g->items[i].col + g->items[i].colspan > g->ncols)
            g->items[i].colspan = g->ncols - g->items[i].col;
        if (g->items[i].colspan < 1)
            g->items[i].colspan = 1;
        if (last >= g->nrows)
            last = g->nrows - 1;
        for (k = 0; k < g->items[i].colspan; k++)
            cw += g->col_w[g->items[i].col + k] + (k ? g->gap : 0.0f);
        cx = col_x[g->items[i].col];
        ch = g->row_top[last] + g->row_h[last] - g->row_top[g->items[i].row];
        if (ch < 0.0f)
            ch = 0.0f;
        layout_block(ctx, g->items[i].box, cx, g->row_top[g->items[i].row], cw,
                     ch > 0.0f ? ch : g->inner_h);
        /* justify-items / align-items: stretch by default */
        if (g->items[i].box->style.width.unit == HPE_LEN_AUTO &&
            st->justify_items != HPE_ALIGN_ITEMS_CENTER &&
            st->justify_items != HPE_ALIGN_ITEMS_FLEX_END) {
            if (cw > g->items[i].box->border_box.w) {
                float grow = cw - g->items[i].box->border_box.w;
                g->items[i].box->content_box.w += grow;
                g->items[i].box->pad_box.w += grow;
                g->items[i].box->border_box.w += grow;
            }
        } else if (st->justify_items == HPE_ALIGN_ITEMS_CENTER) {
            float dx = (cw - g->items[i].box->border_box.w) * 0.5f;
            g->items[i].box->content_box.x += dx;
            g->items[i].box->pad_box.x += dx;
            g->items[i].box->border_box.x += dx;
        } else if (st->justify_items == HPE_ALIGN_ITEMS_FLEX_END) {
            float dx = cw - g->items[i].box->border_box.w;
            g->items[i].box->content_box.x += dx;
            g->items[i].box->pad_box.x += dx;
            g->items[i].box->border_box.x += dx;
        }
    }
}

/**
 * @brief 布局一个网格容器 / Lay out a grid container
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 网格容器盒 / Grid container box
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[in]     inner_h 内容区高度基准 / Inner height basis
 *
 * @return 网格内容区高度 / The grid's content height
 *
 * @note 未显式指定列时按「有多少 item 就排多少列」单行铺开 / With no explicit `grid-template-columns` the items are laid out in a single row
 */
static float layout_grid(LayoutCtx *ctx, HpeBox *box, float inner_w, float inner_h)
{
    HpeStyle *st = &box->style;
    GridState g = {0};

    memset(&g, 0, sizeof(g));
    g.gap = st->grid_gap;
    g.x0 = box->content_box.x;
    g.y0 = box->content_box.y;
    g.inner_w = inner_w;
    g.inner_h = inner_h;

    if (!grid_collect_items(box, &g))
        return 0.0f;
    grid_resolve_ncols(st, &g);
    grid_autoplace(&g, st);
    grid_row_tracks(st, &g);
    grid_col_tracks(ctx, st, &g);
    grid_measure_rows(ctx, &g);
    grid_align_content(st, &g);
    grid_place_items(ctx, st, &g);
    return g.row_top[g.nrows - 1] + g.row_h[g.nrows - 1] - g.y0;
}

/* ---------------- tables ----------------
 *
 * A table is laid out in three steps: collect the rows (descending through
 * row groups), resolve the column widths from the cells' preferred widths, and
 * finally place every cell in its column so the table can size its rows. The
 * automatic table layout algorithm is approximated by the classic "maximum of
 * the columns' preferred widths, then distribute the leftover proportionally"
 * rule, which reproduces the reference rendering for content-shaped tables.
 * `border-collapse` is not modelled: cells keep their own borders and the
 * table's `border-spacing` (default 0) separates them. */

#define HPE_TABLE_MAX_COLS 32

typedef struct {
    HpeBox **rows;
    int count;
    size_t cap;
} TableRows;

typedef struct {
    float *w;
    int count;
} TableCols;

/* one occupied cell of the grid: the box, its column span and the row index
 * it starts at (used to carry a rowspan's height forward). */
typedef struct {
    HpeBox *box;
    int col;
    int colspan;
    int rowspan;
} TableSlot;

/* the resolved grid geometry for one row: where each cell starts and which
 * columns it covers; `n` counts the slots actually present in the row. */
typedef struct {
    TableSlot slots[HPE_TABLE_MAX_COLS];
    int n;
} TableRowSlots;

/**
 * @brief 收集表格中的行盒（穿过行组）/ Collect a table's row boxes, descending through row groups
 *
 * @param[in]     box 表格或行组盒 / Table or row-group box
 * @param[in,out] out 行盒列表 / Row-box list
 *
 * @note 只收集 `table-row`，行组递归其子 / Only `table-row` boxes are collected while row groups recurse into their children
 */
static void table_collect_rows(HpeBox *box, TableRows *out)
{
    HpeBox *child = NULL;
    for (child = box->first_child; child; child = child->next) {
        HpeDisplay d = child->style.display;
        if (d == HPE_DISPLAY_TABLE_ROW) {
            out->rows = (HpeBox **)hpe_grow(out->rows, &out->cap, (size_t)out->count + 1,
                                             sizeof(HpeBox *));
            out->rows[out->count++] = child;
        } else if (d == HPE_DISPLAY_TABLE_ROW_GROUP) {
            table_collect_rows(child, out);
        }
    }
}

/**
 * @brief 收集一行的单元格盒 / Collect the cell boxes of one row
 *
 * @param[in]     row 行盒 / Row box
 * @param[out]    out 单元格数组 / Cell array
 * @param[in]     max 数组容量 / Array capacity
 *
 * @return 单元格个数（不超过 `max`）/ Number of cells, capped at `max`
 */
static int table_row_cells(HpeBox *row, HpeBox **out, int max)
{
    HpeBox *c = NULL;
    int n = 0;
    for (c = row->first_child; c && n < max; c = c->next) {
        if (c->style.display == HPE_DISPLAY_TABLE_CELL)
            out[n++] = c;
    }
    return n;
}

/**
 * @brief 读取单元格的正整数属性 / Read a positive integer cell attribute
 *
 * @param[in] cell 单元格盒 / Cell box
 * @param[in] name 属性名 / Attribute name
 *
 * @return 属性值（至少 1）；缺失或非法时返回 1 / The value, clamped to at least 1; 1 when missing or malformed
 */
static int table_attr_span(HpeBox *cell, const char *name)
{
    const char *v = cell->node ? hpe_dom_attr(cell->node, name) : NULL;
    int n = 0;
    if (!v)
        return 1;
    while (*v >= '0' && *v <= '9') {
        n = n * 10 + (*v - '0');
        v++;
    }
    if (n < 1)
        n = 1;
    return n;
}

/**
 * @brief 把一行的单元格放进网格槽位 / Place a row's cells into grid slots
 *
 * @details 依次按 `colspan` 宽度寻找下一个未被占用的列起点；`rowspan` 只记录，
 *           其高度由被跨越行分摊（本实现按「起始行独自撑开」近似）。
 *          Each cell takes the next free column run as wide as its `colspan`;
 *          `rowspan` is recorded and charged to the starting row.
 *
 * @param[in]     row 行盒 / Row box
 * @param[in,out] out 槽位结果 / Slot result
 * @param[in]     covered 该行已被上方 `rowspan` 占用的列掩码 / Columns already taken by a rowspan from above
 *
 * @note 超过 `HPE_TABLE_MAX_COLS` 的单元被丢弃 / Cells beyond `HPE_TABLE_MAX_COLS` are dropped
 */
static void table_slots_for_row(HpeBox *row, TableRowSlots *out, const unsigned char *covered)
{
    HpeBox *cells[HPE_TABLE_MAX_COLS] = {0};
    unsigned char used[HPE_TABLE_MAX_COLS] = {0};
    int nc = table_row_cells(row, cells, HPE_TABLE_MAX_COLS);
    int c = 0, k = 0;
    memset(used, 0, sizeof(used));
    /* seed with the columns a rowspan from above already occupies */
    for (k = 0; k < HPE_TABLE_MAX_COLS; k++)
        used[k] = covered[k] ? 1 : 0;
    out->n = 0;
    for (c = 0; c < nc && out->n < HPE_TABLE_MAX_COLS; c++) {
        TableSlot *s = &out->slots[out->n];
        int col = 0;
        int cs = table_attr_span(cells[c], "colspan");
        if (cs < 1)
            cs = 1;
        if (cs > HPE_TABLE_MAX_COLS)
            cs = HPE_TABLE_MAX_COLS;
        /* the first column run wide enough for this cell's span */
        while (col + cs <= HPE_TABLE_MAX_COLS) {
            int free_run = 1;
            for (k = 0; k < cs; k++)
                if (used[col + k])
                    free_run = 0;
            if (free_run)
                break;
            col++;
        }
        if (col + cs > HPE_TABLE_MAX_COLS)
            col = HPE_TABLE_MAX_COLS - cs;
        for (k = 0; k < cs; k++)
            used[col + k] = 1;
        s->box = cells[c];
        s->col = col;
        s->colspan = cs;
        s->rowspan = table_attr_span(cells[c], "rowspan");
        out->n++;
    }
}

/**
 * @brief 求一个单元格的首选（最大内容）宽度 / Resolve a cell's preferred (max-content) width
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] cell 单元格盒 / Cell box
 *
 * @return 边框盒首选宽度 / Preferred border-box width
 *
 * @note 显式宽度按 box-sizing 折算内边距与边框 / An explicit width accounts for padding and border per `box-sizing`
 */
static float table_cell_pref_w(LayoutCtx *ctx, HpeBox *cell)
{
    HpeStyle *cs = &cell->style;
    float extra = side_px(ctx, cs, cs->padding[3], ctx->vw) +
                  side_px(ctx, cs, cs->padding[1], ctx->vw) +
                  (cs->border_w[3] > 0.0f ? cs->border_w[3] : 0.0f) +
                  (cs->border_w[1] > 0.0f ? cs->border_w[1] : 0.0f);
    if (cs->width.unit != HPE_LEN_AUTO) {
        float w = resolve_len(ctx, cs, cs->width, ctx->vw);
        if (cs->box_sizing != HPE_BOX_SIZING_BORDER)
            w += extra;
        return w;
    }
    return measure_preferred_w(ctx, cell);
}

/**
 * @brief 解算表格的列宽 / Resolve a table's column widths
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] cols 列宽数组 / Column-width array
 * @param[in]     ncols 列数 / Number of columns
 * @param[in]     avail 表格内容区可用宽度 / Available content width of the table
 * @param[in]     spacing 列间距（`border-spacing`）/ Column spacing (`border-spacing`)
 *
 * @note 先取各列所有单元格首选宽度的最大值，再把剩余（或不足）空间按比例分配 / Each column first takes the maximum of its cells' preferred widths, after which the leftover, or the shortfall, is spread proportionally
 */
static void table_resolve_cols(LayoutCtx *ctx, TableCols *cols, int ncols, float avail,
                               float spacing)
{
    float total = 0.0f;
    int i = 0;
    float gaps = ncols > 1 ? spacing * (float)(ncols - 1) : 0.0f;

    for (i = 0; i < ncols; i++) {
        if (cols->w[i] < 0.0f)
            cols->w[i] = 0.0f;
        total += cols->w[i];
    }
    if (ncols == 0)
        return;
    if (total + gaps <= 0.0f) {
        /* no intrinsic widths at all: share the space equally */
        float share = (avail - gaps) / (float)ncols;
        for (i = 0; i < ncols; i++)
            cols->w[i] = share > 0.0f ? share : 0.0f;
        return;
    }
    if (total + gaps < avail) {
        float extra = (avail - gaps - total) / total;
        for (i = 0; i < ncols; i++)
            cols->w[i] += cols->w[i] * extra;
    } else if (total + gaps > avail) {
        float scale = (avail - gaps) / total;
        if (scale < 0.0f)
            scale = 0.0f;
        for (i = 0; i < ncols; i++)
            cols->w[i] *= scale;
    }
    (void)ctx;
}

/**
 * @brief 求一个网格槽位的总宽度 / Resolve the total width of a grid slot
 *
 * @param[in] cols 已解算的列宽 / Resolved column widths
 * @param[in] spacing 列间距 / Column spacing
 * @param[in] ncols 列数 / Column count
 * @param[in] s 槽位 / Slot
 *
 * @return 该槽位跨越的列宽之和（含内部间距）/ Sum of the spanned columns plus the inner spacing
 */
static float table_slots_width(const TableCols *cols, float spacing, int ncols,
                               const TableSlot *s)
{
    float w = 0.0f;
    int k = 0;
    for (k = 0; k < s->colspan && s->col + k < ncols; k++)
        w += cols->w[s->col + k] + (k ? spacing : 0.0f);
    return w;
}

/**
 * @brief 布局一个表格根盒 / Lay out a table root box
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 表格盒 / Table box
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[in]     inner_h 内容区高度基准 / Inner height basis
 *
 * @return 表格内容区高度 / The table's content height
 *
 * @note 单元格宽度按列统一，行高取该行单元格的最大外高 / Cell widths are unified per column and a row's height is the maximum outer height of its cells
 */
/* Everything the table passes share. */
typedef struct {
    HpeBox *box;
    float inner_w, inner_h;
    float spacing, spacing_v;
    TableRows rows;
    TableRowSlots *slots;
    TableCols cols;
    int ncols;
} TableCtx;

/**
 * @brief 把每个单元格放入网格槽位并求列数 / Place every table cell into a grid slot and derive the column count
 *
 * @param[in,out] t 表格上下文 / Table context
 *
 * @return 有行且有单元格返回 1，否则 0 / 1 when the table has rows and cells, else 0
 *
 * @note 早前行 rowspan 覆盖的列先被标记占用再放本行单元格；列数取所有槽位的最右边界并夹紧到 `HPE_TABLE_MAX_COLS` / Columns covered by rowspans from earlier rows are marked occupied before this row's cells are placed; the column count is the rightmost slot edge, clamped to `HPE_TABLE_MAX_COLS`
 */
static int table_place_slots(TableCtx *t)
{
    int r = 0, i = 0;
    t->ncols = 0;
    t->slots = (TableRowSlots *)hpe_calloc((size_t)t->rows.count, sizeof(TableRowSlots));
    for (r = 0; r < t->rows.count; r++) {
        unsigned char covered[HPE_TABLE_MAX_COLS] = {0};
        int k = 0;
        memset(covered, 0, sizeof(covered));
        /* mark the columns spanned by rowspans started on earlier rows */
        for (i = 0; i < r; i++) {
            int s = 0;
            for (s = 0; s < t->slots[i].n; s++) {
                TableSlot *p = &t->slots[i].slots[s];
                if (p->rowspan > r - i) {
                    for (k = p->col; k < p->col + p->colspan && k < HPE_TABLE_MAX_COLS; k++)
                        covered[k] = 1;
                }
            }
        }
        table_slots_for_row(t->rows.rows[r], &t->slots[r], covered);
        for (i = 0; i < t->slots[r].n; i++) {
            int end = t->slots[r].slots[i].col + t->slots[r].slots[i].colspan;
            if (end > t->ncols)
                t->ncols = end;
        }
    }
    if (t->ncols == 0)
        return 0;
    if (t->ncols > HPE_TABLE_MAX_COLS)
        t->ncols = HPE_TABLE_MAX_COLS;
    return 1;
}

/**
 * @brief 求每列的优先宽度（拆分跨列单元格）/ Per-column preferred width, splitting a spanning cell
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] t 表格上下文 / Table context
 *
 * @note 跨列单元格把其优先宽度按列数均分给各列；随后若该跨列合计仍超过各列之和，再把差额均摊回去 / A spanning cell contributes its preferred width divided by its span to each column; if its total still exceeds the columns' sum, the shortfall is redistributed back
 */
static void table_col_pref_widths(LayoutCtx *ctx, TableCtx *t)
{
    int r = 0, i = 0, c = 0;
    t->cols.w = (float *)hpe_calloc((size_t)t->ncols, sizeof(float));
    t->cols.count = t->ncols;
    for (c = 0; c < t->ncols; c++)
        t->cols.w[c] = -1.0f;
    for (r = 0; r < t->rows.count; r++) {
        for (i = 0; i < t->slots[r].n; i++) {
            TableSlot *s = &t->slots[r].slots[i];
            float pw = table_cell_pref_w(ctx, s->box) / (float)s->colspan;
            int k = 0;
            for (k = 0; k < s->colspan && s->col + k < t->ncols; k++)
                if (pw > t->cols.w[s->col + k])
                    t->cols.w[s->col + k] = pw;
        }
    }
    /* a span's total still wins over its parts' individual maxima */
    for (r = 0; r < t->rows.count; r++) {
        for (i = 0; i < t->slots[r].n; i++) {
            TableSlot *s = &t->slots[r].slots[i];
            float need = 0, have = 0.0f;
            int k = 0;
            if (s->colspan <= 1)
                continue;
            for (k = 0; k < s->colspan && s->col + k < t->ncols; k++)
                have += t->cols.w[s->col + k] + (k ? t->spacing : 0.0f);
            need = table_cell_pref_w(ctx, s->box);
            if (need > have) {
                float add = (need - have) / (float)s->colspan;
                for (k = 0; k < s->colspan && s->col + k < t->ncols; k++)
                    t->cols.w[s->col + k] += add;
            }
        }
    }
    table_resolve_cols(ctx, &t->cols, t->ncols, t->inner_w, t->spacing);
}

/**
 * @brief 求每行的行高 / Measure the height of every table row
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] t 表格上下文 / Table context
 * @param[out]    row_h 接收每行高度 / Receives each row's height
 *
 * @note 在最终列宽下用 y=0 的临时排布取自然高，不提交几何；跨行单元格超过其覆盖行合计时把增量平均加到这些行 / Each cell is laid out at its final column width with a provisional y of 0 so the natural height is known before placement; a spanning cell taller than its rows' combined band has the extra shared evenly
 */
static void table_measure_rows(LayoutCtx *ctx, TableCtx *t, float *row_h)
{
    int r = 0, i = 0;
    for (r = 0; r < t->rows.count; r++) {
        for (i = 0; i < t->slots[r].n; i++) {
            TableSlot *s = &t->slots[r].slots[i];
            float cw = table_slots_width(&t->cols, t->spacing, t->ncols, s);
            if (s->rowspan <= 1) {
                layout_block(ctx, s->box, 0.0f, 0.0f, cw, t->inner_h);
                if (s->box->border_box.h > row_h[r])
                    row_h[r] = s->box->border_box.h;
            }
        }
    }
    for (r = 0; r < t->rows.count; r++) {
        for (i = 0; i < t->slots[r].n; i++) {
            TableSlot *s = &t->slots[r].slots[i];
            float cw = 0, have = 0.0f, need = 0;
            int k = 0, last = r + s->rowspan - 1;
            if (s->rowspan <= 1)
                continue;
            if (last >= t->rows.count)
                last = t->rows.count - 1;
            cw = table_slots_width(&t->cols, t->spacing, t->ncols, s);
            layout_block(ctx, s->box, 0.0f, 0.0f, cw, t->inner_h);
            need = s->box->border_box.h;
            for (k = r; k <= last; k++)
                have += row_h[k] + (k > r ? t->spacing_v : 0.0f);
            if (need > have) {
                float add = (need - have) / (float)(last - r + 1);
                for (k = r; k <= last; k++)
                    row_h[k] += add;
            }
        }
    }
}

/**
 * @brief 最终放置每个单元格 / Final placement of every table cell
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] t 表格上下文 / Table context
 * @param[in]     row_h 每行高度 / Per-row heights
 * @param[in]     row_top 每行顶边 / Per-row top edges
 *
 * @note 单元格始终填满其列带，`auto` 高度时还填满行带，使背景与边框无缝平铺 / A cell always fills its column band and, with an auto height, its row band, so backgrounds and borders tile without gaps
 */
static void table_place_cells(LayoutCtx *ctx, TableCtx *t, const float *row_h, const float *row_top)
{
    int r = 0, c = 0, i = 0;
    for (r = 0; r < t->rows.count; r++) {
        for (i = 0; i < t->slots[r].n; i++) {
            TableSlot *s = &t->slots[r].slots[i];
            float cx = t->box->content_box.x;
            float cw = table_slots_width(&t->cols, t->spacing, t->ncols, s);
            int last = r + s->rowspan - 1;
            float ch = 0;
            for (c = 0; c < s->col; c++)
                cx += t->cols.w[c] + t->spacing;
            if (last >= t->rows.count)
                last = t->rows.count - 1;
            ch = row_top[last] + row_h[last] - row_top[r];
            layout_block(ctx, s->box, cx, row_top[r], cw, ch > 0.0f ? ch : t->inner_h);
            if (cw > s->box->border_box.w) {
                float grow = cw - s->box->border_box.w;
                s->box->content_box.w += grow;
                s->box->pad_box.w += grow;
                s->box->border_box.w += grow;
            }
            if (s->box->style.height.unit == HPE_LEN_AUTO && ch > 0.0f) {
                float got = s->box->border_box.h;
                if (ch > got) {
                    float grow = ch - got;
                    s->box->content_box.h += grow;
                    s->box->pad_box.h += grow;
                    s->box->border_box.h += grow;
                }
            }
        }
    }
}

/**
 * @brief 排版标题与所有行并返回内容底边 / Lay out the caption and every row, returning the content bottom
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] t 表格上下文 / Table context
 * @param[in]     caption 标题盒，可为 `NULL` / Caption box, may be `NULL`
 *
 * @return 内容底边的文档 y / Content bottom in document coordinates
 *
 * @note 标题在内容顶部先排版并横跨整表，其后各行由 `border-spacing` 的垂直分量分隔 / The caption is laid out first at the content top and spans the table, after which rows are separated by the vertical `border-spacing`
 */
static float table_layout_rows(LayoutCtx *ctx, TableCtx *t, HpeBox *caption)
{
    float y = t->box->content_box.y;
    float *row_h = (float *)hpe_calloc((size_t)t->rows.count, sizeof(float));
    float *row_top = (float *)hpe_calloc((size_t)t->rows.count + 1, sizeof(float));
    int r = 0;
    if (caption) {
        layout_block(ctx, caption, t->box->content_box.x, y, t->inner_w, t->inner_h);
        y += caption->border_box.h;
    }
    table_measure_rows(ctx, t, row_h);
    /* row top edges: the first row sits at the content top, later rows are
     * separated by `border-spacing` (the vertical component) */
    row_top[0] = y;
    for (r = 1; r < t->rows.count; r++)
        row_top[r] = row_top[r - 1] + row_h[r - 1] + t->spacing_v;
    table_place_cells(ctx, t, row_h, row_top);
    y = row_top[t->rows.count - 1] + row_h[t->rows.count - 1];
    hpe_free(row_top);
    hpe_free(row_h);
    return y;
}

/**
 * @brief 排版一个表格容器 / Lay out a table container
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 表格盒 / Table box
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[in]     inner_h 内容区高度基准 / Inner height basis
 *
 * @return 内容高度；无行或无法放槽位时返回 0 / The content height, or 0 when there are no rows or slots cannot be placed
 *
 * @note 顺序为收集行、放槽位、求列宽、排行高、落位单元格；标题在行之上且横跨整表 / The order is collect rows, place slots, resolve column widths, measure rows then place cells; the caption sits above the rows and spans the table
 */
static float layout_table(LayoutCtx *ctx, HpeBox *box, float inner_w, float inner_h)
{
    TableCtx t = {0};
    HpeBox *caption = NULL;
    float y = 0;

    memset(&t, 0, sizeof(t));
    t.box = box;
    t.inner_w = inner_w;
    t.inner_h = inner_h;
    t.spacing = box->style.border_spacing_h;
    t.spacing_v = box->style.border_spacing_v;

    /* a caption is laid out above the rows and spans the whole table */
    for (caption = box->first_child; caption; caption = caption->next)
        if (caption->style.display == HPE_DISPLAY_TABLE_CAPTION)
            break;

    table_collect_rows(box, &t.rows);
    if (t.rows.count == 0) {
        if (t.rows.rows)
            hpe_free(t.rows.rows);
        return 0.0f;
    }
    if (!table_place_slots(&t)) {
        hpe_free(t.slots);
        hpe_free(t.rows.rows);
        return 0.0f;
    }
    table_col_pref_widths(ctx, &t);
    y = table_layout_rows(ctx, &t, caption);
    {
        float h = y - box->content_box.y;
        if (h < 0.0f)
            h = 0.0f;
        hpe_free(t.cols.w);
        hpe_free(t.slots);
        hpe_free(t.rows.rows);
        return h;
    }
}

/**
 * @brief 求解块盒的内容宽度 / Solve a block box's content width
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in]     st 计算样式 / Computed style
 * @param[in]     cb_width 包含块宽度 / Containing block width
 * @param[in]     avail_width 去掉水平外边距后的可用宽度 / Available width left after the horizontal margins
 * @param[in]     p 四边内边距 / Four padding sides
 * @param[in]     b 四边边框宽度 / Four border widths
 *
 * @return 内容宽度（非负）/ Content width, clamped to non-negative
 *
 * @note `box-sizing:border-box` 时显式宽度按边框盒解释，需减去内边距与边框 / With `box-sizing:border-box` an explicit width refers to the border box, so padding and borders are subtracted
 */
static float solve_content_width(const LayoutCtx *ctx, HpeStyle *st, float cb_width,
                                 float avail_width, const float p[4], const float b[4])
{
    float border_box_extra = p[3] + p[1] + b[3] + b[1];
    float inner_w = 0;
    float min_w = 0, max_w = 0;

    if (st->width.unit == HPE_LEN_AUTO) {
        inner_w = avail_width - border_box_extra;
    } else {
        inner_w = resolve_len(ctx, st, st->width, cb_width);
        if (st->box_sizing == HPE_BOX_SIZING_BORDER)
            inner_w -= border_box_extra;
    }

    /* `min-width`/`max-width` describe the content box for content-box sizing
     * and the border box for border-box sizing. */
    min_w = resolve_len(ctx, st, st->min_width, cb_width);
    max_w = resolve_len(ctx, st, st->max_width, cb_width);
    if (st->box_sizing == HPE_BOX_SIZING_BORDER) {
        if (min_w > 0.0f)
            min_w -= border_box_extra;
        if (max_w > 0.0f)
            max_w -= border_box_extra;
    }
    if (min_w > 0.0f && inner_w < min_w)
        inner_w = min_w;
    if (max_w > 0.0f && inner_w > max_w)
        inner_w = max_w;
    if (inner_w < 0.0f)
        inner_w = 0.0f;
    return inner_w;
}

/**
 * @brief 清空盒的行列表与浮动态带 / Reset a box's line list and float band
 *
 * @param[in,out] box 块盒 / Block box
 *
 * @note 盒可能被多次排版（收缩适应测量、flex 定尺寸），每次都要从干净状态开始 / A box can be laid out more than once (shrink-to-fit measurement, flex sizing), so it starts from a clean state every time
 */
static void block_reset_lines(HpeBox *box)
{
    int li = 0;
    for (li = 0; li < box->line_count; li++) {
        if (box->lines[li].runs)
            hpe_free(box->lines[li].runs);
        if (box->lines[li].frags)
            hpe_free(box->lines[li].frags);
    }
    box->line_count = 0;
    box->floats.count = 0;
}

/**
 * @brief 解析外边距/内边距/边框，并报告上下边缘是否无边框内边距 / Resolve margins, paddings and borders; report whether the top/bottom edges have neither border nor padding
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in]     st 计算样式 / Computed style
 * @param[in]     avail_width 可用宽度 / Available width
 * @param[out]    m 四边外边距（可负）/ Four margin sides, may be negative
 * @param[out]    p 四边内边距 / Four padding sides
 * @param[out]    b 四边边框宽度 / Four border widths
 * @param[out]    no_top_sep 上边缘无边框内边距为 1 / 1 when the top edge has no border or padding
 * @param[out]    no_bottom_sep 下边缘无边框内边距为 1 / 1 when the bottom edge has no border or padding
 *
 * @note 无分隔的相邻边缘允许子外边距折叠穿透 / Edges without a separator let child margins collapse through
 */
static void block_resolve_edges(LayoutCtx *ctx, HpeStyle *st, float avail_width, float m[4],
                                float p[4], float b[4], int *no_top_sep, int *no_bottom_sep)
{
    /* margins may be negative: an overhang pulls the box out of its container */
    m[0] = margin_px(ctx, st, st->margin[0], avail_width);
    m[1] = margin_px(ctx, st, st->margin[1], avail_width);
    m[2] = margin_px(ctx, st, st->margin[2], avail_width);
    m[3] = margin_px(ctx, st, st->margin[3], avail_width);
    p[0] = side_px(ctx, st, st->padding[0], avail_width);
    p[1] = side_px(ctx, st, st->padding[1], avail_width);
    p[2] = side_px(ctx, st, st->padding[2], avail_width);
    p[3] = side_px(ctx, st, st->padding[3], avail_width);
    b[0] = st->border_w[0] > 0.0f ? st->border_w[0] : 0.0f;
    b[1] = st->border_w[1] > 0.0f ? st->border_w[1] : 0.0f;
    b[2] = st->border_w[2] > 0.0f ? st->border_w[2] : 0.0f;
    b[3] = st->border_w[3] > 0.0f ? st->border_w[3] : 0.0f;
    *no_top_sep = (b[0] <= 0.0f && p[0] <= 0.0f);
    *no_bottom_sep = (b[2] <= 0.0f && p[2] <= 0.0f);
}

/**
 * @brief 分配水平 auto 外边距以居中定宽盒 / Distribute horizontal auto margins to centre a fixed-width box
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in]     st 计算样式 / Computed style
 * @param[in]     avail_width 可用宽度 / Available width
 * @param[in,out] m 四边外边距，auto 侧被写回 / Four margin sides; the auto sides are written back
 * @param[in]     p 四边内边距 / Four padding sides
 * @param[in]     b 四边边框宽度 / Four border widths
 *
 * @note 宽度为 `auto` 或无 auto 侧时不做处理 / Does nothing when the width is `auto` or neither side is auto
 */
static void block_auto_margins(LayoutCtx *ctx, HpeStyle *st, float avail_width, float m[4],
                               const float p[4], const float b[4])
{
    int auto_left = 0, auto_right = 0;
    float outer = 0, free_space = 0;
    if (st->width.unit == HPE_LEN_AUTO)
        return;
    auto_left = st->margin[3].unit == HPE_LEN_AUTO;
    auto_right = st->margin[1].unit == HPE_LEN_AUTO;
    if (!auto_left && !auto_right)
        return;
    outer = resolve_len(ctx, st, st->width, avail_width) + p[3] + p[1] + b[3] + b[1];
    free_space = avail_width - outer;
    if (free_space <= 0.0f)
        return;
    if (auto_left && auto_right) {
        m[3] = free_space * 0.5f;
        m[1] = free_space * 0.5f;
    } else if (auto_left) {
        m[3] = free_space;
    } else {
        m[1] = free_space;
    }
}

/* running block-flow state, carrying the vertical-margin-collapse variables */
typedef struct {
    float cur_y;
    float prev_bottom;
    int first;
    int had_block;
} BlockFlow;

/**
 * @brief 放置并排版一个流内块级子盒 / Position and lay out one in-flow block child
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 父块盒 / Parent block box
 * @param[in,out] child 子盒 / Child box
 * @param[in]     inner_w 父内容区宽度 / Parent inner width
 * @param[in]     inner_h_base 内容区高度基准 / Inner height basis
 * @param[in]     m 父的四边外边距 / Parent's four margin sides
 * @param[in]     b 父的四边边框宽度 / Parent's four border widths
 * @param[in]     no_top_sep 父上边缘无分隔为 1 / 1 when the parent's top edge has no separator
 * @param[in,out] fl 块级流状态 / Block flow state
 *
 * @note 首个无上分隔的子盒与父的上外边距折叠 / The first child on a parent without a top separator collapses its top margin with the parent's
 */
static void block_flow_block_child(LayoutCtx *ctx, HpeBox *box, HpeBox *child, float inner_w,
                                   float inner_h_base, const float m[4], const float b[4],
                                   int no_top_sep, BlockFlow *fl)
{
    float cm[4] = {0};
    float ypass = 0;
    resolve_margins(ctx, &child->style, inner_w, cm);
    if (fl->first) {
        if (no_top_sep)
            ypass = box->content_box.y - b[0] + collapse_margins(m[0], cm[0]) - cm[0];
        else
            ypass = fl->cur_y;
    } else {
        float prev_border_bottom = fl->cur_y - fl->prev_bottom;
        float gap = collapse_margins(fl->prev_bottom, cm[0]);
        ypass = prev_border_bottom + gap - cm[0];
    }
    /* a block-level child honours `clear`: drop its margin box below every
     * same-side float recorded in this container's band */
    if (child->style.clear_side != HPE_CLEAR_NONE) {
        float clear_y = float_clear_offset(&box->floats, (int)child->style.clear_side, ypass);
        if (clear_y > ypass)
            ypass = clear_y;
    }
    fl->cur_y = ypass;
    fl->cur_y += layout_block(ctx, child, box->content_box.x, fl->cur_y, inner_w, inner_h_base);
    fl->prev_bottom = cm[2];
    fl->had_block = 1;
    fl->first = 0;
}

/**
 * @brief 运行流内子项（块流或 flex）并返回内容底边 / Run the in-flow children (block flow or flex), returning the content bottom
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 块盒 / Block box
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[in]     inner_h_base 内容区高度基准 / Inner height basis
 * @param[in]     m 本盒的四边外边距 / This box's four margin sides
 * @param[in]     b 本盒的四边边框宽度 / This box's four border widths
 * @param[in]     no_top_sep 上边缘无分隔为 1 / 1 when the top edge has no separator
 * @param[out]    out_had_block 是否出现过块级子项 / Whether a block child was seen
 * @param[out]    out_prev_bottom 最后一个子项的下外边距 / The last child's bottom margin
 *
 * @return 内容底边的文档 y / Content bottom in document coordinates
 *
 * @note flex 容器走 flex 分支；浮动子盒离开常规流 / A flex container takes the flex branch; floated children leave the flow
 */
/**
 * @brief 把 flex/table/grid 容器交给各自的内层排版 / Hand a flex/table/grid container to its dedicated inner layout
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 块盒 / Block box
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[in]     inner_h_base 内容区高度基准 / Inner height basis
 * @param[out]    out_had_block 置 0（该 display 由内层排版处理）/ Set to 0, since the inner layout handles the display
 * @param[out]    out_prev_bottom 置 0 / Set to 0
 * @param[out]    out_bottom 内容底边的文档 y / Content bottom in document coordinates
 *
 * @return 此处已处理返回 1，否则 0 / 1 when the display was handled here, else 0
 *
 * @note 只认 flex/table/grid；普通块流返回 0 由调用方继续 / Only flex, table and grid are claimed; an ordinary block flow returns 0 for the caller to continue
 */
static int block_flow_special_display(LayoutCtx *ctx, HpeBox *box, float inner_w,
                                      float inner_h_base, int *out_had_block,
                                      float *out_prev_bottom, float *out_bottom)
{
    HpeStyle *st = &box->style;
    float inner_size = 0;
    if (st->display == HPE_DISPLAY_FLEX)
        inner_size = layout_flex(ctx, box, inner_w, inner_h_base);
    else if (st->display == HPE_DISPLAY_TABLE)
        inner_size = layout_table(ctx, box, inner_w, inner_h_base);
    else if (st->display == HPE_DISPLAY_GRID)
        inner_size = layout_grid(ctx, box, inner_w, inner_h_base);
    else
        return 0;
    *out_had_block = 0;
    *out_prev_bottom = 0.0f;
    *out_bottom = box->content_box.y + inner_size;
    return 1;
}

/**
 * @brief 处理一个流内子盒（浮动 / 块级 / 行内）/ Handle one in-flow child (float / block / inline)
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 父块盒 / Parent block box
 * @param[in,out] child 子盒 / Child box
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[in]     inner_h_base 内容区高度基准 / Inner height basis
 * @param[in]     m 父的四边外边距 / Parent's four margin sides
 * @param[in]     b 父的四边边框宽度 / Parent's four border widths
 * @param[in]     no_top_sep 父上边缘无分隔为 1 / 1 when the parent's top edge has no separator
 * @param[in,out] fl 块级流状态 / Block flow state
 * @param[in,out] para 正在累积的段落 / Paragraph being accumulated
 *
 * @note 浮动离开常规流（流外定位的浮动不动），块级子盒跑自己的块流，其余加入行内段落 / Floats leave the flow (an out-of-flow float is left alone), block children run their own flow and the rest join the inline paragraph
 */
static void block_flow_child(LayoutCtx *ctx, HpeBox *box, HpeBox *child, float inner_w,
                             float inner_h_base, const float m[4], const float b[4], int no_top_sep,
                             BlockFlow *fl, HpeParagraph *para)
{
    if (child->style.float_side != HPE_FLOAT_NONE) {
        /* floats leave the flow: text laid out before them stays before */
        if (child->style.position != HPE_POS_ABSOLUTE &&
            child->style.position != HPE_POS_FIXED) {
            flush_paragraph(ctx, box, para, &fl->cur_y, inner_w);
            place_float(ctx, box, child, &fl->cur_y);
        }
        return;
    }
    if (child->kind == HPE_BOX_BLOCK) {
        /* out-of-flow boxes are positioned later, against their containing block */
        if (child->style.position == HPE_POS_ABSOLUTE || child->style.position == HPE_POS_FIXED)
            return;
        flush_paragraph(ctx, box, para, &fl->cur_y, inner_w);
        block_flow_block_child(ctx, box, child, inner_w, inner_h_base, m, b, no_top_sep, fl);
    } else {
        collect_inline(ctx, child, inner_w, para);
    }
}

/**
 * @brief 运行流内子项（块流或 flex）并返回内容底边 / Run the in-flow children (block flow or flex), returning the content bottom
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 块盒 / Block box
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[in]     inner_h_base 内容区高度基准 / Inner height basis
 * @param[in]     m 本盒的四边外边距 / This box's four margin sides
 * @param[in]     b 本盒的四边边框宽度 / This box's four border widths
 * @param[in]     no_top_sep 上边缘无分隔为 1 / 1 when the top edge has no separator
 * @param[out]    out_had_block 是否出现过块级子项 / Whether a block child was seen
 * @param[out]    out_prev_bottom 最后一个子项的下外边距 / The last child's bottom margin
 *
 * @return 内容底边的文档 y / Content bottom in document coordinates
 *
 * @note flex 容器走 flex 分支；浮动子盒离开常规流 / A flex container takes the flex branch; floated children leave the flow
 */
static float block_flow_children(LayoutCtx *ctx, HpeBox *box, float inner_w, float inner_h_base,
                                 const float m[4], const float b[4], int no_top_sep,
                                 int *out_had_block, float *out_prev_bottom)
{
    HpeParagraph para = {0};
    HpeBox *child = NULL;
    BlockFlow fl = {0};
    float special_bottom = 0;

    if (block_flow_special_display(ctx, box, inner_w, inner_h_base, out_had_block, out_prev_bottom,
                                   &special_bottom))
        return special_bottom;

    /* 多栏容器按单栏宽度断行，随后由 hpe_layout_columns 把行盒分配到各栏 */
    float flow_w = inner_w;
    int multicol = box->style.columns.count > 1 || box->style.columns.width > 0.0f;
    if (multicol) {
        int n = 0;
        float cw = 0;
        hpe_layout_columns_resolve(&box->style, inner_w, &n, &cw);
        flow_w = cw;
    }
    fl.cur_y = box->content_box.y;
    fl.prev_bottom = 0.0f;
    fl.first = 1;
    fl.had_block = 0;
    memset(&para, 0, sizeof(para));
    for (child = box->first_child; child; child = child->next)
        block_flow_child(ctx, box, child, flow_w, inner_h_base, m, b, no_top_sep, &fl, &para);
    flush_paragraph(ctx, box, &para, &fl.cur_y, flow_w);
    if (para.items)
        hpe_free(para.items);
    if (multicol)
        fl.cur_y = box->content_box.y + hpe_layout_columns(box);
    *out_had_block = fl.had_block;
    *out_prev_bottom = fl.prev_bottom;
    return fl.cur_y;
}

/**
 * @brief 求块盒的内容高度 / Resolve a block box's content height
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in]     st 计算样式 / Computed style
 * @param[in]     content_h 内容范围高度 / Content extent height
 * @param[in]     avail_width 可用宽度 / Available width
 * @param[in]     avail_height 可用高度（百分比高度基准）/ Available height, the basis for percentage heights
 * @param[in]     p 四边内边距 / Four padding sides
 * @param[in]     b 四边边框宽度 / Four border widths
 *
 * @return 内容高度（非负）/ Content height, clamped to non-negative
 *
 * @note 显式高度优先于内容范围，再受 min/max 夹紧 / An explicit height wins over the content extent and is then clamped by min/max
 */
static float block_resolve_height(LayoutCtx *ctx, HpeStyle *st, float content_h,
                                  float avail_width, float avail_height, const float p[4],
                                  const float b[4])
{
    float inner_h = content_h;
    float explicit_h = -1.0f;
    float border_box_v = p[0] + p[2] + b[0] + b[2];
    float mn = 0, mx = 0;

    if (st->height.unit == HPE_LEN_PX || st->height.unit == HPE_LEN_EM ||
        st->height.unit == HPE_LEN_REM || st->height.unit == HPE_LEN_VH ||
        st->height.unit == HPE_LEN_VW || st->height.unit == HPE_LEN_CH) {
        explicit_h = resolve_len(ctx, st, st->height, avail_width);
    } else if (st->height.unit == HPE_LEN_PCT && avail_height > 0.0f) {
        explicit_h = resolve_len(ctx, st, st->height, avail_height);
    }
    if (explicit_h >= 0.0f) {
        if (st->box_sizing == HPE_BOX_SIZING_BORDER)
            explicit_h -= border_box_v;
        inner_h = explicit_h;
    }
    /* min/max height always describe the content box here */
    mn = resolve_len(ctx, st, st->min_height, avail_height);
    mx = resolve_len(ctx, st, st->max_height, avail_height);
    if (st->box_sizing == HPE_BOX_SIZING_BORDER) {
        if (mn > 0.0f)
            mn -= border_box_v;
        if (mx > 0.0f)
            mx -= border_box_v;
    }
    if (mn > 0.0f && inner_h < mn)
        inner_h = mn;
    if (mx > 0.0f && inner_h > mx)
        inner_h = mx;
    return inner_h < 0.0f ? 0.0f : inner_h;
}

/**
 * @brief 应用 relative 与 sticky 定位的文档坐标偏移 / Apply the `relative` and `sticky` positioning offset
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 块盒 / Block box
 * @param[in]     avail_width 解析基准宽度 / Reference width for resolution
 *
 * @note `relative` 平移本盒及子树；`sticky` 只记录钳制边（`top`/`bottom` 已解析成
 *       像素），实际折算在绘制阶段完成，因为吸附边随当前滚动偏移移动。两者都须在
 *       abspos 流程之前执行，使后代的包含块使用已平移的 padding 盒。
 *       A `relative` box shifts itself and its subtree; `sticky` only records its
 *       clamp edges (`top`/`bottom` resolved to pixels), because the edge it sticks
 *       to moves with the live scroll offset and is therefore applied at paint time.
 *       Both must run before the abspos pass so descendant containing blocks use
 *       the shifted padding box.
 */
static void block_apply_relative_offset(LayoutCtx *ctx, HpeBox *box, float avail_width)
{
    HpeStyle *st = &box->style;
    float ox = 0.0f, oy = 0.0f;
    if (st->position == HPE_POS_STICKY) {
        if (st->inset[0].unit != HPE_LEN_AUTO)
            box->sticky_inset_top = resolve_len(ctx, st, st->inset[0], avail_width);
        if (st->inset[2].unit != HPE_LEN_AUTO)
            box->sticky_inset_bottom = resolve_len(ctx, st, st->inset[2], avail_width);
        /* sticky honours the horizontal insets as an ordinary relative shift --
         * only the vertical edges need the scroll-dependent clamp */
        if (st->inset[3].unit != HPE_LEN_AUTO)
            ox = resolve_len(ctx, st, st->inset[3], avail_width);
        else if (st->inset[1].unit != HPE_LEN_AUTO)
            ox = -resolve_len(ctx, st, st->inset[1], avail_width);
        if (ox != 0.0f)
            box_shift(box, ox, 0.0f);
        return;
    }
    if (st->position != HPE_POS_RELATIVE)
        return;
    if (st->inset[3].unit != HPE_LEN_AUTO)
        ox = resolve_len(ctx, st, st->inset[3], avail_width);
    else if (st->inset[1].unit != HPE_LEN_AUTO)
        ox = -resolve_len(ctx, st, st->inset[1], avail_width);
    if (st->inset[0].unit != HPE_LEN_AUTO)
        oy = resolve_len(ctx, st, st->inset[0], avail_width);
    else if (st->inset[2].unit != HPE_LEN_AUTO)
        oy = -resolve_len(ctx, st, st->inset[2], avail_width);
    if (ox != 0.0f || oy != 0.0f)
        box_shift(box, ox, oy);
}

/**
 * @brief 求 `position:sticky` 盒在当前滚动下的纵向钳制量 / Vertical clamp of a `position:sticky` box under the current scroll
 *
 * @param[in] box 目标盒 / The box
 * @param[in] port_top 滚动端口上边的文档 y / Document y of the scrollport's top edge
 * @param[in] port_bottom 滚动端口下边的文档 y / Document y of the scrollport's bottom edge
 *
 * @return 相对自然位置的像素位移；不适用或无需钳制时为 0 / Pixel shift from the natural position, 0 when it does not apply or no clamp is needed
 *
 * @note 上边与下边同时给定时先满足 `top`（与浏览器一致）；`top:auto` 时退化为只在
 *       越过下边界时上移。盒不低于滚动端口高时不钳制，避免把整块内容推出视口。
 *       判定逻辑本身与布局无关，落在 `hpe_sticky_clamp_shift`，这里只做盒字段适配。
 *       When both edges are given `top` wins, matching browsers; with `top:auto` the
 *       box only shifts up once it would pass the bottom edge. A box at least as tall
 *       as the scrollport is never clamped, which would otherwise push it entirely
 *       out. The rule itself has no layout dependency and lives in
 *       `hpe_sticky_clamp_shift`; this wrapper only adapts the box fields.
 *
 * @see hpe_sticky_clamp_shift hpe_layout_sticky_delta
 */
static float sticky_clamp_delta(const HpeBox *box, float port_top, float port_bottom)
{
    return hpe_sticky_clamp_shift(box->border_box.y, box->border_box.h, box->sticky_inset_top,
                                  box->sticky_inset_bottom, port_top, port_bottom);
}

/**
 * @brief 把 sticky 位移限制在包含块之内 / Limit a sticky shift to the containing block
 *
 * @param[in] box 目标盒 / The box
 * @param[in] shift 钳制量 / The clamp shift
 *
 * @return 限制后的位移 / The limited shift
 *
 * @note 规范要求黏性盒始终落在其包含块内：包含块滚出视口后黏性盒随之离开，
 *       不会越过包含块的上下边继续吸附。包含块取最近的块容器祖先（此处即父盒）
 *       的内容盒；父盒缺失时不做限制。
 *       The spec keeps a sticky box inside its containing block: once the block
 *       scrolls out of view the sticky box leaves with it instead of sticking
 *       forever. The containing block is the nearest block-container ancestor
 *       (here, the parent box); without a parent no limit is applied.
 *
 * @see hpe_layout_sticky_delta
 */
static float sticky_limit_to_cb(const HpeBox *box, float shift)
{
    const HpeBox *cb = box->parent;
    float top = 0, bottom = 0, lo = 0, hi = 0;
    if (!cb || cb->content_box.h <= 0.0f)
        return shift;
    top = box->border_box.y + shift;
    bottom = top + box->border_box.h;
    lo = cb->content_box.y;
    hi = lo + cb->content_box.h;
    if (top < lo)
        shift += lo - top;
    else if (bottom > hi)
        shift -= bottom - hi;
    return shift;
}

/**
 * @brief 公开的 sticky 钳制量（供绘制阶段调用）/ Public sticky clamp, to be called from the paint pass
 *
 * @param[in] box 目标盒 / The box
 * @param[in] origin 滚动端口上边的文档 y / Document y of the scrollport's top edge
 * @param[in] port_h 滚动端口的高度 / Height of the scrollport
 *
 * @return 相对自然位置的像素位移 / Pixel shift from the natural position
 *
 * @note 端口由调用方给出（页面滚动已折算进 `origin`），布局模块不需要反查引擎状态
 *       / The caller supplies the scrollport (with the page scroll already folded
 *       into `origin`), so the layout module never has to reach back into engine state.
 *
 * @see sticky_clamp_delta
 */
float hpe_layout_sticky_delta(const HpeBox *box, float origin, float port_h)
{
    return sticky_limit_to_cb(box, sticky_clamp_delta(box, origin, origin + port_h));
}

/**
 * @brief 放置流外的绝对/固定定位子盒 / Position the out-of-flow absolutely/fixed positioned children
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 块盒 / Block box
 *
 * @note 流外后代相对本盒（已平移的）padding 盒定位 / Out-of-flow descendants position against this box's (possibly shifted) padding box
 */
static void block_position_abspos_children(LayoutCtx *ctx, HpeBox *box)
{
    HpeBox *child = NULL;
    for (child = box->first_child; child; child = child->next) {
        if (child->kind == HPE_BOX_BLOCK &&
            (child->style.position == HPE_POS_ABSOLUTE ||
             child->style.position == HPE_POS_FIXED)) {
            /* deferred pass: position immediately; normal pass: queue */
            if (ctx->abspos_fixup)
                layout_abspos(ctx, child);
            else
                abspos_queue(ctx, child);
        }
    }
}

/**
 * @brief 求内容盒高度：先覆盖浮动，再应用显式/min/max / Content-box height: content extent covering floats, then explicit/min/max
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 块盒 / Block box
 * @param[in]     content_h 内容范围高度 / Content extent height
 * @param[in]     cur_y 流内游标 / In-flow cursor
 * @param[in]     prev_bottom 最后一个子项的下外边距 / The last child's bottom margin
 * @param[in]     had_block 曾出现块级子项为 1 / 1 when a block child was seen
 * @param[in]     no_bottom_sep 下边缘无分隔为 1 / 1 when the bottom edge has no separator
 * @param[in]     avail_width 可用宽度 / Available width
 * @param[in]     avail_height 可用高度 / Available height
 * @param[in]     m 本盒的四边外边距 / This box's four margin sides
 * @param[in]     p 四边内边距 / Four padding sides
 * @param[in]     b 四边边框宽度 / Four border widths
 *
 * @return 内容盒高度 / Content-box height
 *
 * @note 块容器延伸以覆盖其浮动子项 / A block container extends to cover its floated children
 */
static float block_content_height(LayoutCtx *ctx, HpeBox *box, float content_h, float cur_y,
                                  float prev_bottom, int had_block, int no_bottom_sep,
                                  float avail_width, float avail_height, const float m[4],
                                  const float p[4], const float b[4])
{
    int fi = 0;
    /* a block container extends to cover its floated children */
    for (fi = 0; fi < box->floats.count; fi++) {
        float fb = box->floats.items[fi].bottom - box->content_box.y;
        if (fb > content_h)
            content_h = fb;
    }
    if (had_block && no_bottom_sep)
        content_h = (cur_y - prev_bottom - box->content_box.y) + collapse_margins(prev_bottom, m[2]);
    return block_resolve_height(ctx, &box->style, content_h, avail_width, avail_height, p, b);
}

/**
 * @brief 排版一个块盒 / Lay out a block box
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 待排版的块盒 / Block box to lay out
 * @param[in]     x 边框盒左上角文档坐标 X / Document X of the margin-box origin
 * @param[in]     y 边框盒左上角文档坐标 Y / Document Y of the margin-box origin
 * @param[in]     avail_width 可用宽度（margin box）/ Available width, the margin box
 * @param[in]     avail_height 可用高度 / Available height
 *
 * @return 本盒的外侧高度（上外边距 + 边框盒高 + 下外边距）/ The box's outer height (top margin plus border-box height plus bottom margin)
 *
 * @note 负责解析尺寸、排版子项、求解内容高，并放置流外后代 / Resolves the sizes, lays out the children, solves the content height and positions out-of-flow descendants
 */
/**
 * @brief 由内容盒反推边框盒与内边距盒 / Re-derive the border and padding boxes from the settled content box
 *
 * @param[in,out] box 块盒 / Block box
 * @param[in]     inner_w 内容区宽度 / Inner width
 * @param[in]     inner_h 内容区高度 / Inner height
 * @param[in]     p 四边内边距 / Four padding sides
 * @param[in]     b 四边边框宽度 / Four border widths
 *
 * @note 以外边距盒原点与内容盒位置重新拼出两个矩形 / Both rects are rebuilt from the settled content-box position and the outer sizes
 */
static void block_box_rects(HpeBox *box, float inner_w, float inner_h, const float p[4],
                            const float b[4])
{
    box->border_box = hpe_rect(box->content_box.x - b[3] - p[3],
                               box->content_box.y - b[0] - p[0],
                               inner_w + p[3] + p[1] + b[3] + b[1],
                               inner_h + p[0] + p[2] + b[0] + b[2]);
    box->pad_box = hpe_rect(box->content_box.x - p[3], box->content_box.y - p[0],
                            inner_w + p[3] + p[1], inner_h + p[0] + p[2]);
}

/**
 * @brief 元素级滚动容器：预留滚动条并从内容盒扣除其宽度 / Element-level scroll container: reserve the scrollbar and take its gutter out of the content box
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 块盒 / Block box
 * @param[in]     avail_width 可用宽度 / Available width
 * @param[in]     avail_height 可用高度 / Available height
 * @param[in]     m 本盒的四边外边距 / This box's four margin sides
 * @param[in]     p 四边内边距 / Four padding sides
 * @param[in]     b 四边边框宽度 / Four border widths
 * @param[in]     no_top_sep 上边缘无分隔为 1 / 1 when the top edge has no separator
 * @param[in]     no_bottom_sep 下边缘无分隔为 1 / 1 when the bottom edge has no separator
 * @param[in,out] had_block 是否出现过块级子项 / Whether a block child was seen
 * @param[in,out] prev_bottom 最后一个子项的下外边距 / The last child's bottom margin
 * @param[in,out] inner_w 内容区宽度，扣除滚动条后被写回 / Inner width, narrowed by the gutter and written back
 * @param[in,out] inner_h 内容区高度，重排后被写回 / Inner height, written back after the re-run
 *
 * @note overflow 非 scroll/auto 时直接返回；`scroll` 无条件预留，`auto` 仅在内容溢出时收窄内容盒并重跑一次子树排版 / Returns immediately unless overflow is scroll or auto; `scroll` reserves unconditionally while `auto` narrows the box and re-runs the subtree only once the content overflows
 */
static void block_scroll_container(LayoutCtx *ctx, HpeBox *box, float avail_width, float avail_height,
                                   const float m[4], const float p[4], const float b[4], int no_top_sep,
                                   int no_bottom_sep, int *had_block, float *prev_bottom,
                                   float *inner_w, float *inner_h)
{
    HpeStyle *st = &box->style;
    int vscroll = 0, always = 0;
    float natural_h = 0, port = 0, over = 0, gutter = 0;
    if (st->overflow_y != HPE_OVERFLOW_SCROLL && st->overflow_y != HPE_OVERFLOW_AUTO &&
        st->overflow_x != HPE_OVERFLOW_SCROLL && st->overflow_x != HPE_OVERFLOW_AUTO)
        return;

    vscroll = st->overflow_y == HPE_OVERFLOW_SCROLL || st->overflow_y == HPE_OVERFLOW_AUTO;
    gutter = st->scrollbar_width;
    always = st->overflow_y == HPE_OVERFLOW_SCROLL;
    natural_h = box->scroll_content_h;

    box->is_scroll_container = 1;
    if (vscroll && gutter > 0.0f && (always || natural_h > box->pad_box.h)) {
        float cur_y = 0, nw = *inner_w - gutter;
        if (nw < 0.0f)
            nw = 0.0f;
        /* re-run the child layout in the narrowed content box; every child
         * block frees its own line runs on entry, so this is idempotent */
        block_reset_lines(box);
        box->content_box.w = nw;
        *inner_w = nw;
        cur_y = block_flow_children(ctx, box, nw, avail_height, m, b, no_top_sep, had_block,
                                    prev_bottom);
        natural_h = cur_y - box->content_box.y;
        if (natural_h < 0.0f)
            natural_h = 0.0f;
        box->scroll_content_h = natural_h;
        *inner_h = block_content_height(ctx, box, natural_h, cur_y, *prev_bottom, *had_block,
                                        no_bottom_sep, avail_width, avail_height, m, p, b);
        box->content_box.h = *inner_h;
        block_box_rects(box, nw, *inner_h, p, b);
    }
    port = box->pad_box.h;
    over = box->scroll_content_h - port;
    box->scroll_port_h = port;
    box->scroll_max = over > 0.0f ? over : 0.0f;
    if (box->scroll_y > box->scroll_max)
        box->scroll_y = box->scroll_max;
    if (box->scroll_y < 0.0f)
        box->scroll_y = 0.0f;
}

/**
 * @brief 记录块盒的自然内容高度（滚动容器的可达范围）/ Record a block box's natural content height (a scroll container's reachable extent)
 *
 * @param[in,out] box 块盒 / Block box
 * @param[in]     cur_y 内容底边的文档 y / Document y of the content bottom
 *
 * @note 自然内容范围是滚动容器需要能够到达的长度，`block_content_height` 之后可能
 *       会把它夹紧到显式高度 / The natural extent is what a scroll container must be able to reach; `block_content_height` may then clamp it to the explicit height
 */
static void block_set_scroll_content_h(HpeBox *box, float cur_y)
{
    float natural = cur_y - box->content_box.y;
    if (natural < 0.0f)
        natural = 0.0f;
    box->scroll_content_h = natural;
}

/**
 * @brief 排版一个块盒 / Lay out a block box
 *
 * @param[in]     ctx 布局上下文 / Layout context
 * @param[in,out] box 待排版的块盒 / Block box to lay out
 * @param[in]     x 边框盒左上角文档坐标 X / Document X of the margin-box origin
 * @param[in]     y 边框盒左上角文档坐标 Y / Document Y of the margin-box origin
 * @param[in]     avail_width 可用宽度（margin box）/ Available width, the margin box
 * @param[in]     avail_height 可用高度 / Available height
 *
 * @return 本盒的外侧高度（上外边距 + 边框盒高 + 下外边距）/ The box's outer height (top margin plus border-box height plus bottom margin)
 *
 * @note 负责解析尺寸、排版子项、求解内容高，并放置流外后代 / Resolves the sizes, lays out the children, solves the content height and positions out-of-flow descendants
 */
static float layout_block(LayoutCtx *ctx, HpeBox *box, float x, float y, float avail_width,
                          float avail_height)
{
    HpeStyle *st = &box->style;
    float m[4] = {0}, p[4] = {0}, b[4] = {0}, inner_w = 0;
    int no_top_sep = 0, no_bottom_sep = 0;
    float cur_y = 0, inner_h = 0;
    int had_block = 0;
    float prev_bottom = 0.0f;

    /* vertical writing modes run their own block flow / 竖排书写模式走独立的块流 */
    if (st->writing_mode != 0)
        return layout_vertical_block(ctx, box, x, y, avail_width, avail_height);
    block_reset_lines(box);
    /* a replaced element solves its used content size from the intrinsic size
     * and the author's declaration before the ordinary width path runs */
    if (box->is_replaced)
        replaced_used_size(ctx, box, avail_width, avail_height);
    block_resolve_edges(ctx, st, avail_width, m, p, b, &no_top_sep, &no_bottom_sep);
    block_auto_margins(ctx, st, avail_width, m, p, b);

    /* `avail_width` is the margin box; the content width is solved from what is
     * left after the horizontal margins (which may be negative). Percentages
     * still resolve against the full containing block width. */
    inner_w = solve_content_width(ctx, st, avail_width, avail_width - m[3] - m[1], p, b);

    box->content_box.x = x + m[3] + b[3] + p[3];
    box->content_box.y = y + m[0] + b[0] + p[0];
    box->content_box.w = inner_w;

    cur_y = block_flow_children(ctx, box, inner_w, avail_height, m, b, no_top_sep, &had_block,
                                &prev_bottom);
    block_set_scroll_content_h(box, cur_y);
    inner_h = block_content_height(ctx, box, cur_y - box->content_box.y, cur_y, prev_bottom,
                                   had_block, no_bottom_sep, avail_width, avail_height, m, p, b);
    box->content_box.h = inner_h;
    block_box_rects(box, inner_w, inner_h, p, b);

    block_scroll_container(ctx, box, avail_width, avail_height, m, p, b, no_top_sep, no_bottom_sep,
                           &had_block, &prev_bottom, &inner_w, &inner_h);

    block_apply_relative_offset(ctx, box, avail_width);
    block_position_abspos_children(ctx, box);

    {
        float outer_bottom = (had_block && no_bottom_sep)
                                 ? collapse_margins(prev_bottom, m[2])
                                 : m[2];
        return m[0] + box->border_box.h + outer_bottom;
    }
}

static void bind_boxes(HpeBox *box);

/* ---------------- incremental rebuild ----------------
 * After a DOM mutation we need not re-walk the whole document: the stylesheet is
 * unchanged, so a box can only differ from the previous pass if it lies inside
 * the mutated node's subtree. The rebuild below reuses the entire box tree and
 * replaces just the subtree rooted at the mutated node, then replays the
 * ordinary geometry pass -- which is where every position is decided, so the
 * result is identical to a full build (siblings re-flow because the pass runs in
 * full; the reused boxes keep their styles, which cannot have changed).
 */

/**
 * @brief 把盒插入父盒子链表中 ref 之后 / Insert a box after `ref` in a parent's child list
 *
 * @param[in,out] parent 父盒 / Parent box
 * @param[in]     ref 参照盒；`NULL` 表示插到表头 / Reference box, `NULL` inserts at the head
 * @param[in,out] box 待插入的盒 / Box to insert
 *
 * @note 顺序与整体构建一致，因为 ref 是生成盒的最近前置 DOM 兄弟 / Produces the same order as a full build, since `ref` is the nearest preceding DOM sibling that generated a box
 */
static void box_insert_after(HpeBox *parent, HpeBox *ref, HpeBox *box)
{
    box->parent = parent;
    if (!ref) {
        box->next = parent->first_child;
        parent->first_child = box;
        if (!parent->last_child)
            parent->last_child = box;
        return;
    }
    box->next = ref->next;
    ref->next = box;
    if (parent->last_child == ref)
        parent->last_child = box;
}

/**
 * @brief 就地替换某 DOM 节点对应的盒子子树 / Replace the box subtree of one DOM node in place
 *
 * @param[in]     dom 发生变更的 DOM 节点 / The mutated DOM node
 * @param[in]     sheet 样式表 / Stylesheet
 *
 * @return 成功返回 1；无法就地替换时返回 0 / 1 on success, 0 when an in-place replacement is not possible
 *
 * @note 只重建 dom 自身子树；文本节点因无标签返回 0，交给整体构建 / Only `dom`'s own subtree is rebuilt; text nodes return 0 because they have no tag for build_element
 */
static int rebuild_box_in_place(HpeDomNode *dom, HpeStylesheet *sheet)
{
    HpeDomNode *pdom = NULL;
    HpeBox *pbox = NULL, *old = NULL, *fresh = NULL, *ref = NULL, *c = NULL;
    HpeDomNode *psib = NULL;

    if (!dom || !dom->parent)
        return 0;
    pdom = dom->parent;
    pbox = (HpeBox *)pdom->box;
    if (!pbox)
        return 0; /* the parent is not rendered (e.g. inside display:none) */
    if (dom->type == HPE_NODE_TEXT)
        return 0; /* text nodes have no tag for build_element: rebuild the parent */

    /* find and unlink the old box for `dom`, remembering its predecessor */
    ref = NULL;
    old = NULL;
    for (c = pbox->first_child; c; c = c->next) {
        if (c->node == dom) {
            old = c;
            break;
        }
        ref = c;
    }
    if (old) {
        if (ref)
            ref->next = old->next;
        else
            pbox->first_child = old->next;
        if (pbox->last_child == old)
            pbox->last_child = ref;
        hpe_layout_free(old);
    } else {
        /* a newly inserted node: anchor on the box of the nearest preceding DOM
         * sibling, so DOM order is preserved */
        ref = NULL;
        for (psib = pdom->first_child; psib && psib != dom; psib = psib->next_sibling)
            if (psib->box)
                ref = (HpeBox *)psib->box;
        if (psib != dom)
            ref = NULL;
    }

    fresh = build_element(dom, sheet, &pbox->style);
    if (fresh)
        box_insert_after(pbox, ref, fresh);
    return 1;
}

/**
 * @brief 对既有盒子树重跑几何排版 / Re-run the geometry pass over an existing box tree
 *
 * @param[in,out] root 盒子树根 / Box tree root
 * @param[in]     vw 视口宽度 / Viewport width
 * @param[in]     vh 视口高度；非正时取 4*vw / Viewport height, defaulting to 4*vw when not positive
 *
 * @note 不做任何重建，只重算几何并回填反向指针 / Rebuilds nothing; only recomputes geometry and rebinds back pointers
 */
static void relayout_existing(HpeBox *root, float vw, float vh)
{
    LayoutCtx ctx = {0};
    layout_ctx_init(&ctx, vw, vh, root->style.font_size);
    if (root->kind == HPE_BOX_BLOCK)
        layout_block(&ctx, root, 0.0f, 0.0f, vw, ctx.vh);
    abspos_flush(&ctx);
    bind_boxes(root);
}

/**
 * @brief DOM 变更后的增量重建 / Incremental rebuild after a DOM mutation
 *
 * @param[in]     document 文档根节点 / Document root node
 * @param[in]     sheet 样式表 / Stylesheet
 * @param[in]     viewport_width 视口宽度 / Viewport width
 * @param[in]     viewport_height 视口高度 / Viewport height
 * @param[in,out] old_root 上一轮的盒子树 / Previous pass's box tree
 * @param[in]     reflow_root 子树发生变更的最高 DOM 节点 / Highest DOM node whose subtree changed
 *
 * @return 成功时返回复用的 old_root；输入不允许局部重建时返回 `NULL` / The reused `old_root` on success, or `NULL` when the inputs do not permit a partial pass
 *
 * @note 变更子树之外的盒原样复用，只重建从根到 reflow_root 的路径；几何结果与 hpe_layout_build 一致 / Boxes outside the changed subtree are reused verbatim; only the path from the root down to `reflow_root` is rebuilt, and the geometry matches hpe_layout_build
 */
HpeBox *hpe_layout_rebuild(HpeDomNode *document, HpeStylesheet *sheet, float viewport_width,
                           float viewport_height, HpeBox *old_root, HpeDomNode *reflow_root)
{
    HpeDomNode *html = NULL;
    /* contract: return the (reused) root on success, or NULL when the inputs do
     * not permit a partial pass -- `old_root` is left untouched either way, so
     * the caller can fall back to a full build without leaking it. */
    if (!document || !old_root || !reflow_root)
        return NULL;
    hpe_html_picture_set_viewport((int)viewport_width);
    html = hpe_dom_find_tag(document, "html");
    if (!html || old_root->node != html)
        return NULL;
    /* only an element with a rendered parent can be spliced in place; anything
     * else (the root itself, a detached node, a text node) needs a full build */
    if (reflow_root == html || reflow_root->type != HPE_NODE_ELEMENT)
        return NULL;
    if (!rebuild_box_in_place(reflow_root, sheet))
        return NULL;
    relayout_existing(old_root, viewport_width, viewport_height);
    return old_root;
}

/**
 * @brief 为文档构建并排版盒子树 / Build and lay out the box tree for a document
 *
 * @param[in]     document 文档根节点 / Document root node
 * @param[in]     sheet 样式表 / Stylesheet
 * @param[in]     viewport_width 视口宽度 / Viewport width
 * @param[in]     viewport_height 视口高度；非正时取 4*viewport_width / Viewport height, defaulting to 4*viewport_width when not positive
 *
 * @return 盒子树根；无文档或 `<html>` 时返回 `NULL` / Box tree root, or `NULL` when there is no document or no `<html>`
 *
 * @note 视口即初始包含块，`height:100%` 与 abspos `bottom:` 都相对它解析 / The viewport is the initial containing block, so `height:100%` and abspos `bottom:` resolve against it
 */
HpeBox *hpe_layout_build(HpeDomNode *document, HpeStylesheet *sheet, float viewport_width,
                         float viewport_height)
{
    HpeDomNode *html = NULL;
    HpeBox *root = NULL;
    HpeStyle root_parent = {0};
    LayoutCtx ctx = {0};

    if (!document)
        return NULL;
    hpe_html_picture_set_viewport((int)viewport_width);
    html = hpe_dom_find_tag(document, "html");
    if (!html)
        return NULL;

    ctx.vw = viewport_width;
    /* the initial containing block is the viewport: `height: 100%` on html/body
     * and abspos `bottom:` both resolve against it */
    ctx.vh = viewport_height > 0.0f ? viewport_height : viewport_width * 4.0f;
    ctx.root_font_size = HPE_DEFAULT_FONT_PX; /* refined once the root style is known */
    ctx.abspos = NULL;
    ctx.abspos_count = 0;
    ctx.abspos_cap = 0;
    ctx.abspos_fixup = 0;

    root_parent = hpe_style_default();
    root = build_element(html, sheet, &root_parent);
    if (!root)
        return NULL;
    /* `rem` resolves against the root element's font size */
    if (root->style.font_size > 0.0f)
        ctx.root_font_size = root->style.font_size;
    if (root->kind == HPE_BOX_BLOCK)
        layout_block(&ctx, root, 0.0f, 0.0f, viewport_width, ctx.vh);
    abspos_flush(&ctx);
    bind_boxes(root);
    return root;
}

/**
 * @brief 回填元素到盒的反向指针 / Fill in element-to-box back pointers
 *
 * @param[in,out] box 盒子树根 / Box tree root
 *
 * @note 脚本读取 clientWidth/clientHeight 时依赖该指针，须在每次（重新）排版后重建 / Scripts rely on it for clientWidth/clientHeight, so it is rebuilt after every (re)layout
 */
static void bind_boxes(HpeBox *box)
{
    HpeBox *child = NULL;
    if (!box)
        return;
    if (box->node)
        box->node->box = box;
    for (child = box->first_child; child; child = child->next)
        bind_boxes(child);
}


/**
 * @brief 释放整棵盒子树 / Free an entire box tree
 *
 * @param[in,out] box 待释放的盒；可为 `NULL` / Box to free, may be `NULL`
 *
 * @note 递归释放子盒、各行 runs、行数组与浮动态带，并清空对应 DOM 节点的反向指针 / Recursively frees children, each line's runs, the line array and the float band, clearing the matching DOM back pointer
 */
void hpe_layout_free(HpeBox *box)
{
    HpeBox *child = NULL, *next = NULL;
    int i = 0;
    if (!box)
        return;
    for (child = box->first_child; child; child = next) {
        next = child->next;
        hpe_layout_free(child);
    }
    if (box->node && box->node->box == box)
        box->node->box = NULL;
    for (i = 0; i < box->line_count; i++) {
        if (box->lines[i].runs)
            hpe_free(box->lines[i].runs);
        if (box->lines[i].frags)
            hpe_free(box->lines[i].frags);
    }
    if (box->lines)
        hpe_free(box->lines);
    if (box->floats.items)
        hpe_free(box->floats.items);
    if (box->owns_text && box->text)
        hpe_free((void *)box->text);
    hpe_free(box);
}

/**
 * @brief 求根盒的总内容高度 / Total content height of the root box
 *
 * @param[in]     root 根盒 / Root box
 *
 * @return 根盒边框盒底边的文档 y；root 为 `NULL` 时返回 0 / Document y of the root's border-box bottom, or 0 when `root` is `NULL`
 */
float hpe_layout_content_height(HpeBox *root)
{
    if (!root)
        return 0.0f;
    return root->border_box.y + root->border_box.h;
}
