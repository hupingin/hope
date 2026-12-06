/* Hope UI Engine - <picture> / srcset candidate selection (v0.35)
 *
 * 按 media 条件与 w/x 描述符从 `<picture><source>` 与 `<img srcset>` 中挑选
 * 最合适的候选。返回的 URL 存放在模块静态缓冲中（引擎单线程、调用即拷贝），
 * 与 DOM 属性字符串的生命周期解耦。
 * Chooses the best candidate from `<picture><source>` and `<img srcset>` by
 * media condition and w/x descriptors. The returned URL lives in a module
 * static buffer (the engine is single-threaded and callers copy immediately).
 */
#include "html/hpe_html_picture.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/hpe_util.h"

/* 选中 URL 的缓冲容量 / Capacity of the selected URL buffer */
#define HPE_PIC_URL_MAX 1024
/* srcset 项上限 / Maximum srcset entries */
#define HPE_PIC_ENTRY_MAX 16
/* 默认设备像素比 / Default device pixel ratio */
#define HPE_PIC_DPR_DEFAULT 1.0f
/* sizes 缺省时按视口宽度 / Fall back to the viewport width when sizes is absent */
#define HPE_PIC_SLOT_DEFAULT 0.0f

static char g_selected[HPE_PIC_URL_MAX] = {0};
/* 最近一次排版用的视口宽：盒树构建阶段早于几何排版，拿不到 LayoutCtx /
 * Most recent layout viewport width: box-tree building precedes the geometry
 * pass and therefore has no LayoutCtx at hand */
static int g_viewport_w = 0;

/**
 * @brief 解析一个描述符为像素密度 / Parse a descriptor into a pixel density
 *
 * @param[in] desc 描述符（`2x` / `300w`）/ Descriptor text
 * @param[in] slot sizes 给出的槽宽 / Slot width from `sizes`
 *
 * @return 密度，<=0 表示无效 / Effective density, <=0 when invalid
 */
static float pic_density(const char *desc, float slot)
{
    size_t n = 0;
    float v = 0;
    if (!desc || !*desc)
        return HPE_PIC_DPR_DEFAULT;
    n = strlen(desc);
    v = (float)atof(desc);
    if (desc[n - 1] == 'x')
        return v > 0.0f ? v : 0.0f;
    if (desc[n - 1] == 'w' && slot > 0.0f)
        return v / slot;
    return 0.0f;
}

/**
 * @brief 从 srcset 中选出密度最接近且不超过 dpr 的项 / Pick the candidate closest to dpr
 *
 * @param[in] srcset srcset 属性 / srcset attribute
 * @param[in] sizes sizes 属性 / sizes attribute
 * @param[in] dpr 设备像素比 / Device pixel ratio
 *
 * @return 选中项的 URL，未找到返回 NULL / The selected URL or NULL
 */
static const char *pic_choose(const char *srcset, const char *sizes, float dpr)
{
    char buf[HPE_PIC_URL_MAX] = {0};
    char *save = NULL, *tok = NULL;
    float slot = sizes ? (float)atof(sizes) : HPE_PIC_SLOT_DEFAULT;
    float best_d = -1.0f;
    const char *best_url = NULL;
    if (!srcset || strlen(srcset) >= sizeof(buf))
        return NULL;
    snprintf(buf, sizeof(buf), "%s", srcset);
    tok = strtok_r(buf, ",", &save);
    while (tok) {
        char *p = tok, *url = NULL, *desc = NULL;
        float d = 0;
        while (*p == ' ')
            p++;
        url = p;
        while (*p && *p != ' ' && *p != '\t')
            p++;
        if (*p)
            *p++ = '\0';
        while (*p == ' ' || *p == '\t')
            p++;
        desc = p;
        d = pic_density(desc, slot);
        if (d > 0.0f && *url && (best_d < 0.0f || fabsf(d - dpr) < fabsf(best_d - dpr))) {
            best_d = d;
            best_url = url;
        }
        tok = strtok_r(NULL, ",", &save);
    }
    if (!best_url)
        return NULL;
    snprintf(g_selected, sizeof(g_selected), "%s", best_url);
    return g_selected;
}

/**
 * @brief 判断 media 属性是否匹配当前视口 / Test a media attribute against the viewport
 *
 * @param[in] media media 文本 / Media text
 * @param[in] viewport_w 视口宽 / Viewport width
 *
 * @return 匹配返回 1 / 1 when it matches
 */
static int pic_media(const char *media, int viewport_w)
{
    const char *num = NULL;
    char *end = NULL;
    float v = 0;
    if (!media || !*media)
        return 1;
    /* skip `(min-width: ` etc. before the number */
    num = media + strcspn(media, "0123456789.");
    v = strtof(num, &end);
    if (end == num)
        return 0;
    if (!strstr(media, "width"))
        return 0;
    if (strstr(media, "min-width"))
        return (float)viewport_w >= v;
    if (strstr(media, "max-width"))
        return (float)viewport_w <= v;
    return 0;
}

/**
 * @brief 从单个元素的 srcset 取候选，否则回退到 src / Select from one element's srcset or src
 *
 * @param[in] el 元素 / Element
 * @param[in] dpr 设备像素比 / Device pixel ratio
 *
 * @return URL 或 NULL / URL or NULL
 */
static const char *pic_from_element(const HpeDomNode *el, float dpr)
{
    const char *cand = pic_choose(hpe_dom_attr(el, "srcset"), hpe_dom_attr(el, "sizes"), dpr);
    if (cand)
        return cand;
    return hpe_dom_attr(el, "src");
}

/**
 * @brief 为一个 `<img>` 选择最终图片源 / Choose the final image source for an `<img>`
 *
 * @param[in] img `<img>` 节点 / The `<img>` node
 * @param[in] viewport_w 视口宽度 / Viewport width
 * @param[in] dpr 设备像素比 / Device pixel ratio
 *
 * @return 选中的 URL，无候选返回 NULL / The chosen URL, or NULL
 */
const char *hpe_html_picture_src(const HpeDomNode *img, int viewport_w, float dpr)
{
    const HpeDomNode *parent = NULL;
    HpeDomNode *s = NULL;
    if (!img)
        return NULL;
    if (viewport_w <= 0)
        viewport_w = g_viewport_w;
    if (dpr <= 0.0f)
        dpr = HPE_PIC_DPR_DEFAULT;
    parent = img->parent;
    if (parent && parent->tag && !strcmp(parent->tag, "picture")) {
        for (s = parent->first_child; s; s = s->next_sibling) {
            const char *cand = NULL;
            if (!s->tag || strcmp(s->tag, "source"))
                continue;
            if (!pic_media(hpe_dom_attr(s, "media"), viewport_w))
                continue;
            cand = pic_from_element(s, dpr);
            if (cand)
                return cand;
        }
    }
    return pic_from_element(img, dpr);
}

/**
 * @brief 记录本轮排版的视口宽 / Record the viewport width for the current layout pass
 *
 * @details 盒树构建阶段尚无 `LayoutCtx`，`<source media>` 与 `w` 描述符需要在此提前
 *          知道视口宽；绘制阶段传入 0 即沿用该值。
 *          Box-tree building runs before `LayoutCtx` exists, so `media` and `w`
 *          descriptors need the viewport width here; passing 0 at paint time
 *          picks this value up.
 *
 * @param[in] w 视口宽（CSS 像素）/ Viewport width in CSS pixels
 */
void hpe_html_picture_set_viewport(int w)
{
    g_viewport_w = w > 0 ? w : 0;
}
