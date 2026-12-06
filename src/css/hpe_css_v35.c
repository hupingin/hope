/* Hope UI Engine - v0.35 CSS property appliers (effects / layout / pseudo)
 *
 * 本文件承载第三属性字（HPE_PROP3_*）的全部声明解析：绘制特效、多栏、
 * 双向文本、滚动吸附、计数器与伪元素。所有字段均随同一存在位整体拷贝，
 * 避免简写与长属性之间出现残留状态。
 * This file holds every declaration parser for the third property word
 * (HPE_PROP3_*): effects, multi-column, bidi, scroll snap, counters and
 * pseudo-elements. Each group shares one presence bit so a shorthand and its
 * longhands can never leave stale sibling fields behind.
 */
#include "css/hpe_css.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/hpe_util.h"

/* 百分比基准 / Percentage denominator */
#define HPE_V35_PERCENT 100.0f
/* 角度换算：度→度（渐变方向复用）/ Degrees per full turn */
#define HPE_V35_TURN_DEG 360.0f
/* 默认边框宽度 / Default medium border width */
#define HPE_V35_MEDIUM_PX 3.0f
/* 默认列间距 / Default column gap in em */
#define HPE_V35_COL_GAP_EM 1.0f
/* 默认混合模式字符串长度上限 / Bound for blend-mode keyword parsing */
#define HPE_V35_BUF_MAX 512
/* `thick` 轮廓宽度的像素值 / Pixel width of the `thick` outline keyword */
#define HPE_V35_OUTLINE_THICK_PX 5.0f
/* 默认字号换算成像素的基数 / Default font size used to resolve em lengths */
#define HPE_V35_PX_PER_EM 16.0f
/* 计数器简写最多切出的 token 数 / Maximum tokens split from a counter shorthand */
#define HPE_V35_COUNTER_TOKENS 32

/**
 * @brief 把值按空白切成 token（原地修改）/ Split a value into whitespace tokens in place
 *
 * @param[in,out] s 待切分的字符串 / String to split
 * @param[out]    out token 指针数组 / Output token pointer array
 * @param[in]     max 数组容量 / Array capacity
 *
 * @return token 个数 / Token count
 */
static int v35_split(char *s, char **out, int max)
{
    int n = 0;
    while (*s && n < max) {
        while (*s == ' ' || *s == '\t' || *s == ',')
            s++;
        if (!*s)
            break;
        out[n++] = s;
        while (*s && *s != ' ' && *s != '\t' && *s != ',')
            s++;
        if (*s)
            *s++ = '\0';
    }
    return n;
}

/**
 * @brief 解析可能带 px / % 的长度，写入像素值或比例 / Parse a px / percent length into pixels or a fraction
 *
 * @param[in]  s 长度文本 / Length text
 * @param[out] px 像素值 / Pixel value
 * @param[out] pct 1 表示百分比 / 1 when the value is a percentage
 *
 * @return 解析成功返回 1 / 1 on success
 */
static int v35_length(const char *s, float *px, int *pct)
{
    char *end = NULL;
    float v = 0;
    if (!s || !*s)
        return 0;
    v = strtof(s, &end);
    if (end == s)
        return 0;
    if (*end == '%') {
        *px = v / HPE_V35_PERCENT;
        *pct = 1;
    } else {
        *px = v;
        *pct = 0;
    }
    return 1;
}

/**
 * @brief 把四值简写展开为 top/right/bottom/left / Expand a 1~4 value shorthand into TRBL
 *
 * @param[in]  tok token 数组 / Token array
 * @param[in]  n token 个数 / Token count
 * @param[out] out 四元输出 / Four-slot output
 *
 * @note 缺值按 CSS 规则镜像补全 / Missing values mirror the CSS shorthand rules
 */
static void v35_expand4(char **tok, int n, float *out)
{
    int i = 0;
    for (i = 0; i < 4; i++)
        out[i] = 0;
    if (n <= 0 || n > 4)
        return;
    if (n == 1) {
        for (i = 0; i < 4; i++)
            out[i] = tok[0][0] == '0' ? 0 : (float)atof(tok[0]);
    } else if (n == 2) {
        for (i = 0; i < 4; i++)
            out[i] = (float)atof(tok[i & 1]);
    } else if (n == 3) {
        out[0] = (float)atof(tok[0]);
        out[1] = out[3] = (float)atof(tok[1]);
        out[2] = (float)atof(tok[2]);
    } else {
        for (i = 0; i < 4; i++)
            out[i] = (float)atof(tok[i]);
    }
}

