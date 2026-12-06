/* Hope UI Engine - box tree and block/inline layout */
#ifndef HPE_LAYOUT_H
#define HPE_LAYOUT_H

#include "css/hpe_css.h"
#include "dom/hpe_dom.h"
#include "render/hpe_font.h"

/* 布局尺寸保护上限：盒宽高超过即夹取，避免病态样式撑爆内存 / Layout dimension guard. */
#define HPE_LAYOUT_DIM_CAP 4096

/* 表单控件的固有尺寸（对齐浏览器缺省值）/ Intrinsic sizes of form controls,
 * mirroring the browser defaults. */
#define HPE_FORM_DEFAULT_W 170        /* 文本类控件宽 / Text-like control width */
#define HPE_FORM_DEFAULT_H 22         /* 文本类控件高 / Text-like control height */
#define HPE_FORM_CHECK_PX 13          /* 复选/单选框边长 / Checkbox and radio box size */
#define HPE_FORM_RANGE_W 130          /* 滑块宽 / Range slider width */
#define HPE_FORM_RANGE_H 16           /* 滑块高 / Range slider height */
#define HPE_FORM_COLOR_W 44           /* 取色器宽 / Colour picker width */
#define HPE_FORM_COLOR_H 23           /* 取色器高 / Colour picker height */
#define HPE_FORM_FILE_W 210           /* 文件选择宽 / File input width */
#define HPE_FORM_FILE_H 22            /* 文件选择高 / File input height */
#define HPE_FORM_PROGRESS_W 160       /* 进度条宽 / Progress bar width */
#define HPE_FORM_METER_W 120          /* 度量条宽 / Meter width */
#define HPE_FORM_BAR_H 16             /* 进度/度量条高 / Progress and meter bar height */
#define HPE_FORM_TEXT_SIZE_MAX 200    /* `size` 属性参与固有宽计算的上限 / Largest `size` attribute that still drives the intrinsic width */
#define HPE_FORM_CHAR_ADVANCE 9       /* 文本控件每字符平均步进（像素）/ Average per-character advance used for the text-family hint */
#define HPE_FORM_TEXT_PADDING 17      /* 文本控件的左右内边距合计（像素）/ Combined horizontal padding of the text family */

/* canvas 固有尺寸（HTML 缺省 300×150）/ Intrinsic canvas size, the HTML default. */
#define HPE_CANVAS_INTRINSIC_W 300
#define HPE_CANVAS_INTRINSIC_H 150

/* 内联布局最多同时打开的匿名内联盒数：超出则拒收，防止深嵌套栈溢出 /
 * Largest number of simultaneously open inline boxes; deeper nesting is rejected. */
#define HPE_INLINE_OPEN_MAX 24

/* ---------------- 东亚文字区段 / East-Asian script ranges ----------------
 * 判断「要不要按表意文字走整字折行、竖排时是否直立」所用的码点区间。区间端点
 * 本身就是语义，直接读是十六进制数、看不出指哪一族文字，故统一命名。
 * Code-point ranges used to decide integral wrapping and upright vertical
 * orientation. The endpoints *are* the semantics — as bare hex they do not say
 * which script they cover — so they are named here.
 */
#define HPE_UNI_HANGUL_JAMO_LO 0x1100    /* 谚文字母区段起点 / Start of the Hangul Jamo block */
#define HPE_UNI_HANGUL_JAMO_HI 0x11FF    /* 谚文字母区段终点 / End of the Hangul Jamo block */
#define HPE_UNI_CJK_RADICAL_LO 0x2E80    /* 部首 + 假名 + 注音 + 汉字统一表意区段起点 / Start of the radical, kana and CJK ideograph run */
#define HPE_UNI_CJK_RADICAL_HI 0xA4CF    /* 上述区段终点（其后为彝文，不算表意整体）/ End of that run; Yi follows and is not part of it */
#define HPE_UNI_HANGUL_SYLLABLE_LO 0xAC00 /* 谚文音节区段起点 / Start of the precomposed Hangul syllables */
#define HPE_UNI_HANGUL_SYLLABLE_HI 0xD7AF /* 谚文音节区段终点 / End of the precomposed Hangul syllables */
#define HPE_UNI_CJK_COMPAT_LO 0xF900     /* CJK 兼容表意区段起点 / Start of the CJK compatibility ideographs */
#define HPE_UNI_CJK_COMPAT_HI 0xFAFF     /* CJK 兼容表意区段终点 / End of the CJK compatibility ideographs */
#define HPE_UNI_CJK_STROKE_LO 0xFE30     /* CJK 兼容形式区段起点（竖排标点）/ Start of the CJK compatibility forms, the vertical punctuation */
#define HPE_UNI_CJK_STROKE_HI 0xFE4F     /* CJK 兼容形式区段终点 / End of the CJK compatibility forms */
#define HPE_UNI_HALFWIDTH_LO 0xFF00      /* 半宽与全宽形式区段起点 / Start of the halfwidth and fullwidth forms */
#define HPE_UNI_HALFWIDTH_HI 0xFF60      /* 半宽与全宽形式区段终点（不含全宽符号后段）/ End of that block, excluding the trailing fullwidth signs */
#define HPE_UNI_SUPPLEMENTAL_CJK_LO 0x20000 /* 表意文字扩展 B 区起点 / Start of CJK unified ideographs extension B */
#define HPE_UNI_SUPPLEMENTAL_CJK_HI 0x3FFFF /* 表意文字扩展 B..F 覆盖范围终点 / End of the range covered by extensions B through F */

