/* Hope UI Engine - css parsing, selectors and the cascade */
#ifndef HPE_CSS_H
#define HPE_CSS_H

#include "base/hpe_types.h"
#include "base/hpe_util.h"
#include "css/hpe_css_fontface.h"
#include "dom/hpe_dom.h"

typedef enum HpeDisplay {
    HPE_DISPLAY_INLINE = 0,
    HPE_DISPLAY_BLOCK,
    HPE_DISPLAY_NONE,
    HPE_DISPLAY_INLINE_BLOCK,
    HPE_DISPLAY_FLEX,
    HPE_DISPLAY_GRID,            /* grid container */
    HPE_DISPLAY_TABLE,           /* the table wrapper/root */
    HPE_DISPLAY_TABLE_ROW,       /* <tr> */
    HPE_DISPLAY_TABLE_CELL,      /* <td> / <th> */
    HPE_DISPLAY_TABLE_ROW_GROUP, /* <thead> / <tbody> / <tfoot> */
    HPE_DISPLAY_TABLE_CAPTION,
    /* `flow-root` is a block container that always establishes a new BFC */
    HPE_DISPLAY_FLOW_ROOT
} HpeDisplay;

/* flex container axes; only `row` is reverse-free, `*-reverse` is unsupported */
typedef enum HpeFlexDir {
    HPE_FLEX_ROW = 0,
    HPE_FLEX_COLUMN
} HpeFlexDir;

/* align-items / align-self; HPE_ALIGN_ITEMS_AUTO only appears in align-self */
typedef enum HpeAlignItems {
    HPE_ALIGN_ITEMS_STRETCH = 0,
    HPE_ALIGN_ITEMS_FLEX_START,
    HPE_ALIGN_ITEMS_CENTER,
    HPE_ALIGN_ITEMS_FLEX_END,
    HPE_ALIGN_ITEMS_BASELINE,
    HPE_ALIGN_ITEMS_AUTO
} HpeAlignItems;

typedef enum HpeJustify {
    HPE_JUSTIFY_START = 0,
    HPE_JUSTIFY_CENTER,
    HPE_JUSTIFY_END,
    HPE_JUSTIFY_SPACE_BETWEEN,
    HPE_JUSTIFY_SPACE_AROUND
} HpeJustify;


typedef enum HpePosition {
    HPE_POS_STATIC = 0,
    HPE_POS_RELATIVE,
    HPE_POS_ABSOLUTE,
    HPE_POS_FIXED,
    /* `sticky` is relative-positioned until the scrollport would move it past
     * its inset, then it clamps to that edge (a relative/in-flow hybrid) */
    HPE_POS_STICKY
} HpePosition;

typedef enum HpeFloatSide {
    HPE_FLOAT_NONE = 0,
    HPE_FLOAT_LEFT,
    HPE_FLOAT_RIGHT
} HpeFloatSide;

typedef enum HpeClearSide {
    HPE_CLEAR_NONE = 0,
    HPE_CLEAR_LEFT,
    HPE_CLEAR_RIGHT,
    HPE_CLEAR_BOTH
} HpeClearSide;

typedef enum HpeTextAlign {
    HPE_ALIGN_LEFT = 0,
    HPE_ALIGN_CENTER,
    HPE_ALIGN_RIGHT
} HpeTextAlign;

typedef enum HpeWhiteSpace {
    HPE_WS_NORMAL = 0,
    HPE_WS_NOWRAP,
    HPE_WS_PRE,
    HPE_WS_PRE_WRAP,
    HPE_WS_PRE_LINE
} HpeWhiteSpace;

typedef enum HpeBoxSizing {
    HPE_BOX_SIZING_CONTENT = 0,
    HPE_BOX_SIZING_BORDER
} HpeBoxSizing;

typedef enum HpeOverflow {
    HPE_OVERFLOW_VISIBLE = 0,
    HPE_OVERFLOW_HIDDEN,
    HPE_OVERFLOW_SCROLL,
    HPE_OVERFLOW_AUTO
} HpeOverflow;

typedef enum HpeVisibility {
    HPE_VISIBILITY_VISIBLE = 0,
    HPE_VISIBILITY_HIDDEN,
    HPE_VISIBILITY_COLLAPSE
} HpeVisibility;

typedef enum HpeTextDecoration {
    HPE_TD_NONE = 0,
    HPE_TD_UNDERLINE = 1 << 0,
    HPE_TD_OVERLINE = 1 << 1,
    HPE_TD_LINE_THROUGH = 1 << 2
} HpeTextDecoration;

typedef enum HpeListStyleType {
    HPE_LIST_DISC = 0,
    HPE_LIST_CIRCLE,
    HPE_LIST_SQUARE,
    HPE_LIST_DECIMAL,
    HPE_LIST_NONE
} HpeListStyleType;

typedef enum HpeListStylePosition {
    HPE_LIST_OUTSIDE = 0,
    HPE_LIST_INSIDE
} HpeListStylePosition;

typedef enum HpeVerticalAlign {
    HPE_VALIGN_BASELINE = 0,
    HPE_VALIGN_MIDDLE,
    HPE_VALIGN_TOP,
    HPE_VALIGN_BOTTOM,
    HPE_VALIGN_TEXT_TOP,
    HPE_VALIGN_TEXT_BOTTOM
} HpeVerticalAlign;

/* one stop of a linear gradient */
typedef struct HpeGradientStop {
    float pos; /* 0..1 */
    HpeColor color;
} HpeGradientStop;

typedef enum HpeBackgroundKind {
    HPE_BG_NONE = 0,
    HPE_BG_LINEAR_GRADIENT,
    HPE_BG_RADIAL_GRADIENT, /* geometry lives in the `bg_radial*` fields below */
    HPE_BG_CONIC_GRADIENT,  /* `angle_deg` holds the start angle */
    HPE_BG_URL /* an external image referenced by `background-image: url(...)` */
} HpeBackgroundKind;

/* how a replaced element's content is fitted into its content box */
typedef enum HpeObjectFit {
    HPE_OBJECT_FIT_FILL = 0,
    HPE_OBJECT_FIT_CONTAIN,
    HPE_OBJECT_FIT_COVER,
    HPE_OBJECT_FIT_NONE,
    HPE_OBJECT_FIT_SCALE_DOWN
} HpeObjectFit;

/* how a background image layer tiles inside its positioning area */
typedef enum HpeBgRepeat {
    HPE_BG_REPEAT_REPEAT = 0,
    HPE_BG_REPEAT_X,
    HPE_BG_REPEAT_Y,
    HPE_BG_REPEAT_NO_REPEAT
} HpeBgRepeat;

/* longest storable `url()` reference in `background-image` */
#define HPE_BG_URL_MAX 512

/* largest number of `background` layers a single declaration may carry */
#define HPE_BG_LAYER_MAX 3

/* parsed `background-image`: one gradient layer plus its stored stops, or an
 * external image referenced by `url(...)`. The gradient geometry fields are
 * shared with the `bg_radial*` / `bg_conic_from` members of HpeStyle so that a
 * whole `HpeStyle` stays trivially copyable (see the cascade copy tables). */
#define HPE_MAX_GRADIENT_STOPS 8
typedef struct HpeBackground {
    HpeBackgroundKind kind;
    float angle_deg; /* 0 = to top, 90 = to right (css `to` direction mapped to degrees) */
    HpeGradientStop stops[HPE_MAX_GRADIENT_STOPS];
    int stop_count;
    char url[HPE_BG_URL_MAX]; /* `kind == HPE_BG_URL`: the raw `url()` argument */
} HpeBackground;

/* flattening limits shared by the style struct and the cascade */
#define HPE_CONTENT_MAX 256
#define HPE_GRID_MAX_TRACKS 12

/* ---------------- v0.35+ effect / layout structures ---------------- */

/* outline styles: none / solid / dashed / dotted / double */
typedef enum HpeOutlineStyle {
    HPE_OUTLINE_NONE = 0, HPE_OUTLINE_SOLID, HPE_OUTLINE_DASHED,
    HPE_OUTLINE_DOTTED, HPE_OUTLINE_DOUBLE
} HpeOutlineStyle;