/**
 * @brief 解析 outline-style 关键字 / Parse an outline-style keyword
 *
 * @param[in] s 关键字 / Keyword
 *
 * @return HpeOutlineStyle 值 / The HpeOutlineStyle value
 */
static int v35_outline_style(const char *s)
{
    if (!s)
        return HPE_OUTLINE_NONE;
    if (!strcmp(s, "solid"))
        return HPE_OUTLINE_SOLID;
    if (!strcmp(s, "dashed"))
        return HPE_OUTLINE_DASHED;
    if (!strcmp(s, "dotted"))
        return HPE_OUTLINE_DOTTED;
    if (!strcmp(s, "double"))
        return HPE_OUTLINE_DOUBLE;
    return HPE_OUTLINE_NONE;
}

/**
 * @brief 写入 outline 声明 / Apply an `outline` declaration
 *
 * @param[in,out] d 目标样式 / Target style
 * @param[in]     prop 属性名 / Property name
 * @param[in]     value 声明值 / Declaration value
 *
 * @note 简写整组解析；长属性只改自己那一项但共用同一个存在位 /
 *       The shorthand parses the whole group; longhands change only their own field
 *       yet share the same presence bit
 */
static void v35_outline(HpeStyle *d, const char *prop, const char *value)
{
    char buf[HPE_V35_BUF_MAX] = {0};
    char *tok[16] = {0};
    int n = 0, i = 0, pct = 0;
    HpeColor c = {0};
    float v = 0;

    if (!value || strlen(value) >= sizeof(buf))
        return;
    snprintf(buf, sizeof(buf), "%s", value);
    n = v35_split(buf, tok, 16);
    if (!strcmp(prop, "outline-color")) {
        if (hpe_color_parse(value, &c))
            d->outline.color = c;
    } else if (!strcmp(prop, "outline-style")) {
        d->outline.style = v35_outline_style(value);
    } else if (!strcmp(prop, "outline-width")) {
        if (v35_length(value, &v, &pct))
            d->outline.width = v;
    } else if (!strcmp(prop, "outline-offset")) {
        if (v35_length(value, &v, &pct))
            d->outline.offset = v;
    } else {
        for (i = 0; i < n; i++) {
            if (hpe_color_parse(tok[i], &c))
                d->outline.color = c;
            else if (!strcmp(tok[i], "thin"))
                d->outline.width = 1.0f;
            else if (!strcmp(tok[i], "medium"))
                d->outline.width = HPE_V35_MEDIUM_PX;
            else if (!strcmp(tok[i], "thick"))
                d->outline.width = HPE_V35_OUTLINE_THICK_PX;
            else if (v35_length(tok[i], &v, &pct))
                d->outline.width = v;
            else
                d->outline.style = v35_outline_style(tok[i]);
        }
    }
    d->set3 |= HPE_PROP3_OUTLINE;
}

/**
 * @brief 解析 clip-path 形状函数 / Parse a `clip-path` shape function
 *
 * @param[in,out] d 目标样式 / Target style
 * @param[in]     value 声明值 / Declaration value
 *
 * @note 支持 inset() / circle() / polygon()；坐标存为 0..1 比例 /
 *       Supports inset(), circle() and polygon(); coordinates are stored as 0..1 fractions
 */
/** @brief 解析 polygon() 顶点 / Parse polygon() vertices
 *  @param[in,out] cp 裁剪形状 / Clip shape
 *  @param[in] p 参数文本 / Argument text */