/* 不换行空格 U+00A0：在 CSS 中是空白但不是可折行点 / NO-BREAK SPACE,
 * whitespace for collapsing yet not a line-break opportunity. */
#define HPE_UNI_NO_BREAK_SPACE 0x00A0
#define HPE_UNI_NO_BREAK_SPACE_U 0x00A0u /* 同上，`uint32_t` 码点形式 / The same code point as a `uint32_t` */

typedef enum HpeBoxKind {
    HPE_BOX_BLOCK = 0,
    HPE_BOX_INLINE,
    HPE_BOX_TEXT,
    HPE_BOX_INLINE_BLOCK
} HpeBoxKind;

typedef struct HpeTextRun {
    const char *text;
    int len;
    HpeFont *font;
    HpeColor color;
    float x;
    float width;
    float ascent;
    float descent;
    float line_height;
    struct HpeBox *atomic;   /* non-NULL => this run is an inline-block box */
} HpeTextRun;

typedef struct HpeLine {
    HpeTextRun *runs;
    int run_count;
    size_t run_cap;
    float width;
    float height;
    float baseline;
    float y;
    /* vertical writing mode reinterprets this line as a text column:
     * `col_x` is the column's left offset relative to the content box,
     * `width` is the column width, and each run's `x`/`width` become the
     * vertical start offset and vertical length. */
    float col_x;
    /* per-line fragments of the inline boxes that contribute content: one
     * entry per still-open inline box when the line ends or closes */
    struct HpeInlineFrag *frags;
    int frag_count;
    size_t frag_cap;
} HpeLine;

/* one line's horizontal slice of an inline box (content-box coords) */
typedef struct HpeInlineFrag {
    struct HpeBox *box;
    float x0, x1;          /* content extent on this line */
    float ascent, descent; /* the inline box's own font metrics */
    int flags;             /* 1 = box starts here (paint left pad/border),
                              2 = box ends here (paint right pad/border) */
} HpeInlineFrag;

/* one floated box inside a block container's float band */
typedef struct HpeFloatBox {
    struct HpeBox *box;
    float top, bottom; /* band extent in document coords (margin box) */
    float left, right; /* horizontal extent in document coords (margin box) */
    int side;          /* HpeFloatSide */
} HpeFloatBox;

typedef struct HpeFloatBand {
    HpeFloatBox *items;
    int count;
    size_t cap;
} HpeFloatBand;