/* `outline` draws outside the border edge and never affects layout */
typedef struct HpeOutline {
    HpeColor color;
    float width;
    float offset;
    int style; /* HpeOutlineStyle */
} HpeOutline;

/* maximum number of polygon vertices in clip-path: polygon() */
#define HPE_CLIP_POLY_MAX 16

/* `clip-path` shapes; coordinates are 0..1 fractions of the border box */
typedef struct HpeClipPath {
    int kind; /* 0 none, 1 inset, 2 circle, 3 polygon */
    float inset[4];  /* top right bottom left, fractions */
    float inset_radius;
    float cx, cy;    /* circle centre, fractions */
    float radius;    /* circle radius, fraction of the shorter side */
    float poly[HPE_CLIP_POLY_MAX * 2]; /* x,y pairs */
    int poly_count;
    int evenodd; /* clip-rule on the polygon */
} HpeClipPath;

/* CSS filter function chain (`blur()` / `brightness()` / ... ) */
#define HPE_FILTER_MAX 8
typedef enum HpeFilterKind {
    HPE_FILTER_BLUR = 1, HPE_FILTER_BRIGHTNESS, HPE_FILTER_CONTRAST,
    HPE_FILTER_SATURATE, HPE_FILTER_GRAYSCALE, HPE_FILTER_INVERT,
    HPE_FILTER_SEPIA, HPE_FILTER_HUE_ROTATE, HPE_FILTER_OPACITY,
    HPE_FILTER_DROP_SHADOW
} HpeFilterKind;

typedef struct HpeFilterFunc {
    int kind;    /* HpeFilterKind */
    float value; /* first numeric argument (px / ratio / degrees) */
    HpeColor color; /* drop-shadow colour */
    float ox, oy;   /* drop-shadow offsets */
} HpeFilterFunc;

typedef struct HpeFilter {
    HpeFilterFunc funcs[HPE_FILTER_MAX];
    int count;
} HpeFilter;

/* CSS compositing: mix-blend-mode keywords */
typedef enum HpeBlendMode {
    HPE_BLEND_NORMAL = 0, HPE_BLEND_MULTIPLY, HPE_BLEND_SCREEN,
    HPE_BLEND_OVERLAY, HPE_BLEND_DARKEN, HPE_BLEND_LIGHTEN,
    HPE_BLEND_COLOR_DODGE, HPE_BLEND_COLOR_BURN, HPE_BLEND_HARD_LIGHT,
    HPE_BLEND_SOFT_LIGHT, HPE_BLEND_DIFFERENCE, HPE_BLEND_EXCLUSION,
    HPE_BLEND_HUE, HPE_BLEND_SATURATION, HPE_BLEND_COLOR, HPE_BLEND_LUMINOSITY
} HpeBlendMode;

/* `border-image` nine-slice parameters; `url` holds the raw url() argument */
typedef struct HpeBorderImage {
    char url[HPE_BG_URL_MAX];
    float slice[4];    /* top right bottom left, px */
    float width[4];    /* border-image-width, px */
    float outset[4];   /* border-image-outset, px */
    int slice_pct[4];  /* 1 when the matching slice is a percentage */
    int repeat;        /* 0 stretch, 1 repeat, 2 round, 3 space */
    int valid;         /* 1 when a usable source was parsed */
} HpeBorderImage;

/* multi-column layout parameters */
typedef struct HpeColumns {
    int count;         /* column-count, 0 = auto */
    float width;       /* column-width, 0 = auto */
    float gap;         /* column-gap */
    float rule_width;
    HpeColor rule_color;
    int rule_style;    /* HpeOutlineStyle-compatible */
    int span;          /* column-span: 0 none, 1 all */
} HpeColumns;

/* counter declarations: name/value pairs for counter-reset / counter-increment */
#define HPE_COUNTER_MAX 8
typedef struct HpeCounterDecl {
    char name[HPE_COUNTER_MAX][32];
    int value[HPE_COUNTER_MAX];
    int count;
} HpeCounterDecl;

/* `::marker` / list-marker customisation */
typedef struct HpeMarkerStyle {
    char content[HPE_CONTENT_MAX];
    int has_content;
    HpeColor color;
    float size;        /* 0 = inherit from the list item */
} HpeMarkerStyle;

/* `::first-line` / `::first-letter` inherit only a small text subset */
typedef struct HpePseudoText {
    HpeColor color;
    float font_size;
    int font_weight;
    int text_decoration;
    int set; /* bitmask of the fields above */
} HpePseudoText;

/* which HpePseudoText fields a `::first-line` / `::first-letter` block declared */
#define HPE_PSET_COLOR       (1 << 0)
#define HPE_PSET_FONT_SIZE   (1 << 1)
#define HPE_PSET_FONT_WEIGHT (1 << 2)
#define HPE_PSET_DECORATION  (1 << 3)

/* a box-shadow / text-shadow (one layer) */
typedef struct HpeShadow {
    float ox, oy, blur, spread;
    HpeColor color;
    int valid;
} HpeShadow;

/* a 2d affine transform: [a c e; b d f; 0 0 1] */
typedef struct HpeTransform {
    float a, b, c, d, e, f;
    int identity;
} HpeTransform;

/* parsed `cursor` value; the Win32 chrome maps these to system cursor ids */
typedef enum HpeCursor {
    HPE_CURSOR_AUTO = 0,
    HPE_CURSOR_DEFAULT,
    HPE_CURSOR_POINTER,
    HPE_CURSOR_TEXT,
    HPE_CURSOR_MOVE,
    HPE_CURSOR_WAIT,
    HPE_CURSOR_HELP,
    HPE_CURSOR_CROSSHAIR,
    HPE_CURSOR_NOT_ALLOWED,
    HPE_CURSOR_GRAB,
    HPE_CURSOR_GRABBING,
    HPE_CURSOR_EW_RESIZE,
    HPE_CURSOR_NS_RESIZE
} HpeCursor;


/* CSS 关键字字号（`medium` 为 16px 基准）/ Keyword font sizes anchored at the 16px `medium`. */
#define HPE_CSS_FONT_SMALL_PX 13.0f
#define HPE_CSS_FONT_LARGER_PX 19.0f
#define HPE_CSS_FONT_LARGE_PX 18.0f
#define HPE_CSS_FONT_XLARGE_PX 24.0f
#define HPE_CSS_FONT_XXLARGE_PX 32.0f
/* `background-position: center`（百分比 50%）/ The `center` keyword as a percentage. */
#define HPE_CSS_POS_CENTER_PCT 50.0f
/* `linear-gradient(to <corner>)` 的对应角度 / Angles for the `to <corner>` gradient keywords. */
#define HPE_CSS_DIR_RIGHT_DEG 90.0f
#define HPE_CSS_DIR_TOP_RIGHT_DEG 45.0f
#define HPE_CSS_DIR_BOTTOM_RIGHT_DEG 135.0f
#define HPE_CSS_DIR_BOTTOM_LEFT_DEG 225.0f
#define HPE_CSS_DIR_LEFT_DEG 270.0f
#define HPE_CSS_DIR_TOP_LEFT_DEG 315.0f
/* `cubic-bezier` `ease-in` 的两条控制点分量 / The two control values of `ease-in`. */
#define HPE_CSS_EASE_IN_CTRL1 0.42f
#define HPE_CSS_EASE_IN_CTRL2 0.58f

/* 选择器特异度的位权（对齐 CSS 规范 A,B,C 三档）/ Specificity weights of a
 * compound selector, matching the spec's three columns. */
#define HPE_SPEC_ID 100
#define HPE_SPEC_CLASS 10
#define HPE_SPEC_ELEMENT 1
/* 百分比数值（含关键帧 `to` 与 `<percentage>`）的上界 / Upper bound of a percentage. */
#define HPE_PERCENT_MAX 100

/* 滚动条 `thin` 关键字的宽度（`auto` 见 `HPE_SCROLLBAR_WIDTH_AUTO`）/
 * Scrollbar width for the `thin` keyword; `auto` lives in `HPE_SCROLLBAR_WIDTH_AUTO`. */
#define HPE_SCROLLBAR_THIN_PX 8.0f