static void v35_clip_poly(HpeClipPath *cp, char *p)
{
    float v = 0;
    int pct = 0;
    cp->kind = 3;
    while ((p = strchr(p, ',')) != NULL && cp->poly_count < HPE_CLIP_POLY_MAX) {
        p++;
        if (v35_length(p, &v, &pct) && cp->poly_count < HPE_CLIP_POLY_MAX) {
            cp->poly[cp->poly_count * 2] = v;
            cp->poly[cp->poly_count * 2 + 1] = 0;
            cp->poly_count++;
        }
        p = strchr(p, ' ');
        if (p) {
            p++;
            if (v35_length(p, &v, &pct) && cp->poly_count > 0)
                cp->poly[(cp->poly_count - 1) * 2 + 1] = v;
        }
    }
}

/** @brief 解析 clip-path 形状函数 / Parse a clip-path shape function
 *  @param[in,out] d 目标样式 / Target style
 *  @param[in] value 声明值 / Declaration value */
static void v35_clip_path(HpeStyle *d, const char *value)
{
    HpeClipPath cp = {0};
    char buf[HPE_V35_BUF_MAX] = {0};
    char *p = NULL, *q = NULL, *at = NULL;
    int pct = 0, i = 0;
    float v = 0;
    if (!value || strlen(value) >= sizeof(buf)) return;
    snprintf(buf, sizeof(buf), "%s", value);
    p = strchr(buf, '(');
    if (!p) return;
    p++;
    q = strrchr(p, ')');
    if (q) *q = '\0';
    if (!strncmp(buf, "inset", 5)) {
        cp.kind = 1;
        if (v35_length(p, &v, &pct))
            for (i = 0; i < 4; i++) cp.inset[i] = v;
    } else if (!strncmp(buf, "circle", 6)) {
        float cx = 0, cy = 0;
        cp.kind = 2;
        cp.cx = cp.cy = 0.5f;
        if (v35_length(p, &v, &pct)) cp.radius = v;
        at = strstr(p, "at ");
        if (at) {
            at += 3;
            if (v35_length(at, &cx, &pct) && strchr(at, ' ') &&
                v35_length(strchr(at, ' ') + 1, &cy, &pct)) {
                cp.cx = cx; cp.cy = cy;
            }
        }
    } else if (!strncmp(buf, "polygon", 7)) {
        v35_clip_poly(&cp, p);
    }
    d->clip_path = cp;
    d->set3 |= HPE_PROP3_CLIP_PATH;
}

/**
 * @brief 解析单个 filter 函数 / Parse one filter function into a slot
 *
 * @param[out] fn 目标函数槽 / Destination function slot
 * @param[in]  s 函数文本（如 `blur(3px)`）/ Function text such as `blur(3px)`
 *
 * @return 成功返回 1 / 1 on success
 */
static int v35_filter_func(HpeFilterFunc *fn, const char *s)
{
    char *p = NULL;
    float v = 0;
    int pct = 0;

    fn->kind = 0;
    fn->value = 0;
    fn->ox = fn->oy = 0;
    memset(&fn->color, 0, sizeof(fn->color));
    p = strchr(s, '(');
    if (!p)
        return 0;
    if (!strncmp(s, "blur", 4))
        fn->kind = HPE_FILTER_BLUR;
    else if (!strncmp(s, "brightness", 10))
        fn->kind = HPE_FILTER_BRIGHTNESS;
    else if (!strncmp(s, "contrast", 8))
        fn->kind = HPE_FILTER_CONTRAST;
    else if (!strncmp(s, "saturate", 8))
        fn->kind = HPE_FILTER_SATURATE;
    else if (!strncmp(s, "grayscale", 9))
        fn->kind = HPE_FILTER_GRAYSCALE;
    else if (!strncmp(s, "invert", 6))
        fn->kind = HPE_FILTER_INVERT;
    else if (!strncmp(s, "sepia", 5))
        fn->kind = HPE_FILTER_SEPIA;
    else if (!strncmp(s, "hue-rotate", 10))
        fn->kind = HPE_FILTER_HUE_ROTATE;
    else if (!strncmp(s, "opacity", 7))
        fn->kind = HPE_FILTER_OPACITY;
    else if (!strncmp(s, "drop-shadow", 11))
        fn->kind = HPE_FILTER_DROP_SHADOW;
    if (!fn->kind)
        return 0;
    if (v35_length(p + 1, &v, &pct))
        fn->value = v;
    if (fn->kind == HPE_FILTER_DROP_SHADOW) {
        char *q = strchr(p + 1, ' ');
        if (q)
            v35_length(q + 1, &fn->oy, &pct);
    }
    return 1;
}