typedef struct HpeBox {
    HpeBoxKind kind;
    HpeDomNode *node;
    HpeStyle style;
    HpeRect border_box;
    HpeRect content_box;
    HpeRect pad_box;     /* padding box in document coords (containing block for abspos) */
    const char *text;
    int text_len;
    /* generated content (`::before` / `::after`) owns its text; text borrowed
     * from a DOM text node must not be freed by hpe_layout_free */
    int owns_text;
    HpeLine *lines;
    int line_count;
    size_t line_cap;
    struct HpeBox *parent;
    struct HpeBox *first_child;
    struct HpeBox *last_child;
    struct HpeBox *next;
    HpeFloatBand floats; /* floated children of this block container */
    /* replaced element (`<img>`): the intrinsic pixel size of the decoded
     * content plus the size the author asked for (`auto` when none was given).
     * `repl_css_*` is kept verbatim so the used size can be recomputed on every
     * layout pass without the previously written px value being mistaken for an
     * author declaration. */
    int is_replaced;
    int repl_w;
    int repl_h;
    HpeLength repl_css_w;
    HpeLength repl_css_h;
    float repl_used_w; /* last solved used content width */
    float repl_used_h; /* last solved used content height */
    /* element-level scrolling: set when `overflow` is `scroll`/`auto` and the
     * content overflows. `scroll_max` is the largest legal `scroll_y`, and
     * `scroll_y` is the live offset the engine mutates on wheel input. */
    float scroll_y;
    float scroll_max;
    float scroll_port_h; /* the visible (padding-box) height used to clamp */
    float scroll_content_h; /* natural (unclamped) content height */
    int is_scroll_container;
    /* `position:sticky` resolved insets, in pixels, for the `top` and `bottom`
     * edges. A negative value means the longhand was `auto`, i.e. that side
     * imposes no clamp. The actual clamp is applied at paint time, because the
     * scrollport edge the box sticks to moves with the current scroll offset. */
    float sticky_inset_top;
    float sticky_inset_bottom;
    /* multi-column geometry (v0.35): 0 when the box is not a multi-column container */
    int columns_count;
    float column_width;
    float column_gap;
} HpeBox;

/**
 * @brief 为文档构建并排版盒子树 / Build and lay out the box tree for a document
 *
 * @param[in]     document 文档根节点 / Document root node
 * @param[in]     sheet 样式表 / Stylesheet
 * @param[in]     viewport_width 视口宽度 / Viewport width
 * @param[in]     viewport_height 视口高度 / Viewport height
 *
 * @return 盒子树根；无文档或 `<html>` 时返回 `NULL` / Box tree root, or `NULL` when there is no document or no `<html>`
 *
 * @note 视口即初始包含块 / The viewport is the initial containing block
 */
HpeBox *hpe_layout_build(HpeDomNode *document, HpeStylesheet *sheet, float viewport_width,
                         float viewport_height);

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
 * @note 变更子树之外的盒原样复用，几何结果与 hpe_layout_build 一致 / Boxes outside the changed subtree are reused verbatim and the geometry matches hpe_layout_build
 */
HpeBox *hpe_layout_rebuild(HpeDomNode *document, HpeStylesheet *sheet, float viewport_width,
                           float viewport_height, HpeBox *old_root,
                           HpeDomNode *reflow_root);

/**
 * @brief 释放整棵盒子树 / Free an entire box tree
 *
 * @param[in,out] box 待释放的盒；可为 `NULL` / Box to free, may be `NULL`
 */
void hpe_layout_free(HpeBox *box);

/**
 * @brief 求根盒的总内容高度 / Total content height of the root box
 *
 * @param[in]     root 根盒 / Root box
 *
 * @return 根盒边框盒底边的文档 y；root 为 `NULL` 时返回 0 / Document y of the root's border-box bottom, or 0 when `root` is `NULL`
 */
float hpe_layout_content_height(HpeBox *root);

/**
 * @brief 判断一个元素是否按替换盒处理的表单控件 / Test whether an element is a replaced form control
 *
 * @param[in] node 目标元素 / Target element
 *
 * @return input（button 型除外）与 select / progress / meter 返回 1 / 1 for an `input`
 *         (except button types) and for `select` / `progress` / `meter`
 */
int form_is_replaced_control(const HpeDomNode *node);

/**
 * @brief 求 `position:sticky` 盒在当前滚动下的纵向钳制量 / Vertical clamp of a `position:sticky` box under the current scroll
 *
 * @param[in] box 目标盒 / The box
 * @param[in] origin 滚动端口上边的文档 y / Document y of the scrollport's top edge
 * @param[in] port_h 滚动端口的高度 / Height of the scrollport
 *
 * @return 相对自然位置的像素位移；不适用或无需钳制时为 0 / Pixel shift from the natural position, 0 when it does not apply or no clamp is needed
 *
 * @note sticky 不是布局期的静态偏移：吸附边随滚动移动，所以判定放在绘制阶段
 *       / Sticky is not a static layout offset: the edge it sticks to moves with the
 *       scroll, so the decision belongs in the paint pass
 */
float hpe_layout_sticky_delta(const HpeBox *box, float origin, float port_h);

#endif /* HPE_LAYOUT_H */