/* a `background-position` / `background-size` pair (px or %; `auto` = negative sentinel) */
typedef struct HpeBgPos {
    float x, y;      /* position: px, or a percentage when `x_pct`/`y_pct` */
    int x_pct, y_pct;
    float size_x, size_y; /* size: px, or a percentage when `sx_pct`/`sy_pct` */
    int sx_pct, sy_pct;
    int size_auto;        /* 1 = `background-size: auto` (use the intrinsic size) */
    int size_cover, size_contain;
    int present;
} HpeBgPos;

/* gradient geometry shared by the scalar first layer and every stacked
 * `bg_layers[]` entry, so the paint path can read either one uniformly */
typedef struct HpeBgGeom {
    int radial;        /* 1 for a radial-gradient / 径向渐变 */
    int radial_circle; /* 1 for `circle` */
    int radial_size;   /* `HpeRadialSize` extent keyword */
    float radial_cx;   /* centre X as a 0..1 fraction */
    float radial_cy;   /* centre Y as a 0..1 fraction */
    float conic_from;  /* `conic-gradient(from Ndeg)`, 0 = pointing up */
} HpeBgGeom;

/* one additional `background` layer beyond the first (a CSS comma list). The
 * bottom layer keeps living in the scalar `background_image` / `bg_pos` /
 * `bg_repeat` members of HpeStyle, which avoids touching every existing read
 * site; layers 1..N-1 are stacked here and painted in reverse source order
 * (the first declared layer is drawn last, i.e. nearest the viewer). */
typedef struct HpeBgLayer {
    HpeBackground image; /* gradient stops or a `url()` reference */
    HpeBgPos pos;        /* `background-position` / `background-size` */
    HpeBgRepeat repeat;  /* `background-repeat` */
    /* gradient geometry, mirroring the first layer's `bg_radial*` scalars so a
     * stacked layer stays self-contained (see HpeStyle.bg_radial_*) */
    int radial;          /* 1 for a radial-gradient / 径向渐变 */
    int radial_circle;   /* 1 for `circle` */
    int radial_size;     /* `HpeRadialSize` extent keyword */
    float radial_cx;     /* centre X as a 0..1 fraction */
    float radial_cy;     /* centre Y as a 0..1 fraction */
    float conic_from;    /* `conic-gradient(from Ndeg)`, 0 = pointing up */
} HpeBgLayer;

/* one `grid-template-*` track: a length or a fraction (`fr`) */
typedef struct HpeGridTrack {
    int kind; /* 0 = px, 1 = fr, 2 = auto, 3 = % */
    float value;
} HpeGridTrack;

typedef struct HpeGridSpec {
    HpeGridTrack tracks[HPE_GRID_MAX_TRACKS];
    int count;
    int present;
} HpeGridSpec;

/* relationship of a compound to the compound on its left inside a selector */
typedef enum HpeCombinator {
    HPE_COMB_DESCENDANT = 0, /* (space) */
    HPE_COMB_CHILD,          /* > */
    HPE_COMB_ADJ_SIBLING,    /* + */
    HPE_COMB_GEN_SIBLING     /* ~ */
} HpeCombinator;

/* one bit per longhand; the style struct carries the resolved values */
#define HPE_PROP_DISPLAY       (1ull << 0)
#define HPE_PROP_COLOR         (1ull << 1)
#define HPE_PROP_BACKGROUND    (1ull << 2)
#define HPE_PROP_WIDTH         (1ull << 3)
#define HPE_PROP_HEIGHT        (1ull << 4)
#define HPE_PROP_MARGIN_TOP    (1ull << 5)
#define HPE_PROP_MARGIN_RIGHT  (1ull << 6)
#define HPE_PROP_MARGIN_BOTTOM (1ull << 7)
#define HPE_PROP_MARGIN_LEFT   (1ull << 8)
#define HPE_PROP_PADDING_TOP   (1ull << 9)
#define HPE_PROP_PADDING_RIGHT (1ull << 10)
#define HPE_PROP_PADDING_BOTTOM (1ull << 11)
#define HPE_PROP_PADDING_LEFT  (1ull << 12)
#define HPE_PROP_BORDER_WIDTH  (1ull << 13)
#define HPE_PROP_BORDER_COLOR  (1ull << 14)
#define HPE_PROP_FONT_SIZE     (1ull << 15)
#define HPE_PROP_FONT_WEIGHT   (1ull << 16)
#define HPE_PROP_TEXT_ALIGN    (1ull << 17)
#define HPE_PROP_LINE_HEIGHT   (1ull << 18)
#define HPE_PROP_WHITE_SPACE   (1ull << 19)
#define HPE_PROP_FONT_FAMILY   (1ull << 20)
#define HPE_PROP_POSITION      (1ull << 21)
#define HPE_PROP_INSET_TOP     (1ull << 22)
#define HPE_PROP_INSET_RIGHT   (1ull << 23)
#define HPE_PROP_INSET_BOTTOM  (1ull << 24)
#define HPE_PROP_INSET_LEFT    (1ull << 25)
#define HPE_PROP_Z_INDEX       (1ull << 26)
#define HPE_PROP_FLOAT         (1ull << 27)
#define HPE_PROP_CLEAR         (1ull << 28)
#define HPE_PROP_BORDER_RADIUS (1ull << 29)
/* per-side border widths follow the HPE_PROP_BORDER_TOP + i pattern (t, r, b, l) */
#define HPE_PROP_BORDER_TOP    (1ull << 30)
#define HPE_PROP_BORDER_RIGHT  (1ull << 31)
#define HPE_PROP_BORDER_BOTTOM (1ull << 32)
#define HPE_PROP_BORDER_LEFT   (1ull << 33)
#define HPE_PROP_FLEX_DIR      (1ull << 34)
#define HPE_PROP_ALIGN_ITEMS   (1ull << 35)
#define HPE_PROP_JUSTIFY       (1ull << 36)
#define HPE_PROP_GAP           (1ull << 37)
#define HPE_PROP_FLEX_GROW     (1ull << 38)
#define HPE_PROP_ALIGN_SELF    (1ull << 39)
#define HPE_PROP_MIN_WIDTH     (1ull << 40)

/* A second word is needed because the property set outgrew 64 bits; properties
 * from here on use HPE_PROP2_* and are applied from `HpeStyle.set2`. */
#define HPE_PROP2_BORDER_TOP_COLOR    (1ull << 0)
#define HPE_PROP2_BORDER_RIGHT_COLOR  (1ull << 1)
#define HPE_PROP2_BORDER_BOTTOM_COLOR (1ull << 2)
#define HPE_PROP2_BORDER_LEFT_COLOR   (1ull << 3)
#define HPE_PROP2_MIN_HEIGHT          (1ull << 4)
#define HPE_PROP2_MAX_WIDTH           (1ull << 5)
#define HPE_PROP2_MAX_HEIGHT          (1ull << 6)
#define HPE_PROP2_BOX_SIZING          (1ull << 7)
#define HPE_PROP2_OVERFLOW_X          (1ull << 8)
#define HPE_PROP2_OVERFLOW_Y          (1ull << 9)
#define HPE_PROP2_OPACITY             (1ull << 10)
#define HPE_PROP2_VISIBILITY          (1ull << 11)
#define HPE_PROP2_CURSOR              (1ull << 12)
#define HPE_PROP2_TEXT_DECORATION     (1ull << 13)
#define HPE_PROP2_LETTER_SPACING      (1ull << 14)
#define HPE_PROP2_WORD_SPACING        (1ull << 15)
#define HPE_PROP2_TEXT_INDENT         (1ull << 16)
#define HPE_PROP2_VERTICAL_ALIGN      (1ull << 17)
#define HPE_PROP2_LIST_STYLE_TYPE     (1ull << 18)
#define HPE_PROP2_LIST_STYLE_POSITION (1ull << 19)
#define HPE_PROP2_BACKGROUND_IMAGE    (1ull << 20)
#define HPE_PROP2_BOX_SHADOW          (1ull << 21)
#define HPE_PROP2_TEXT_SHADOW         (1ull << 22)
#define HPE_PROP2_TRANSFORM           (1ull << 23)
#define HPE_PROP2_TRANSITION          (1ull << 24)
#define HPE_PROP2_ANIMATION           (1ull << 25)
#define HPE_PROP2_CONTENT             (1ull << 26)
#define HPE_PROP2_FLEX_WRAP           (1ull << 27)
#define HPE_PROP2_ORDER               (1ull << 28)
#define HPE_PROP2_FLEX_BASIS          (1ull << 29)
#define HPE_PROP2_FLEX_SHRINK         (1ull << 30)
#define HPE_PROP2_BACKGROUND_POSITION (1ull << 31)
#define HPE_PROP2_BACKGROUND_SIZE     (1ull << 32)
#define HPE_PROP2_RADIAL_GRADIENT     (1ull << 33)
#define HPE_PROP2_GRID_TEMPLATE_COLUMNS (1ull << 34)
#define HPE_PROP2_GRID_TEMPLATE_ROWS  (1ull << 35)
#define HPE_PROP2_GRID_GAP            (1ull << 36)
#define HPE_PROP2_DIRECTION           (1ull << 37)
#define HPE_PROP2_SCROLLBAR_WIDTH     (1ull << 38)
#define HPE_PROP2_TABLE_LAYOUT        (1ull << 39)
#define HPE_PROP2_BORDER_SPACING      (1ull << 40)
#define HPE_PROP2_ROW_REVERSE         (1ull << 41)
#define HPE_PROP2_GRID_COLUMN         (1ull << 42)
#define HPE_PROP2_GRID_ROW            (1ull << 43)
#define HPE_PROP2_JUSTIFY_ITEMS       (1ull << 44)
#define HPE_PROP2_ALIGN_CONTENT       (1ull << 45)
#define HPE_PROP2_GRID_AUTO_FLOW      (1ull << 46)
/* geometric properties of an external image layer: `background-repeat` plus the
 * replaced-element `object-fit` / `object-position` pair */