/**
 * @brief 写入 filter / backdrop-filter 声明 / Apply a filter or backdrop-filter declaration
 *
 * @param[in,out] d 目标样式 / Target style
 * @param[in]     backdrop 1 表示 backdrop-filter / 1 for `backdrop-filter`
 * @param[in]     value 声明值 / Declaration value
 */
static void v35_filter(HpeStyle *d, int backdrop, const char *value)
{
    HpeFilter flt = {0};
    char buf[HPE_V35_BUF_MAX] = {0};
    char *save = NULL, *tok = NULL;
    int kind = 0;

    if (!value || strlen(value) >= sizeof(buf))
        return;
    snprintf(buf, sizeof(buf), "%s", value);
    if (!strcmp(buf, "none")) {
        if (backdrop)
            d->backdrop_filter.count = 0;
        else
            d->filter.count = 0;
    }
    tok = strtok_r(buf, " ", &save);
    while (tok && flt.count < HPE_FILTER_MAX) {
        if (v35_filter_func(&flt.funcs[flt.count], tok))
            flt.count++;
        tok = strtok_r(NULL, " ", &save);
    }
    kind = backdrop ? HPE_PROP3_BACKDROP_FILTER : HPE_PROP3_FILTER;
    if (backdrop)
        d->backdrop_filter = flt;
    else
        d->filter = flt;
    d->set3 |= kind;
}

/**
 * @brief 解析 blend-mode 关键字 / Parse a mix-blend-mode keyword
 *
 * @param[in] s 关键字 / Keyword
 *
 * @return HpeBlendMode 值 / The HpeBlendMode value
 */
static int v35_blend(const char *s)
{
    if (!s)
        return HPE_BLEND_NORMAL;
    if (!strcmp(s, "multiply"))
        return HPE_BLEND_MULTIPLY;
    if (!strcmp(s, "screen"))
        return HPE_BLEND_SCREEN;
    if (!strcmp(s, "overlay"))
        return HPE_BLEND_OVERLAY;
    if (!strcmp(s, "darken"))
        return HPE_BLEND_DARKEN;
    if (!strcmp(s, "lighten"))
        return HPE_BLEND_LIGHTEN;
    if (!strcmp(s, "color-dodge"))
        return HPE_BLEND_COLOR_DODGE;
    if (!strcmp(s, "color-burn"))
        return HPE_BLEND_COLOR_BURN;
    if (!strcmp(s, "hard-light"))
        return HPE_BLEND_HARD_LIGHT;
    if (!strcmp(s, "soft-light"))
        return HPE_BLEND_SOFT_LIGHT;
    if (!strcmp(s, "difference"))
        return HPE_BLEND_DIFFERENCE;
    if (!strcmp(s, "exclusion"))
        return HPE_BLEND_EXCLUSION;
    if (!strcmp(s, "hue"))
        return HPE_BLEND_HUE;
    if (!strcmp(s, "saturation"))
        return HPE_BLEND_SATURATION;
    if (!strcmp(s, "color"))
        return HPE_BLEND_COLOR;
    if (!strcmp(s, "luminosity"))
        return HPE_BLEND_LUMINOSITY;
    return HPE_BLEND_NORMAL;
}

/**
 * @brief 解析 border-image 声明 / Apply a border-image declaration
 *
 * @param[in,out] d 目标样式 / Target style
 * @param[in]     prop 属性名 / Property name
 * @param[in]     value 声明值 / Declaration value
 *
 * @note 只接受 `url(...)` 源；其余分量按 TRBL 展开 /
 *       Only `url(...)` sources are accepted; the remaining components expand as TRBL
 */
/**
 * @brief 从声明值中取 url() 参数 / Extract the `url()` argument of a declaration
 *
 * @param[in]  value 声明值 / Declaration value
 * @param[out] out 存放 URL 的缓冲 / Buffer receiving the URL
 * @param[in]  cap 缓冲容量 / Buffer capacity
 *
 * @return 找到返回 1 / 1 when a URL was found
 */
static int v35_url_arg(const char *value, char *out, size_t cap)
{
    const char *p = strstr(value, "url("), *e = NULL;
    size_t n = 0;
    if (!p)
        return 0;
    p += 4;
    e = strchr(p, ')');
    if (!e)
        return 0;
    n = (size_t)(e - p);
    if (n >= cap)
        n = cap - 1;
    memcpy(out, p, n);
    out[n] = '\0';
    return 1;
}

/**
 * @brief 去掉 url() 参数两侧的成对引号 / Strip matching surrounding quotes from a url() argument
 *
 * @param[in]  in 原始参数 / Raw argument
 * @param[out] out 输出缓冲 / Output buffer
 * @param[in]  cap 输出容量 / Output capacity
 */
static void v35_unquote(const char *in, char *out, int cap)
{
    int n = (int)strlen(in);
    if (n >= 2 && ((in[0] == '"' && in[n - 1] == '"') ||
                   (in[0] == '\'' && in[n - 1] == '\''))) {
        in++;
        n -= 2;
    }
    if (n >= cap)
        n = cap - 1;
    memcpy(out, in, (size_t)n);
    out[n] = '\0';
}

/**
 * @brief 判断 token 是否以数字开头 / Whether a token starts with a number
 *
 * @param[in] tok 待测 token / Token to test
 *
 * @return 数字开头返回 1，否则 0 / 1 when the token starts with a number, otherwise 0
 *
 * @note `20`、`-4`、`.5`、`6px`、`20%` 都算数字；`url(...)`、`repeat`、`fill` 不算 /
 *       `20`, `-4`, `.5`, `6px` and `20%` count; `url(...)`, `repeat` and `fill` do not
 */
static int v35_is_numeric(const char *tok)
{
    return tok[0] == '-' || tok[0] == '.' || (tok[0] >= '0' && tok[0] <= '9');
}

/**
 * @brief 解析 border-image 声明 / Apply a border-image declaration
 *
 * @param[in,out] d 目标样式 / Target style
 * @param[in]     prop 属性名 / Property name
 * @param[in]     value 声明值 / Declaration value
 *
 * @note 只接受 `url(...)` 源（引号会被剥掉）；数值 token 才参与 slice/width/outset 的
 *       TRBL 展开，`url(...)` 与 `stretch/repeat/round/space/fill` 等关键字被跳过 /
 *       Only `url(...)` sources are accepted (surrounding quotes are stripped); numeric
 *       tokens drive the TRBL expansion of slice/width/outset while `url(...)` and the
 *       `stretch/repeat/round/space/fill` keywords are skipped
 */
static void v35_border_image(HpeStyle *d, const char *prop, const char *value)
{
    HpeBorderImage bi = d->border_image;
    char buf[HPE_V35_BUF_MAX] = {0};
    char *tok[16] = {0};
    char *num[4] = {0};
    int n = 0, i = 0, nn = 0;

    if (!value || strlen(value) >= sizeof(buf))
        return;
    snprintf(buf, sizeof(buf), "%s", value);
    if (!strcmp(prop, "border-image") || !strcmp(prop, "border-image-source")) {
        char url[HPE_BG_URL_MAX] = {0};
        if (v35_url_arg(value, url, sizeof(url))) {
            v35_unquote(url, bi.url, (int)sizeof(bi.url));
            bi.valid = 1;
        }
    }
    n = v35_split(buf, tok, 16);
    for (i = 0; i < n; i++) {
        if (!strcmp(tok[i], "stretch"))
            bi.repeat = 0;
        else if (!strcmp(tok[i], "repeat"))
            bi.repeat = 1;
        else if (!strcmp(tok[i], "round"))
            bi.repeat = 2;
        else if (!strcmp(tok[i], "space"))
            bi.repeat = 3;
        else if (v35_is_numeric(tok[i]) && nn < 4)
            num[nn++] = tok[i];
    }
    if (!strcmp(prop, "border-image-outset"))
        v35_expand4(num, nn, bi.outset);
    else if (!strcmp(prop, "border-image-width"))
        v35_expand4(num, nn, bi.width);
    else if (!strcmp(prop, "border-image-slice") || !strcmp(prop, "border-image"))
        v35_expand4(num, nn, bi.slice);
    d->border_image = bi;
    d->set3 |= HPE_PROP3_BORDER_IMAGE;
}