#define HPE_PROP2_BACKGROUND_REPEAT   (1ull << 47)
#define HPE_PROP2_OBJECT_FIT          (1ull << 48)
#define HPE_PROP2_OBJECT_POSITION     (1ull << 49)
#define HPE_PROP2_WRITING_MODE        (1ull << 50)
/* containment / isolation / will-change: box-model independent flags that change
 * the formatting context and the stacking order (see HPE_CONTAIN_* / HPE_WILL_*) */
#define HPE_PROP2_CONTAIN             (1ull << 51)
#define HPE_PROP2_ISOLATION           (1ull << 52)
#define HPE_PROP2_WILL_CHANGE         (1ull << 53)
/* third property word: effects, multi-column, bidi and pseudo-element features
 * introduced after v0.34. `HPE_PROP3_*` bits are applied from `HpeStyle.set3`. */
#define HPE_PROP3_OUTLINE          (1ull << 0)
#define HPE_PROP3_CLIP_PATH        (1ull << 1)
#define HPE_PROP3_BORDER_IMAGE     (1ull << 2)
#define HPE_PROP3_FILTER           (1ull << 3)
#define HPE_PROP3_BACKDROP_FILTER  (1ull << 4)
#define HPE_PROP3_MIX_BLEND_MODE   (1ull << 5)
#define HPE_PROP3_COLUMNS          (1ull << 6)
#define HPE_PROP3_COLUMN_SPAN      (1ull << 7)
#define HPE_PROP3_UNICODE_BIDI     (1ull << 8)
#define HPE_PROP3_TEXT_ORIENTATION (1ull << 9)
#define HPE_PROP3_TEXT_COMBINE     (1ull << 10)
#define HPE_PROP3_SCROLL_SNAP      (1ull << 11)
#define HPE_PROP3_SCROLL_BEHAVIOR  (1ull << 12)
#define HPE_PROP3_OVERSCROLL       (1ull << 13)
#define HPE_PROP3_COUNTER_RESET    (1ull << 14)
#define HPE_PROP3_COUNTER_INCREMENT (1ull << 15)
#define HPE_PROP3_MARKER           (1ull << 16)
#define HPE_PROP3_FIRST_LINE       (1ull << 17)
#define HPE_PROP3_FIRST_LETTER     (1ull << 18)
#define HPE_PROP3_SELECTION        (1ull << 19)
#define HPE_PROP3_FONT_FACE        (1ull << 20)

/* per-side border color uses one bit plus the shared HpeStyle.border_colors[4] */

/* `contain` flags — the subset the engine acts on. `strict` is all four and
 * `content` is layout | paint | style, exactly as the spec defines them. */
#define HPE_CONTAIN_SIZE   1
#define HPE_CONTAIN_LAYOUT 2
#define HPE_CONTAIN_PAINT  4
#define HPE_CONTAIN_STYLE  8

/* `will-change` flags — only the hints that change how the box is painted are
 * kept; an unknown property name is simply ignored. */
#define HPE_WILL_TRANSFORM       1
#define HPE_WILL_OPACITY         2
#define HPE_WILL_SCROLL_POSITION 4
#define HPE_WILL_CONTENTS        8

/* `scrollbar-width` initial value is `auto`, i.e. a classic 12px scrollbar. The
 * resolved width is stored as plain pixels, and 0 (`scrollbar-width: none`) is a
 * legal value, so the default cannot double as a "not set" sentinel. */
#define HPE_SCROLLBAR_WIDTH_AUTO 12.0f

/* ---------------- transitions & animations ----------------
 * CSS Transitions / CSS Animations subset: declarations parsed into the style,
 * `@keyframes` stored in the stylesheet and the interpolation clock driven by
 * the engine (see hope_anim.c / hope.c). 可插值子集见 HpeAnimProp。 */

typedef struct HpeStyle HpeStyle; /* HpeKeyframeStop below holds one by pointer */

/* one animatable longhand; `get`/`set`/`lerp` dispatch on this id */
typedef enum HpeAnimProp {
    HPE_AP_NONE = 0,
    HPE_AP_COLOR,
    HPE_AP_BACKGROUND_COLOR,
    HPE_AP_BORDER_COLOR, /* 四边一起插值 / all four sides together */
    HPE_AP_OPACITY,
    HPE_AP_WIDTH,
    HPE_AP_HEIGHT,
    HPE_AP_MARGIN_TOP, HPE_AP_MARGIN_RIGHT, HPE_AP_MARGIN_BOTTOM, HPE_AP_MARGIN_LEFT,
    HPE_AP_PADDING_TOP, HPE_AP_PADDING_RIGHT, HPE_AP_PADDING_BOTTOM, HPE_AP_PADDING_LEFT,
    HPE_AP_INSET_TOP, HPE_AP_INSET_RIGHT, HPE_AP_INSET_BOTTOM, HPE_AP_INSET_LEFT,
    HPE_AP_FONT_SIZE,
    HPE_AP_LETTER_SPACING,
    HPE_AP_LINE_HEIGHT,
    HPE_AP_FONT_WEIGHT,
    HPE_AP_BORDER_RADIUS,
    HPE_AP_TRANSFORM,
    HPE_AP_ALL, /* 仅 `transition-property` 使用 / `transition-property` only */
    HPE_AP_COUNT
} HpeAnimProp;

/* value categories stored in HpeAnimValue, one per HpeAnimProp */
#define HPE_AV_LEN       1 /* HpeLength (same-unit interpolation) */
#define HPE_AV_COLOR     2 /* one HpeColor */
#define HPE_AV_COLOR4    3 /* border_colors[4] */
#define HPE_AV_FLOAT     4 /* opacity / font-weight / line-height */
#define HPE_AV_TRANSFORM 5 /* HpeTransform (decomposed interpolation) */

/* a snapshot of one animatable property's current computed value */
typedef struct HpeAnimValue {
    int prop;  /* HpeAnimProp */
    int type;  /* HPE_AV_* */
    int valid; /* 0 when the property holds no interpolable value (e.g. auto) */
    HpeLength len;
    HpeColor color;
    HpeColor colors[4];
    float f;
    HpeTransform tf;
} HpeAnimValue;