/**
 * @brief 解析 columns 系列声明 / Apply a multi-column declaration
 *
 * @param[in,out] d 目标样式 / Target style
 * @param[in]     prop 属性名 / Property name
 * @param[in]     value 声明值 / Declaration value
 */
/** @brief 解析 columns 简写的两个数值 / Parse the two numbers of the columns shorthand
 *  @param[in,out] col 多栏参数 / Column parameters
 *  @param[in] tok token 数组 / Token array
 *  @param[in] n token 个数 / Token count */
static void v35_columns_short(HpeColumns *col, char **tok, int n)
{
    int i = 0, pct = 0, width_set = 0, count_set = 0;
    float v = 0;
    for (i = 0; i < n; i++) {
        if (!strcmp(tok[i], "auto")) continue;
        if (!count_set && atoi(tok[i]) > 0 && strchr(tok[i], '.')) {
            col->width = (float)atof(tok[i]); width_set = 1;
        } else if (!width_set && v35_length(tok[i], &v, &pct) && strstr(tok[i], "px")) {
            col->width = v; width_set = 1;
        } else if (!width_set && !count_set && atoi(tok[i]) > 0) {
            col->count = atoi(tok[i]); count_set = 1;
        }
    }
}

/** @brief 解析 columns 系列声明 / Apply a multi-column declaration
 *  @param[in,out] d 目标样式 / Target style
 *  @param[in] prop 属性名 / Property name
 *  @param[in] value 声明值 / Declaration value */
static void v35_columns(HpeStyle *d, const char *prop, const char *value)
{
    HpeColumns col = d->columns;
    char buf[HPE_V35_BUF_MAX] = {0};
    char *tok[16] = {0};
    int n = 0, i = 0, pct = 0;
    float v = 0;
    if (!value || strlen(value) >= sizeof(buf)) return;
    snprintf(buf, sizeof(buf), "%s", value);
    n = v35_split(buf, tok, 16);
    if (!strcmp(prop, "column-gap") || !strcmp(prop, "grid-column-gap")) {
        if (v35_length(value, &v, &pct)) col.gap = v;
    } else if (!strcmp(prop, "column-rule") || !strcmp(prop, "column-rule-color")) {
        HpeColor c = {0};
        if (hpe_color_parse(value, &c)) col.rule_color = c;
        if (!strcmp(prop, "column-rule"))
            for (i = 0; i < n; i++) if (v35_length(tok[i], &v, &pct)) col.rule_width = v;
    } else if (!strcmp(prop, "column-rule-width")) {
        if (v35_length(value, &v, &pct)) col.rule_width = v;
    } else if (!strcmp(prop, "column-rule-style")) {
        col.rule_style = v35_outline_style(value);
    } else if (!strcmp(prop, "column-count")) {
        col.count = atoi(value);
        if (col.count < 1) col.count = 1;
    } else if (!strcmp(prop, "column-width")) {
        if (v35_length(value, &v, &pct)) col.width = v;
    } else if (!strcmp(prop, "columns")) {
        v35_columns_short(&col, tok, n);
    }
    if (col.gap <= 0) col.gap = HPE_V35_COL_GAP_EM * HPE_V35_PX_PER_EM;
    d->columns = col;
    d->set3 |= HPE_PROP3_COLUMNS;
}

/**
 * @brief 解析 column-span / unicode-bidi / text-orientation / text-combine-upright
 *
 * @param[in,out] d 目标样式 / Target style
 * @param[in]     prop 属性名 / Property name
 * @param[in]     value 声明值 / Declaration value
 */
static void v35_text_mode(HpeStyle *d, const char *prop, const char *value)
{
    uint64_t bit = 0;
    if (!strcmp(prop, "column-span")) {
        d->columns.span = !strcmp(value, "all") ? 1 : 0;
        bit = HPE_PROP3_COLUMN_SPAN;
    } else if (!strcmp(prop, "unicode-bidi")) {
        d->unicode_bidi = 0;
        if (!strcmp(value, "embed"))
            d->unicode_bidi = 1;
        else if (!strcmp(value, "bidi-override"))
            d->unicode_bidi = 2;
        else if (!strcmp(value, "isolate"))
            d->unicode_bidi = 3;
        else if (!strcmp(value, "plaintext"))
            d->unicode_bidi = 4;
        bit = HPE_PROP3_UNICODE_BIDI;
    } else if (!strcmp(prop, "text-orientation")) {
        d->text_orientation = 0;
        if (!strcmp(value, "upright"))
            d->text_orientation = 1;
        else if (!strcmp(value, "sideways"))
            d->text_orientation = 2;
        bit = HPE_PROP3_TEXT_ORIENTATION;
    } else if (!strcmp(prop, "text-combine-upright")) {
        d->text_combine = !strcmp(value, "all") ? 1 : 0;
        bit = HPE_PROP3_TEXT_COMBINE;
    }
    d->set3 |= bit;
}

/**
 * @brief 解析滚动吸附声明 / Apply a scroll-snap declaration
 *
 * @param[in,out] d 目标样式 / Target style
 * @param[in]     prop 属性名 / Property name
 * @param[in]     value 声明值 / Declaration value
 */
static void v35_scroll(HpeStyle *d, const char *prop, const char *value)
{
    char buf[HPE_V35_BUF_MAX] = {0};
    char *tok[16] = {0};
    int n = 0, i = 0;

    if (!value || strlen(value) >= sizeof(buf))
        return;
    snprintf(buf, sizeof(buf), "%s", value);
    n = v35_split(buf, tok, 16);
    if (!strcmp(prop, "scroll-snap-type")) {
        d->scroll_snap_type = 0;
        if (!strcmp(tok[0], "x"))
            d->scroll_snap_type = 1;
        else if (!strcmp(tok[0], "y"))
            d->scroll_snap_type = 2;
        else if (!strcmp(tok[0], "block"))
            d->scroll_snap_type = 3;
        else if (!strcmp(tok[0], "inline"))
            d->scroll_snap_type = 4;
        else if (!strcmp(tok[0], "both"))
            d->scroll_snap_type = 5;
        d->set3 |= HPE_PROP3_SCROLL_SNAP;
    } else if (!strcmp(prop, "scroll-snap-align")) {
        d->scroll_snap_align = 0;
        for (i = 0; i < n; i++) {
            if (!strcmp(tok[i], "start"))
                d->scroll_snap_align |= 1;
            else if (!strcmp(tok[i], "end"))
                d->scroll_snap_align |= 2;
            else if (!strcmp(tok[i], "center"))
                d->scroll_snap_align |= 4;
        }
        d->set3 |= HPE_PROP3_SCROLL_SNAP;
    } else if (!strcmp(prop, "scroll-behavior")) {
        d->scroll_behavior = !strcmp(value, "smooth") ? 1 : 0;
        d->set3 |= HPE_PROP3_SCROLL_BEHAVIOR;
    } else if (!strcmp(prop, "overscroll-behavior")) {
        d->overscroll_behavior = 0;
        if (!strcmp(value, "contain"))
            d->overscroll_behavior = 1;
        else if (!strcmp(value, "none"))
            d->overscroll_behavior = 2;
        d->set3 |= HPE_PROP3_OVERSCROLL;
    }
}

/**
 * @brief 解析 counter-reset / counter-increment / @counter-style 名称
 *
 * @param[in,out] out 目标计数器声明 / Destination counter declaration
 * @param[in]     value 声明值 / Declaration value
 * @param[in]     default_value 未给出数值时的增量 / Default increment
 */
static void v35_counter(HpeCounterDecl *out, const char *value, int default_value)
{
    char buf[HPE_V35_BUF_MAX] = {0};
    char *tok[HPE_V35_COUNTER_TOKENS] = {0};
    int n = 0, i = 0;

    if (!value || strlen(value) >= sizeof(buf))
        return;
    snprintf(buf, sizeof(buf), "%s", value);
    n = v35_split(buf, tok, HPE_V35_COUNTER_TOKENS);
    for (i = 0; i < n && out->count < HPE_COUNTER_MAX; i++) {
        int k = out->count;
        snprintf(out->name[k], sizeof(out->name[k]), "%s", tok[i]);
        out->value[k] = default_value;
        if (i + 1 < n && atoi(tok[i + 1]))
            out->value[k] = atoi(tok[++i]);
        else if (tok[i][0] >= '0' && tok[i][0] <= '9') {
            out->value[k] = atoi(tok[i]);
            out->name[k][0] = '\0';
        }
        if (out->name[k][0])
            out->count++;
    }
}