/* timing function: keywords, cubic-bezier(x1,y1,x2,y2) and steps(n, pos) */
typedef enum HpeEasingKind {
    HPE_EASING_LINEAR = 0,
    HPE_EASING_EASE,
    HPE_EASING_EASE_IN,
    HPE_EASING_EASE_OUT,
    HPE_EASING_EASE_IN_OUT,
    HPE_EASING_CUBIC,
    HPE_EASING_STEPS
} HpeEasingKind;

typedef struct HpeEasing {
    int kind; /* HpeEasingKind */
    float x1, y1, x2, y2; /* HPE_EASING_CUBIC control points */
    int steps;            /* HPE_EASING_STEPS interval count */
    int steps_start;      /* 1 = steps(n, start) */
} HpeEasing;

/* one entry of the comma list in `transition-*` */
#define HPE_TRANS_MAX 8
typedef struct HpeTransition {
    int prop; /* HpeAnimProp, or HPE_AP_ALL */
    float duration, delay; /* 秒 / seconds */
    HpeEasing easing;
} HpeTransition;

/* animation-direction values */
#define HPE_ANIM_DIR_NORMAL 0
#define HPE_ANIM_DIR_REVERSE 1
#define HPE_ANIM_DIR_ALTERNATE 2
#define HPE_ANIM_DIR_ALTERNATE_REVERSE 3

/* animation-fill-mode values */
#define HPE_ANIM_FILL_NONE 0
#define HPE_ANIM_FILL_FORWARDS 1
#define HPE_ANIM_FILL_BACKWARDS 2
#define HPE_ANIM_FILL_BOTH 3

/* one entry of the comma list in `animation-*` */
#define HPE_ANIM_MAX 4
#define HPE_ANIM_NAME_MAX 64
typedef struct HpeAnimDecl {
    char name[HPE_ANIM_NAME_MAX]; /* @keyframes 名（"" = 未声明）/ keyframes name */
    float duration, delay;        /* 秒 / seconds */
    float iter_count;             /* 次数；`iter_infinite` 时忽略 / loop count */
    int iter_infinite;            /* `infinite` */
    int direction;                /* HPE_ANIM_DIR_* */
    int fill;                     /* HPE_ANIM_FILL_* */
    HpeEasing easing;
} HpeAnimDecl;

/* one stop of an @keyframes block: a percentage plus its declarations
 * (heap-owned style, freed with the stylesheet) */
#define HPE_KF_STOPS_MAX 16
typedef struct HpeKeyframeStop {
    float pct; /* 0..100 */
    HpeStyle *decl;
} HpeKeyframeStop;

/* one named @keyframes rule; later definitions with the same name replace it */
typedef struct HpeKeyframes {
    char name[HPE_ANIM_NAME_MAX];
    HpeKeyframeStop stops[HPE_KF_STOPS_MAX];
    int stop_count;
} HpeKeyframes;

/* CSS custom properties (`--name`) and var() declarations (v0.23).
 * Both live inline in HpeStyle so the whole style stays trivially copyable;
 * the caps are deliberately modest (a page rarely needs more than a handful). */
#define HPE_CUSTOM_PROP_MAX 8
#define HPE_VAR_DECL_MAX 8
#define HPE_CUSTOM_NAME_MAX 32
#define HPE_CUSTOM_VALUE_MAX 192

typedef struct HpeCustomProp {
    char name[HPE_CUSTOM_NAME_MAX];  /* name without the leading `--` */
    char value[HPE_CUSTOM_VALUE_MAX]; /* raw token stream, may itself contain var() */
    int important;
    int declared; /* set by this element's cascade, 0 when merely inherited */
} HpeCustomProp;

typedef struct HpeVarDecl {
    char prop[HPE_CUSTOM_NAME_MAX];   /* property name receiving the var() value */
    char value[HPE_CUSTOM_VALUE_MAX]; /* raw value containing var() */
} HpeVarDecl;

/* Registration subset: syntax / inherits / initial-value. */
typedef struct HpePropertyReg {
    char name[HPE_CUSTOM_NAME_MAX];
    char syntax[48];
    char initial[HPE_CUSTOM_VALUE_MAX];
    int inherits;
} HpePropertyReg;

/* A fully resolved (or partially, via `set`) inline style.
 * `line_height` <= 0 means "auto", a negative value -n means the n-multiple of font-size.
 * `border_w[]` is ordered top, right, bottom, left — the same order as margin/padding.
 * `imp` / `imp2` mirror `set` / `set2` and mark which declared properties carried
 * `!important`; the cascade applies normal declarations first, then important ones. */