/**
 * @brief 解析伪元素样式声明 / Apply a pseudo-element style declaration
 *
 * @param[in,out] d 目标样式 / Target style
 * @param[in]     prop 属性名 / Property name
 * @param[in]     value 声明值 / Declaration value
 *
 * @note `::first-line`/`::first-letter` 的样式由选择器层写入对应结构；
 *       `::selection` 的 color/background-color 直接落在样式上 /
 *       The selector layer fills first-line/first-letter structures; `::selection`
 *       color and background land directly on the style
 */
static void v35_pseudo(HpeStyle *d, const char *prop, const char *value)
{
    HpeColor c = {0};
    if (!value)
        return;
    if (!strcmp(prop, "selection-color")) {
        if (hpe_color_parse(value, &c))
            d->selection_text = c;
    } else if (!strcmp(prop, "selection-background")) {
        if (hpe_color_parse(value, &c))
            d->selection_color = c;
    } else if (!strcmp(prop, "marker-content")) {
        snprintf(d->marker.content, sizeof(d->marker.content), "%s", value);
        d->marker.has_content = 1;
    } else if (!strcmp(prop, "marker-color")) {
        if (hpe_color_parse(value, &c))
            d->marker.color = c;
    }
    d->set3 |= HPE_PROP3_SELECTION | HPE_PROP3_MARKER;
}

/**
 * @brief 第三属性字的总入口 / Dispatcher for third-word properties
 *
 * @param[in,out] d 目标样式 / Target style
 * @param[in]     prop 属性名（小写）/ Lowercase property name
 * @param[in]     value 声明值 / Declaration value
 *
 * @return 命中返回 1，否则 0 / 1 when handled, otherwise 0
 */
int hpe_css_apply_v35(HpeStyle *d, const char *prop, const char *value)
{
    if (!d || !prop || !value)
        return 0;
    if (!strcmp(prop, "outline") || !strcmp(prop, "outline-width") ||
        !strcmp(prop, "outline-style") || !strcmp(prop, "outline-color") ||
        !strcmp(prop, "outline-offset")) {
        v35_outline(d, prop, value);
    } else if (!strcmp(prop, "clip-path")) {
        v35_clip_path(d, value);
    } else if (!strcmp(prop, "filter")) {
        v35_filter(d, 0, value);
    } else if (!strcmp(prop, "backdrop-filter")) {
        v35_filter(d, 1, value);
    } else if (!strcmp(prop, "mix-blend-mode")) {
        d->blend_mode = v35_blend(value);
        d->set3 |= HPE_PROP3_MIX_BLEND_MODE;
    } else if (!strncmp(prop, "border-image", 12)) {
        v35_border_image(d, prop, value);
    } else if (!strcmp(prop, "column-span") || !strcmp(prop, "unicode-bidi") ||
               !strcmp(prop, "text-orientation") || !strcmp(prop, "text-combine-upright")) {
        v35_text_mode(d, prop, value);
    } else if (!strcmp(prop, "columns") || !strncmp(prop, "column-", 7)) {
        v35_columns(d, prop, value);
    } else if (!strncmp(prop, "scroll-", 7) || !strcmp(prop, "overscroll-behavior")) {
        v35_scroll(d, prop, value);
    } else if (!strcmp(prop, "counter-reset")) {
        v35_counter(&d->counter_reset, value, 0);
        d->set3 |= HPE_PROP3_COUNTER_RESET;
    } else if (!strcmp(prop, "counter-increment")) {
        v35_counter(&d->counter_increment, value, 1);
        d->set3 |= HPE_PROP3_COUNTER_INCREMENT;
    } else if (!strncmp(prop, "selection-", 10) || !strncmp(prop, "marker-", 7)) {
        v35_pseudo(d, prop, value);
    } else {
        return 0;
    }
    return 1;
}