typedef struct HpeStyle {
    uint64_t set;
    uint64_t set2; /* second property word, see HPE_PROP2_* */
    uint64_t imp;  /* important bits for `set` */
    uint64_t imp2; /* important bits for `set2` */
    uint64_t set3; /* third property word, see HPE_PROP3_* */
    uint64_t imp3; /* important bits for `set3` */
    HpeDisplay display;
    HpeColor color;
    HpeColor background;
    HpeColor border_color;            /* shorthand colour for all four sides */
    HpeColor border_colors[4];        /* per-side, top right bottom left */
    HpeLength width;
    HpeLength height;
    HpeLength margin[4];  /* top right bottom left */
    HpeLength padding[4]; /* top right bottom left */
    float border_w[4];    /* top right bottom left */
    float border_radius;
    float font_size;
    int font_weight;
    HpeTextAlign text_align;
    float line_height;
    HpeWhiteSpace white_space;
    HpeFontFamily family;
    HpePosition position;
    HpeLength inset[4];   /* top, right, bottom, left */
    int z_index;
    int z_auto;
    HpeFloatSide float_side;
    HpeClearSide clear_side;
    int flex_dir;
    int align_items;
    int justify;
    int align_self;  /* HPE_ALIGN_ITEMS_AUTO when unset */
    float gap;
    float flex_grow;
    HpeLength min_width;
    HpeLength min_height;
    HpeLength max_width;
    HpeLength max_height;
    HpeBoxSizing box_sizing;
    HpeOverflow overflow_x;
    HpeOverflow overflow_y;
    float opacity;
    HpeVisibility visibility;
    int cursor; /* HpeCursor id, parsed but not yet applied by the chrome */
    HpeTextDecoration text_decoration;
    HpeLength letter_spacing; /* may be negative; `auto` means `normal` (0) */
    HpeLength word_spacing;
    HpeLength text_indent;
    HpeVerticalAlign vertical_align;
    HpeListStyleType list_style_type;
    HpeListStylePosition list_style_position;
    HpeBackground background_image;
    /* extra `background` layers (1..HPE_BG_LAYER_MAX-1) from a comma list; the
     * first layer stays in the scalar members above */
    HpeBgLayer bg_layers[HPE_BG_LAYER_MAX > 1 ? HPE_BG_LAYER_MAX - 1 : 1];
    int bg_layer_count;
    HpeShadow box_shadow;
    HpeShadow text_shadow;
    HpeTransform transform;
    /* transition declarations (comma list, HPE_TRANS_MAX entries) */
    HpeTransition transitions[HPE_TRANS_MAX];
    int transition_count;
    /* animation declarations (comma list, HPE_ANIM_MAX entries) */
    HpeAnimDecl anims[HPE_ANIM_MAX];
    int anim_count;
    /* generated content, resolved to text for ::before / ::after */
    char content[HPE_CONTENT_MAX];
    char attr_content[96]; /* `attr(name)` argument of `content`, resolved at box build */
    char content_counter[32]; /* `counter(name)` argument of `content` */
    int has_content;
    /* flex item longhands */
    int flex_wrap;         /* 0 = nowrap, 1 = wrap, 2 = wrap-reverse */
    int order;
    HpeLength flex_basis;
    float flex_shrink;
    int row_reverse;       /* flex-direction: *-reverse */
    /* background placement (background-position / background-size) */
    HpeBgPos bg_pos;
    /* radial-gradient geometry, shared with the `bg_radial*` members of HpeStyle
     * so that a whole `HpeStyle` stays trivially copyable (see the cascade copy
     * tables). The centre is a 0..1 fraction of the positioning area and the two
     * radii are resolved per box size at paint time from this size keyword. */
    int bg_radial;         /* 1 when `background-image` was a radial-gradient */
    int bg_radial_circle;  /* 1 for `circle`, 0 for `ellipse` */
    int bg_radial_size;    /* `HpeRadialSize` extent keyword / 尺寸关键字 */
    float bg_radial_cx;    /* centre X as a 0..1 fraction / 中心 X 比例 */
    float bg_radial_cy;    /* centre Y as a 0..1 fraction / 中心 Y 比例 */
    float bg_conic_from;   /* `conic-gradient(from Ndeg ...)`, 0 = pointing up */
    /* grid container specs */
    HpeGridSpec grid_cols;
    HpeGridSpec grid_rows;
    float grid_gap;
    /* grid item placement (`grid-column` / `grid-row`, 1-based; 0 = auto,
     * a negative value -n means `span n`) */
    int grid_col_start, grid_col_end;
    int grid_row_start, grid_row_end;
    int justify_items;   /* HpeAlignItems values, applied to grid items */
    int align_content;   /* HpeJustify values, applied to the whole grid */
    int grid_auto_flow;  /* 0 = row, 1 = column */
    int table_layout_fixed;
    float border_spacing_h, border_spacing_v;
    int direction_rtl;
    float scrollbar_width;
    /* replaced-element content fitting and external background-image tiling */
    HpeObjectFit object_fit;
    HpeBgPos object_pos; /* `object-position`, shares HpeBgPos' px / % form */
    HpeBgRepeat bg_repeat;
    /* vertical text (CSS Writing Modes): 0 = horizontal-tb, 1 = vertical-rl,
     * 2 = vertical-lr / 竖排文本：0 横排，1 从右向左竖排，2 从左向右竖排 */
    int writing_mode;
    /* containment (HPE_CONTAIN_* bit mask): a `layout`/`strict` box establishes
     * an independent formatting context, a `paint`/`strict` box establishes a
     * stacking context / 包含：layout/strict 建立独立格式化上下文，paint/strict
     * 建立层叠上下文 */
    int contain;
    /* `isolation: isolate` forces a stacking context (even when the box is not
     * positioned) so a descendant's blend mode cannot reach outside it /
     * `isolation: isolate` 强制建立层叠上下文，使后代的混合模式不会溢出到外部 */
    int isolate;
    /* `will-change` hints (HPE_WILL_* bit mask): the transform/opacity hints
     * make the box a stacking context up front, as the spec requires /
     * `will-change` 提示位：transform/opacity 提示提前把盒变成层叠上下文 */
    int will_change;
    /* CSS custom properties and pending var() declarations (v0.23) */
    HpeCustomProp custom[HPE_CUSTOM_PROP_MAX];
    int custom_count;
    HpeVarDecl vars[HPE_VAR_DECL_MAX];
    int var_count;
    /* v0.35+ effect / layout properties; every group shares one presence bit so
     * a later longhand declaration cannot leave stale siblings behind */
    HpeOutline outline;
    HpeClipPath clip_path;
    HpeBorderImage border_image;
    HpeFilter filter;
    HpeFilter backdrop_filter;
    int blend_mode;  /* HpeBlendMode */
    HpeColumns columns;
    int unicode_bidi; /* 0 normal, 1 embed, 2 bidi-override, 3 isolate, 4 plaintext */
    int text_orientation; /* 0 mixed, 1 upright, 2 sideways */
    int text_combine;     /* 1 when text-combine-upright: all */
    int scroll_snap_type; /* 0 none, 1 x, 2 y, 3 block, 4 inline, 5 both */
    int scroll_snap_align; /* HpeSnapAlign bitmask: 1 start, 2 end, 4 center */
    int scroll_behavior;  /* 0 auto, 1 smooth */
    int overscroll_behavior; /* 0 auto, 1 contain, 2 none */
    HpeCounterDecl counter_reset;
    HpeCounterDecl counter_increment;
    HpeMarkerStyle marker;
    HpePseudoText first_line;
    HpePseudoText first_letter;
    HpeColor selection_color;
    HpeColor selection_text;
    char font_face[HPE_FACE_NAME_MAX]; /* @font-face 匹配到的 CSS 族名 / Matched @font-face family */
} HpeStyle;

typedef struct HpeAttrSel {
    char *name;
    char *op;   /* "", "=", "~=", "|=", "^=", "$=", "*=" */
    char *value;
} HpeAttrSel;

/**
 * @brief 第三属性字声明分派 / Dispatch a third-word property declaration
 *
 * @param[in,out] d 目标样式 / Target style
 * @param[in]     prop 小写属性名 / Lowercase property name
 * @param[in]     value 声明值 / Declaration value
 *
 * @return 命中返回 1，否则 0 / 1 when handled, otherwise 0
 */
int hpe_css_apply_v35(HpeStyle *d, const char *prop, const char *value);

/* ---------------- media queries ---------------- */

/* recognised media features (the `(...)` conditions in a query) */
#define HPE_MF_MIN_WIDTH  1
#define HPE_MF_MAX_WIDTH  2
#define HPE_MF_MIN_HEIGHT 3
#define HPE_MF_MAX_HEIGHT 4
#define HPE_MF_WIDTH      5
#define HPE_MF_HEIGHT     6

/* media types the engine distinguishes; anything else is treated as `all` */
#define HPE_MTYPE_UNSET  -1
#define HPE_MTYPE_ALL    0
#define HPE_MTYPE_SCREEN 1
#define HPE_MTYPE_PRINT  2

#define HPE_MEDIA_MAX_ALT   4 /* comma-separated alternatives (OR) */
#define HPE_MEDIA_MAX_COND  4 /* `and`-joined conditions inside one alternative */
#define HPE_MEDIA_MAX_DEPTH 2 /* nested @media blocks */

/* one comma-separated alternative of an @media condition list */
typedef struct HpeMediaAlt {
    int negate;    /* leading `not` */
    int type;      /* HPE_MTYPE_* */
    int unknown;   /* an unrecognised type/feature forces a mismatch */
    int cond_count;
    struct {
        int feature; /* HPE_MF_* */
        float value; /* px */
    } conds[HPE_MEDIA_MAX_COND];
} HpeMediaAlt;

/* one @media condition list, evaluated against the viewport at cascade time
 * (so a resize re-evaluates correctly without re-parsing the stylesheet). */
typedef struct HpeMediaQuery {
    int present; /* 0 = the rule is unconditional */
    int alt_count;
    HpeMediaAlt alts[HPE_MEDIA_MAX_ALT];
} HpeMediaQuery;

/* pseudo-elements the engine materialises as anonymous boxes */
typedef enum HpePseudoElement {
    HPE_PE_NONE = 0,
    HPE_PE_BEFORE,
    HPE_PE_AFTER,
    HPE_PE_FIRST_LINE,   /* `::first-line` — styles the block's first line only */
    HPE_PE_FIRST_LETTER, /* `::first-letter` — styles the first line's first glyph */
    HPE_PE_SELECTION     /* `::selection` — styles the highlighted text range */
} HpePseudoElement;

/* state / structural pseudo-class bits; a compound selector may carry several
 * (`a:hover.foo:first-child`). Parametric forms (`:nth-child(an+b)`, `:not()`,
 * `:is()`, `:where()`) have dedicated fields below instead. */
#define HPE_PS_HOVER        (1u << 0)
#define HPE_PS_FOCUS        (1u << 1)
#define HPE_PS_ACTIVE       (1u << 2)
#define HPE_PS_VISITED      (1u << 3)
#define HPE_PS_FIRST_CHILD  (1u << 4)
#define HPE_PS_LAST_CHILD   (1u << 5)
#define HPE_PS_ONLY_CHILD   (1u << 6)
#define HPE_PS_FIRST_OF_TYPE (1u << 7)
#define HPE_PS_LAST_OF_TYPE  (1u << 8)
#define HPE_PS_ONLY_OF_TYPE  (1u << 9)
#define HPE_PS_EMPTY         (1u << 10)
#define HPE_PS_CHECKED       (1u << 11)
#define HPE_PS_DISABLED      (1u << 12)
#define HPE_PS_ENABLED       (1u << 13)
#define HPE_PS_LINK          (1u << 14)
#define HPE_PS_TARGET        (1u << 15)
/* `:host` — 匹配 shadow tree 的根级元素对应宿主 / Matches a shadow tree's host */
#define HPE_PS_HOST          (1u << 16)

/* one `an+b` formula as used by :nth-child() and friends; matches index i when
 * a != 0 and (i - b) is a non-negative multiple of a (or, for a < 0, when i
 * steps down from b and stays >= 1). `present` marks the pseudo being used. */
typedef struct HpeNth {
    int a; /* step; `odd` = 2, `even` = 2 with b = 0/1 */
    int b; /* offset */
    int present;
} HpeNth;

typedef struct HpeSelector HpeSelector;

typedef struct HpeCompound {
    char *tag; /* NULL or "*" means any element */
    char *id;
    char **classes;
    int class_count;
    size_t class_cap;
    HpeAttrSel *attrs;
    int attr_count;
    size_t attr_cap;
    unsigned pseudo; /* HPE_PS_* bits */
    HpeNth nth_child;      /* :nth-child(an+b) */
    HpeNth nth_last_child; /* :nth-last-child(an+b) */
    HpeNth nth_of_type;    /* :nth-of-type(an+b) */
    HpeNth nth_last_of_type; /* :nth-last-of-type(an+b) */
    HpeSelector *not_list;   /* :not(...) argument (any match fails) */
    int not_count;
    HpeSelector *is_list;    /* :is(...) / :where(...) argument */
    int is_count;
    int is_where;            /* 1 for `:where()`, which contributes no specificity */
    int pseudo_element;      /* HpePseudoElement */
    int comb; /* HpeCombinator for this part (relative to the previous part) */
} HpeCompound;

struct HpeSelector {
    HpeCompound *parts; /* left to right, the last part is the subject */
    int count;
    size_t cap;
    int specificity;
};


typedef struct HpeRule {
    HpeSelector *selectors;
    int selector_count;
    size_t selector_cap;
    HpeStyle *decls;
    int decl_count;
    size_t decl_cap;
    int order;
    /* conditions from enclosing @media blocks (all must match); 0 = unconditional */
    HpeMediaQuery mq[HPE_MEDIA_MAX_DEPTH];
    int mq_depth;
} HpeRule;

typedef struct HpeStylesheet {
    HpeRule *rules;
    int rule_count;
    size_t rule_cap;
    int next_order;
    float vw; /* viewport width/height used to evaluate @media at cascade time */
    float vh;
    /* @keyframes store (heap, grown on demand; freed by hpe_css_free) */
    HpeKeyframes *kf;
    int kf_count;
    size_t kf_cap;
    /* @property registrations (heap, grown on demand; freed by hpe_css_free) */
    HpePropertyReg *props;
    int prop_count;
    size_t prop_cap;
} HpeStylesheet;

/* engine-side hook applied after every element cascade so the animation clock
 * can overlay interpolated values onto the freshly computed style (set by
 * hope.c, see hope_anim.c; runs only for element nodes) */
typedef void (*HpeCssAnimHook)(void *ud, const HpeDomNode *node, HpeStyle *style);

/**
 * @brief 初始化样式表并载入内置 UA 样式 / Initialise a stylesheet and load the built-in UA stylesheet
 *
 * @details 先把整个结构清零，再把视口默认设为 800x600，最后解析 `hpe_ua_stylesheet()` 的文本，因此新样式表一开始就带有浏览器默认样式。
 *          The struct is zeroed, the viewport defaults to 800x600, and the text from `hpe_ua_stylesheet()` is parsed, so a fresh sheet already carries the user-agent defaults.
 *
 * @param[in,out] sheet 目标样式表 / Target stylesheet
 *
 * @note 传 `NULL` 时直接返回 / Returns immediately when `NULL` is passed
 *
 * @see hpe_css_free hpe_css_parse
 */
void hpe_css_init(HpeStylesheet *sheet);

/**
 * @brief 释放样式表持有的全部规则 / Release every rule held by a stylesheet
 *
 * @param[in,out] sheet 目标样式表 / Target stylesheet
 *
 * @note 逐条释放规则后把整个结构清零，可安全重复调用 / Rules are released one by one and the struct is then zeroed, so repeated calls are safe
 *
 * @see hpe_css_init
 */
void hpe_css_free(HpeStylesheet *sheet);

/**
 * @brief 解析一段 CSS 文本并追加到样式表 / Parse CSS text and append it to a stylesheet
 *
 * @details 在栈上分配一个媒体查询栈后调用 `css_parse_into` 从第 0 层开始递归解析，规则按出现顺序追加，不会清空已有规则。
 *          A media-query stack is allocated on the stack and `css_parse_into` recurses from depth 0; rules are appended in source order and existing rules are kept.
 *
 * @param[in,out] sheet 目标样式表 / Target stylesheet
 * @param[in]     css 待解析的 CSS 文本 / CSS text to parse
 * @param[in]     length `css` 的字节长度 / Byte length of `css`
 *
 * @see css_parse_into hpe_css_init
 */
void hpe_css_parse(HpeStylesheet *sheet, const char *css, size_t length);

/**
 * @brief 设置用于求值 @media 的视口尺寸 / Set the viewport size used to evaluate @media
 *
 * @details 只写入宽高两个字段，不重新解析样式表；规则的 `@media` 条件在层叠时按此尺寸即时求值，因此在重新层叠前调用即可让媒体查询随窗口变化生效。
 *          Only the width and height fields are written and the sheet is not re-parsed; each rule's `@media` conditions are evaluated against this size at cascade time, so calling it before a re-cascade makes media queries follow the window.
 *
 * @param[in,out] sheet 目标样式表 / Target stylesheet
 * @param[in]     vw 视口宽度（像素）/ Viewport width in pixels
 * @param[in]     vh 视口高度（像素）/ Viewport height in pixels
 *
 * @note 传 `NULL` 时直接返回 / Returns immediately when `NULL` is passed
 *
 * @see hpe_css_compute
 */
void hpe_css_set_viewport(HpeStylesheet *sheet, float vw, float vh);

/**
 * @brief 测试单个选择器是否匹配给定节点 / Test whether a standalone selector matches a node
 *
 * @details 把 `sel` 当作可能含逗号的完整选择器文本解析成规则，任一选择器命中即算匹配；组合符会沿节点的祖先与兄弟链回溯。
 *          `sel` is parsed as a full selector list that may contain commas and a hit on any one selector counts as a match; combinators walk the node's ancestors and siblings.
 *
 * @param[in]     node 待测试的 DOM 节点 / DOM node to test
 * @param[in]     sel 选择器文本（可含逗号）/ Selector text, possibly comma-separated
 * @param[in]     len `sel` 的字节长度 / Byte length of `sel`
 *
 * @return 匹配返回 1，否则返回 0 / 1 on a match, 0 otherwise
 *
 * @note 供 `querySelector` 一类接口使用 / Used by interfaces such as `querySelector`
 *
 * @see selector_matches compound_matches
 */
int hpe_css_selector_matches(const HpeDomNode *node, const char *sel, size_t len);

/**
 * @brief 返回一份填好 CSS 初始值的默认样式 / Return a default style seeded with CSS initial values
 *
 * @details 先 `memset` 清零，再依次调用 `style_init_box` 与 `style_init_scalars`，因此所有非零初值（如 `auto`、透明色、单位变换、`font-size: 16px`）都已就位。
 *          The struct is zeroed first, then `style_init_box` and `style_init_scalars` fill in every non-zero initial value such as `auto`, transparent colours, the identity transform and `font-size: 16px`.
 *
 * @return 初始化完毕的样式值（按值返回）/ A fully initialised style returned by value
 *
 * @see style_init_box style_init_scalars
 */
HpeStyle hpe_style_default(void);

/**
 * @brief 解析声明块并写入样式 / Parse a declaration block into a style
 *
 * @details 输入通常是 `style=""` 属性的内容；按 `;` 切分后逐条解析 `属性: 值`，识别并记录 `!important`，非法或空声明被忽略。
 *          The input is normally the content of a `style=""` attribute; it is split on `;` and each `property: value` pair is parsed, `!important` is detected and recorded, and malformed or empty declarations are skipped.
 *
 * @param[in]     text 声明块文本 / Declaration block text
 * @param[in]     length `text` 的字节长度 / Byte length of `text`
 * @param[out]    decl 接收解析结果的样式 / Receives the parsed style
 *
 * @note 进入时先清空 `decl`；`text` 为空时只做清零 / `decl` is cleared on entry; when `text` is empty only the clear happens
 *
 * @see apply_property strip_important
 */
void hpe_css_parse_declarations(const char *text, size_t length, HpeStyle *decl);

/**
 * @brief 读取计算样式中的自定义属性值 / Read a custom property from a computed style
 *
 * @param[in]  style 计算样式 / Computed style
 * @param[in]  name 属性名（可带或不带 `--`）/ Property name, with or without `--`
 * @param[out] out 接收值的缓冲 / Buffer receiving the value
 * @param[in]  n 缓冲容量 / Buffer capacity
 *
 * @return 找到返回 1，否则 0 / 1 when found, 0 otherwise
 */
int hpe_css_style_custom_value(const HpeStyle *style, const char *name, char *out, size_t n);

/**
 * @brief 计算节点的最终样式（两趟层叠）/ Compute a node's final style with a two-pass cascade
 *
 * @details 第一趟从 `hpe_style_default` 出发并按 `parent` 继承可继承属性，收集所有媒体条件通过且选择器匹配的规则，按（specificity, 源码顺序）排序后依次应用，最后叠加内联 `style=""`（胜过普通样式表声明）。
 *          Pass one starts from `hpe_style_default`, inherits the inheritable properties from `parent`, gathers every rule whose media conditions pass and whose selectors match, applies them sorted by (specificity, source order), and finally overlays the inline `style=""`, which beats a normal stylesheet declaration.
 *          第二趟只处理 `!important` 声明：把它们（含内联）按同一种键排序后仅应用被标记为 important 的位；在 important 层内内联仍胜过样式表，其余由源码顺序决定。
 *          Pass two handles `!important` declarations only: they are sorted by the same key and only the bits flagged important are applied; within the important origin an inline `style=""` still beats a stylesheet, otherwise source order decides.
 *
 * @param[in,out] sheet 样式表；为 `NULL` 时跳过规则匹配 / Stylesheet; rule matching is skipped when `NULL`
 * @param[in]     node 待计算样式的 DOM 节点 / DOM node whose style is computed
 * @param[in]     parent 父节点样式，用于继承；可为 `NULL` / Parent style used for inheritance; may be `NULL`
 * @param[out]    out 接收计算后的样式 / Receives the computed style
 *
 * @note 计算得到的样式保留“已声明”位（`set`/`set2`），供绘制阶段区分显式值与继承值 / The computed style keeps the "declared" bits (`set`/`set2`) so later stages can tell an explicit value from an inherited one
 *
 * @see apply_decl apply_decl_important inherit_parent_style
 */
void hpe_css_compute(HpeStylesheet *sheet, const HpeDomNode *node, const HpeStyle *parent,
                     HpeStyle *out);

/**
 * @brief 计算 `::before` / `::after` 伪元素的计算样式 / Compute a `::before` / `::after` pseudo-element's style
 *
 * @details 从宿主元素的计算样式出发，套用所有选择器命中（末段带同向伪元素）的规则，并叠加宿主元素内联 `style` 的可继承部分；结果保留「已声明」位。
 *          Starting from the host element's computed style, every rule whose selectors end in the matching pseudo-element is applied, and the inheritable part of the host's inline `style` is overlaid; the "declared" bits are kept.
 *
 * @param[in,out] sheet 样式表；为 `NULL` 时只用宿主样式 / Stylesheet; when `NULL` only the host style is used
 * @param[in]     node 宿主元素 / Host element
 * @param[in]     host_style 宿主元素的计算样式 / The host element's computed style
 * @param[in]     which `HPE_PE_BEFORE` 或 `HPE_PE_AFTER` / `HPE_PE_BEFORE` or `HPE_PE_AFTER`
 * @param[out]    out 接收计算后的样式 / Receives the computed style
 *
 * @note 只有末段复合选择器带有同向伪元素的选择器才参与匹配 / Only selectors whose final compound carries the matching pseudo-element take part
 *
 * @see hpe_css_compute
 */
void hpe_css_compute_pseudo(HpeStylesheet *sheet, const HpeDomNode *node, const HpeStyle *host_style,
                            int which, HpeStyle *out);

/**
 * @brief 返回内置的用户代理默认样式表文本 / Return the built-in user-agent stylesheet text
 *
 * @details 这份常量文本为 `html`/`body`、标题、列表、表格、表单控件等元素提供 `display`、`margin`、`font-size` 等浏览器默认值，在 `hpe_css_init` 时被解析进样式表。
 *          This constant text supplies browser-default `display`, `margin`, `font-size` and similar values for `html`/`body`, headings, lists, tables and form controls; it is parsed into the sheet by `hpe_css_init`.
 *
 * @return 以 NUL 结尾的 UA 样式表 CSS 文本 / NUL-terminated CSS text of the user-agent stylesheet
 *
 * @see hpe_css_init
 */
const char *hpe_ua_stylesheet(void);

/**
 * @brief 在元素的内联 `style` 属性中设置一个属性 / Set one property in an element's inline `style` attribute
 *
 * @details 扫描现有 `style` 属性，遇到同名属性就替换其值（值为空则删除），其余声明原样保留；没有同名属性时在末尾追加 `prop: value;`，最后整体写回属性。
 *          The existing `style` attribute is scanned; a declaration with the same name has its value replaced (or removed when the new value is empty) while other declarations are kept verbatim, and when no match exists `prop: value;` is appended before writing the attribute back.
 *
 * @param[in,out] node 目标 DOM 元素 / Target DOM element
 * @param[in]     prop CSS 属性名（小写、带连字符）/ CSS property name, lowercase and dashed
 * @param[in]     value 属性值；空串或 `NULL` 表示删除该属性 / Property value; an empty string or `NULL` removes the property
 *
 * @note 供 JavaScript DOM 桥使用 / Used by the JavaScript DOM bridge
 *
 * @see hpe_css_inline_get inline_append
 */
void hpe_css_inline_set(HpeDomNode *node, const char *prop, const char *value);

/**
 * @brief 读取元素内联 `style` 属性中的一个属性值 / Read one property value from an element's inline `style` attribute
 *
 * @details 按 `;` 切分内联样式，逐个比较小写的属性名，命中后把去除首尾空白的值写入 `out` 并返回 1。
 *          The inline style is split on `;` and property names are compared case-insensitively; on a hit the trimmed value is written to `out` and 1 is returned.
 *
 * @param[in]     node 目标 DOM 元素 / Target DOM element
 * @param[in]     prop 要查询的 CSS 属性名 / CSS property name to look up
 * @param[out]    out 接收属性值的缓冲区 / Buffer that receives the property value
 * @param[in]     out_size 接收缓冲区容量（字节）/ Capacity of the output buffer in bytes
 *
 * @return 找到返回 1，否则返回 0 / 1 when found, 0 otherwise
 *
 * @note 属性值以去空白后的文本原样返回，不做规范化 / The value is returned as trimmed text without normalisation
 *
 * @see hpe_css_inline_set
 */
int hpe_css_inline_get(const HpeDomNode *node, const char *prop, char *out, size_t out_size);

/**
 * @brief 注册层叠后的动画覆盖钩子 / Register the post-cascade animation override hook
 *
 * @param[in] fn 钩子函数，`NULL` 表示注销 / Hook function, `NULL` unregisters
 * @param[in] ud 透传给钩子的用户数据 / Opaque data passed through to the hook
 *
 * @note `hpe_css_compute` 在元素节点层叠完成后调用钩子，供动画时钟把插值结果写进计算样式；
 *       由引擎在创建时注册（见 hope_anim.c）/ `hpe_css_compute` invokes the hook after an
 *       element's cascade so the animation clock can overlay interpolated values onto the
 *       computed style; the engine registers it at creation (see hope_anim.c)
 *
 * @see hpe_css_compute
 */
void hpe_css_set_anim_hook(HpeCssAnimHook fn, void *ud);

#endif /* HPE_CSS_H */
