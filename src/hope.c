#include "hope.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/hpe_util.h"
#include "canvas/hpe_canvas.h"
#include "css/hpe_css.h"
#include "css/hpe_css_fontface.h"
#include "dom/hpe_dom.h"
#include "hope_internal.h"
#include "hope_form.h"
#include "hope_details.h"
#include "hope_editable.h"
#include "html/hpe_encoding.h"
#include "html/hpe_html_image_map.h"
#include "html/hpe_html_media.h"
#include "paint/hpe_svg.h"
#include "html/hpe_html.h"
#include "js/hpe_js.h"
#include "js/hpe_js_dom.h"
#include "js/hpe_js_custom.h"
#include "js/hpe_js_selection.h"
#include "js/hpe_js_observer.h"
#include "layout/hpe_layout.h"
#include "paint/hpe_paint.h"
#include "paint/hpe_paint_form.h"
#include "paint/hpe_paint_details.h"
#include "platform/hpe_platform.h"
#include "render/hpe_emoji.h"
#include "render/hpe_image.h"

static void hope_form_hook(void *ud, HpeDomNode *form, int kind);
static void hope_dialog_hook(void *ud, HpeDomNode *dialog, int kind);
static void hope_scroll_hook(void *ud, HpeDomNode *node, int kind, float x, float y);
static void hope_validity_hook(void *ud, HpeDomNode *node, const char *msg);
static float hope_scroll_getter(void *ud, HpeDomNode *node, int axis);
static void hope_canvas_invalidate(void);
static HpeDomNode *find_element_by_id(HpeEngine *engine, const char *id);
static void hope_write_hook(void *ud, const char *text);
static void hope_fullscreen_hook(void *ud, HpeDomNode *node, int kind);
static void hope_sel_get(void *ud, HpeDomNode **anchor, int *anchor_off, HpeDomNode **focus,
                         int *focus_off);
static void hope_sel_set(void *ud, HpeDomNode *anchor, int anchor_off, HpeDomNode *focus,
                         int focus_off);
/* 媒体时钟上一次的动画世界时刻 / Last animation-clock value seen by media playback */
static double g_media_clock = 0.0;
static void hope_sel_clear(void *ud);
static void type_into_by_id(HpeEngine *engine, const char *spec);
static void form_snap_by_id(HpeEngine *engine, const char *id);
static void drag_move(HpeEngine *engine, int x, int y);
/* the engine instance canvas invalidation marks dirty (single-instance API) */
static HpeEngine *g_canvas_engine = NULL;
/* script node currently running; document.write inserts just before it */
static HpeDomNode *g_cur_script = NULL;
/* original inline style of the fullscreen element, restored on exit */
static char *g_fs_style_backup = NULL;

#define HPE_MAX_SCRIPTS 64

/* built-in "blank page" shown when the engine is started without a file */
static const char BLANK_PAGE[] =
    "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>blank</title>"
    "<style>"
    "html,body{margin:0;padding:0;background:#ffffff;}"
    ".hint{margin:0;padding:56px 0 0 0;text-align:center;color:#b3bac4;"
    "font-family:sans-serif;font-size:14px;}"
    "</style></head><body>"
    "<p class=\"hint\">blank page \xE2\x80\x94 "
    "\xE5\x9C\xA8\xE4\xB8\x8A\xE6\x96\xB9\xE5\x9C\xB0\xE5\x9D\x80\xE6\xA0\x8F"
    "\xE8\xBE\x93\xE5\x85\xA5\xE6\x9C\xAC\xE5\x9C\xB0 HTML "
    "\xE6\x96\x87\xE4\xBB\xB6\xE8\xB7\xAF\xE5\xBE\x84\xEF\xBC\x8C"
    "\xE5\x9B\x9E\xE8\xBD\xA6\xE6\x89\x93\xE5\xBC\x80</p>"
    "</body></html>";

static int click_element_by_id(HpeEngine *engine, const char *id);
static void print_text_by_id(HpeEngine *engine, const char *id);
static void clear_target_flags(HpeDomNode *node);
static void hope_focus_hook(void *ud, HpeDomNode *node);
static void hope_layout_hook(void *ud);
static void hope_viewport_hook(void *ud, float *w, float *h, float *sx, float *sy);
static void key_names_of(int vk, int printable, char *key, char *code, size_t n);
static HpeDomNode *node_from_hit(HpeEngine *engine, int x, int y);
static void nav_push(HpeEngine *engine, const char *path);
/* ---------------- stylesheets ---------------- */



/**
 * @brief 查找文档的 `<base href>` / Find the document's `<base href>`
 *
 * @param[in,out] node 开始查找的 DOM 节点，递归其子树 / DOM node to search from, recursing into its subtree
 *
 * @return 首个非空 `href` 的指针（由 DOM 拥有），未找到返回 `NULL` / Pointer to the first non-empty `href` owned by the DOM, `NULL` when none
 *
 * @note 深度优先遍历；按规范首个带非空 href 的 `<base>` 生效 / Depth-first; per spec the first `<base>` with a non-empty href wins
 */
static const char *find_base_href(HpeDomNode *node)
{
    HpeDomNode *child = NULL;
    for (child = node->first_child; child; child = child->next_sibling) {
        if (child->type == HPE_NODE_ELEMENT) {
            const char *base = NULL;
            if (strcmp(child->tag, "base") == 0)
                base = hpe_dom_attr(child, "href");
            if (base && *base)
                return base;
            {
                const char *found = find_base_href(child);
                if (found)
                    return found;
            }
        }
    }
    return NULL;
}

/**
 * @brief 把文档相对地址解析为绝对路径 / Resolve a document-relative reference to an absolute path
 *
 * @param[in,out] engine 引擎实例，提供 `<base href>` / Engine instance, supplies `<base href>`
 * @param[out]    out 接收绝对路径的缓冲区 / Buffer that receives the absolute path
 * @param[in]     out_size 输出缓冲区容量（字节）/ Capacity of the output buffer in bytes
 * @param[in]     dir 文档所在目录 / Directory of the document
 * @param[in]     rel 待解析的相对引用 / Relative reference to resolve
 *
 * @note 存在 `<base href>` 且 `rel` 非绝对时以 base 所在目录为基准，否则用文档目录 / Uses the base href's directory when a base is present and `rel` is not absolute, otherwise the document directory
 */
static void resolve_url(HpeEngine *engine, char *out, size_t out_size, const char *dir,
                        const char *rel)
{
    if (engine->base_href[0] && !hpe_path_is_absolute(rel)) {
        char basedir[HPE_MAX_PATH] = {0};
        hpe_path_dir(engine->base_href, basedir, sizeof(basedir));
        hpe_path_join(out, out_size, basedir, rel);
    } else {
        hpe_path_join(out, out_size, dir, rel);
    }
}

/**
 * @brief 把 rel 属性规范成小写、空格分隔的 token 串 / Normalise a rel attribute into a lowercase space-separated token string
 *
 * @param[in]     rel 待规范的 rel 属性值 / rel attribute value to normalise
 * @param[out]    out 接收规范串的缓冲区 / Buffer that receives the normalised string
 * @param[in]     out_size 输出缓冲区容量（字节）/ Capacity of the output buffer in bytes
 *
 * @note 合并连续空白、去首尾空白并转小写，使 `rel="ICON"` 与 `rel="shortcut icon"` 可预测比较 / Collapses runs of whitespace, trims it and lowercases, so `rel="ICON"` and `rel="shortcut icon"` compare predictably
 */
static void normalize_rel(const char *rel, char *out, size_t out_size)
{
    size_t o = 0;
    int last_space = 1;
    for (; rel && *rel && o + 1 < out_size; rel++) {
        if (hpe_is_space(*rel)) {
            if (!last_space) {
                out[o++] = ' ';
                last_space = 1;
            }
        } else {
            out[o++] = (char)hpe_ascii_lower((unsigned char)*rel);
            last_space = 0;
        }
    }
    while (o > 0 && out[o - 1] == ' ')
        o--;
    out[o] = '\0';
}

/**
 * @brief 判断 rel 串是否含指定 token / Test whether a rel string contains a given token
 *
 * @param[in]     rel 规范化的 rel token 串 / Normalised rel token string
 * @param[in]     token 要查找的 token（不区分大小写）/ Token to look for (case-insensitive)
 *
 * @return 含该 token 返回 1，否则 0 / 1 when the token is present, otherwise 0
 *
 * @note 按空格分词后逐段比较 / Splits on spaces and compares each field
 */
static int rel_has_token(const char *rel, const char *token)
{
    const char *p = rel;
    size_t tl = strlen(token);
    while (*p) {
        while (*p == ' ')
            p++;
        if (hpe_str_ieq_n(p, token, tl) && (p[tl] == ' ' || p[tl] == '\0'))
            return 1;
        while (*p && *p != ' ')
            p++;
    }
    return 0;
}

/**
 * @brief 递归收集 `<style>` 规则与 `<link rel=stylesheet>` 外链样式 / Recursively collect `<style>` rules and `<link rel=stylesheet>` external sheets
 *
 * @param[in,out] engine 引擎实例，规则累加进 `sheet` / Engine instance, rules are appended to `sheet`
 * @param[in,out] node 开始遍历的 DOM 节点 / DOM node to walk from
 * @param[in]     dir 解析外链 href 的基准目录 / Base directory used to resolve external hrefs
 *
 * @note 非 stylesheet 的 `<link>` 记入资源提示表（上限 `HPE_MAX_LINKS`）；外链读取失败打印到 stderr 后跳过 / Non-stylesheet `<link>`s are recorded as resource hints (capped at `HPE_MAX_LINKS`); a failed external read is reported on stderr and skipped
 */
static void collect_styles(HpeEngine *engine, HpeDomNode *node, const char *dir)
{
    HpeDomNode *child = NULL;

    /* rules inside a shadow root join the same stylesheet in this subset;
     * `:host` keeps them distinct from ordinary document rules */
    if (node->shadow_root)
        collect_styles(engine, node->shadow_root, dir);
    for (child = node->first_child; child; child = child->next_sibling) {
        if (child->type != HPE_NODE_ELEMENT)
            continue;

        if (strcmp(child->tag, "style") == 0) {
            HpeDomNode *text = child->first_child;
            if (text && text->type == HPE_NODE_TEXT && text->text)
                hpe_css_parse(&engine->sheet, text->text, strlen(text->text));
        } else if (strcmp(child->tag, "link") == 0) {
            const char *rel = hpe_dom_attr(child, "rel");
            const char *href = hpe_dom_attr(child, "href");
            if (rel && href) {
                if (rel_has_token(rel, "stylesheet")) {
                    char full[HPE_MAX_PATH] = {0};
                    char *css = NULL;
                    resolve_url(engine, full, sizeof(full), dir, href);
                    css = hpe_read_file(full, NULL);
                    if (css) {
                        hpe_css_parse(&engine->sheet, css, strlen(css));
                        hpe_free(css);
                    } else {
                        fprintf(stderr, "hope: cannot open stylesheet %s\n", full);
                    }
                } else if (engine->link_count < HPE_MAX_LINKS) {
                    /* record non-stylesheet resource hints (icon/preload/...) */
                    int idx = engine->link_count++;
                    char tokens[24] = {0};
                    normalize_rel(rel, tokens, sizeof(tokens));
                    snprintf(engine->links[idx].rel, sizeof(engine->links[idx].rel), "%s",
                             tokens);
                    resolve_url(engine, engine->links[idx].href,
                                sizeof(engine->links[idx].href), dir, href);
                }
            }
        }
        collect_styles(engine, child, dir);
    }
}

/* A script can add/remove a <style>/<link> or rewrite a <style>'s text after the
 * first collection. The DOM sink below reports exactly those edits; a later
 * relayout then rebuilds the author rules. The sink fires before the sheet is
 * touched, so it only records "a sheet-affecting change happened" + a signature
 * of the last node involved; the real re-read happens in refresh_styles(). */
static HpeDomNode *g_style_sig = NULL;
static unsigned int g_style_rev = 0;
static int g_style_dirty = 0;

/**
 * @brief 判断节点是否会增删改样式表 / Test whether a node can add, remove or edit the stylesheet
 *
 * @param[in,out] n 待检查的 DOM 节点 / DOM node to inspect
 *
 * @return 是 `<style>`/`<link>` 元素或其文本子节点返回 1，否则 0 / 1 for a `<style>`/`<link>` element or its text child, otherwise 0
 */
static int is_style_host(HpeDomNode *n)
{
    if (!n)
        return 0;
    if (n->type == HPE_NODE_ELEMENT)
        return strcmp(n->tag, "style") == 0 || strcmp(n->tag, "link") == 0;
    if (n->type == HPE_NODE_TEXT && n->parent && n->parent->tag)
        return strcmp(n->parent->tag, "style") == 0;
    return 0;
}

/* ---------------- mutation classification ----------------
 * Every DOM change reports here. Two consumers share the record:
 *   - the author-sheet tracker (a <style>/<link> touched -> re-read the sheet)
 *   - the reflow tracker (how much layout/repaint the change needs)
 * The reflow level only ever ratchets up; flush_mutations() acts on it and
 * then resets. */

/**
 * @brief 按属性位集判定所需重排级别 / Classify the reflow level a property bit set requires
 *
 * @details 保守策略：除非每个变更位都确知为纯绘制，整组声明按 `HPE_REFLOW_LAYOUT` 处理 / Conservative: the whole declaration set is treated as `HPE_REFLOW_LAYOUT` unless every changed bit is known to be paint-only.
 *
 * @param[in]     set 变更涉及的属性位集 / Bit set of the changed properties
 * @param[in]     set2 变更涉及的第二组属性位集 / Second bit set of the changed properties
 *
 * @return 所需重排级别 `HPE_REFLOW_*` / The `HPE_REFLOW_*` level required
 * @retval HPE_REFLOW_LAYOUT 任一变更属性影响几何（盒度量/位置/流/排版）/ A changed property affects geometry (box metrics, position, flow, typography)
 * @retval HPE_REFLOW_PAINT 仅纯视觉属性（颜色/不透明度/阴影）/ Only purely visual properties (colour, opacity, shadow)
 * @retval HPE_REFLOW_NONE 无变更 / Nothing changed
 *
 * @see reflow_for_inline_style reflow_for_attr
 */
static int reflow_for_props(uint64_t set, uint64_t set2, uint64_t set3)
{
    /* geometry: box metrics, position, flow, typography (all change line boxes) */
    const uint64_t geom =
        HPE_PROP_DISPLAY | HPE_PROP_WIDTH | HPE_PROP_HEIGHT | HPE_PROP_MARGIN_TOP |
        HPE_PROP_MARGIN_RIGHT | HPE_PROP_MARGIN_BOTTOM | HPE_PROP_MARGIN_LEFT |
        HPE_PROP_PADDING_TOP | HPE_PROP_PADDING_RIGHT | HPE_PROP_PADDING_BOTTOM |
        HPE_PROP_PADDING_LEFT | HPE_PROP_BORDER_WIDTH | HPE_PROP_FONT_SIZE |
        HPE_PROP_FONT_WEIGHT | HPE_PROP_TEXT_ALIGN | HPE_PROP_LINE_HEIGHT |
        HPE_PROP_WHITE_SPACE | HPE_PROP_FONT_FAMILY | HPE_PROP_POSITION |
        HPE_PROP_INSET_TOP | HPE_PROP_INSET_RIGHT | HPE_PROP_INSET_BOTTOM |
        HPE_PROP_INSET_LEFT | HPE_PROP_Z_INDEX | HPE_PROP_FLOAT | HPE_PROP_CLEAR |
        HPE_PROP_BORDER_RADIUS | HPE_PROP_BORDER_TOP | HPE_PROP_BORDER_RIGHT |
        HPE_PROP_BORDER_BOTTOM | HPE_PROP_BORDER_LEFT | HPE_PROP_FLEX_DIR |
        HPE_PROP_ALIGN_ITEMS | HPE_PROP_JUSTIFY | HPE_PROP_GAP | HPE_PROP_FLEX_GROW |
        HPE_PROP_ALIGN_SELF | HPE_PROP_MIN_WIDTH;
    const uint64_t geom2 = HPE_PROP2_MIN_HEIGHT | HPE_PROP2_MAX_WIDTH | HPE_PROP2_MAX_HEIGHT |
                           HPE_PROP2_BOX_SIZING | HPE_PROP2_OVERFLOW_X | HPE_PROP2_OVERFLOW_Y |
                           HPE_PROP2_VISIBILITY | HPE_PROP2_LETTER_SPACING |
                           HPE_PROP2_WORD_SPACING | HPE_PROP2_TEXT_INDENT |
                           HPE_PROP2_VERTICAL_ALIGN | HPE_PROP2_LIST_STYLE_TYPE |
                           HPE_PROP2_LIST_STYLE_POSITION | HPE_PROP2_BACKGROUND_IMAGE |
                           HPE_PROP2_TRANSFORM |
                           /* `contain` can introduce a formatting context, so it
                            * has to reflow; `isolation` / `will-change` only
                            * change painting and stay in the paint bucket */
                           HPE_PROP2_CONTAIN;
    /* 第三字中改变盒几何/行盒的属性触发布局，其余只重绘 */
    const uint64_t geom3 = HPE_PROP3_OUTLINE | HPE_PROP3_COLUMNS |
                           HPE_PROP3_COLUMN_SPAN | HPE_PROP3_UNICODE_BIDI |
                           HPE_PROP3_TEXT_ORIENTATION | HPE_PROP3_TEXT_COMBINE |
                           HPE_PROP3_FIRST_LINE | HPE_PROP3_FIRST_LETTER;
    if ((set & geom) || (set2 & geom2) || (set3 & geom3))
        return HPE_REFLOW_LAYOUT;
    if (set || set2 || set3)
        return HPE_REFLOW_PAINT;
    return HPE_REFLOW_NONE;
}

/**
 * @brief 比较 style 属性新旧值得出重排级别 / Compare old and new `style` attribute values to get the reflow level
 *
 * @param[in]     old_value 变更前的 style 值，可为 NULL / Previous style value, may be NULL
 * @param[in]     new_value 变更后的 style 值，可为 NULL / New style value, may be NULL
 *
 * @return 所需重排级别 `HPE_REFLOW_*` / The `HPE_REFLOW_*` level required
 *
 * @note 两份解析后的声明位掩码完全一致时返回 `HPE_REFLOW_NONE` / Returns `HPE_REFLOW_NONE` when both parsed declaration sets carry identical bit masks
 *
 * @see reflow_for_props
 */
static int reflow_for_inline_style(const char *old_value, const char *new_value)
{
    HpeStyle a = {0}, b = {0};
    a = hpe_style_default();
    b = hpe_style_default();
    if (old_value)
        hpe_css_parse_declarations(old_value, strlen(old_value), &a);
    if (new_value)
        hpe_css_parse_declarations(new_value, strlen(new_value), &b);
    if (a.set == b.set && a.set2 == b.set2 && a.set3 == b.set3)
        return HPE_REFLOW_NONE;
    return reflow_for_props(a.set ^ b.set, a.set2 ^ b.set2, a.set3 ^ b.set3);
}

/**
 * @brief 判定某属性变更所需的重排级别 / Classify the reflow level an attribute change requires
 *
 * @param[in,out] target 属性所在 DOM 元素 / DOM element the attribute belongs to
 * @param[in]     name 属性名 / Attribute name
 * @param[in]     old_value 变更前的属性值 / Previous attribute value
 *
 * @return 所需重排级别 `HPE_REFLOW_*` / The `HPE_REFLOW_*` level required
 *
 * @note `<svg>` 元素（几何存于属性）与 `class`/`id` 变更按 `HPE_REFLOW_LAYOUT`；`style` 走内联比较；其余属性对本引擎无影响返回 `HPE_REFLOW_NONE` / `<svg>` (geometry lives in its attributes) and `class`/`id` changes yield `HPE_REFLOW_LAYOUT`; `style` goes through the inline comparison; other attributes are inert here and give `HPE_REFLOW_NONE`
 *
 * @see reflow_for_inline_style
 */
static int reflow_for_attr(HpeDomNode *target, const char *name, const char *old_value)
{
    const char *new_value = NULL;
    if (!target || !name)
        return HPE_REFLOW_LAYOUT;
    if (target->type == HPE_NODE_ELEMENT && target->tag && strcmp(target->tag, "svg") == 0)
        return HPE_REFLOW_LAYOUT; /* SVG geometry lives in attributes */
    /* `style` is the only attribute that reaches the cascade; class/id change
     * which rules match; everything else is inert for this engine. */
    if (hpe_str_ieq(name, "style")) {
        new_value = hpe_dom_attr(target, name);
        return reflow_for_inline_style(old_value, new_value);
    }
    if (hpe_str_ieq(name, "class") || hpe_str_ieq(name, "id"))
        return HPE_REFLOW_LAYOUT;
    /* `open` drives <details> child visibility and <dialog> display via the
     * `dialog[open]` UA rule, so it changes geometry. */
    if (hpe_str_ieq(name, "open"))
        return HPE_REFLOW_LAYOUT;
    return HPE_REFLOW_NONE;
}

/**
 * @brief 把待重排级别抬升到 `need` / Ratchet the pending reflow level up to `need`
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     need 要达到的重排级别 `HPE_REFLOW_*` / Reflow level to ratchet up to (`HPE_REFLOW_*`)
 *
 * @note 只抬升不下降；`hpe_engine_flush` 处理后统一清零 / Only ratchets up, never down; `hpe_engine_flush` resets it after acting
 *
 * @see hpe_engine_flush
 */
static void note_reflow(HpeEngine *engine, int need)
{
    if (!engine || need <= engine->reflow_need)
        return;
    engine->reflow_need = need;
}

/**
 * @brief 判断 `anc` 是否为 `node` 自身或其祖先 / Test whether `anc` is `node` itself or one of its ancestors
 *
 * @param[in,out] anc 候选祖先节点 / Candidate ancestor node
 * @param[in,out] node 被检查的节点 / Node being inspected
 *
 * @return 是返回 1，否则 0 / 1 when it is, otherwise 0
 */
static int dom_is_ancestor(HpeDomNode *anc, HpeDomNode *node)
{
    for (; node; node = node->parent)
        if (node == anc)
            return 1;
    return 0;
}

/**
 * @brief 记录需局部重建的盒子树对应的 DOM 节点 / Record the DOM node whose box subtree an incremental rebuild must replace
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in,out] node 变更涉及的 DOM 节点 / DOM node involved in the change
 *
 * @note 只保留最靠近根的外层候选，深入已记录子树内的变更不会缩小作用域；文本节点上溯到元素；无父的分离节点无盒信息被忽略 / Keeps the outermost candidate so a change nested inside an already-recorded subtree does not narrow the scope; a text node walks up to its element; a detached node (no parent) carries no box information and is ignored
 *
 * @see hpe_engine_flush
 */
static void note_reflow_node(HpeEngine *engine, HpeDomNode *node)
{
    if (!engine || !node)
        return;
    if (node->type == HPE_NODE_TEXT)
        node = node->parent;
    while (node && node->type != HPE_NODE_ELEMENT)
        node = node->parent;
    if (!node || node->type != HPE_NODE_ELEMENT || !node->parent)
        return; /* detached: no box to splice against (a full build covers it) */
    if (!engine->reflow_node || dom_is_ancestor(node, engine->reflow_node))
        engine->reflow_node = node;
}

/**
 * @brief DOM 变更汇聚点：分类重排并跟踪样式表编辑 / DOM mutation sink: classify the reflow and track stylesheet edits
 *
 * @param[in,out] ud 宿主回调透传的引擎实例 / Opaque user data, the engine instance
 * @param[in]     kind 变更种类 `HPE_MUT_*` / Mutation kind (`HPE_MUT_*`)
 * @param[in,out] target 变更的目标 DOM 节点 / DOM node the mutation targets
 * @param[in]     name 变更的属性名（`HPE_MUT_ATTR` 时）/ Attribute name (for `HPE_MUT_ATTR`)
 * @param[in]     old_value 变更前的旧值 / Previous value
 * @param[in,out] added 新增的节点 / Added node
 * @param[in,out] removed 被移除的节点 / Removed node
 *
 * @note 触及 `<style>`/`<link>` 会标记样式表脏并强制定界为全量布局（把 `reflow_node` 置空）；`HPE_MUT_CHILD_LIST` 与 `HPE_MUT_TEXT` 记为其父节点的局部重排 / Touching `<style>`/`<link>` marks the sheet dirty and forces an unbounded LAYOUT (clears `reflow_node`); `HPE_MUT_CHILD_LIST` and `HPE_MUT_TEXT` are recorded as a partial reflow of the parent
 *
 * @see refresh_styles hpe_engine_flush
 */
static void style_sink(void *ud, int kind, HpeDomNode *target, const char *name,
                       const char *old_value, HpeDomNode *added, HpeDomNode *removed)
{
    HpeEngine *engine = (HpeEngine *)ud;
    int need = HPE_REFLOW_NONE;

    if (is_style_host(target) || is_style_host(added) || is_style_host(removed)) {
        g_style_dirty = 1;
        if (is_style_host(added))
            g_style_sig = added;
        else if (is_style_host(removed))
            g_style_sig = removed;
        else
            g_style_sig = target;
        g_style_rev++;
        need = HPE_REFLOW_LAYOUT;
    }

    if (kind == HPE_MUT_CHILD_LIST) {
        /* a node entering or leaving the tree moves boxes around its parent;
         * `target` is that parent (the child-list owner) */
        if (added || removed) {
            note_reflow(engine, HPE_REFLOW_LAYOUT);
            note_reflow_node(engine, target);
        }
    } else if (kind == HPE_MUT_ATTR) {
        need = reflow_for_attr(target, name, old_value);
        note_reflow(engine, need);
        if (need == HPE_REFLOW_LAYOUT)
            note_reflow_node(engine, target);
    } else if (kind == HPE_MUT_TEXT) {
        /* a text edit changes a line box's content -> relayout of its parent */
        note_reflow(engine, HPE_REFLOW_LAYOUT);
        note_reflow_node(engine, target);
    }
    if (need)
        note_reflow(engine, need);
    if (engine) {
        engine->mutation_pending = 1;
        /* any <style>/<link> edit changes every box: no partial rebuild possible */
        if (is_style_host(target) || is_style_host(added) || is_style_host(removed))
            engine->reflow_node = NULL;
    }
}

/**
 * @brief `<style>`/`<link>` 变动后重建作者规则 / Rebuild the author rules after a `<style>`/`<link>` change
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @return 重建了样式表返回 1（调用方须重新级联），否则 0 / 1 when the sheet was rebuilt (the caller must re-cascade), otherwise 0
 *
 * @note 从干净表开始：`hpe_css_init` 先追加 UA 规则，再遍历（可能已被脚本编辑的）树收集作者规则；link 提示表重新扫描以免累积 / Starts from a clean sheet: `hpe_css_init` re-adds the user-agent rules, then the (possibly script-edited) tree is walked for author rules; the link hint list is re-scanned so it does not accumulate
 *
 * @see is_style_host collect_styles
 */
static int refresh_styles(HpeEngine *engine)
{
    char dir[HPE_MAX_PATH] = {0};
    if (!g_style_dirty)
        return 0;
    g_style_dirty = 0;

    /* start from a clean sheet: hpe_css_init appends the user agent rules, then
     * collect_styles walks the (possibly edited) tree for the author ones. */
    hpe_font_face_clear();
    hpe_font_face_set_doc_path(engine->path);
    hpe_css_free(&engine->sheet);
    hpe_css_init(&engine->sheet);
    engine->author_rule_base = engine->sheet.rule_count;
    engine->link_count = 0; /* re-scan, so the hint list does not accumulate */
    hpe_path_dir(engine->path ? engine->path : ".", dir, sizeof(dir));
    collect_styles(engine, engine->doc, dir);
    engine->style_sig = g_style_sig;
    engine->style_rev = g_style_rev;
    return 1;
}

/**
 * @brief 按（可能已编辑的）DOM 重算每个盒的样式 / Recompute every box's style from the (possibly edited) DOM
 *
 * @param[in,out] box 起始盒，递归其子树 / Starting box, recursing into its subtree
 * @param[in,out] sheet 用于级联的样式表 / Stylesheet used for the cascade
 * @param[in]     parent 父盒的计算样式，可为 NULL / Parent box's computed style, may be NULL
 *
 * @note 只覆盖样式、不动几何；纯几何编辑因无相应属性而无操作，因而零代价 / Only styles are overwritten, geometry is untouched; a pure-geometry edit is a no-op with no such property, so it pays nothing
 *
 * @see hpe_engine_flush
 */
static void restyle_boxes(HpeBox *box, HpeStylesheet *sheet, const HpeStyle *parent)
{
    HpeBox *child = NULL;
    HpeStyle style = {0};
    HpeStyle child_parent = {0};

    if (!box)
        return;
    if (box->kind == HPE_BOX_TEXT) {
        if (parent) {
            hpe_css_compute(sheet, NULL, parent, &style);
            box->style = style;
        }
        return;
    }
    hpe_css_compute(sheet, box->node, parent, &style);
    box->style = style;
    child_parent = style;
    for (child = box->first_child; child; child = child->next)
        restyle_boxes(child, sheet, &child_parent);
}

/**
 * @brief 执行 LAYOUT 级 flush 的盒树重建 / Rebuild the box tree for a LAYOUT-level flush
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in,out] scope 局部重建的 DOM 作用域，NULL 表示整树重建 / DOM scope for a partial rebuild, NULL for a full rebuild
 *
 * @note 有有效 `scope` 且未设 `HPE_NO_PARTIAL` 时走 `hpe_layout_rebuild` 局部子树重建，否则整树重建；`HOPE_TRACE_REFLOW` 打印走了哪条路径 / Does a partial subtree rebuild via `hpe_layout_rebuild` when a valid `scope` exists and `HPE_NO_PARTIAL` is unset, otherwise a full rebuild; `HOPE_TRACE_REFLOW` traces which path ran
 *
 * @see hpe_engine_flush
 */
static void flush_rebuild_layout(HpeEngine *engine, HpeDomNode *scope)
{
    HpeBox *partial = NULL;

    if (scope && !getenv("HPE_NO_PARTIAL"))
        partial = hpe_layout_rebuild(engine->doc, &engine->sheet, (float)engine->width,
                                     (float)engine->height, engine->root, scope);
    if (partial) {
        if (getenv("HOPE_TRACE_REFLOW"))
            fprintf(stderr, "hope: flush -> LAYOUT (partial)\n");
    } else {
        if (getenv("HOPE_TRACE_REFLOW"))
            fprintf(stderr, "hope: flush -> LAYOUT (full)\n");
        if (engine->root) {
            hpe_layout_free(engine->root);
            engine->root = NULL;
        }
        engine->root = hpe_layout_build(engine->doc, &engine->sheet, (float)engine->width,
                                        (float)engine->height);
    }
    engine->content_height = hpe_layout_content_height(engine->root);
}

/**
 * @brief 把滚动偏移夹到 `[0, content_height - view_height]` / Clamp the scroll offset to `[0, content_height - view_height]`
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @see hpe_engine_scroll_by
 */
static void clamp_scroll(HpeEngine *engine)
{
    float max_scroll =
        HPE_MAX(0.0f, engine->content_height - (float)hpe_engine_view_height(engine));
    if (engine->scroll_y > max_scroll)
        engine->scroll_y = max_scroll;
    if (engine->scroll_y < 0.0f)
        engine->scroll_y = 0.0f;
}

/**
 * @brief 应用自上次以来记录的 DOM 变更 / Apply the DOM mutations recorded since the last call
 *
 * @details 惰性重排策略：LAYOUT 重建受影响的盒子树（作用域无界时整树）；PAINT 重算样式并重绘；NONE 完全跳过渲染。
 *          Lazy policy: LAYOUT rebuilds the affected box subtree (everything when unbounded); PAINT recomputes styles and repaints; NONE skips the render entirely.
 *
 * @param[in,out] engine 引擎实例，NULL 时直接返回 / Engine instance, returns early when NULL
 * @param[in]     force 非零请求全量重建（新加载或缩放）/ Non-zero requests a full rebuild (fresh load or resize)
 *
 * @note `HPE_FORCE_EAGER` 强制走急切全量路径以便与惰性结果对比；处理后清零 `reflow_need`/`reflow_node`/`mutation_pending` 并按需置 `HPE_DIRTY_FULL` / `HPE_FORCE_EAGER` forces the eager full path so the lazy result can be compared; afterwards `reflow_need`/`reflow_node`/`mutation_pending` are cleared and `HPE_DIRTY_FULL` is set as needed
 *
 * @see hpe_engine_relayout flush_rebuild_layout restyle_boxes
 */
void hpe_engine_flush(HpeEngine *engine, int force)
{
    int need = 0;
    HpeDomNode *scope = NULL;

    if (!engine)
        return;
    if (force) {
        need = HPE_REFLOW_LAYOUT;
    } else {
        need = engine->reflow_need;
        scope = engine->reflow_node;
        if (refresh_styles(engine))
            need = HPE_REFLOW_LAYOUT; /* the sheet changed: scope is meaningless */
        /* diagnostic/benchmark aid: force the eager path so the lazy result can
         * be compared against a full rebuild */
        if (getenv("HPE_FORCE_EAGER") && need != HPE_REFLOW_NONE) {
            need = HPE_REFLOW_LAYOUT;
            scope = NULL;
        }
    }
    engine->reflow_need = HPE_REFLOW_NONE;
    engine->reflow_node = NULL;
    engine->mutation_pending = 0;
    if (!engine->doc)
        return;

    hpe_css_set_viewport(&engine->sheet, (float)engine->width,
                         (float)hpe_engine_view_height(engine));

    if (need == HPE_REFLOW_LAYOUT) {
        flush_rebuild_layout(engine, scope);
    } else if (need == HPE_REFLOW_PAINT && engine->root) {
        HpeStyle root_parent = hpe_style_default();
        if (getenv("HOPE_TRACE_REFLOW"))
            fprintf(stderr, "hope: flush -> PAINT (restyle only)\n");
        restyle_boxes(engine->root, &engine->sheet, &root_parent);
    } else {
        if (getenv("HOPE_TRACE_REFLOW"))
            fprintf(stderr, "hope: flush -> NONE\n");
        return; /* nothing changed: leave the existing frame alone */
    }

    clamp_scroll(engine);
    engine->dirty = HPE_DIRTY_FULL;
}

/**
 * @brief 取路径的最后一段 / Get the final path component
 *
 * @param[in]     path 文件路径 / File path
 *
 * @return 末尾的文件名部分，`path` 为 NULL 时返回空串 / The trailing file name, an empty string when `path` is NULL
 *
 * @note 同时识别 `/` 与 `\` 分隔符 / Handles both `/` and `\` separators
 */

static const char *path_basename(const char *path)
{
    const char *base = path;
    const char *p = NULL;
    if (!path)
        return "";
    for (p = path; *p; p++) {
        if (*p == '/' || *p == '\\')
            base = p + 1;
    }
    return base;
}

/**
 * @brief 刷新状态行文本 / Refresh the status-line text
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @note 汇总文件名、尺寸、是否含地址栏、加载/绘制耗时与滚动位置，并在末尾追加粘性加载错误（若有）/ Formats the file name, size, chrome flag, load/paint timings and scroll position, appending the sticky load error when present
 *
 * @see hpe_engine_status
 */
void hpe_engine_refresh_status(HpeEngine *engine)
{
    int n = snprintf(engine->status, sizeof(engine->status),
                     "%s  |  %dx%d%s  |  load %.1f ms  |  paint %.1f ms  |  scroll %.0f/%.0f",
                     engine->path ? path_basename(engine->path) : "(blank page)", engine->width,
                     engine->height, engine->chrome_h > 0 ? " +chrome" : "", engine->load_ms,
                     engine->render_ms, engine->scroll_y,
                     HPE_MAX(0.0f, engine->content_height - (float)hpe_engine_view_height(engine)));
    if (engine->error[0] && n > 0 && n < (int)sizeof(engine->status))
        snprintf(engine->status + n, sizeof(engine->status) - (size_t)n, "  |  ERR: %s",
                 engine->error);
    if (engine->bubble_node) {
        size_t used = strlen(engine->status);
        snprintf(engine->status + used, sizeof(engine->status) - used, "  |  bubble %s",
                 engine->bubble_msg);
    }
}

/**
 * @brief 取页面视口高度（窗口高减地址栏）/ Get the page viewport height (window height minus chrome)
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @return 视口高度（像素），不小于 0；`engine` 为 NULL 时返回 0 / Viewport height in pixels, never below 0; 0 when `engine` is NULL
 */
int hpe_engine_view_height(HpeEngine *engine)
{
    int h = 0;
    if (!engine)
        return 0;
    h = engine->height - engine->chrome_h;
    return h > 0 ? h : 0;
}

/**
 * @brief 递归打印盒树及行/文本段（调试）/ Recursively dump the box tree with lines and runs (debug)
 *
 * @param[in,out] box 起始盒，递归其子树 / Starting box, recursing into its subtree
 * @param[in]     depth 当前缩进层级 / Current indentation depth
 *
 * @note 输出到 stderr；`HOPE_DEBUG` 下由 `load_source` 在加载后调用，供无头诊断 / Writes to stderr; called by `load_source` after a load under `HOPE_DEBUG` for headless diagnostics
 *
 * @see dump_dom
 */
static void dump_boxes(HpeBox *box, int depth)
{
    HpeBox *child = NULL;
    int i = 0;
    for (i = 0; i < depth; i++)
        fprintf(stderr, "  ");
    fprintf(stderr, "%s<%s> bb=(%.0f,%.0f %.0fx%.0f) cb=(%.0f,%.0f %.0fx%.0f) lines=%d fs=%.0f\n",
            box->kind == HPE_BOX_TEXT ? "T" : (box->kind == HPE_BOX_INLINE ? "I" : "B"),
            box->node && box->node->tag ? box->node->tag : "#text", box->border_box.x,
            box->border_box.y, box->border_box.w, box->border_box.h, box->content_box.x,
            box->content_box.y, box->content_box.w, box->content_box.h, box->line_count,
            box->style.font_size);
    for (i = 0; i < box->line_count; i++)
        fprintf(stderr, "        line y=%.0f h=%.0f w=%.0f runs=%d\n", box->lines[i].y,
                box->lines[i].height, box->lines[i].width, box->lines[i].run_count);
    for (i = 0; i < box->line_count; i++) {
        int ri = 0;
        for (ri = 0; ri < box->lines[i].run_count; ri++) {
            HpeTextRun *run = &box->lines[i].runs[ri];
            if (run->atomic)
                fprintf(stderr, "          run x=%.1f w=%.1f <atomic>\n", run->x, run->width);
            else if (run->font)
                fprintf(stderr, "          run x=%.1f w=%.1f \"%.*s\" #%02x%02x%02x\n", run->x,
                        run->width, run->len > HPE_LOG_RUN_MAX ? HPE_LOG_RUN_MAX : run->len, run->text, run->color.r,
                        run->color.g, run->color.b);
        }
    }
    for (child = box->first_child; child; child = child->next)
        dump_boxes(child, depth + 1);
}

/**
 * @brief 收集子树的 `<script>` 元素 / Collect the `<script>` elements of a subtree
 *
 * @param[in,out] node 开始遍历的 DOM 节点 / DOM node to walk from
 * @param[out]    out 接收脚本元素的数组 / Array that receives the script elements
 * @param[in]     max 数组容量上限 / Maximum number of array entries
 * @param[in,out] count 已收集个数 / Number collected so far
 *
 * @note 按文档顺序填充，最多 `max` 个 / Fills in document order, at most `max` entries
 *
 * @see run_scripts
 */

static void collect_script_nodes(HpeDomNode *node, HpeDomNode **out, int max, int *count)
{
    HpeDomNode *child = NULL;
    for (child = node->first_child; child; child = child->next_sibling) {
        if (child->type != HPE_NODE_ELEMENT)
            continue;
        if (strcmp(child->tag, "script") == 0 && *count < max)
            out[(*count)++] = child;
        collect_script_nodes(child, out, max, count);
    }
}

/**
 * @brief 模块加载器：解析说明符并读取模块源码 / Module loader: resolve a specifier and read the module source
 *
 * @param[in,out] ud 宿主透传的基础目录 / Opaque user data, the base directory
 * @param[in]     spec 模块说明符 / Module specifier
 * @param[in]     from_dir 发起导入的模块所在目录，空则用 `ud` / Directory of the importing module, `ud` when empty
 * @param[out]    out_path 接收解析后的模块路径 / Receives the resolved module path
 * @param[out]    out_src 接收模块源码 / Receives the module source
 *
 * @return 加载成功返回 1，否则 0 / 1 when loaded, otherwise 0
 *
 * @note 无扩展名的说明符补 `.js`；裸说明符回退到文档目录；失败时不写出 `out_path` / Appends `.js` to an extension-less specifier; a bare specifier falls back to the document directory; `out_path` is not written on failure
 */
static int hope_module_load(void *ud, const char *spec, const char *from_dir, char **out_path,
                            char **out_src)
{
    char full[1024] = {0};
    const char *base = from_dir && *from_dir ? from_dir : (const char *)ud;
    size_t n = 0;

    if (!spec || !*spec)
        return 0;
    /* bare specifiers fall back to the document directory */
    if (spec[0] == '.' || spec[0] == '/')
        hpe_path_join(full, sizeof(full), base ? base : ".", spec);
    else
        hpe_path_join(full, sizeof(full), base ? base : ".", spec);
    /* allow extension-less specifiers */
    n = strlen(full);
    if (n < 3 || strcmp(full + n - 3, ".js") != 0) {
        if (n + 4 < sizeof(full))
            strcpy(full + n, ".js");
    }
    *out_src = hpe_read_file(full, NULL);
    if (!*out_src)
        return 0;
    *out_path = hpe_strdup(full);
    return 1;
}

/**
 * @brief 读取单个 `<script>` 的源码 / Read one `<script>`'s source
 *
 * @param[in,out] node `<script>` 元素节点 / The `<script>` element node
 * @param[in]     dir 解析 `src` 的基准目录 / Base directory used to resolve `src`
 * @param[out]    is_module 置为非空表示 `type="module"` / Set non-NULL for `type="module"`
 *
 * @return 新分配的缓冲区（须 `hpe_free`），无内容返回 `NULL` / A freshly allocated buffer (free with `hpe_free`), `NULL` when there is nothing
 *
 * @note 有 `src` 时读文件，否则取内联原始文本 / Reads the `src` file when present, otherwise the inline raw text
 */
static char *script_source(HpeDomNode *node, const char *dir, const char **is_module)
{
    const char *src_attr = hpe_dom_attr(node, "src");
    const char *type_attr = hpe_dom_attr(node, "type");

    *is_module = type_attr && strcmp(type_attr, "module") == 0 ? "1" : NULL;
    if (src_attr && *src_attr) {
        char full[1024] = {0};
        char *code = NULL;
        hpe_path_join(full, sizeof(full), dir, src_attr);
        code = hpe_read_file(full, NULL);
        if (!code)
            fprintf(stderr, "hope: cannot open script %s\n", full);
        return code;
    }
    {
        HpeDomNode *text = node->first_child;
        if (text && text->type == HPE_NODE_TEXT && text->text && text->text[0])
            return hpe_strdup(text->text);
    }
    return NULL;
}

/**
 * @brief 在引擎 JS 上下文中求值一个已收集的 `<script>` / Evaluate one already-collected `<script>` in the engine's JS context
 *
 * @param[in,out] engine 引擎实例，提供 `js` / Engine instance, provides `js`
 * @param[in,out] node 要执行的 `<script>` 元素 / The `<script>` element to run
 * @param[in]     dir 脚本所在目录 / Directory of the script
 *
 * @note module 走 `hpe_js_eval_module`，否则 `hpe_js_eval`；错误打印到 stderr 且不中断后续脚本 / Modules go through `hpe_js_eval_module`, otherwise `hpe_js_eval`; an error is printed to stderr and does not stop later scripts
 *
 * @see run_scripts
 */
static void run_one_script(HpeEngine *engine, HpeDomNode *node, const char *dir)
{
    const char *is_module = NULL;
    char errbuf[256] = {0};
    char *code = script_source(node, dir, &is_module);
    int rc = 0;

    if (!code)
        return;
    errbuf[0] = '\0';
    /* an external module's `import.meta.url` is its own file; an inline one
     * reports the document it came from */
    if (is_module) {
        const char *src = hpe_dom_attr(node, "src");
        char full[1024] = {0};
        if (src && *src) {
            hpe_path_join(full, sizeof(full), dir, src);
            hpe_js_set_entry_path(engine->js, full);
        } else {
            hpe_js_set_entry_path(engine->js, engine->path);
        }
    }
    rc = is_module ? hpe_js_eval_module(engine->js, code, dir, errbuf, sizeof(errbuf))
                   : hpe_js_eval(engine->js, code, errbuf, sizeof(errbuf));
    if (rc != 0)
        fprintf(stderr, "hope: script error: %s\n", errbuf);
    hpe_free(code);
}

/**
 * @brief 把 `document.write` 文本解析成 HTML 片段并插到当前脚本节点之前 / Parse `document.write` text as an HTML fragment and insert it before the running script node
 *
 * @param[in,out] ud   引擎实例 / Engine instance
 * @param[in]     text 脚本写入的 HTML 文本 / HTML text written by the script
 *
 * @note 引擎先完整建 DOM 再跑脚本，做不到真正的解析器重入；写入内容在当前脚本位置展开，内含的 `<script>` 不会二次执行。`hpe_dom_insert_before` 不发变更通知，故这里显式抬升重排级别 / The engine builds the whole DOM before running scripts, so true parser re-entry is impossible: written content expands at the running script's position and nested `<script>` elements are not executed. `hpe_dom_insert_before` emits no mutation notice, so the reflow level is raised explicitly here
 *
 * @see run_scripts hpe_html_parse note_reflow
 */
static void hope_write_hook(void *ud, const char *text)
{
    HpeEngine *engine = (HpeEngine *)ud;
    HpeDomNode *parsed = NULL, *src = NULL, *body = NULL, *frag = NULL, *child = NULL;
    if (!engine || !text || !*text)
        return;
    parsed = hpe_html_parse(text, strlen(text));
    src = parsed ? hpe_dom_find_tag(parsed, "body") : NULL;
    body = hpe_dom_find_tag(engine->doc, "body");
    if (!src || !body) {
        if (parsed)
            hpe_dom_free(parsed);
        return;
    }
    frag = hpe_dom_fragment();
    while ((child = src->first_child) != NULL) {
        hpe_dom_detach(child);
        hpe_dom_append(frag, child);
    }
    hpe_dom_insert_before(body, frag, g_cur_script);
    hpe_dom_free(parsed);
    note_reflow(engine, HPE_REFLOW_LAYOUT);
    engine->dirty = HPE_DIRTY_FULL;
}

/**
 * @brief 进入/退出全屏：切换元素的固定定位样式并派发事件 / Enter or leave fullscreen: toggle the element's fixed overlay style and dispatch the event
 *
 * @param[in,out] ud   引擎实例 / Engine instance
 * @param[in]     node 目标元素（退出时为原全屏元素）/ Target element (the previous fullscreen element on exit)
 * @param[in]     kind 0 进入全屏、1 退出全屏 / 0 to enter, 1 to leave
 *
 * @note 采用内联 `position:fixed` + 视口像素尺寸覆盖页面，避免改动布局/绘制模块；原 style 属性保存在 `g_fs_style_backup`，退出时还原。每次切换派发 `fullscreenchange` / Uses inline `position:fixed` with viewport pixel dimensions to cover the page, avoiding changes to layout/paint; the original style is saved in `g_fs_style_backup` and restored on exit. Every transition dispatches `fullscreenchange`
 *
 * @see dm_request_fullscreen dm_exit_fullscreen
 */
static void hope_fullscreen_hook(void *ud, HpeDomNode *node, int kind)
{
    HpeEngine *engine = (HpeEngine *)ud;
    char style[256] = {0};
    const char *old = NULL;
    if (!engine || !node)
        return;
    if (kind == 0) {
        if (g_fs_style_backup) {
            hpe_free(g_fs_style_backup);
            g_fs_style_backup = NULL;
        }
        old = hpe_dom_attr(node, "style");
        if (old && *old)
            g_fs_style_backup = hpe_strdup(old);
        snprintf(style, sizeof(style),
                 "position:fixed;left:0;top:0;width:%dpx;height:%dpx;"
                 "z-index:2147483647;background:#ffffff",
                 engine->width, engine->height);
    } else {
        snprintf(style, sizeof(style), "%s", g_fs_style_backup ? g_fs_style_backup : "");
        if (g_fs_style_backup) {
            hpe_free(g_fs_style_backup);
            g_fs_style_backup = NULL;
        }
    }
    hpe_dom_set_attr(node, "style", style);
    note_reflow(engine, HPE_REFLOW_LAYOUT);
    engine->dirty = HPE_DIRTY_FULL;
    hpe_js_dom_dispatch_self(engine->js, engine->doc, "fullscreenchange", NULL);
}

/**
 * @brief 把 DOM/表单/滚动/canvas 等钩子接入新建的 JS 上下文 / Wire DOM, form, scroll and canvas hooks into the fresh JS context
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @note 在 `hpe_js_dom_install` 之后调用；脚本里的 focus/layout/form/dialog/scroll/canvas/选区操作据此回传引擎 / Called after `hpe_js_dom_install`; script-side focus/layout/form/dialog/scroll/canvas/selection calls route back into the engine through these
 */
static void install_script_hooks(HpeEngine *engine)
{
    static HpeJsSelApi sel_api = {0};
    /* `el.focus()` / `el.blur()` keep `:focus` and relayout in sync */
    hpe_js_dom_set_focus_hook(engine->js, hope_focus_hook, engine);
    /* geometry getters (offsetWidth & friends) force a layout, like browsers */
    hpe_js_dom_set_layout_hook(engine->js, hope_layout_hook, engine);
    /* `getBoundingClientRect` needs the viewport size and scroll offsets */
    hpe_js_dom_set_viewport_hook(engine->js, hope_viewport_hook, engine);
    /* `form.submit()` / `form.reset()` route into the engine form world */
    hpe_js_dom_set_form_hook(hope_form_hook, engine);
    /* `dialog.show()` / `showModal()` / `close()` drive the modal top layer */
    hpe_js_dom_set_dialog_hook(hope_dialog_hook, engine);
    /* scrollTo/scrollBy/scrollIntoView/scrollTop route back into the engine */
    hpe_js_dom_set_scroll_hook(hope_scroll_hook, engine);
    hpe_js_dom_set_scroll_getter(hope_scroll_getter, engine);
    /* reportValidity() failures paint the engine-owned validation bubble */
    hpe_js_dom_set_validity_hook(hope_validity_hook, engine);
    /* 2D canvas drawing marks the frame dirty even without a DOM mutation */
    hpe_canvas_set_invalidate(hope_canvas_invalidate);
    /* document.write / writeln re-enter the parser as an inserted fragment */
    hpe_js_dom_set_write_hook(hope_write_hook, engine);
    /* fullscreen requests swap the element's inline overlay style */
    hpe_js_dom_set_fullscreen_hook(hope_fullscreen_hook, engine);
    sel_api.ud = engine;
    sel_api.get = hope_sel_get;
    sel_api.set = hope_sel_set;
    sel_api.clear = hope_sel_clear;
    hpe_js_sel_set_api(&sel_api);
}

/**
 * @brief 重建 JS 上下文并执行文档内全部脚本 / Rebuild the JS context and run every script in the document
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @note 先销毁旧 JS 上下文；无脚本时不创建上下文直接返回；安装 DOM 绑定与模块加载器后按文档顺序执行（上限 `HPE_MAX_SCRIPTS`）/ Destroys the old JS context first; returns without creating one when there are no scripts; installs the DOM bindings and module loader, then runs them in document order (capped at `HPE_MAX_SCRIPTS`)
 *
 * @see run_one_script collect_script_nodes
 */
static void run_scripts(HpeEngine *engine)
{
    HpeDomNode *scripts[HPE_MAX_SCRIPTS] = {0};
    int count = 0;
    int i = 0;
    char dir[1024] = {0};
    HpeJsModuleLoader loader = {0};

    if (engine->js) {
        hpe_js_observers_reset(engine->js);
        hpe_js_destroy(engine->js);
        engine->js = NULL;
    }
    collect_script_nodes(engine->doc, scripts, HPE_MAX_SCRIPTS, &count);
    if (count == 0)
        return;

    engine->js = hpe_js_create();
    hpe_js_dom_install(engine->js, engine->doc);
    install_script_hooks(engine);

    hpe_path_dir(engine->path ? engine->path : ".", dir, sizeof(dir));
    hpe_js_set_current_dir(engine->js, dir);
    loader.load = hope_module_load;
    loader.ud = dir;
    hpe_js_set_module_loader(engine->js, &loader);

    for (i = 0; i < count; i++) {
        g_cur_script = scripts[i];
        run_one_script(engine, scripts[i], dir);
    }
    g_cur_script = NULL;
    /* the document and its scripts are parsed: fire DOMContentLoaded on the
     * document node (window listeners share it) as browsers do */
    hpe_js_dom_dispatch_self(engine->js, engine->doc, "DOMContentLoaded", NULL);
}

/**
 * @brief 递归打印 DOM 元素与文本节点（调试）/ Recursively dump DOM elements and text nodes (debug)
 *
 * @param[in,out] node 起始 DOM 节点 / Starting DOM node
 * @param[in]     depth 当前缩进层级 / Current indentation depth
 *
 * @note 元素打印标签与 class，文本最多打印 40 字节；输出到 stderr / Elements print their tag and class, text is truncated to 40 bytes; writes to stderr
 *
 * @see dump_boxes
 */

static void dump_dom(HpeDomNode *node, int depth)
{
    HpeDomNode *child = NULL;
    int i = 0;
    for (child = node->first_child; child; child = child->next_sibling) {
        for (i = 0; i < depth; i++)
            fprintf(stderr, "  ");
        if (child->type == HPE_NODE_ELEMENT) {
            const char *cls = hpe_dom_attr(child, "class");
            fprintf(stderr, "<%s%s%s>\n", child->tag, cls ? " class=" : "", cls ? cls : "");
            dump_dom(child, depth + 1);
        } else if (child->type == HPE_NODE_TEXT) {
            int len = child->text ? (int)strlen(child->text) : 0;
            fprintf(stderr, "\"%.40s\" (%d bytes)\n", child->text ? child->text : "", len);
        }
    }
}

/**
 * @brief 急切重排：无条件全量重建盒树 / Eager relayout: unconditionally rebuild the whole box tree
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @note 等价于 `hpe_engine_flush(engine, 1)`；供加载、缩放、悬停、定时器等必须重排的路径使用，惰性策略在 `hpe_engine_flush` / Equivalent to `hpe_engine_flush(engine, 1)`; used by paths that must relayout (load, resize, hover, timers), while the lazy policy lives in `hpe_engine_flush`
 *
 * @see hpe_engine_flush
 */
void hpe_engine_relayout(HpeEngine *engine)
{
    /* the eager entry point (load, resize, hover, timers, dev hooks): it always
     * rebuilds. The lazy policy lives in hpe_engine_flush(), used by the event
     * paths that can prove a mutation is paint-only or absent. */
    hpe_engine_flush(engine, 1);
}

/**
 * @brief 创建引擎实例并初始化像素缓冲 / Create an engine instance and initialise its pixel buffer
 *
 * @param[in]     width 窗口宽度 / Window width
 * @param[in]     height 窗口高度 / Window height
 *
 * @return 新引擎实例 / The new engine instance
 *
 * @note 非正或缺失的宽高分别回退为 800×600 / Non-positive dimensions fall back to 800×600
 *
 * @see hpe_engine_destroy
 */

HpeEngine *hpe_engine_create(int width, int height)
{
    HpeEngine *engine = (HpeEngine *)hpe_calloc(1, sizeof(HpeEngine));
    engine->width = width > 0 ? width : HPE_VIEWPORT_W;
    engine->height = height > 0 ? height : HPE_VIEWPORT_H;
    engine->page_cursor = HPE_CURSOR_DEFAULT;
    engine->caret_key = -1;
    engine->chrome_hover_btn = -1;
    engine->tab_count = 1; /* the start document lives in tab 0 */
    engine->tabs[0].used = 1;
    hpe_anim_install(engine); /* register the post-cascade animation hook */
    g_canvas_engine = engine;
    hpe_pixmap_init(&engine->pm, engine->width, engine->height);
    snprintf(engine->status, sizeof(engine->status), "hope: ready");
    return engine;
}

/**
 * @brief 销毁引擎并释放全部资源 / Destroy the engine and release all resources
 *
 * @param[in,out] engine 引擎实例，NULL 时直接返回 / Engine instance, returns early when NULL
 *
 * @note 释放盒树、DOM、样式表、像素缓冲与 JS 上下文，并关闭字体子系统 / Frees the box tree, DOM, stylesheet, pixel buffer and JS context, and shuts the font subsystem down
 *
 * @see hpe_engine_create
 */
void hpe_engine_destroy(HpeEngine *engine)
{
    if (!engine)
        return;
    hpe_dom_clear_mutation_sinks();
    hpe_canvas_shutdown();
    g_canvas_engine = NULL;
    if (engine->root)
        hpe_layout_free(engine->root);
    if (engine->doc)
        hpe_dom_free(engine->doc);
    hpe_css_free(&engine->sheet);
    hpe_pixmap_free(&engine->pm);
    if (engine->js) {
        hpe_js_observers_reset(engine->js);
        hpe_js_destroy(engine->js);
        engine->js = NULL;
    }
    if (g_fs_style_backup) {
        hpe_free(g_fs_style_backup);
        g_fs_style_backup = NULL;
    }
    if (engine->path)
        hpe_free(engine->path);
    hpe_image_shutdown();
    hpe_font_shutdown();
    hpe_emoji_shutdown();
    hpe_sel_shutdown(engine);
    hpe_anim_shutdown(engine);
    hpe_form_shutdown(engine);
    hpe_free(engine);
}

/**
 * @brief 拆掉上一份文档的全部产物，准备重新加载 / Tear down everything the previous document produced, ready for a new load
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     path 新文档路径，NULL 表示空白页 / New document path, NULL for the blank page
 *
 * @note 释放旧路径/盒树/DOM 并重建样式表（含 `hpe_css_init` 的 UA 规则）；`path` 为 NULL 时清空路径 / Frees the old path, box tree and DOM and rebuilds the sheet (with the user-agent rules from `hpe_css_init`); a NULL `path` clears the path
 *
 * @see load_source
 */
static void reset_document(HpeEngine *engine, const char *path)
{
    /* strdup first: on reload `path` is `engine->path` itself, so freeing the
     * old one before copying would read freed memory */
    char *copy = path ? hpe_strdup(path) : NULL;
    if (engine->path) {
        hpe_free(engine->path);
        engine->path = NULL;
    }
    engine->path = copy;
    if (engine->root) {
        hpe_layout_free(engine->root);
        engine->root = NULL;
    }
    if (engine->doc) {
        hpe_dom_free(engine->doc);
        engine->doc = NULL;
    }
    hpe_font_face_clear();
    hpe_css_free(&engine->sheet);
    hpe_css_init(&engine->sheet); /* user agent styles */
    /* the old DOM is about to be freed: drop the selection that references it */
    hpe_sel_reset(engine);
    /* the old DOM goes with it: zero the animation clock and its node states */
    hpe_anim_reset(engine);
    /* media states point into the old DOM: drop them with the document */
    hpe_media_reset();
    hpe_custom_reset();
    g_media_clock = 0.0;
    /* drop the form editing state and the value snapshot it holds */
    if (engine->form_value0) {
        hpe_free(engine->form_value0);
        engine->form_value0 = NULL;
    }
    engine->form_focus = NULL;
    engine->form_caret = 0;
    /* a modal <dialog> belongs to the old document */
    hpe_dialog_set_modal(NULL);
    /* canvas surfaces belong to the old document's DOM nodes */
    hpe_canvas_shutdown();
}

/**
 * @brief `form.submit()` / `form.reset()` 的引擎侧回调 / Engine-side callback for `form.submit()` / `form.reset()`
 *
 * @param[in,out] ud 引擎实例 / Engine instance
 * @param[in,out] form 目标 form 元素 / The target form element
 * @param[in]     kind 0 = `submit`（绕过事件跳转 `action`），1 = `reset`（恢复默认值）/ 0 = `submit` (navigate to `action` bypassing events), 1 = `reset` (restore defaults)
 */
static void hope_form_hook(void *ud, HpeDomNode *form, int kind)
{
    HpeEngine *engine = (HpeEngine *)ud;
    const char *action = NULL;

    if (!engine || !form)
        return;
    if (kind == 0) {
        action = hpe_dom_attr(form, "action");
        if (action && *action)
            hpe_engine_load_file(engine, action);
    } else if (kind == 1) {
        hpe_form_reset(engine->doc, form);
    }
}

/**
 * @brief 2D canvas 绘制后的重绘通知 / Repaint notification after 2D canvas drawing
 */
static void hope_canvas_invalidate(void)
{
    if (g_canvas_engine)
        g_canvas_engine->dirty = HPE_DIRTY_FULL;
}

/**
 * @brief `<dialog>` show/showModal/close 的引擎侧实现 / Engine-side behaviour for `<dialog>` show/showModal/close
 *
 * @param[in,out] ud 引擎实例 / Engine instance
 * @param[in,out] dialog 目标 `<dialog>` / The target `<dialog>`
 * @param[in]     kind 0 = show（非模态），1 = showModal（模态），2 = close / 0 = show, 1 = showModal, 2 = close
 *
 * @note 模态状态由 `hpe_dialog_set_modal` 记录，绘制层据此画遮罩；close 派发 `close` 事件 / Modal state is tracked by `hpe_dialog_set_modal` for the backdrop; close fires a `close` event
 */
static void hope_dialog_hook(void *ud, HpeDomNode *dialog, int kind)
{
    HpeEngine *engine = (HpeEngine *)ud;
    HpeJsEventInit init = {0};

    if (!engine || !dialog)
        return;
    if (kind == 2) {
        if (hpe_dialog_modal() == dialog)
            hpe_dialog_set_modal(NULL);
        if (engine->js) {
            memset(&init, 0, sizeof(init));
            hpe_js_dom_dispatch_ex(engine->js, dialog, "close", &init);
        }
    } else {
        hpe_dialog_set_modal(kind == 1 ? dialog : NULL);
    }
    engine->dirty = HPE_DIRTY_FULL;
}
/* ---------------- scroll API (v0.28) ---------------- */



/**
 * @brief 在盒树中查找 DOM 节点对应的盒 / Find the box generated for a DOM node
 */
static HpeBox *hope_box_for_node(HpeBox *root, const HpeDomNode *node)
{
    while (root) {
        HpeBox *hit = NULL;
        if (root->node == node)
            return root;
        if (root->first_child) {
            hit = hope_box_for_node(root->first_child, node);
            if (hit)
                return hit;
        }
        root = root->next;
    }
    return NULL;
}

/**
 * @brief 接收 JS 的校验失败报告并显示气泡 / Receive a JS validity failure and show its bubble
 *
 * @param[in,out] ud   引擎实例 / Engine instance
 * @param[in]     node 未通过约束的控件 / Control that failed its constraints
 * @param[in]     msg  校验提示文本 / Validation message
 *
 * @note 以动画时钟计时，重复报告会刷新到期时刻 / Timed by the animation clock; a repeated report refreshes the expiry
 */
static void hope_validity_hook(void *ud, HpeDomNode *node, const char *msg)
{
    HpeEngine *engine = (HpeEngine *)ud;
    if (!engine || !node || !msg)
        return;
    engine->bubble_node = node;
    snprintf(engine->bubble_msg, sizeof(engine->bubble_msg), "%s", msg);
    engine->bubble_until = engine->anim.clock + HPE_BUBBLE_SECS;
    engine->dirty = HPE_DIRTY_FULL;
}

/**
 * @brief 立即关闭校验气泡 / Dismiss the validation bubble immediately
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 */
static void hope_bubble_dismiss(HpeEngine *engine)
{
    if (!engine || !engine->bubble_node)
        return;
    engine->bubble_node = NULL;
    engine->bubble_msg[0] = '\0';
    engine->dirty = HPE_DIRTY_FULL;
}

/**
 * @brief 推进校验气泡的到期计时 / Advance the validation bubble's expiry timer
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @return 气泡在本 tick 消失返回 1，否则 0 / 1 when the bubble expired this tick, otherwise 0
 */
static int hope_bubble_tick(HpeEngine *engine)
{
    if (engine->bubble_node && engine->anim.clock >= engine->bubble_until) {
        hope_bubble_dismiss(engine);
        return 1;
    }
    return 0;
}

/**
 * @brief 为当前帧设置校验气泡的绘制锚点 / Prepare the validation-bubble anchor for this frame
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @note 把页面坐标换算为设备坐标；节点已移除时顺手关闭气泡 / Converts page coordinates to device coordinates and dismisses the bubble if its node is gone
 */
static void hope_bubble_prepare_paint(HpeEngine *engine)
{
    HpeBox *box = NULL;
    HpeRect anchor = {0};
    if (!engine->bubble_node) {
        hpe_paint_form_set_validity_bubble(NULL, NULL);
        return;
    }
    box = hope_box_for_node(engine->root, engine->bubble_node);
    if (!box) {
        hope_bubble_dismiss(engine);
        hpe_paint_form_set_validity_bubble(NULL, NULL);
        return;
    }
    anchor = box->border_box;
    if (box->style.position != HPE_POS_FIXED)
        anchor.y -= engine->scroll_y;
    anchor.y += (float)engine->chrome_h;
    hpe_paint_form_set_validity_bubble(&anchor, engine->bubble_msg);
}

/**
 * @brief 找最近的 scroll-snap 目标位置 / Find the nearest scroll-snap target offset
 *
 * @param[in] engine 引擎 / Engine
 * @param[in] y 期望滚动位置 / Desired scroll offset
 *
 * @return 吸附后的位置 / Snapped offset
 *
 * @note 只在根元素声明 `scroll-snap-type: y/block/both` 时生效；子孙带
 *       `scroll-snap-align` 的盒按 start/end/center 吸附 / Only applies when the
 *       root declares a vertical snap type; descendants with `scroll-snap-align`
 *       snap their start, end or centre to the viewport
 */
static float hope_snap_scroll(HpeEngine *engine, float y)
{
    HpeBox *box = NULL;
    float best = y, best_d = 0, view_h = 0;
    int found = 0;
    if (!engine || !engine->root)
        return y;
    if (!(engine->root->style.scroll_snap_type == 2 ||
          engine->root->style.scroll_snap_type == 3 ||
          engine->root->style.scroll_snap_type == 5))
        return y;
    view_h = (float)hpe_engine_view_height(engine);
    for (box = engine->root->first_child; box; box = box->next) {
        float cand = 0;
        float d = 0;
        int align = box->style.scroll_snap_align;
        if (!align)
            continue;
        if (align & 1)
            cand = box->border_box.y;
        else if (align & 2)
            cand = box->border_box.y + box->border_box.h - view_h;
        else
            cand = box->border_box.y + box->border_box.h * 0.5f - view_h * 0.5f;
        d = cand > y ? cand - y : y - cand;
        if (!found || d < best_d) {
            best = cand;
            best_d = d;
            found = 1;
        }
    }
    return found ? best : y;
}

/**
 * @brief 设置页面滚动偏移并派发 scroll 事件 / Set the page scroll offset and dispatch a scroll event
 */
static void hope_page_scroll_to(HpeEngine *engine, float y)
{
    float before = engine->scroll_y;
    engine->scroll_y = hope_snap_scroll(engine, y);
    clamp_scroll(engine);
    engine->scroll_y = floorf(engine->scroll_y + 0.5f);
    if (engine->scroll_y == before)
        return;
    if (engine->dirty == HPE_DIRTY_NONE)
        engine->dirty = HPE_DIRTY_SCROLL;
    hpe_engine_refresh_status(engine);
    hpe_engine_scroll_event(engine, NULL);
}

/* smooth scrolling (`scroll-behavior: smooth`, 批次 H). The engine's animation
 * clock drives the animation, so HOPE_TEST_ANIM_STEP keeps headless dumps
 * deterministic; the duration is a fixed UA choice, Chrome-style. */
#define HPE_SMOOTH_SCROLL_SECS 0.5

/* the instant element setter, defined with the scroll hooks below */
static void hope_element_scroll_set(HpeEngine *engine, HpeDomNode *node, float value);

/**
 * @brief 判断根元素是否声明了 scroll-behavior: smooth / Whether the root element declares scroll-behavior: smooth
 */
static int page_scroll_smooth(HpeEngine *engine)
{
    return engine->root && engine->root->style.scroll_behavior == 1;
}

/**
 * @brief ease-in-out 三次缓动 / Cubic ease-in-out curve
 *
 * @param[in] t 归一化进度 0..1 / Normalised progress 0..1
 *
 * @return 缓动后的进度 / The eased progress
 */
static float smooth_ease(float t)
{
    if (t < 0.5f)
        return 4.0f * t * t * t;
    return 1.0f - 4.0f * (1.0f - t) * (1.0f - t) * (1.0f - t);
}

/**
 * @brief 启动一次页面平滑滚动 / Start one animated page scroll
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     target 目标偏移（启动时夹取）/ Target offset (snapped on start)
 */
static void hope_smooth_start_page(HpeEngine *engine, float target)
{
    engine->ss_page_active = 1;
    engine->ss_page_from = engine->scroll_y;
    engine->ss_page_target = target;
    engine->ss_page_start = engine->anim.clock;
}

/**
 * @brief 启动一次元素容器平滑滚动 / Start one animated element-container scroll
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     box 滚动容器 / The scroll container
 * @param[in]     target 目标偏移 / Target offset
 */
static void hope_smooth_start_elem(HpeEngine *engine, HpeBox *box, float target)
{
    engine->ss_elem = box;
    engine->ss_elem_from = box->scroll_y;
    engine->ss_elem_target = target;
    engine->ss_elem_start = engine->anim.clock;
}

/**
 * @brief 推进在途的平滑滚动 / Advance any in-flight smooth scroll
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @return 仍有滚动在途返回 1（页面需要继续重绘），否则 0 / 1 while a scroll is still in flight, otherwise 0
 *
 * @note 页面与元素容器两条动画独立推进；进度达到 1 时写入精确目标值收尾；动画期间
 *       用户滚轮会直接改写偏移并在轮路径上取消动画 /
 *       The page and the element animation advance independently; progress 1 writes the
 *       exact target; a user wheel cancels the animation on its path
 */
static int hope_smooth_tick(HpeEngine *engine)
{
    int active = 0;
    float t = 0.0f;
    if (engine->ss_page_active) {
        t = (float)((engine->anim.clock - engine->ss_page_start) / HPE_SMOOTH_SCROLL_SECS);
        if (t >= 1.0f) {
            engine->ss_page_active = 0;
            hope_page_scroll_to(engine, engine->ss_page_target);
        } else if (t > 0.0f) {
            hope_page_scroll_to(engine, engine->ss_page_from +
                                (engine->ss_page_target - engine->ss_page_from) * smooth_ease(t));
            active = 1;
        } else {
            active = 1;
        }
    }
    if (engine->ss_elem) {
        t = (float)((engine->anim.clock - engine->ss_elem_start) / HPE_SMOOTH_SCROLL_SECS);
        if (t >= 1.0f) {
            HpeDomNode *node = engine->ss_elem->node;
            engine->ss_elem = NULL;
            hope_element_scroll_set(engine, node, engine->ss_elem_target);
        } else if (t > 0.0f) {
            hope_element_scroll_set(engine, engine->ss_elem->node,
                                    engine->ss_elem_from +
                                    (engine->ss_elem_target - engine->ss_elem_from) *
                                    smooth_ease(t));
            active = 1;
        } else {
            active = 1;
        }
    }
    return active;
}

/**
 * @brief 立即设置元素滚动容器的垂直偏移 / Set an element scroll container's vertical offset instantly
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     node 容器节点 / The container's node
 * @param[in]     value 目标偏移 / Target offset
 *
 * @note 平滑滚动动画的逐帧写入也走这里，因此不会递归触发动画 / The smooth-scroll animation
 *       writes each frame through here too, so it never re-triggers itself
 */
static void hope_element_scroll_set(HpeEngine *engine, HpeDomNode *node, float value)
{
    HpeBox *box = hope_box_for_node(engine->root, node);
    float before = 0;
    if (!box || !box->is_scroll_container)
        return;
    if (value < 0.0f)
        value = 0.0f;
    if (value > box->scroll_max)
        value = box->scroll_max;
    value = floorf(value + 0.5f);
    before = box->scroll_y;
    box->scroll_y = value;
    if (box->scroll_y == before)
        return;
    engine->dirty = HPE_DIRTY_FULL;
    hpe_engine_scroll_event(engine, node);
}

/**
 * @brief 设置元素滚动容器的垂直偏移（尊重 scroll-behavior）/ Set an element scroll container's vertical offset, honouring scroll-behavior
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     node 容器节点 / The container's node
 * @param[in]     value 目标偏移 / Target offset
 *
 * @note 容器声明 `scroll-behavior: smooth` 时改为启动一段动画；已有动画在途则重新起跳 /
 *       With `scroll-behavior: smooth` on the container this starts an animation instead;
 *       a new request restarts from the current offset
 */
static void hope_element_scroll_to(HpeEngine *engine, HpeDomNode *node, float value)
{
    HpeBox *box = hope_box_for_node(engine->root, node);
    if (!box || !box->is_scroll_container)
        return;
    if (box->style.scroll_behavior == 1 && value != box->scroll_y) {
        hope_smooth_start_elem(engine, box, value);
        return;
    }
    hope_element_scroll_set(engine, node, value);
}

/**
 * @brief 把元素滚入视口 / Scroll an element into view
 */
static void hope_scroll_into_view(HpeEngine *engine, HpeDomNode *node)
{
    HpeBox *box = hope_box_for_node(engine->root, node);
    float view_h = 0, top = 0, bottom = 0;
    float target = -1.0f;
    if (!box)
        return;
    view_h = (float)hpe_engine_view_height(engine);
    top = box->border_box.y;
    bottom = top + box->border_box.h;
    if (top < engine->scroll_y)
        target = top;
    else if (bottom > engine->scroll_y + view_h)
        target = bottom - view_h;
    if (target < 0.0f)
        return;
    if (page_scroll_smooth(engine))
        hope_smooth_start_page(engine, target);
    else
        hope_page_scroll_to(engine, target);
}

/**
 * @brief JS 滚动 API 回传引擎的入口 / Entry point for JS scroll API calls into the engine
 */
static void hope_scroll_hook(void *ud, HpeDomNode *node, int kind, float x, float y)
{
    HpeEngine *engine = (HpeEngine *)ud;
    float target = 0.0f;
    if (!engine)
        return;
    switch (kind) {
    case 0: /* scrollTo */
        target = y;
        break;
    case 1: /* scrollBy */
        target = engine->scroll_y + y;
        break;
    case 2: /* scrollIntoView */
        hope_scroll_into_view(engine, node);
        return;
    case 3: /* element.scrollTop = y */
        hope_element_scroll_to(engine, node, y);
        return;
    case 4: /* element.scrollLeft = x (no horizontal scroll containers yet) */
        HPE_UNUSED(x);
        return;
    default:
        return;
    }
    /* scrollTo / scrollBy animate only when the root declares smooth behavior */
    if (page_scroll_smooth(engine) && target != engine->scroll_y)
        hope_smooth_start_page(engine, target);
    else
        hope_page_scroll_to(engine, target);
}

/**
 * @brief JS 读取滚动偏移的引擎回调 / Engine callback for JS scroll offset reads
 */
static float hope_scroll_getter(void *ud, HpeDomNode *node, int axis)
{
    HpeEngine *engine = (HpeEngine *)ud;
    HpeBox *box = NULL;
    if (!engine)
        return 0.0f;
    if (!node)
        return axis == 1 ? engine->scroll_y : 0.0f;
    box = hope_box_for_node(engine->root, node);
    if (box && box->is_scroll_container && axis == 1)
        return box->scroll_y;
    return 0.0f;
}

/**
 * @brief 把引擎页面选区读给 JS Selection / Read the engine's page selection for JS
 */
static void hope_sel_get(void *ud, HpeDomNode **anchor, int *anchor_off, HpeDomNode **focus,
                         int *focus_off)
{
    HpeEngine *engine = (HpeEngine *)ud;
    if (!engine)
        return;
    *anchor = engine->sel_anchor.node;
    *anchor_off = engine->sel_anchor.off;
    *focus = engine->sel_focus.node;
    *focus_off = engine->sel_focus.off;
}

/**
 * @brief 把 JS Selection 写回引擎页面选区 / Write a JS selection back into the engine
 */
static void hope_sel_set(void *ud, HpeDomNode *anchor, int anchor_off, HpeDomNode *focus,
                         int focus_off)
{
    HpeEngine *engine = (HpeEngine *)ud;
    if (!engine)
        return;
    engine->sel_anchor.node = anchor;
    engine->sel_anchor.off = anchor_off;
    engine->sel_focus.node = focus;
    engine->sel_focus.off = focus_off;
    engine->dirty = HPE_DIRTY_FULL;
}

/**
 * @brief 清空引擎页面选区 / Clear the engine's page selection
 */
static void hope_sel_clear(void *ud)
{
    HpeEngine *engine = (HpeEngine *)ud;
    if (engine) {
        hpe_sel_clear(engine);
        engine->dirty = HPE_DIRTY_FULL;
    }
}

/**
 * @brief 解码原始字节、解析 DOM 并解析 `<base href>` / Decode the raw bytes, parse the DOM and resolve `<base href>`
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in,out] src 原始字节缓冲，函数接管并释放 / Raw byte buffer; ownership is taken and freed
 * @param[in]     size 缓冲区字节数 / Number of bytes in the buffer
 * @param[in]     path 文档路径，供相对引用重定基 / Document path, used to rebase relative references
 *
 * @note 按 BOM / `<meta charset>` / UTF-8 校验探测编码并转成 UTF-8 再解析；在收集作者样式前解析 base href，使相对引用正确重定基 / Detects the charset (BOM / `<meta charset>` / UTF-8 validation), decodes to UTF-8 before parsing, and resolves base href before author styles are collected so relative references rebase correctly
 *
 * @see reset_document install_styles
 */
static void parse_document(HpeEngine *engine, char *src, size_t size, const char *path)
{
    char dir[HPE_MAX_PATH] = {0};
    char *utf8 = NULL;
    size_t declen = 0;
    HpeDocEncoding enc = HPE_ENC_UTF8;
    int from_meta = 0;
    const char *base = NULL;

    utf8 = hpe_html_decode(src, size, &declen, &enc, &from_meta);
    hpe_free(src);
    snprintf(engine->doc_encoding, sizeof(engine->doc_encoding), "%s", hpe_encoding_name(enc));
    engine->meta_charset = from_meta;
    engine->link_count = 0;
    engine->base_href[0] = '\0';

    engine->doc = hpe_html_parse(utf8, declen);
    hpe_free(utf8);

    hpe_path_dir(path ? path : ".", dir, sizeof(dir));
    base = find_base_href(engine->doc);
    if (base) {
        if (hpe_path_is_absolute(base))
            snprintf(engine->base_href, sizeof(engine->base_href), "%s", base);
        else
            hpe_path_join(engine->base_href, sizeof(engine->base_href), dir, base);
    }
    /* the image module resolves `src` / `url()` against this directory; a
     * `<base href>` rebases relative references exactly like `resolve_url` */
    if (engine->base_href[0])
        hpe_path_dir(engine->base_href, dir, sizeof(dir));
    hpe_image_set_base_dir(dir);
}

/**
 * @brief 收集作者规则并安装 DOM 变更汇聚点 / Collect the author rules and install the DOM mutation sink
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     path 文档路径，用于解析外链 / Document path, used to resolve external links
 *
 * @note 记录 `author_rule_base` 与样式签名，并注册 `style_sink`，使脚本后续对 `<style>`/`<link>` 的改动保持同步 / Records `author_rule_base` and the style signature, and registers `style_sink` so later `<style>`/`<link>` edits by page scripts stay in sync
 *
 * @see collect_styles style_sink
 */
static void install_styles(HpeEngine *engine, const char *path)
{
    char dir[HPE_MAX_PATH] = {0};

    hpe_font_face_set_doc_path(path);
    hpe_path_dir(path ? path : ".", dir, sizeof(dir));
    collect_styles(engine, engine->doc, dir);
    engine->author_rule_base = engine->sheet.rule_count;
    engine->style_sig = NULL;
    engine->style_rev = g_style_rev;
    g_style_dirty = 0;
    g_style_sig = NULL;
    hpe_dom_add_mutation_sink(style_sink, engine);
}

/**
 * @brief `HOPE_DEBUG` 下转储 DOM 与前若干条级联规则 / Under `HOPE_DEBUG`, dump the DOM and the first few cascade rules
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @note 未设置 `HOPE_DEBUG` 时直接返回；最多打印 40 条规则 / Returns immediately when `HOPE_DEBUG` is unset; at most 40 rules are printed
 *
 * @see dump_dom
 */
static void debug_dump_document(HpeEngine *engine)
{
    int ri = 0;
    if (!getenv("HOPE_DEBUG"))
        return;
    dump_dom(engine->doc, 0);
    fprintf(stderr, "hope: %d css rules after UA+author\n", engine->sheet.rule_count);
    for (ri = 0; ri < engine->sheet.rule_count && ri < HPE_DEBUG_RULE_MAX; ri++) {
        HpeRule *r = &engine->sheet.rules[ri];
        int si = 0, di = 0;
        fprintf(stderr, "  rule %d: %d selectors, %d decls, spec=%d\n", ri, r->selector_count,
                r->decl_count, r->selector_count ? r->selectors[0].specificity : -1);
        for (si = 0; si < r->selector_count; si++) {
            HpeSelector *s = &r->selectors[si];
            int pi = 0;
            fprintf(stderr, "    sel:");
            for (pi = 0; pi < s->count; pi++) {
                HpeCompound *c = &s->parts[pi];
                fprintf(stderr, " [%s%s%s cls=%d]", c->tag ? c->tag : "*", c->id ? "#" : "",
                        c->id ? c->id : "", c->class_count);
                if (c->class_count)
                    fprintf(stderr, "(.%s)", c->classes[0]);
            }
            fprintf(stderr, "\n");
        }
        for (di = 0; di < r->decl_count; di++)
            fprintf(stderr, "    decl set=0x%llx font=%.1f\n",
                    (unsigned long long)r->decls[di].set, r->decls[di].font_size);
    }
}

/**
 * @brief 运行 `HOPE_TEST_*` 合成事件测试钩子 / Run the `HOPE_TEST_*` synthetic-event test hooks
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @note 读取环境变量：`HOPE_TEST_CLICK`（按 id 点击）、`HOPE_TEST_CLICK_AT`（`x,y;x,y` 按坐标点击）、`HOPE_TEST_HOVER`（`x,y` 悬停）、`HOPE_TEST_WAIT`（在给定秒数内跑 tick）、`HOPE_TEST_TICKS`（精确泵 N 个 tick，配 `HOPE_TEST_ANIM_STEP` 得到确定性动画时钟）、`HOPE_TEST_TEXT`（按 id 打印文本）、`HOPE_TEST_ANIM_SNAPSHOT`（按 id 打印动画后的计算值）；在排版后调用一次，供无头 `--dump` 验证交互页与动画 / Reads env vars: `HOPE_TEST_CLICK` (click by id), `HOPE_TEST_HOVER` (`x,y` hover), `HOPE_TEST_WAIT` (tick for the given seconds), `HOPE_TEST_TICKS` (pump exactly N ticks; pair with `HOPE_TEST_ANIM_STEP` for a deterministic animation clock), `HOPE_TEST_TEXT` (print text by id), `HOPE_TEST_ANIM_SNAPSHOT` (print the post-animation computed values by id); runs once after layout so headless `--dump` can verify interactive pages and animations
 *
 * @see click_element_by_id print_text_by_id
 */
/**
 * @brief 测试钩子：合成一次 Pointer Events 序列 / Test hook: synthesise a pointer-event sequence
 */
static void test_hook_pointer(HpeEngine *engine)
{
    const char *spec = getenv("HOPE_TEST_POINTER");
    int x = 0, y = 0;
    if (!spec || sscanf(spec, "%d,%d", &x, &y) < 2)
        return;
    hpe_engine_pointer_event(engine, x, y, 0, 0, 1, 1, "mouse", 0);
    /* the move/up land outside the target: only setPointerCapture can route
     * them back, which is exactly what the assertion page checks */
    hpe_engine_pointer_event(engine, x + HPE_TEST_OFFSET, y + HPE_TEST_OFFSET, 2, 0, 1, 1, "mouse", 0);
    hpe_engine_pointer_event(engine, x + HPE_TEST_OFFSET, y + HPE_TEST_OFFSET, 1, 0, 0, 1, "mouse", 0);
    hpe_engine_pointer_event(engine, x, y, 3, 0, 0, 1, "mouse", 0);
    hpe_engine_pointer_event(engine, x, y, 4, 0, 0, 1, "mouse", 0);
}

/**
 * @brief 测试钩子：合成可取消的 contextmenu / Test hook: synthesise a cancelable contextmenu
 */
static void test_hook_contextmenu(HpeEngine *engine)
{
    const char *spec = getenv("HOPE_TEST_CONTEXTMENU");
    int x = 0, y = 0, button = 2;
    if (!spec || sscanf(spec, "%d,%d,%d", &x, &y, &button) < 2)
        return;
    hpe_engine_contextmenu(engine, x, y, button, 0, NULL);
}

/**
 * @brief 测试钩子：合成带完整增量字段的 wheel / Test hook: synthesise a wheel with all delta fields
 */
static void test_hook_wheel_ex(HpeEngine *engine)
{
    const char *spec = getenv("HOPE_TEST_WHEEL_EX");
    int x = 0, y = 0, dx = 0, dy = 0, dz = 0, mode = 0;
    if (!spec || sscanf(spec, "%d,%d,%d,%d,%d,%d", &x, &y, &dx, &dy, &dz, &mode) < 6)
        return;
    hpe_engine_wheel_event_ex(engine, x, y, dx, dy, dz, mode, 0);
}

/**
 * @brief 测试钩子：在已聚焦的正文控件上做一次输入法组合 / Test hook: compose IME on the focused control
 */
static void test_hook_body_ime(HpeEngine *engine)
{
    const char *text = getenv("HOPE_TEST_BODY_IME");
    if (!text || !*text)
        return;
    hpe_engine_ime_compose(engine, "nihao");
    hpe_engine_ime_compose(engine, text);
    hpe_engine_ime_commit(engine, text);
}

/**
 * @brief 测试钩子：走真实鼠标路径触发页面内拖放 / Test hook: drive an in-page drag through the mouse path
 */
static void test_hook_drag(HpeEngine *engine)
{
    const char *spec = getenv("HOPE_TEST_DRAG");
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    if (!spec || sscanf(spec, "%d,%d,%d,%d", &x0, &y0, &x1, &y1) < 4)
        return;
    hpe_engine_mouse_event(engine, x0, y0, 0, 1);
    hpe_engine_mouse_move(engine, x1, y1);
    hpe_engine_mouse_event(engine, x1, y1, 0, 0);
}

/**
 * @brief 测试钩子：模拟本地文件拖入 / Test hook: simulate a local file drop
 */
static void test_hook_drop_files(HpeEngine *engine)
{
    const char *spec = getenv("HOPE_TEST_DROP_FILES");
    const char *paths[1] = {0};
    char path[512] = {0};
    int x = 0, y = 0;
    if (!spec || sscanf(spec, "%d,%d,%511s", &x, &y, path) < 3)
        return;
    paths[0] = path;
    hpe_engine_drop_files(engine, x, y, paths, 1);
}

/**
 * @brief 派发 Task #8 的输入事件钩子 / Dispatch the Task #8 input-event hooks
 */
static void test_hook_task8(HpeEngine *engine)
{
    test_hook_pointer(engine);
    test_hook_contextmenu(engine);
    test_hook_wheel_ex(engine);
    test_hook_body_ime(engine);
    test_hook_drag(engine);
    test_hook_drop_files(engine);
}

/**
 * @brief 无头测试：按窗口坐标依次点击 / Headless hook: click a list of window coordinates
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     spec `x,y;x,y...` 坐标列表 / Semicolon-separated `x,y` pairs
 *
 * @note 走真实命中路径，因此客户端图像映射与 SVG 图形会像真实点击那样解析 /
 *       Uses the real hit-test path so image maps and SVG shapes resolve as on a real click
 *
 * @see run_test_hooks
 */
static void test_click_at_hook(HpeEngine *engine, const char *spec)
{
    char pts[512] = {0};
    char *tok = NULL;
    if (!spec || !*spec)
        return;
    snprintf(pts, sizeof(pts), "%s", spec);
    for (tok = strtok(pts, ";"); tok; tok = strtok(NULL, ";")) {
        int px = 0, py = 0;
        if (sscanf(tok, "%d,%d", &px, &py) == 2) {
            hpe_engine_mouse_event_mods(engine, px, py, 0, 1, 0);
            hpe_engine_mouse_event_mods(engine, px, py, 0, 0, 0);
        }
    }
}

/**
 * @brief 无头测试：按 id 列表依次点击 / Headless hook: click a list of ids
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     spec 分号分隔的 id 列表 / Semicolon-separated ids
 *
 * @see click_element_by_id
 */
static void test_click_ids_hook(HpeEngine *engine, const char *spec)
{
    char ids[512] = {0};
    char *tok = NULL;
    if (!spec || !*spec)
        return;
    snprintf(ids, sizeof(ids), "%s", spec);
    for (tok = strtok(ids, ";"); tok; tok = strtok(NULL, ";"))
        click_element_by_id(engine, tok);
}

/**
 * @brief 无头测试：聚焦可编辑元素并键入文本 / Headless hook: focus an editable and type
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     spec `id:text` 输入描述 / `id:text` input description
 *
 * @note `\b` 表示退格一个码点 / `\b` erases one code point
 *
 * @see run_test_hooks
 */
static void test_edit_hook(HpeEngine *engine, const char *spec)
{
    char buf[512] = {0};
    char *colon = NULL, *p = NULL;
    HpeDomNode *target = NULL;
    if (!spec || !*spec)
        return;
    snprintf(buf, sizeof(buf), "%s", spec);
    colon = strchr(buf, ':');
    if (!colon)
        return;
    *colon = '\0';
    target = find_element_by_id(engine, buf);
    if (!target || !hpe_editable_is(target))
        return;
    hpe_engine_set_focus(engine, target);
    for (p = colon + 1; *p; ) {
        uint32_t cp = 0;
        int adv = 0;
        if (!strncmp(p, "\\b", 2)) {
            hpe_engine_key_event(engine, HPE_KEY_BACKSPACE, 0, 0, 0, 0);
            p += 2;
            continue;
        }
        adv = hpe_utf8_next(p, &cp);
        if (adv <= 0)
            break;
        hpe_engine_key_event(engine, 0, (int)cp, 0, 0, 0);
        p += adv;
    }
}

/**
 * @brief 无头测试：按 tick 数或等待秒数推进时间 / Headless hook: advance time by ticks or seconds
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     ticks 精确 tick 数字符串 / Exact tick count string
 * @param[in]     wait 等待秒数字符串 / Wait duration in seconds as a string
 *
 * @note 与 `HOPE_TEST_ANIM_STEP` 配合得到确定性的动画时间 / Pairs with `HOPE_TEST_ANIM_STEP` for deterministic animation time
 *
 * @see hpe_engine_tick
 */
static void test_timing_hook(HpeEngine *engine, const char *ticks, const char *wait)
{
    if (ticks && *ticks) {
        int n = atoi(ticks);
        int i = 0;
        for (i = 0; i < n; i++)
            hpe_engine_tick(engine);
    }
    if (wait && *wait) {
        double w = atof(wait);
        double t0 = hpe_time_seconds();
        while (hpe_time_seconds() - t0 < w)
            hpe_engine_tick(engine);
    }
}

/**
 * @brief 运行 `HOPE_TEST_*` 合成事件测试钩子 / Run the `HOPE_TEST_*` synthetic-event test hooks
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @note 读取环境变量：`HOPE_TEST_CLICK`（按 id 点击）、`HOPE_TEST_CLICK_AT`（`x,y;x,y` 按坐标点击）、`HOPE_TEST_EDIT`（可编辑输入）、`HOPE_TEST_HOVER`（`x,y` 悬停）、`HOPE_TEST_TICKS`/`HOPE_TEST_WAIT`（推进时间）、`HOPE_TEST_TEXT`（按 id 打印文本）；排版后调用一次，供无头 `--dump` 验证交互页 / Reads the `HOPE_TEST_*` env vars; runs once after layout so headless `--dump` can verify interactive pages
 *
 * @see click_element_by_id print_text_by_id
 */
static void run_test_hooks(HpeEngine *engine)
{
    const char *test_click = getenv("HOPE_TEST_CLICK");
    const char *test_click_at = getenv("HOPE_TEST_CLICK_AT");
    const char *test_edit = getenv("HOPE_TEST_EDIT");
    const char *test_hover = getenv("HOPE_TEST_HOVER");
    const char *test_wait = getenv("HOPE_TEST_WAIT");
    const char *test_text = getenv("HOPE_TEST_TEXT");
    const char *test_ticks = getenv("HOPE_TEST_TICKS");
    const char *test_anim_snap = getenv("HOPE_TEST_ANIM_SNAPSHOT");
    const char *test_form_type = getenv("HOPE_TEST_FORM_TYPE");
    const char *test_form_snap = getenv("HOPE_TEST_FORM_SNAP");

    test_click_ids_hook(engine, test_click);
    test_click_at_hook(engine, test_click_at);
    test_edit_hook(engine, test_edit);
    if (test_form_type && *test_form_type)
        type_into_by_id(engine, test_form_type);
    /* page listeners are installed by now, so synthesised input reaches them
     * before HOPE_TEST_WAIT drains the timers and snapshots results */
    test_hook_task8(engine);
    if (test_hover && *test_hover) {
        int hx = 0, hy = 0;
        if (sscanf(test_hover, "%d,%d", &hx, &hy) == 2)
            hpe_engine_mouse_move(engine, hx, hy);
    }
    test_timing_hook(engine, test_ticks, test_wait);
    if (test_text && *test_text)
        print_text_by_id(engine, test_text);
    if (test_anim_snap && *test_anim_snap)
        hpe_anim_snapshot_dump(engine, test_anim_snap);
    if (test_form_snap && *test_form_snap)
        form_snap_by_id(engine, test_form_snap);
}

/**
 * @brief 共享加载流水线 / Shared load pipeline
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in,out] src 原始字节缓冲，函数接管并释放 / Raw byte buffer; ownership is taken and freed
 * @param[in]     size 缓冲区字节数 / Number of bytes in the buffer
 * @param[in]     path 文档路径，NULL 表示内置空白页 / Document path, NULL for the built-in blank page
 *
 * @return 排版出盒树返回 1，否则 0 / 1 when a box tree was produced, otherwise 0
 *
 * @note 清错、重置、解析、收集样式，先排版一次（供脚本读取 `clientWidth`/`clientHeight`），跑脚本后再排版一次，最后跑测试钩子；记录加载耗时并刷新状态 / Clears the error, resets, parses and collects styles, lays out once (so scripts can read `clientWidth`/`clientHeight`), runs the scripts and lays out again, then runs the test hooks; records the load time and refreshes the status
 *
 * @see parse_document run_scripts
 */
static int load_source(HpeEngine *engine, char *src, size_t size, const char *path)
{
    double t0 = hpe_time_seconds();

    engine->error[0] = '\0'; /* a new document clears the previous load error */
    /* a new document is about to replace the old one: give page scripts a
     * beforeunload chance while the previous JS context is still alive */
    if (engine->js && engine->doc)
        hpe_js_dom_dispatch_self(engine->js, engine->doc, "beforeunload", NULL);
    reset_document(engine, path);
    parse_document(engine, src, size, path);
    install_styles(engine, path);
    debug_dump_document(engine);

    engine->scroll_y = 0.0f;
    /* a fresh document cancels any smooth scroll left over from the old one */
    engine->ss_page_active = 0;
    engine->ss_elem = NULL;
    /* a fresh document also drops any validation bubble from the old one */
    hope_bubble_dismiss(engine);
    /* form fixup: default-value snapshots + button label injection, before the
     * first layout so buttons render their labels */
    hpe_form_install(engine);
    /* lay out once before running page scripts: they read clientWidth /
     * clientHeight (which force a layout in browsers) to size their output.
     * The second layout below picks up whatever the script changed. */
    hpe_engine_relayout(engine);
    run_scripts(engine);
    hpe_engine_relayout(engine);
    run_test_hooks(engine);

    if (getenv("HOPE_DEBUG") && engine->root)
        dump_boxes(engine->root, 0);
    engine->load_ms = (hpe_time_seconds() - t0) * HPE_SEC_TO_MS;
    hpe_engine_refresh_status(engine);
    return engine->root != NULL;
}

/**
 * @brief 加载并排版一个 HTML 文件 / Load and lay out an HTML file
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     path 要加载的文件路径 / Path of the file to load
 *
 * @return 加载成功返回 1，否则 0 / 1 when loaded, otherwise 0
 * @retval     1 已读取并排版 / The file was read and laid out
 * @retval     0 `engine`/`path` 为 NULL 或文件无法打开（错误写入状态行）/ `engine` or `path` is NULL, or the file could not be opened (the error is stored in the status line)
 *
 * @note 启用地址栏时把绝对路径写入地址栏 / Writes the absolute path into the address bar when chrome is enabled
 *
 * @see load_source hpe_engine_reload
 */
int hpe_engine_load_file(HpeEngine *engine, const char *path)
{
    char *src = NULL;
    char *keep = NULL; /* `path` may alias `engine->path`, which reset_document frees */
    size_t size = 0;
    char abs[2048] = {0};

    if (!engine || !path)
        return 0;
    keep = hpe_strdup(path);
    if (!keep)
        return 0;

    src = hpe_read_file(keep, &size);
    if (!src) {
        snprintf(engine->error, sizeof(engine->error), "cannot open %s", keep);
        snprintf(engine->status, sizeof(engine->status), "hope: cannot open %s", keep);
        hpe_free(keep);
        return 0;
    }
    if (!load_source(engine, src, size, keep)) {
        hpe_free(keep);
        return 0;
    }
    if (engine->chrome_h > 0) {
        hpe_path_absolute(abs, sizeof(abs), keep);
        hpe_chrome_set_text(engine, abs);
        nav_push(engine, abs);
    }
    hpe_free(keep);
    return 1;
}

/**
 * @brief 加载内置空白页 / Load the built-in blank page
 *
 * @param[in,out] engine 引擎实例，NULL 时返回 0 / Engine instance, returns 0 when NULL
 *
 * @return 加载成功返回 1，否则 0 / 1 when loaded, otherwise 0
 *
 * @note 无文件参数启动时使用；启用地址栏时清空地址并失焦 / Used when the engine starts without a file argument; clears and blurs the address bar when chrome is enabled
 *
 * @see hpe_engine_load_file
 */
int hpe_engine_load_blank(HpeEngine *engine)
{
    char *src = NULL;
    if (!engine)
        return 0;
    src = hpe_strdup(BLANK_PAGE);
    if (!src)
        return 0;
    if (!load_source(engine, src, strlen(BLANK_PAGE), NULL))
        return 0;
    if (engine->chrome_h > 0) {
        hpe_chrome_set_text(engine, "");
        engine->addr_focus = 0;
        engine->ime_comp_len = 0;
        nav_push(engine, NULL);
    }
    return 1;
}

/**
 * @brief 把一次成功加载推入历史栈 / Push one successful load onto the navigation history
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     path 刚加载的绝对路径，NULL 表示内置空白页 / The absolute path just loaded, NULL for the built-in blank page
 *
 * @note 重放历史（`nav_suppress`）时不推入；新导航会截断 `nav_pos` 之后的前进尾巴；同样的连续路径不重复推入；栈满时丢弃最旧一项 / Nothing is pushed while replaying history (`nav_suppress`); a fresh navigation truncates the forward tail past `nav_pos`; a repeated consecutive path is not pushed twice; the oldest entry is dropped when the ring is full
 *
 * @see hpe_engine_back hpe_engine_forward
 */
static void nav_push(HpeEngine *engine, const char *path)
{
    const char *abs = path ? path : "";
    if (engine->nav_suppress)
        return;
    if (engine->nav_count > 0 && !strcmp(engine->nav[engine->nav_pos], abs))
        return; /* same page: reload must not grow the history */
    if (engine->nav_pos + 1 < engine->nav_count)
        engine->nav_count = engine->nav_pos + 1; /* drop the forward tail */
    if (engine->nav_count >= HPE_NAV_MAX) {
        int i = 0;
        for (i = 1; i < HPE_NAV_MAX; i++)
            memcpy(engine->nav[i - 1], engine->nav[i], HPE_MAX_PATH);
        engine->nav_count = HPE_NAV_MAX - 1;
        engine->nav_pos = engine->nav_count - 1;
    }
    if (engine->nav_count == 0)
        engine->nav_pos = 0;
    else
        engine->nav_pos = engine->nav_count;
    snprintf(engine->nav[engine->nav_pos], HPE_MAX_PATH, "%s", abs);
    engine->nav_count = engine->nav_pos + 1;
}

/**
 * @brief 重放历史栈中的某一项 / Replay one entry of the navigation history
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     pos 目标历史下标 / Target history index
 *
 * @return 加载成功返回 1，否则 0 / 1 when the entry loaded, otherwise 0
 *
 * @note 置 `nav_suppress` 使加载路径不再推入历史，随后恢复 / Sets `nav_suppress` so the load path does not push again, then restores it
 *
 * @see nav_push hpe_engine_back
 */
static int nav_replay(HpeEngine *engine, int pos)
{
    int ok = 0;
    if (pos < 0 || pos >= engine->nav_count)
        return 0;
    engine->nav_pos = pos;
    engine->nav_suppress = 1;
    if (engine->nav[pos][0])
        ok = hpe_engine_load_file(engine, engine->nav[pos]);
    else
        ok = hpe_engine_load_blank(engine);
    engine->nav_suppress = 0;
    if (ok)
        engine->dirty = HPE_DIRTY_FULL;
    return ok;
}

/**
 * @brief 回退到上一历史项 / Go back to the previous history entry
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @return 发生了导航返回 1，否则 0 / 1 when a navigation happened, otherwise 0
 *
 * @note 历史位置已在首项时什么都不做 / Does nothing when the history position is already at the first entry
 *
 * @see hpe_engine_forward
 */
int hpe_engine_back(HpeEngine *engine)
{
    if (!engine || engine->nav_pos <= 0)
        return 0;
    return nav_replay(engine, engine->nav_pos - 1);
}

/**
 * @brief 前进到下一历史项 / Go forward to the next history entry
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @return 发生了导航返回 1，否则 0 / 1 when a navigation happened, otherwise 0
 *
 * @note 历史位置已在末项时什么都不做 / Does nothing when the history position is already at the last entry
 *
 * @see hpe_engine_back
 */
int hpe_engine_forward(HpeEngine *engine)
{
    if (!engine || engine->nav_pos + 1 >= engine->nav_count)
        return 0;
    return nav_replay(engine, engine->nav_pos + 1);
}
/* ---------------- tabs ---------------- */



/**
 * @brief 取当前打开的标签数 / Get the number of open tabs
 *
 * @param[in]     engine 引擎实例 / Engine instance
 *
 * @return 标签数，`engine` 为 NULL 时返回 0 / Tab count, 0 when `engine` is NULL
 */
int hpe_engine_tab_count(HpeEngine *engine)
{
    return engine ? engine->tab_count : 0;
}

/**
 * @brief 取当前活动标签下标 / Get the active tab's index
 *
 * @param[in]     engine 引擎实例 / Engine instance
 *
 * @return 活动标签下标，`engine` 为 NULL 时返回 -1 / Active tab index, -1 when `engine` is NULL
 */
int hpe_engine_tab_active(HpeEngine *engine)
{
    return engine ? engine->tab_active : -1;
}

/**
 * @brief 把活动标签的实时状态写回标签槽 / Write the active tab's live state back into its slot
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @note 实时导航环就是活动标签的历史；切换前保存路径/历史/滚动 / The live navigation ring IS the active tab's history; path, history and scroll are saved before a switch
 */
static void tab_save_active(HpeEngine *engine)
{
    HpeTab *t = &engine->tabs[engine->tab_active];
    t->used = 1;
    snprintf(t->path, sizeof(t->path), "%s", engine->path ? engine->path : "");
    memcpy(t->nav, engine->nav, sizeof(t->nav));
    t->nav_count = engine->nav_count;
    t->nav_pos = engine->nav_pos;
    t->scroll_y = engine->scroll_y;
}

/**
 * @brief 从标签槽恢复实时导航状态并重载文档 / Restore the live navigation state from a tab slot and reload its document
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     t 目标标签槽 / The target tab slot
 *
 * @return 加载成功返回 1，否则 0 / 1 when the document loaded, otherwise 0
 *
 * @note 以 `nav_suppress` 重载（切换不是导航），随后恢复该标签的滚动偏移 / Reloads with `nav_suppress` (a switch is not a navigation), then restores the tab's scroll offset
 */
static int tab_restore(HpeEngine *engine, const HpeTab *t)
{
    int ok = 0;
    memcpy(engine->nav, t->nav, sizeof(engine->nav));
    engine->nav_count = t->nav_count;
    engine->nav_pos = t->nav_pos;
    engine->nav_suppress = 1;
    if (t->path[0])
        ok = hpe_engine_load_file(engine, t->path);
    else
        ok = hpe_engine_load_blank(engine);
    engine->nav_suppress = 0;
    engine->scroll_y = t->scroll_y;
    clamp_scroll(engine);
    hpe_sel_reset(engine);
    engine->dirty = HPE_DIRTY_FULL;
    return ok;
}

/**
 * @brief 新建一个空白标签并切换过去 / Open a new blank tab and switch to it
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @return 成功返回 1，已达上限返回 0 / 1 on success, 0 when the tab limit is reached
 *
 * @note 先保存当前标签状态，再以空白页初始化新标签的导航环 / Saves the current tab's state first, then initialises the new tab's navigation ring with a blank page
 */
int hpe_engine_tab_new(HpeEngine *engine)
{
    HpeTab *t = NULL;
    if (!engine || engine->tab_count >= HPE_TAB_MAX)
        return 0;
    tab_save_active(engine);
    engine->tab_active = engine->tab_count++;
    t = &engine->tabs[engine->tab_active];
    memset(t, 0, sizeof(*t));
    t->used = 1;
    engine->nav_count = 0;
    engine->nav_pos = 0;
    hpe_engine_load_blank(engine); /* pushes the blank entry into the fresh ring */
    engine->dirty = HPE_DIRTY_FULL;
    return 1;
}

/**
 * @brief 关闭指定下标的标签 / Close the tab at the given index
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     index 待关闭标签的下标 / Index of the tab to close
 *
 * @return 成功返回 1，下标非法返回 0 / 1 on success, 0 for an invalid index
 *
 * @note 关闭最后一个标签会重置为空白页而不是关闭 / Closing the last tab resets it to the blank page instead
 *
 * @see hpe_engine_tab_new hpe_engine_tab_switch
 */
int hpe_engine_tab_close(HpeEngine *engine, int index)
{
    HpeTab *t = NULL;
    int i = 0;
    if (!engine || index < 0 || index >= engine->tab_count)
        return 0;
    if (engine->tab_count == 1) {
        /* the last tab resets to a fresh blank page instead of closing */
        engine->nav_count = 0;
        engine->nav_pos = 0;
        hpe_engine_load_blank(engine);
        engine->dirty = HPE_DIRTY_FULL;
        return 1;
    }
    tab_save_active(engine);
    for (i = index; i < engine->tab_count - 1; i++)
        engine->tabs[i] = engine->tabs[i + 1];
    engine->tab_count--;
    if (engine->tab_active > index)
        engine->tab_active--;
    else if (engine->tab_active >= engine->tab_count)
        engine->tab_active = engine->tab_count - 1;
    t = &engine->tabs[engine->tab_active];
    tab_restore(engine, t);
    return 1;
}

/**
 * @brief 切换到指定下标的标签 / Switch to the tab at the given index
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     index 目标标签下标 / Index of the target tab
 *
 * @return 成功返回 1；下标非法或已是当前标签返回 0 / 1 on success, 0 for an invalid index or the already-active tab
 *
 * @note 切换会保存当前标签的路径/历史/滚动，重载目标标签的文档并恢复其滚动 / Switching saves the current tab's path/history/scroll, reloads the target document and restores its scroll
 *
 * @see hpe_engine_tab_close
 */
int hpe_engine_tab_switch(HpeEngine *engine, int index)
{
    if (!engine || index < 0 || index >= engine->tab_count || index == engine->tab_active)
        return 0;
    tab_save_active(engine);
    engine->tab_active = index;
    return tab_restore(engine, &engine->tabs[index]);
}

/**
 * @brief 重新加载当前文档 / Reload the current document
 *
 * @param[in,out] engine 引擎实例，NULL 时返回 0 / Engine instance, returns 0 when NULL
 *
 * @return 加载成功返回 1，否则 0 / 1 when reloaded, otherwise 0
 *
 * @note 无路径时加载内置空白页 / Loads the built-in blank page when there is no path
 *
 * @see hpe_engine_load_file hpe_engine_load_blank
 */
int hpe_engine_reload(HpeEngine *engine)
{
    if (!engine)
        return 0;
    if (!engine->path)
        return hpe_engine_load_blank(engine);
    return hpe_engine_load_file(engine, engine->path);
}

/**
 * @brief 调整窗口与像素缓冲尺寸并重排 / Resize the window and pixel buffer and relayout
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     width 新的窗口宽度 / New window width
 * @param[in]     height 新的窗口高度 / New window height
 *
 * @note 宽高非正或与当前完全一致时直接返回；否则重设缓冲、重排并刷新状态 / Returns early for non-positive or unchanged dimensions; otherwise resizes the buffer, relayouts and refreshes the status
 *
 * @see hpe_engine_relayout
 */
void hpe_engine_resize(HpeEngine *engine, int width, int height)
{
    if (!engine || width <= 0 || height <= 0)
        return;
    if (width == engine->width && height == engine->height)
        return;
    engine->width = width;
    engine->height = height;
    hpe_pixmap_resize(&engine->pm, width, height);
    hpe_engine_relayout(engine);
    hpe_engine_refresh_status(engine);
}

/**
 * @brief 按行滚动页面 / Scroll the page by a number of lines
 *
 * @param[in,out] engine 引擎实例，NULL 时直接返回 / Engine instance, returns early when NULL
 * @param[in]     lines 滚动的行数，可正可负 / Number of lines to scroll, may be negative
 *
 * @note 一行等于 `HPE_SCROLL_LINE_PX` 像素；夹到合法范围后取整到整像素，使损伤矩形路径与全量重绘逐字节一致；仅在未脏时置 `HPE_DIRTY_SCROLL` / One line is `HPE_SCROLL_LINE_PX` pixels; the offset is clamped then snapped to whole pixels so the damage-rect path stays byte-identical to a full repaint; only sets `HPE_DIRTY_SCROLL` when not already dirty
 *
 * @see hpe_engine_scroll_offset clamp_scroll
 */
void hpe_engine_scroll_by(HpeEngine *engine, float lines)
{
    float max_scroll = 0;
    if (!engine)
        return;
    engine->ss_page_active = 0; /* a user scroll cancels the smooth animation */
    max_scroll =
        HPE_MAX(0.0f, engine->content_height - (float)hpe_engine_view_height(engine));
    engine->scroll_y += lines * HPE_SCROLL_LINE_PX;
    if (engine->scroll_y < 0.0f)
        engine->scroll_y = 0.0f;
    if (engine->scroll_y > max_scroll)
        engine->scroll_y = max_scroll;
    /* the renderer is pixel-based: snapping the offset to whole pixels keeps the
     * damage-rect path byte-identical to a full repaint at any scroll position
     * (an un-snapped 204.4px offset would round differently per path) */
    engine->scroll_y = floorf(engine->scroll_y + 0.5f);
    if (engine->dirty == HPE_DIRTY_NONE)
        engine->dirty = HPE_DIRTY_SCROLL;
    hpe_engine_refresh_status(engine);
}

/**
 * @brief 在给定视口坐标处找最深的可滚动元素 / Find the deepest scrollable element at a viewport coordinate
 *
 * @details 沿盒树下行，保留「滚动范围大于 0 且指针落在其边框盒内」的最深元素；
 *          子元素的坐标已含祖先容器的滚动偏移，因此沿途把 `elem_scroll` 累加进去再比较。
 *          Walks the box tree keeping the deepest element with a positive scroll range that contains the point; because a descendant's coordinates already include its ancestors' scroll offsets, `elem_scroll` accumulates as the walk descends.
 *
 * @param[in]     box 当前盒 / Current box
 * @param[in]     x 视口 x / Viewport x
 * @param[in]     y_vp 视口 y（不含页面滚动）/ Viewport y without the page scroll
 * @param[in]     page_scroll 页面滚动偏移 / Page scroll offset
 * @param[in]     elem_scroll 祖先容器的累计滚动偏移 / Accumulated element scroll of the ancestors
 * @param[in,out] best 目前找到的最深滚动容器 / Deepest scroll container found so far
 *
 * @return 更新后的最深滚动容器 / The updated deepest scroll container
 *
 * @see hpe_engine_wheel_scroll
 */
static HpeBox *find_scroll_container(HpeBox *box, float x, float y_vp, float page_scroll,
                                     float elem_scroll, HpeBox *best)
{
    HpeBox *child = NULL;
    float ytest = 0;
    if (!box)
        return best;
    ytest = box->style.position == HPE_POS_FIXED ? y_vp + elem_scroll : y_vp + page_scroll;
    if (x < box->border_box.x || ytest < box->border_box.y ||
        x > box->border_box.x + box->border_box.w ||
        ytest > box->border_box.y + box->border_box.h)
        return best;
    if (box->is_scroll_container && box->scroll_max > 0.0f)
        best = box;
    for (child = box->first_child; child; child = child->next)
        best = find_scroll_container(child, x, y_vp, page_scroll, elem_scroll + box->scroll_y,
                                     best);
    return best;
}

/**
 * @brief 把滚轮事件投递给指针处的滚动容器 / Deliver a wheel event to the scroll container under the pointer
 *
 * @details 指针落在可滚动元素（`overflow:scroll`/`auto` 且内容溢出）上时滚动该元素，
 *          未被消费的行数继续冒泡给整页，模拟浏览器的滚动链。元素滚动发生在被裁剪的
 *          子树内部，损伤矩形路径只能整体平移页面，无法表示它，所以一旦元素偏移发生
 *          实际变化就强制一次全量重绘。
 *          When the pointer is over a scrollable element the element scrolls and the
 *          remaining lines bubble to the page, mirroring browser scroll chaining. An element
 *          scroll happens inside a clipped subtree, which the damage-rect path (a whole-page
 *          shift) cannot represent, so a full repaint is forced whenever the offset moved.
 *
 * @param[in,out] engine 引擎实例，NULL 或无盒树时返回 0 / Engine instance; 0 when NULL or without a box tree
 * @param[in]     x 视口 x（窗口坐标，含浏览器外框）/ Viewport x in window coordinates, chrome included
 * @param[in]     y 视口 y（窗口坐标，含浏览器外框）/ Viewport y in window coordinates, chrome included
 * @param[in]     lines 滚动的行数，正为下滚 / Lines to scroll, positive scrolls down
 *
 * @return 有元素消费该事件返回 1，否则返回 0 / 1 when an element consumed the wheel, 0 otherwise
 *
 * @see find_scroll_container hpe_engine_scroll_by
 */
int hpe_engine_wheel_scroll(HpeEngine *engine, int x, int y, float lines)
{
    HpeBox *target = NULL;
    float cy = 0, delta = 0, want_line = lines * HPE_SCROLL_LINE_PX;
    if (!engine || !engine->root)
        return 0;
    /* the chrome strip is not part of the document: a wheel over the address bar
     * scrolls neither an element nor the page (the event is just consumed) */
    if (engine->chrome_h > 0 && y < engine->chrome_h)
        return 1;
    /* window coords: the page viewport starts below the browser chrome */
    cy = (float)(y - engine->chrome_h);
    target = find_scroll_container(engine->root, (float)x, cy, engine->scroll_y, 0.0f, NULL);
    if (!target)
        return 0;
    delta = want_line;
    if (engine->ss_elem == target)
        engine->ss_elem = NULL; /* a user wheel cancels the element's smooth scroll */
    {
        float before = target->scroll_y;
        float want = before + delta;
        if (want < 0.0f)
            want = 0.0f;
        if (want > target->scroll_max)
            want = target->scroll_max;
        want = floorf(want + 0.5f);
        target->scroll_y = want;
        /* whatever the element could not consume bubbles up to the page, which
         * is what makes a nested scroller chain into the document */
        delta -= want - before;
    }
    if (target->scroll_y != 0.0f || delta != want_line)
        engine->dirty = HPE_DIRTY_FULL;
    if (delta != 0.0f)
        hpe_engine_scroll_by(engine, delta / HPE_SCROLL_LINE_PX);
    hpe_engine_refresh_status(engine);
    return 1;
}

/**
 * @brief 向页面派发滚轮事件 / Dispatch a wheel event into the page
 *
 * @param[in,out] engine 引擎实例，无 JS 上下文时返回 0 / Engine instance; 0 without a JS context
 * @param[in]     x X 坐标（窗口坐标）/ X coordinate in window space
 * @param[in]     y Y 坐标（窗口坐标）/ Y coordinate in window space
 * @param[in]     delta_x 水平滚动量（像素）/ Horizontal scroll amount in pixels
 * @param[in]     lines 垂直滚动行数，正为下滚 / Vertical scroll in lines, positive scrolls down
 * @param[in]     mods `HPE_MOD_*` 修饰键掩码 / The `HPE_MOD_*` modifier mask
 *
 * @return 有监听器触发返回 1，否则 0 / 1 when any listener ran, otherwise 0
 *
 * @note 打到指针下的元素上并向上冒泡；事件对象带 `deltaX`/`deltaY`/`deltaMode`
 *       Targets the element under the pointer and bubbles; the event object carries `deltaX`/`deltaY`/`deltaMode`
 *
 * @see hpe_engine_wheel_scroll
 */
int hpe_engine_wheel_event_ex(HpeEngine *engine, int x, int y, int delta_x, int delta_y,
                              int delta_z, int delta_mode, int mods)
{
    HpeDomNode *node = NULL;
    HpeJsEventInit init = {0};
    if (!engine || !engine->js)
        return 0;
    node = node_from_hit(engine, x, y);
    if (!node)
        return 0;
    memset(&init, 0, sizeof(init));
    init.client_x = x;
    init.client_y = y - engine->chrome_h;
    init.delta_x = delta_x;
    init.delta_y = delta_y;
    init.delta_z = delta_z;
    init.delta_mode = delta_mode;
    init.ctrl = (mods & HPE_MOD_CTRL) != 0;
    init.shift = (mods & HPE_MOD_SHIFT) != 0;
    init.alt = (mods & HPE_MOD_ALT) != 0;
    return hpe_js_dom_dispatch_ex(engine->js, node, "wheel", &init);
}

/**
 * @brief 向页面派发滚轮事件 / Dispatch a wheel event into the page
 *
 * @param[in,out] engine 引擎实例，无 JS 上下文时返回 0 / Engine instance; 0 without a JS context
 * @param[in]     x X 坐标（窗口坐标）/ X coordinate in window space
 * @param[in]     y Y 坐标（窗口坐标）/ Y coordinate in window space
 * @param[in]     delta_x 水平滚动量（像素）/ Horizontal scroll amount in pixels
 * @param[in]     lines 垂直滚动行数，正为下滚（按 `HPE_SCROLL_LINE_PX` 换算成 `deltaY`）/ Vertical scroll in lines, positive scrolls down (converted to `deltaY` via `HPE_SCROLL_LINE_PX`)
 * @param[in]     mods `HPE_MOD_*` 修饰键掩码 / The `HPE_MOD_*` modifier mask
 *
 * @return 有监听器触发返回 1，否则 0 / 1 when any listener ran, otherwise 0
 *
 * @note 打到指针下的元素上并向上冒泡；等价于 `hpe_engine_wheel_event_ex` 且只带垂直行数 / Targets the element under the pointer and bubbles; equivalent to `hpe_engine_wheel_event_ex` with only the vertical line count
 *
 * @see hpe_engine_wheel_event_ex
 */
int hpe_engine_wheel_event(HpeEngine *engine, int x, int y, int delta_x, float lines, int mods)
{
    return hpe_engine_wheel_event_ex(engine, x, y, delta_x,
                                     (int)(lines * HPE_SCROLL_LINE_PX), 0, 0, mods);
}

/**
 * @brief 构造一份指针/鼠标事件的公共字段 / Build the common fields of a pointer/mouse event
 */
static void pointer_init(HpeJsEventInit *init, int x, int y, int button, int buttons,
                         int pointer_id, const char *ptype, int mods)
{
    memset(init, 0, sizeof(*init));
    init->client_x = x;
    init->client_y = y;
    init->button = button;
    init->buttons = buttons;
    init->pointer_id = pointer_id;
    init->pointer_type = ptype;
    init->is_primary = 1;
    init->ctrl = (mods & HPE_MOD_CTRL) != 0;
    init->shift = (mods & HPE_MOD_SHIFT) != 0;
    init->alt = (mods & HPE_MOD_ALT) != 0;
}

/**
 * @brief 把指针事件投递给捕获目标或命中元素 / Deliver a pointer event to its capture target or hit element
 */
static int pointer_dispatch(HpeEngine *engine, const char *type, int x, int y,
                            int button, int buttons, int pointer_id, const char *ptype,
                            int mods, int cancelable, int *prevented)
{
    HpeDomNode *node = NULL;
    HpeJsEventInit init = {0};
    if (!engine || !engine->js)
        return 0;
    node = hpe_js_dom_capture_target(engine->js, pointer_id);
    if (!node)
        node = node_from_hit(engine, x, y);
    if (!node)
        return 0;
    pointer_init(&init, x, y - engine->chrome_h, button, buttons, pointer_id, ptype, mods);
    if (!strcmp(type, "pointerenter") || !strcmp(type, "pointerleave"))
        return hpe_js_dom_dispatch_self(engine->js, node, type, &init);
    if (cancelable)
        return hpe_js_dom_dispatch_cancelable(engine->js, node, type, &init, prevented);
    return hpe_js_dom_dispatch_ex(engine->js, node, type, &init);
}

/**
 * @brief 派发 Pointer Events 子集事件 / Dispatch a Pointer Events subset event
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     x X 坐标（窗口坐标）/ X coordinate in window space
 * @param[in]     y Y 坐标（窗口坐标）/ Y coordinate in window space
 * @param[in]     kind 0 = pointerdown、1 = pointerup、2 = pointermove、3 = pointerenter、4 = pointerleave、5 = pointercancel / The event kind
 * @param[in]     button 变化的按键（0 左、1 中、2 右）/ Button that changed (0 left, 1 middle, 2 right)
 * @param[in]     buttons 当前按下的按键位掩码 / Bit mask of the buttons currently down
 * @param[in]     pointer_id 指针标识 / Pointer identity
 * @param[in]     pointer_type 指针种类（如 `"mouse"`）/ Pointer type such as `"mouse"`
 * @param[in]     mods `HPE_MOD_*` 修饰键掩码 / The `HPE_MOD_*` modifier mask
 *
 * @return 有监听器触发返回 1，否则 0 / 1 when any listener ran, otherwise 0
 *
 * @note 若脚本调用了 `setPointerCapture`，事件会改派到捕获元素；enter/leave 不冒泡 / A `setPointerCapture` redirects the event to the capturing element; enter/leave do not bubble
 */
int hpe_engine_pointer_event(HpeEngine *engine, int x, int y, int kind, int button,
                             int buttons, int pointer_id, const char *pointer_type, int mods)
{
    static const char *names[] = {
        "pointerdown", "pointerup", "pointermove", "pointerenter",
        "pointerleave", "pointercancel", NULL
    };
    if (!engine || kind < 0 || kind > 5)
        return 0;
    return pointer_dispatch(engine, names[kind], x, y, button, buttons, pointer_id,
                            pointer_type, mods, 0, NULL);
}

/**
 * @brief 在指针处派发可取消的 `contextmenu` / Dispatch a cancelable `contextmenu` at the pointer
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     x X 坐标（窗口坐标）/ X coordinate in window space
 * @param[in]     y Y 坐标（窗口坐标）/ Y coordinate in window space
 * @param[in]     button 触发按键（通常为 2）/ Triggering button, usually 2
 * @param[in]     mods `HPE_MOD_*` 修饰键掩码 / The `HPE_MOD_*` modifier mask
 * @param[out]    prevented 处理器调用 `preventDefault` 时置 1，可为 `NULL` / Set to 1 on `preventDefault`, may be `NULL`
 *
 * @return 有监听器触发返回 1，否则 0 / 1 when any listener ran, otherwise 0
 */
int hpe_engine_contextmenu(HpeEngine *engine, int x, int y, int button, int mods,
                           int *prevented)
{
    int dummy = 0;
    if (!engine)
        return 0;
    return pointer_dispatch(engine, "contextmenu", x, y, button, 1 << (button & 7),
                            1, "mouse", mods, 1, prevented ? prevented : &dummy);
}

/**
 * @brief 派发拖放事件 / Dispatch a drag-and-drop event
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     x X 坐标（窗口坐标）/ X coordinate in window space
 * @param[in]     y Y 坐标（窗口坐标）/ Y coordinate in window space
 * @param[in]     kind 0 = dragstart、1 = dragover、2 = drop、3 = dragend / The event kind
 *
 * @return 有监听器触发返回 1，否则 0 / 1 when any listener ran, otherwise 0
 *
 * @note 事件对象带共享的 `dataTransfer`；`dragover` 的 `preventDefault` 记入引擎，决定随后的 `drop` 是否派发；`dragend` 派发到记录的拖拽源 / The event carries the shared `dataTransfer`; `preventDefault` on `dragover` is remembered and decides whether `drop` fires; `dragend` targets the recorded drag source
 */
int hpe_engine_drag_event(HpeEngine *engine, int x, int y, int kind)
{
    static const char *names[] = { "dragstart", "dragover", "drop", "dragend", NULL };
    HpeDomNode *node = NULL;
    HpeJsEventInit init = {0};
    int fired = 0, prevented = 0;
    if (!engine || !engine->js || kind < 0 || kind > 3)
        return 0;
    node = kind == 3 ? engine->drag_node : node_from_hit(engine, x, y);
    if (!node)
        node = engine->doc;
    if (!node)
        return 0;
    pointer_init(&init, x, y - engine->chrome_h, 0, 1, 1, "mouse", 0);
    init.data_transfer = hpe_js_dom_drag_data(engine->js);
    if (kind == 1) {
        fired = hpe_js_dom_dispatch_cancelable(engine->js, node, names[kind], &init,
                                               &prevented);
        engine->drag_allowed = prevented;
        return fired;
    }
    if (kind == 3)
        return hpe_js_dom_dispatch_ex(engine->js, node, names[kind], &init);
    fired = hpe_js_dom_dispatch_cancelable(engine->js, node, names[kind], &init, &prevented);
    if (kind == 0 && prevented)
        engine->drag_active = 0;
    return fired;
}

/**
 * @brief 判断路径后缀是否匹配（大小写不敏感） / Whether the path suffix matches (case-insensitive)
 *
 * @param[in] path   待检查的文件路径 / The file path to check
 * @param[in] suffix 小写后缀（含点），如 ".html" / Lower-case suffix including the dot, e.g. ".html"
 *
 * @return 匹配返回 1，否则 0 / 1 when matching, otherwise 0
 */
static int drop_suffix_is(const char *path, const char *suffix)
{
    size_t n = strlen(path), m = strlen(suffix), i;
    if (n < m)
        return 0;
    for (i = 0; i < m; i++) {
        char a = path[n - m + i];
        if (a >= 'A' && a <= 'Z')
            a = (char)(a - 'A' + 'a');
        if (a != suffix[i])
            return 0;
    }
    return 1;
}

/**
 * @brief 页面未消费拖放时，自动打开拖入的第一个本地 HTML 文件 / Auto-open the first dropped local HTML file when the page did not consume the drop
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     paths  拖入的文件路径列表 / The dropped file paths
 * @param[in]     count  路径个数 / Number of paths
 *
 * @return 已导航打开返回 1，否则 0 / 1 when the navigation happened, otherwise 0
 *
 * @note 只有 `.html` / `.htm`（大小写不敏感）才自动打开；`busy` 护栏防止无头测试钩子
 *       在加载管线内再次触发拖放导致的递归加载 / Only `.html` / `.htm` (case-insensitive) auto-opens; the
 *       `busy` guard stops recursive loads when the headless test hook fires a drop inside the load pipeline
 */
static int drop_open_local_file(HpeEngine *engine, const char **paths, int count)
{
    static int busy = 0;
    int opened = 0;
    if (busy || count <= 0 || !paths || !paths[0])
        return 0;
    if (!drop_suffix_is(paths[0], ".html") && !drop_suffix_is(paths[0], ".htm"))
        return 0;
    busy = 1;
    opened = hpe_engine_load_file(engine, paths[0]);
    busy = 0;
    return opened;
}

/**
 * @brief 把外部拖入的文件交给页面 / Deliver externally dropped files to the page
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     x X 坐标（窗口坐标）/ X coordinate in window space
 * @param[in]     y Y 坐标（窗口坐标）/ Y coordinate in window space
 * @param[in]     paths UTF-8 文件路径数组 / Array of UTF-8 file paths
 * @param[in]     count 路径个数 / Number of paths
 *
 * @return 有监听器触发或页面未消费时自动打开了本地 HTML 返回 1，否则 0 / 1 when a listener ran or an unconsumed local HTML was auto-opened, otherwise 0
 *
 * @note 先清空并填充共享 `dataTransfer.files`，再依次派发 `dragover`/`drop`/`dragend`；页面未消费时本地 `.html`/`.htm` 按浏览器默认行为导航打开 / Clears and fills the shared `dataTransfer.files`, then dispatches `dragover`/`drop`/`dragend`; when the page did not consume the drop a local `.html`/`.htm` navigates as the browser default action
 */
int hpe_engine_drop_files(HpeEngine *engine, int x, int y, const char **paths, int count)
{
    int i = 0, fired = 0;
    if (!engine)
        return 0;
    if (engine->js) {
        hpe_js_dom_drag_data_clear(engine->js);
        for (i = 0; i < count; i++)
            hpe_js_dom_drag_data_add_file(engine->js, paths[i]);
        hpe_engine_drag_event(engine, x, y, 1); /* dragover: page may preventDefault */
        fired = hpe_engine_drag_event(engine, x, y, 2); /* drop */
        hpe_engine_drag_event(engine, x, y, 3); /* dragend */
    }
    /* the page did not consume the drop: a local .html/.htm acts like the
     * browser default action — navigate to it (chrome address + history are
     * updated inside hpe_engine_load_file) */
    if (!fired && drop_open_local_file(engine, paths, count))
        fired = 1;
    return fired;
}

/**
 * @brief 把虚拟键码翻译成 `key`/`code` 名字 / Translate a virtual key code into `key`/`code` names
 *
 * @param[in]     vk 虚拟键码 / Virtual key code
 * @param[in]     printable 可打印字符（0 表示不是可打印键）/ The printable character, or 0 when the key is not printable
 * @param[out]    key 接收 `KeyboardEvent.key` / Receives `KeyboardEvent.key`
 * @param[out]    code 接收 `KeyboardEvent.code` / Receives `KeyboardEvent.code`
 * @param[in]     n 两个缓冲的容量 / Capacity of both buffers
 *
 * @note 只覆盖外壳会转发的编辑键与字母数字键；其余给空串 / Covers only the editing keys and alphanumerics the shell forwards; everything else yields an empty string
 */
static void key_names_of(int vk, int printable, char *key, char *code, size_t n)
{
    static const struct {
        int vk;
        const char *key;
        const char *code;
    } table[] = {
        {0x08, "Backspace", "Backspace"}, {0x0D, "Enter", "Enter"},
        {0x09, "Tab", "Tab"},             {0x1B, "Escape", "Escape"},
        {0x2E, "Delete", "Delete"},       {0x25, "ArrowLeft", "ArrowLeft"},
        {0x26, "ArrowUp", "ArrowUp"},     {0x27, "ArrowRight", "ArrowRight"},
        {0x28, "ArrowDown", "ArrowDown"}, {0x24, "Home", "Home"},
        {0x23, "End", "End"},             {0x21, "PageUp", "PageUp"},
        {0x22, "PageDown", "PageDown"},   {0x20, " ", "Space"},
        {0, NULL, NULL},
    };
    size_t i = 0;
    int c = printable;
    key[0] = '\0';
    code[0] = '\0';
    /* A `keydown` carries no printable character, but the shell's virtual key
     * code is still an ASCII letter or digit for those keys, so recover it. */
    if (c == 0 && ((vk >= HPE_VK_DIGIT_LO && vk <= HPE_VK_DIGIT_HI) || (vk >= HPE_VK_LETTER_LO && vk <= HPE_VK_LETTER_HI)))
        c = vk;
    if (c > 0 && c < 0x80) {
        snprintf(key, n, "%c", (char)(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c));
        if (c >= 'a' && c <= 'z')
            snprintf(code, n, "Key%c", (char)(c - 'a' + 'A'));
        else if (c >= 'A' && c <= 'Z')
            snprintf(code, n, "Key%c", (char)c);
        else if (c >= '0' && c <= '9')
            snprintf(code, n, "Digit%c", (char)c);
        return;
    }
    for (i = 0; table[i].key; i++) {
        if (table[i].vk == vk) {
            snprintf(key, n, "%s", table[i].key);
            snprintf(code, n, "%s", table[i].code);
            return;
        }
    }
}

/**
 * @brief 向页面派发键盘事件 / Dispatch a keyboard event into the page
 *
 * @param[in,out] engine 引擎实例，无 JS 上下文时返回 0 / Engine instance; 0 without a JS context
 * @param[in]     vk 虚拟键码（非可打印键）/ Virtual key code for keys that are not printable
 * @param[in]     printable 可打印字符（0 表示不是可打印键）/ The printable character, or 0 when the key is not printable
 * @param[in]     mods `HPE_MOD_*` 修饰键掩码 / The `HPE_MOD_*` modifier mask
 * @param[in]     phase 0 = `keydown`，1 = `keyup`，2 = `keypress` / 0 = `keydown`, 1 = `keyup`, 2 = `keypress`
 * @param[in]     repeat 按住重复为 1 / 1 while the key is held down
 *
 * @return 有监听器触发返回 1，否则 0 / 1 when any listener ran, otherwise 0
 *
 * @note 目标是当前获得 `:focus` 的元素，无焦点时退回 `document.body` / The target is the element owning `:focus`, falling back to `document.body`
 */
int hpe_engine_key_event(HpeEngine *engine, int vk, int printable, int mods, int phase,
                         int repeat)
{
    static const char *names[] = {"keydown", "keyup", "keypress"};
    HpeDomNode *node = NULL;
    HpeJsEventInit init = {0};
    char key[32] = {0}, code[32] = {0};
    int editable_focus = 0;
    if (!engine || !engine->js || phase < 0 || phase > 2)
        return 0;
    if (phase == 0)
        hope_bubble_dismiss(engine);
    node = engine->focus_node;
    editable_focus = hpe_editable_is(node);
    if (!node) {
        node = engine->doc; /* fall back to the document element */
        while (node && node->type != HPE_NODE_ELEMENT)
            node = node->first_child;
    }
    if (!node)
        return 0;
    key_names_of(vk, printable, key, code, sizeof(key));
    memset(&init, 0, sizeof(init));
    init.key_code = printable > 0 ? printable : vk;
    init.ctrl = (mods & HPE_MOD_CTRL) != 0;
    init.shift = (mods & HPE_MOD_SHIFT) != 0;
    init.alt = (mods & HPE_MOD_ALT) != 0;
    init.key = key;
    init.code = code;
    init.repeat = repeat;
    hpe_js_dom_dispatch_ex(engine->js, node, names[phase], &init);
    /* the focused text control consumes printable/editing keys as its default
     * action after `keydown` (firing `input` on every edit) */
    if (phase == 0 && hpe_form_key(engine, vk, printable, mods))
        return 1;
    if (phase == 0 && editable_focus && hpe_editable_key(engine, vk, printable, mods))
        return 1;
    return 0;
}

/**
 * @brief 向页面派发一次 `scroll` 事件 / Dispatch a `scroll` event into the page
 *
 * @param[in,out] engine 引擎实例，无 JS 上下文时返回 0 / Engine instance; 0 without a JS context
 * @param[in,out] target 滚动发生的元素；传 `NULL` 表示文档 / The element that scrolled, or `NULL` for the document
 *
 * @return 有监听器触发返回 1，否则 0 / 1 when any listener ran, otherwise 0
 *
 * @note `scroll` 不冒泡，因此只在目标元素上触发 / `scroll` does not bubble, so it fires on the target only
 */
int hpe_engine_scroll_event(HpeEngine *engine, HpeDomNode *target)
{
    HpeDomNode *node = target;
    if (!engine || !engine->js)
        return 0;
    if (!node)
        node = engine->doc; /* page scroll: document-level target */
    if (!node)
        return 0;
    return hpe_js_dom_dispatch_self(engine->js, node, "scroll", NULL);
}

/**
 * @brief 查询是否禁用损伤矩形滚动（`HPE_NO_DIRTY`）/ Test whether damage-rect scrolling is disabled (`HPE_NO_DIRTY`)
 *
 * @return 禁用为 1，否则 0 / 1 when disabled, otherwise 0
 *
 * @note 环境变量只读一次并缓存，作为基准对比用 / The environment variable is read once and cached, as a benchmark aid
 */
static int dirty_disabled(void)
{
    static int flag = -1;
    if (flag < 0)
        flag = getenv("HPE_NO_DIRTY") != NULL;
    return flag;
}

/* One box that has to be repainted verbatim after the scroll strip shift, together
 * with the device rect it occupies this frame. */
typedef struct HpeOverlay {
    HpeBox *box;
    HpeRect clip; /* device-space rect, ready to hand to hpe_paint_region */
} HpeOverlay;

/**
 * @brief 判断盒树中是否存在 `position:sticky` 盒 / Test whether the box tree contains a `position:sticky` box
 *
 * @param[in] box 起始盒，递归其子树 / Starting box, recursing into its subtree
 *
 * @return 存在返回 1，否则 0 / 1 when one exists, otherwise 0
 *
 * @note sticky 盒的吸附位置随滚动偏移而变，而滚动条带只能平移像素：被顶出视口的
 *       那一块残留在条带够不到的地方。因此页面只要含 sticky 盒就退回整帧重绘，
 *       而不是让增量路径产生与全量不一致的画面。
 *       A sticky box's clamp depends on the live scroll offset while the strip can only
 *       translate pixels: what it pushes out of the viewport is left behind where the
 *       strip cannot reach. A page carrying one therefore falls back to a full repaint
 *       instead of letting the incremental path drift away from the full one.
 *
 * @see render_scrolled
 */
static int tree_has_sticky(HpeBox *box)
{
    HpeBox *child = NULL;
    for (child = box->first_child; child; child = child->next) {
        if (child->style.position == HPE_POS_STICKY || tree_has_sticky(child))
            return 1;
    }
    return 0;
}

static void page_scrollbar_seek(HpeEngine *engine, float pointer_y);

/**
 * @brief 收集 `position:fixed` 的盒及其设备矩形 / Collect the `position:fixed` boxes with their device rects
 *
 * @param[in,out] box 起始盒，递归其子树 / Starting box, recursing into its subtree
 * @param[out]    out 接收盒与矩形的数组 / Array that receives each box and its rect
 * @param[in]     max 数组容量上限 / Maximum number of array entries
 * @param[in,out] count 已收集个数 / Number collected so far
 * @param[in]     origin_y 视口内容顶边的设备 y / Device y of the viewport content's top edge
 *
 * @note 递归子树，最多 `max` 个；供仅滚动的局部重绘使用。fixed 盒的布局坐标已是
 *       视口坐标，抬到 `origin_y` 之下即在屏幕上就位。
 *       Recurses the subtree, at most `max` entries; used by the scroll-only partial
 *       repaint. A fixed box is already laid out in viewport coordinates, so lifting it
 *       below `origin_y` puts it where the screen shows it.
 *
 * @see render_scrolled
 */
static void collect_fixed_boxes(HpeBox *box, HpeOverlay *out, int max, int *count, float origin_y)
{
    HpeBox *child = NULL;
    for (child = box->first_child; child; child = child->next) {
        if (child->style.position == HPE_POS_FIXED && *count < max) {
            out[*count].box = child;
            out[*count].clip = child->border_box;
            out[*count].clip.y += origin_y;
            (*count)++;
        }
        collect_fixed_boxes(child, out, max, count, origin_y);
    }
}

/**
 * @brief 绘制页面级滚动条（仅启用外壳时）/ Paint the page-level scrollbar (only when chrome is enabled)
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @note 无溢出或未启用外壳（`chrome_h == 0`）时不绘；作为 chrome 层压在页面之上，
 *       因此每次整帧或滚动重绘后都要再叠一次 / Skipped when there is no overflow or the
 *       browser chrome is off (`chrome_h == 0`); drawn as a chrome layer on top of the
 *       page, so it has to be re-laid after every full or scrolled repaint
 *
 * @see hpe_paint_page_scrollbar hpe_engine_render render_scrolled
 */
static void paint_page_scrollbar(HpeEngine *engine)
{
    float view_h = 0;
    if (!engine || engine->chrome_h <= 0)
        return;
    view_h = (float)hpe_engine_view_height(engine);
    hpe_paint_page_scrollbar(&engine->pm, (float)engine->chrome_h, view_h, engine->scroll_y,
                             engine->content_height, HPE_PAGE_SCROLLBAR_W);
}

/**
 * @brief 取页面滚动条滑块的高度与位置 / Compute the page-scrollbar thumb's height and position
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[out]    out_thumb_h 接收滑块高度 / Receives the thumb height
 * @param[out]    out_thumb_y 接收滑块顶边的设备 y / Receives the thumb's top edge in device y
 *
 * @return 有可拖动的滚动条返回 1，否则 0 / 1 when there is a draggable scrollbar, otherwise 0
 *
 * @note 几何与 `hpe_paint_page_scrollbar` 必须完全一致，否则拖动会与视觉错位 / The geometry must match `hpe_paint_page_scrollbar` exactly or dragging would drift from what is drawn
 *
 * @see hpe_paint_page_scrollbar hpe_page_scrollbar_mouse
 */
static int page_scrollbar_thumb(HpeEngine *engine, float *out_thumb_h, float *out_thumb_y)
{
    float view_h = (float)hpe_engine_view_height(engine);
    float max_scroll = 0, thumb_h = 0, pos = 0;
    if (!engine || engine->chrome_h <= 0 || !(view_h > 0.0f))
        return 0;
    if (!(engine->content_height > view_h))
        return 0;
    max_scroll = engine->content_height - view_h;
    thumb_h = view_h * (view_h / engine->content_height);
    if (thumb_h < HPE_SCROLLBAR_THUMB_MIN)
        thumb_h = HPE_SCROLLBAR_THUMB_MIN;
    if (thumb_h > view_h)
        thumb_h = view_h;
    if (engine->scroll_y > max_scroll)
        pos = view_h - thumb_h;
    else
        pos = (engine->scroll_y / max_scroll) * (view_h - thumb_h);
    *out_thumb_h = thumb_h;
    *out_thumb_y = (float)engine->chrome_h + pos;
    return 1;
}

/**
 * @brief 处理页面滚动条上的指针事件 / Handle a pointer event on the page scrollbar
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     x X 坐标（窗口坐标）/ X coordinate in window space
 * @param[in]     y Y 坐标（窗口坐标）/ Y coordinate in window space
 * @param[in]     down 按下为 1、抬起为 0 / 1 when pressed, 0 when released
 *
 * @return 事件被滚动条消费返回 1，否则 0 / 1 when the scrollbar consumed the event, otherwise 0
 *
 * @note 指针落在右缘条带内（或正在拖动）时：拖动滑块按抓握偏移跟随，点击轨道则把滑块中心
 *       对齐到点击处（翻页），松开结束拖动。`y` 在条带内即返回 1，使页面点击不被误触发
 *       / When the pointer is in the right-edge gutter (or a drag is in flight): dragging the
 *       thumb follows the grab offset, clicking the track centres the thumb on the click, and
 *       releasing ends the drag. Returning 1 for any hit inside the gutter keeps the page from
 *       seeing the click
 *
 * @see page_scrollbar_thumb hpe_engine_mouse_event_mods
 */
static int page_scrollbar_mouse(HpeEngine *engine, int x, int y, int down)
{
    float thumb_h = 0, thumb_y = 0;
    int in_gutter = 0;

    if (!engine || engine->chrome_h <= 0)
        return 0;
    if (!page_scrollbar_thumb(engine, &thumb_h, &thumb_y))
        return 0;
    in_gutter = (float)x >= (float)engine->width - HPE_PAGE_SCROLLBAR_W && y >= engine->chrome_h;

    if (down) {
        if (!in_gutter)
            return 0;
        if ((float)y >= thumb_y && (float)y < thumb_y + thumb_h) {
            engine->page_sb_grab = (float)y - thumb_y; /* grab the thumb */
        } else {
            engine->page_sb_grab = thumb_h * 0.5f; /* click the track: centre the thumb */
            page_scrollbar_seek(engine, (float)y);
        }
        engine->page_sb_drag = 1;
        return 1;
    }

    /* release */
    if (engine->page_sb_drag) {
        engine->page_sb_drag = 0;
        return 1;
    }
    return 0;
}

/**
 * @brief 把滑块顶边拖到指定设备 y / Drag the thumb's top edge to a device y
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     pointer_y 指针设备 y / Pointer device y
 *
 * @note 反解 `hpe_paint_page_scrollbar` 的线性投影得到滚动偏移，夹紧后吸附到整像素 /
 *       Inverts the linear projection of `hpe_paint_page_scrollbar` to get the scroll offset,
 *       clamped and snapped to whole pixels
 *
 * @see page_scrollbar_mouse hpe_engine_scroll_by
 */
static void page_scrollbar_seek(HpeEngine *engine, float pointer_y)
{
    float view_h = (float)hpe_engine_view_height(engine);
    float max_scroll = engine->content_height - view_h;
    float thumb_h = 0, thumb_y = 0, want = 0;

    if (!page_scrollbar_thumb(engine, &thumb_h, &thumb_y))
        return;
    (void)thumb_y; /* only the thumb height affects the mapping */
    want = pointer_y - (float)engine->chrome_h - engine->page_sb_grab;
    if (want < 0.0f)
        want = 0.0f;
    if (want > view_h - thumb_h)
        want = view_h - thumb_h;
    want = (view_h - thumb_h) > 0.0f ? (want / (view_h - thumb_h)) * max_scroll : 0.0f;
    want = floorf(want + 0.5f);
    if (want < 0.0f)
        want = 0.0f;
    if (want > max_scroll)
        want = max_scroll;
    if (want != engine->scroll_y) {
        engine->scroll_y = want;
        if (engine->dirty == HPE_DIRTY_NONE)
            engine->dirty = HPE_DIRTY_SCROLL;
    }
}

/**
 * @brief 仅滚动的局部重绘 / Scroll-only repaint
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @note 先按滚动差竖直平移已有像素并重绘露出的条带；位移达到整屏则回退为
 *       `hpe_paint_document` 全量；`fixed` 盒与 `sticky` 盒的位置依赖当前滚动偏移，
 *       不能靠平移像素得到，最后按其覆盖范围整块重绘。
 *       Shifts the existing pixels by the scroll delta then repaints the exposed strip;
 *       a delta of a full viewport or more falls back to a full `hpe_paint_document`;
 *       `fixed` and `sticky` boxes depend on the live scroll offset and cannot be
 *       produced by shifting pixels, so their extents are repainted last.
 *
 * @see hpe_engine_render collect_overlay_boxes
 */
static void render_scrolled(HpeEngine *engine)
{
    HpeColor bg = hpe_rgb(255, 255, 255);
    float dy = engine->scroll_y - engine->painted_scroll;
    int dyi = (int)(dy >= 0.0f ? dy + 0.5f : dy - 0.5f);
    int origin_y = engine->chrome_h;
    int view_h = hpe_engine_view_height(engine);
    HpeOverlay fixed[64] = {0};
    int fc = 0, i = 0;

    if (dyi == 0)
        return; /* sub-pixel remainder: keep accumulating for next time */
    /* a sticky box's clamp moves with the scroll offset and the strip cannot undo
     * the part it pushed off screen, so such a page takes the full repaint */
    if (dyi >= view_h || dyi <= -view_h || tree_has_sticky(engine->root)) {
        hpe_paint_document(&engine->pm, engine->root, engine->scroll_y, bg, (float)origin_y);
        hpe_chrome_paint(engine);
        paint_page_scrollbar(engine);
        engine->painted_scroll = engine->scroll_y;
        return;
    }

    /* only the page viewport scrolls: the chrome strip stays pinned */
    hpe_pixmap_shift_v_rect(&engine->pm, dyi, origin_y, engine->height);
    engine->painted_scroll += (float)dyi;

    if (dyi > 0) {
        int strip_y = engine->height - dyi;
        if (strip_y < origin_y)
            strip_y = origin_y;
        hpe_paint_region(&engine->pm, engine->root, engine->painted_scroll, bg,
                         hpe_rect(0.0f, (float)strip_y, (float)engine->width,
                                  (float)(engine->height - strip_y)),
                         (float)origin_y);
    } else {
        hpe_paint_region(&engine->pm, engine->root, engine->painted_scroll, bg,
                         hpe_rect(0.0f, (float)origin_y, (float)engine->width,
                                  (float)(-dyi)),
                         (float)origin_y);
    }

    /* fixed boxes stay glued to the viewport: repaint their regions over the
     * shifted content (the region repaint replays the whole tree clipped) */
    collect_fixed_boxes(engine->root, fixed, (int)(sizeof(fixed) / sizeof(fixed[0])), &fc,
                        (float)origin_y);
    for (i = 0; i < fc; i++)
        hpe_paint_region(&engine->pm, engine->root, engine->painted_scroll, bg, fixed[i].clip,
                         (float)origin_y);

    /* the scrollbar is chrome: it must sit on top of the shifted content */
    paint_page_scrollbar(engine);
}

/**
 * @brief 按脏标记把引擎绘制到像素缓冲 / Paint the engine into its pixel buffer according to the dirty flag
 *
 * @param[in,out] engine 引擎实例，NULL 时直接返回 / Engine instance, returns early when NULL
 *
 * @note 脏标记为 `HPE_DIRTY_NONE` 且已绘制过时整帧跳过（使无实际变更的 DOM mutation 免费）；`HPE_DIRTY_CHROME` 只重画地址栏，`HPE_DIRTY_SCROLL` 走 `render_scrolled`（`HPE_NO_DIRTY` 下跳过），否则整帧重绘；结束清零脏标记并记录绘制耗时 / Skips the whole frame when the flag is `HPE_DIRTY_NONE` and a frame exists (making a no-op mutation free); `HPE_DIRTY_CHROME` repaints only the bar, `HPE_DIRTY_SCROLL` goes through `render_scrolled` (skipped under `HPE_NO_DIRTY`), otherwise a full repaint; clears the flag and records the paint time
 *
 * @see render_scrolled hpe_engine_pixmap
 */
void hpe_engine_render(HpeEngine *engine)
{
    double t0 = 0;
    if (!engine)
        return;
    /* observers run before the damage check so their callbacks can dirty the frame */
    if (engine->js)
        hpe_js_observers_pump(engine->js);
    /* nothing changed since the last frame: skip the whole paint (this is what
     * makes a DOM mutation that turns out to be a no-op free) */
    if (engine->dirty == HPE_DIRTY_NONE && engine->painted) {
        if (getenv("HOPE_TRACE_REFLOW"))
            fprintf(stderr, "hope: render -> skipped (no damage)\n");
        return;
    }
    t0 = hpe_time_seconds();
    /* refresh the paint-time selection map (box pointers may have changed) */
    hpe_sel_prepare(engine);
    /* the caret of the focused form control (box pointers may have changed) */
    hpe_paint_form_set_focus(engine->form_focus, engine->form_caret);
    /* the validation bubble is anchored to the live box tree each frame */
    hope_bubble_prepare_paint(engine);
    /* the modal <dialog> whose backdrop must be painted this frame */
    hpe_paint_set_modal_dialog(hpe_dialog_modal());
    if (engine->dirty == HPE_DIRTY_CHROME && engine->painted)
        hpe_chrome_paint(engine);
    else if (engine->dirty == HPE_DIRTY_SCROLL && engine->root && !dirty_disabled() &&
             !engine->bubble_node)
        render_scrolled(engine);
    else {
        hpe_paint_document(&engine->pm, engine->root, engine->scroll_y, hpe_rgb(255, 255, 255),
                           (float)engine->chrome_h);
        paint_page_scrollbar(engine);
        hpe_chrome_paint(engine);
        engine->painted_scroll = engine->scroll_y;
        engine->painted = 1;
    }
    engine->dirty = HPE_DIRTY_NONE;
    engine->render_ms = (hpe_time_seconds() - t0) * HPE_SEC_TO_MS;
    hpe_engine_refresh_status(engine);
}

/**
 * @brief 取引擎的像素缓冲 / Get the engine's pixel buffer
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @return 像素缓冲指针，`engine` 为 NULL 时返回 `NULL` / Pointer to the pixel buffer, `NULL` when `engine` is NULL
 */
const HpePixmap *hpe_engine_pixmap(HpeEngine *engine)
{
    return engine ? &engine->pm : NULL;
}

/**
 * @brief 取状态行文本 / Get the status-line text
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @return 状态文本，`engine` 为 NULL 时返回空串 / The status text, an empty string when `engine` is NULL
 *
 * @see hpe_engine_refresh_status
 */
const char *hpe_engine_status(HpeEngine *engine)
{
    return engine ? engine->status : "";
}

/**
 * @brief 取当前纵向滚动偏移 / Get the current vertical scroll offset
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @return 滚动偏移（像素），`engine` 为 NULL 时返回 0 / Scroll offset in pixels, 0 when `engine` is NULL
 *
 * @see hpe_engine_scroll_by
 */
float hpe_engine_scroll_offset(HpeEngine *engine)
{
    return engine ? engine->scroll_y : 0.0f;
}

/**
 * @brief 脚本 `focus()`/`blur()` 到引擎焦点的回调 / Callback bridging script `focus()`/`blur()` into the engine focus
 *
 * @param[in,out] ud 引擎实例 / Engine instance
 * @param[in,out] node 目标元素，NULL 表示失焦 / Target element, NULL to blur
 *
 * @note 直接转给 `hpe_engine_set_focus`，由它负责 `:focus` 标记与重排 / Forwards straight to `hpe_engine_set_focus`, which owns the `:focus` flag and the relayout
 *
 * @see hpe_engine_set_focus hpe_js_dom_set_focus_hook
 */
static void hope_focus_hook(void *ud, HpeDomNode *node)
{
    HpeEngine *engine = (HpeEngine *)ud;

    hpe_engine_set_focus((HpeEngine *)ud, node);
    /* keep the form editing state (caret + change-on-blur snapshot) in sync */
    hpe_form_focus_notify(engine, node);
}

/**
 * @brief 脚本读几何属性前触发排版的回调 / Callback forcing a layout before script geometry reads
 *
 * @param[in,out] ud 引擎实例 / Engine instance
 *
 * @note 浏览器在 `offsetWidth`/`clientWidth` 这类读取上强制布局；这里做同样的事，使脚本刚建的元素也能量到尺寸 / Browsers force a layout on reads such as `offsetWidth`/`clientWidth`; doing the same here lets elements a script just built be measured
 *
 * @see hpe_engine_relayout hpe_js_dom_set_layout_hook
 */
static void hope_layout_hook(void *ud)
{
    HpeEngine *engine = (HpeEngine *)ud;
    if (engine && engine->doc)
        hpe_engine_relayout(engine);
}

/**
 * @brief 交给脚本的视口尺寸与滚动偏移 / Viewport size and scroll offsets handed to script
 *
 * @param[in,out] ud 引擎实例 / Engine instance
 * @param[out]    w 视口宽 / Viewport width
 * @param[out]    h 视口高 / Viewport height
 * @param[out]    sx 水平滚动偏移（本引擎恒为 0）/ Horizontal scroll offset (always 0 here)
 * @param[out]    sy 垂直滚动偏移 / Vertical scroll offset
 *
 * @note `getBoundingClientRect` 用它把文档坐标换算成视口坐标 / `getBoundingClientRect` uses it to map document coordinates onto the viewport
 *
 * @see hpe_js_dom_set_viewport_hook
 */
static void hope_viewport_hook(void *ud, float *w, float *h, float *sx, float *sy)
{
    HpeEngine *engine = (HpeEngine *)ud;
    if (!engine)
        return;
    *w = (float)engine->width;
    *h = (float)hpe_engine_view_height(engine);
    *sx = 0.0f;
    *sy = engine->scroll_y;
}

/**
 * @brief 设置焦点元素并同步 `:focus` 状态 / Set the focus element and sync the `:focus` state
 *
 * @details 清除旧焦点元素的 `:focus` 标记并置位新元素；`:focus` 是选择器，因此焦点变化会触发一次重排并刷新状态行。
 *          The previous focus element's `:focus` flag is cleared and the new one is set; because `:focus` is a selector the change triggers a relayout and refreshes the status line.
 *
 * @param[in,out] engine 引擎实例，NULL 时直接返回 / Engine instance, returns immediately when NULL
 * @param[in,out] node 新的焦点元素，传 NULL 表示清除焦点 / New focus element, NULL clears the focus
 *
 * @note 若 `node` 与当前焦点相同则不做任何事 / Does nothing when `node` already owns the focus
 *
 * @see hpe_engine_focused_node
 */
/**
 * @brief 派发 `focus`/`blur` 事件（焦点变化时）/ Dispatch `focus`/`blur` events on a focus change
 */
static void focus_fire_events(HpeEngine *engine, HpeDomNode *old, HpeDomNode *node)
{
    if (!engine->js)
        return;
    if (old)
        hpe_js_dom_dispatch(engine->js, old, "blur", 0, 0);
    if (node)
        hpe_js_dom_dispatch(engine->js, node, "focus", 0, 0);
}

/**
 * @brief 设置焦点元素并同步 `:focus` 状态 / Set the focus element and sync the `:focus` state
 *
 * @param[in,out] engine 引擎实例，NULL 时直接返回 / Engine instance, returns immediately when NULL
 * @param[in,out] node 新的焦点元素，`NULL` 表示清除焦点 / The new focus element, `NULL` clears the focus
 *
 * @note 清除旧焦点元素的 `:focus` 标记并置位新元素，派发 `blur`/`focus` 事件，随后重排并刷新状态行；`node` 与当前焦点相同时不做任何事 / Clears the previous focus element's `:focus` flag, sets the new one, dispatches `blur`/`focus`, then relayouts and refreshes the status line; nothing happens when `node` already owns the focus
 *
 * @see hpe_engine_focused_node
 */
void hpe_engine_set_focus(HpeEngine *engine, HpeDomNode *node)
{
    HpeDomNode *old = NULL;

    if (!engine)
        return;
    if (engine->focus_node == node) {
        if (node)
            node->focused = 1;
        return;
    }
    old = engine->focus_node;
    if (old)
        old->focused = 0;
    engine->focus_node = node;
    if (node)
        node->focused = 1;
    focus_fire_events(engine, old, node);
    hpe_engine_relayout(engine);
    hpe_engine_refresh_status(engine);
}

/**
 * @brief 取当前拥有焦点的 DOM 节点 / Get the DOM node that currently owns the focus
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @return 焦点元素，无焦点或 `engine` 为 NULL 时返回 `NULL` / The focused element, or `NULL` when nothing is focused or `engine` is `NULL`
 *
 * @see hpe_engine_set_focus
 */
HpeDomNode *hpe_engine_focused_node(HpeEngine *engine)
{
    return engine ? engine->focus_node : NULL;
}

/**
 * @brief 设置 URL 片段目标元素 / Set the URL-fragment target element
 *
 * @details 清除旧目标的 `:target` 标记并置位新元素；`:target` 是选择器，因此变化会触发一次重排。
 *          The previous target's `:target` flag is cleared and the new one is set; because `:target` is a selector the change triggers a relayout.
 *
 * @param[in,out] engine 引擎实例，NULL 时直接返回 / Engine instance, returns immediately when NULL
 * @param[in,out] node 新的片段目标元素，传 NULL 表示无目标 / New fragment target, NULL clears it
 *
 * @see hpe_engine_focused_node
 */
void hpe_engine_set_target(HpeEngine *engine, HpeDomNode *node)
{
    if (!engine)
        return;
    if (engine->doc)
        clear_target_flags(engine->doc);
    if (node)
        node->targeted = 1;
    hpe_engine_relayout(engine);
    hpe_engine_refresh_status(engine);
}

/**
 * @brief 取上次加载文档所用的字符编码 / Get the charset the last loaded document was decoded from
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @return 编码名（如 `utf-8`、`latin1`、`utf-16le`、`utf-16be`），`engine` 为 NULL 时返回空串 / The charset label (e.g. `utf-8`, `latin1`, `utf-16le`, `utf-16be`), an empty string when `engine` is NULL
 *
 * @note 直到下次加载前有效 / Valid until the next load
 */

const char *hpe_engine_document_encoding(HpeEngine *engine)
{
    return engine ? engine->doc_encoding : "";
}

/**
 * @brief 查询编码是否来自文档内 `<meta charset>` / Query whether the charset came from an in-document `<meta charset>`
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @return 来自 meta 返回 1，否则 0 / 1 when it came from meta, otherwise 0
 *
 * @note 与来自 BOM 或 UTF-8 校验的情况区分 / Distinguishes it from a BOM or UTF-8 validation
 */
int hpe_engine_meta_charset(HpeEngine *engine)
{
    return engine ? engine->meta_charset : 0;
}

/**
 * @brief 取解析后的 `<base href>` / Get the resolved `<base href>`
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @return 绝对基址，文档未声明时返回空串 / The absolute base URL, an empty string when the document declares none
 */
const char *hpe_engine_base_href(HpeEngine *engine)
{
    return engine ? engine->base_href : "";
}

/**
 * @brief 取非 stylesheet 的 `<link>` 资源数 / Get the number of non-stylesheet `<link>` resources
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @return 记录的资源提示个数（icon/preload/alternate 等），`engine` 为 NULL 时返回 0 / Number of recorded resource hints (icon/preload/alternate ...), 0 when `engine` is NULL
 *
 * @see hpe_engine_link_at
 */
int hpe_engine_link_count(HpeEngine *engine)
{
    return engine ? engine->link_count : 0;
}

/**
 * @brief 取某条资源提示的归一化 rel 与绝对 href / Get a resource hint's normalised rel token and resolved absolute href
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     index 资源提示下标 / Resource hint index
 * @param[out]    rel 接收归一化 rel token 串，可为 NULL / Receives the normalised rel token string, may be NULL
 * @param[out]    href 接收解析后的绝对地址，可为 NULL / Receives the resolved absolute URL, may be NULL
 *
 * @return `index` 有效返回 1，越界返回 0 / 1 for a valid `index`, 0 when out of range
 *
 * @note 越界时不写出任何输出 / Nothing is written when the index is out of range
 *
 * @see hpe_engine_link_count
 */
int hpe_engine_link_at(HpeEngine *engine, int index, const char **rel, const char **href)
{
    if (!engine || index < 0 || index >= engine->link_count)
        return 0;
    if (rel)
        *rel = engine->links[index].rel;
    if (href)
        *href = engine->links[index].href;
    return 1;
}
/* ---------------- hit testing & events ---------------- */



/**
 * @brief 在盒树中做命中测试，返回最深命中的盒 / Hit-test the box tree, returning the deepest matching box
 *
 * @param[in,out] box 起始盒，递归其子树 / Starting box, recursing into its subtree
 * @param[in]     x X 坐标（视口坐标）/ X coordinate in viewport space
 * @param[in]     y_vp Y 坐标（视口坐标）/ Y coordinate in viewport space
 * @param[in]     scroll 文档滚动偏移 / Document scroll offset
 *
 * @return 命中的盒，未命中返回 `NULL` / The hit box, `NULL` when nothing matched
 *
 * @note `fixed` 盒按视口坐标比较，普通流盒按文档坐标（视口 y 加滚动量）；子级优先，最深命中获胜 / `fixed` boxes compare in viewport coordinates, normal-flow boxes in document coordinates (viewport y plus scroll); children are tested first and the deepest match wins
 *
 * @see node_from_hit
 */
static HpeBox *hit_test_box(HpeBox *box, float x, float y_vp, float scroll)
{
    HpeBox *child = NULL;
    float ytest = 0;
    if (!box)
        return NULL;
    ytest = box->style.position == HPE_POS_FIXED ? y_vp : y_vp + scroll;
    if (x < box->border_box.x || ytest < box->border_box.y ||
        x > box->border_box.x + box->border_box.w ||
        ytest > box->border_box.y + box->border_box.h)
        return NULL;
    for (child = box->first_child; child; child = child->next) {
        HpeBox *r = hit_test_box(child, x, y_vp, scroll);
        if (r)
            return r; /* deepest match wins */
    }
    return box;
}

/**
 * @brief 命中 `<img usemap>` 时改判为对应的 `<area>` / Remap an `<img usemap>` hit to its `<area>`
 *
 * @param[in] hit 命中的盒 / The hit box
 * @param[in] x 横坐标（视口坐标）/ X in viewport coordinates
 * @param[in] y_doc 纵坐标（文档坐标）/ Y in document coordinates
 *
 * @return 命中的 `<area>`，否则 NULL / The matching `<area>` or NULL
 *
 * @see node_from_hit hpe_html_image_map_area
 */
static HpeDomNode *image_map_from_hit(const HpeBox *hit, float x, float y_doc)
{
    if (!hit || !hit->node || !hit->node->tag)
        return NULL;
    if (strcmp(hit->node->tag, "img") || !hpe_dom_attr(hit->node, "usemap"))
        return NULL;
    return hpe_html_image_map_area(hit->node, x - hit->border_box.x,
                                   y_doc - hit->border_box.y, hit->content_box.w,
                                   hit->content_box.h, (float)hit->repl_w, (float)hit->repl_h);
}

/**
 * @brief 由窗口坐标求命中的 DOM 元素 / Resolve the DOM element under a window coordinate
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     x X 坐标（窗口坐标）/ X coordinate in window space
 * @param[in]     y Y 坐标（窗口坐标）/ Y coordinate in window space
 *
 * @return 命中的元素节点，未命中或落在地址栏内返回 `NULL` / The hit element, `NULL` when nothing matched or the point is inside the chrome strip
 *
 * @note 减去地址栏高度后做命中测试；`<svg>` 子树无盒，改由 SVG 模块判定具体图形；客户端图像映射命中 `<area>`；非元素节点上溯到元素 / Subtracts the chrome height before hit-testing; an `<svg>` has no boxes for its children so the SVG module decides the shape; client-side image maps resolve to `<area>`; non-element nodes walk up to their element
 *
 * @see hit_test_box hpe_engine_mouse_move
 */
static HpeDomNode *node_from_hit(HpeEngine *engine, int x, int y)
{
    HpeBox *hit = NULL;
    HpeDomNode *node = NULL;
    /* mouse coords are window coords: the page viewport starts below the chrome */
    int cy = y - engine->chrome_h;
    if (cy < 0)
        return NULL;
    hit = hit_test_box(engine->root, (float)x, (float)cy, engine->scroll_y);
    node = hit ? hit->node : NULL;
    /* an <svg> has no boxes for its children, so the deepest box is the element
     * itself: ask the SVG module which shape is under the pointer. */
    if (node && node->tag && !strcmp(node->tag, "svg")) {
        HpeDomNode *shape = hpe_svg_hit_test(hit, (float)x, (float)cy + engine->scroll_y);
        if (shape)
            node = shape;
    }
    if (node && node->tag && !strcmp(node->tag, "img")) {
        HpeDomNode *area = image_map_from_hit(hit, (float)x,
                                              (float)cy + engine->scroll_y);
        if (area)
            node = area;
    }
    while (node && node->type != HPE_NODE_ELEMENT)
        node = node->parent;
    return node;
}

/**
 * @brief 清除子树的 `:hover` 标记 / Clear the `:hover` flags of a subtree
 *
 * @param[in,out] node 起始 DOM 节点 / Starting DOM node
 *
 * @note 递归自身及其所有兄弟子树 / Recurses over the node and all its siblings
 *
 * @see hpe_engine_mouse_move
 */
static void clear_hover_flags(HpeDomNode *node)
{
    for (; node; node = node->next_sibling) {
        node->hovered = 0;
        if (node->first_child)
            clear_hover_flags(node->first_child);
    }
}

/**
 * @brief 清除子树的 `:target` 标记 / Clear the `:target` flags of a subtree
 *
 * @param[in,out] node 起始 DOM 节点 / Starting DOM node
 *
 * @note 递归自身及其所有兄弟子树 / Recurses over the node and all its siblings
 *
 * @see hpe_engine_set_target
 */
static void clear_target_flags(HpeDomNode *node)
{
    for (; node; node = node->next_sibling) {
        node->targeted = 0;
        if (node->first_child)
            clear_target_flags(node->first_child);
    }
}

/**
 * @brief 解析窗口某点应显示的光标 / Resolve the cursor to show for a window point
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     x X 坐标（窗口坐标）/ X coordinate in window space
 * @param[in]     y Y 坐标（窗口坐标）/ Y coordinate in window space
 *
 * @note 地址栏条带优先（输入框内 I-beam、其余箭头）；页面内取命中盒解析出的 `cursor`（继承属性，已反映作者/UA 级联），`auto` 时文本盒用 I-beam、其余用箭头；结果存入 `engine->page_cursor` 供平台层 `query_cursor` 读取 / The chrome strip wins (I-beam in the field, arrow elsewhere); over the page the hit box's resolved `cursor` is used (an inherited property, so it already reflects the author/UA cascade), falling back to the I-beam for text boxes and the arrow otherwise; the result is stored in `engine->page_cursor` for the platform layer's `query_cursor`
 *
 * @see hpe_engine_mouse_move node_from_hit
 */
static void page_cursor_update(HpeEngine *engine, int x, int y)
{
    HpeBox *hit = NULL;
    int cur = hpe_chrome_cursor_at(engine, x, y);
    if (cur >= 0) {
        engine->page_cursor = cur;
        return;
    }
    hit = hit_test_box(engine->root, (float)x, (float)(y - engine->chrome_h), engine->scroll_y);
    if (!hit) {
        engine->page_cursor = HPE_CURSOR_DEFAULT;
        return;
    }
    if (hit->style.cursor != HPE_CURSOR_AUTO)
        engine->page_cursor = hit->style.cursor;
    else
        engine->page_cursor =
            hit->kind == HPE_BOX_TEXT ? HPE_CURSOR_TEXT : HPE_CURSOR_DEFAULT;
}

/**
 * @brief 处理指针移动：更新 `:hover` 并派发 `mousemove` / Handle a pointer move: update `:hover` and fire `mousemove`
 *
 * @param[in,out] engine 引擎实例，NULL 或无盒树时返回 0 / Engine instance, returns 0 when NULL or without a box tree
 * @param[in]     x X 坐标（窗口坐标）/ X coordinate in window space
 * @param[in]     y Y 坐标（窗口坐标）/ Y coordinate in window space
 *
 * @return 需要重绘返回 1（悬停变化或有监听器改动了页面），否则 0 / 1 when a repaint is needed (hover changed or a listener mutated the page), otherwise 0
 *
 * @note 地址栏拖选进行中时交给地址栏处理；悬停变化总是强制重排（`:hover` 是选择器），否则仅在监听器产生变更时惰性 flush / Hands off to the address bar while a drag selection is live; a hover change always forces a relayout (`:hover` is a selector), otherwise a listener-driven change is flushed lazily
 *
 * @see node_from_hit clear_hover_flags
 */
/**
 * @brief 悬停元素变化时派发 `mouseleave`/`mouseenter` / Fire `mouseleave`/`mouseenter` when the hovered element changed
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     node 新的悬停元素 / The newly hovered element
 * @param[in]     x X 坐标（窗口坐标）/ X coordinate in window space
 * @param[in]     y Y 坐标（窗口坐标）/ Y coordinate in window space
 *
 * @note 事件对象带坐标与 `related`（指针来自的旧元素）；无 JS 上下文时不派发 / The event object carries the coordinates and `related` (the element the pointer came from); nothing is dispatched without a JS context
 *
 * @see hpe_engine_mouse_move
 */
static void hover_notify(HpeEngine *engine, HpeDomNode *node, int x, int y)
{
    HpeJsEventInit init = {0};
    if (!engine->js)
        return;
    memset(&init, 0, sizeof(init));
    init.client_x = x;
    init.client_y = y - engine->chrome_h;
    init.related = engine->hover_node; /* where the pointer came from */
    init.pointer_id = 1;
    init.pointer_type = "mouse";
    init.is_primary = 1;
    if (engine->hover_node) {
        hpe_js_dom_dispatch_self(engine->js, engine->hover_node, "mouseleave", &init);
        hpe_js_dom_dispatch_self(engine->js, engine->hover_node, "pointerleave", &init);
    }
    if (node) {
        hpe_js_dom_dispatch_self(engine->js, node, "mouseenter", &init);
        hpe_js_dom_dispatch_self(engine->js, node, "pointerenter", &init);
    }
}

/**
 * @brief 处理指针移动：更新 `:hover` 并派发 `mousemove` / Handle a pointer move: update `:hover` and fire `mousemove`
 *
 * @param[in,out] engine 引擎实例，NULL 或无盒树时返回 0 / Engine instance, returns 0 when NULL or without a box tree
 * @param[in]     x X 坐标（窗口坐标）/ X coordinate in window space
 * @param[in]     y Y 坐标（窗口坐标）/ Y coordinate in window space
 *
 * @return 需要重绘返回 1（悬停变化或有监听器改动了页面），否则 0 / 1 when a repaint is needed (hover changed or a listener mutated the page), otherwise 0
 *
 * @note 地址栏拖选进行中时交给地址栏处理；悬停变化总是强制重排（`:hover` 是选择器），否则仅在监听器产生变更时惰性 flush / Hands off to the address bar while a drag selection is live; a hover change always forces a relayout (`:hover` is a selector), otherwise a listener-driven change is flushed lazily
 *
 * @see node_from_hit clear_hover_flags
 */
int hpe_engine_mouse_move(HpeEngine *engine, int x, int y)
{
    HpeDomNode *node = NULL;
    int hover_changed = 0, fired = 0;

    if (!engine || !engine->root)
        return 0;
    page_cursor_update(engine, x, y);
    /* a live page-scrollbar drag keeps tracking the pointer, even off the gutter */
    if (engine->page_sb_drag) {
        page_scrollbar_seek(engine, (float)y);
        hpe_engine_refresh_status(engine);
        return 1;
    }
    /* a drag that started inside the address bar keeps receiving the moves, even
     * once the pointer leaves the strip */
    if (hpe_chrome_mouse_move(engine, x, y))
        return 1;
    /* an in-progress page selection drag extends with the pointer */
    if (engine->sel_drag && hpe_sel_mouse_move(engine, x, y) &&
        engine->dirty == HPE_DIRTY_NONE)
        engine->dirty = HPE_DIRTY_FULL;
    node = node_from_hit(engine, x, y); /* NULL inside the chrome strip */

    hover_changed = node != engine->hover_node;
    if (hover_changed) {
        clear_hover_flags(engine->doc);
        if (node)
            node->hovered = 1;
        hover_notify(engine, node, x, y);
        engine->hover_node = node;
    }

    drag_move(engine, x, y);
    if (engine->js && node) {
        pointer_dispatch(engine, "pointermove", x, y, 0, engine->pointer_buttons,
                         1, "mouse", 0, 0, NULL);
        if (hpe_js_dom_dispatch(engine->js, node, "mousemove", x, y - engine->chrome_h))
            fired = 1;
    }

    /* a hover change always needs a fresh cascade (":hover" is a selector the
     * style resolver evaluates), so force; handlers may also have edited the DOM
     * -- the flush picks those up at whatever depth the sink recorded. */
    if (hover_changed) {
        hpe_engine_relayout(engine);
        hpe_engine_refresh_status(engine);
    } else if (fired && engine->reflow_need != HPE_REFLOW_NONE) {
        hpe_engine_flush(engine, 0);
        hpe_engine_refresh_status(engine);
    }
    return hover_changed || fired;
}

/**
 * @brief 推进地址栏插入符闪烁时钟 / Advance the address-bar caret blink clock
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 *
 * @return 闪烁相位翻转返回 1（调用方应标记地址栏重绘），否则 0 / 1 when the blink phase flipped (the caller should mark the bar for repaint), otherwise 0
 *
 * @note 累积自上次推进以来的秒数（截断到 0.5s 以内）；焦点、插入符位置或选区端点变化时重启周期并立即可见；相位为 0.5s 可见 + 0.5s 隐藏，有选区时隐藏（与 Chrome 一致）。由 `hpe_engine_tick` 与 `hpe_chrome_paint` 共同驱动，因累积的是真实流逝时间，重复调用不会产生漂移 / Accumulates the seconds since the last advance (clamped within 0.5s); a focus, caret-position or selection-end change restarts the cycle and shows the caret immediately; the phase is 0.5s visible + 0.5s hidden, and the caret hides while a selection is live (matching Chrome). Driven from both `hpe_engine_tick` and `hpe_chrome_paint`; because it accumulates real elapsed time, repeated calls cause no drift
 *
 * @see hpe_engine_tick hpe_chrome_paint
 */
int hpe_engine_caret_advance(HpeEngine *engine)
{
    double now = 0, dt = 0;
    int key = 0, on = 0;

    if (!engine)
        return 0;
    now = hpe_time_seconds();
    dt = now - engine->tick_last;
    if (dt < 0.0 || dt > 0.5)
        dt = dt < 0.0 ? 0.0 : 0.5;
    engine->tick_last = now;
    /* any focus/caret/selection change restarts the cycle with the caret shown */
    key = engine->addr_focus ? engine->addr_caret ^ (engine->addr_anchor << 16) : -1;
    if (key != engine->caret_key) {
        engine->caret_key = key;
        engine->caret_t = 0.0;
        on = engine->addr_focus && engine->addr_caret == engine->addr_anchor;
    } else {
        engine->caret_t += dt;
        on = engine->addr_focus && engine->addr_caret == engine->addr_anchor &&
             fmod(engine->caret_t, 1.0) < 0.5;
    }
    if (on == engine->caret_on)
        return 0;
    engine->caret_on = on;
    return 1;
}

/**
 * @brief 泵到期定时器与 rAF 回调 / Drain due timers and rAF callbacks
 *
 * @param[in,out] engine 引擎实例，NULL 时返回 0 / Engine instance, returns 0 when NULL
 *
 * @return 有回调运行、动画在途或插入符闪烁相位翻转返回 1（页面应重绘），否则 0 / 1 when a callback ran, an animation is in flight or the caret blink phase flipped (the page should be repainted), otherwise 0
 *
 * @note 有回调或动画活动时惰性 flush 并刷新状态；动画时钟与插入符时钟均独立于 JS 上下文，无脚本时同样工作 / Lazily flushes and refreshes the status when a callback ran or an animation is in flight; both the animation clock and the caret clock run independently of the JS context, so they work without scripts
 *
 * @see hpe_engine_flush hpe_engine_caret_advance hpe_anim_tick
 */
int hpe_engine_tick(HpeEngine *engine)
{
    int fired = 0;
    int caret_repaint = 0;
    int anim_active = 0;
    int smooth_active = 0;
    int bubble_active = 0;
    if (!engine)
        return 0;
    caret_repaint = hpe_engine_caret_advance(engine);
    if (caret_repaint && engine->dirty == HPE_DIRTY_NONE)
        engine->dirty = HPE_DIRTY_CHROME;
    anim_active = hpe_anim_tick(engine);
    bubble_active = hope_bubble_tick(engine);
    if (bubble_active && engine->dirty == HPE_DIRTY_NONE)
        engine->dirty = HPE_DIRTY_FULL;
    if (anim_active && engine->reflow_need < engine->anim.reflow_need)
        engine->reflow_need = engine->anim.reflow_need;
    if (anim_active) {
        hpe_engine_flush(engine, 0);
        hpe_engine_refresh_status(engine);
    }
    /* smooth scrolling runs off the same animation clock */
    smooth_active = hope_smooth_tick(engine);
    if (smooth_active && engine->dirty == HPE_DIRTY_NONE)
        engine->dirty = HPE_DIRTY_SCROLL;
    {
        /* media shares the animation clock, so HOPE_TEST_ANIM_STEP also gives
         * deterministic playback positions in headless dumps */
        double now = engine->anim.clock;
        double dt = now - g_media_clock;
        if (dt > 0.0) {
            g_media_clock = now;
            if (hpe_media_tick(dt) && engine->dirty == HPE_DIRTY_NONE)
                engine->dirty = HPE_DIRTY_FULL;
        }
    }
    if (!engine->js)
        return caret_repaint || anim_active || smooth_active || bubble_active;
    hpe_js_run_timers(engine->js, hpe_time_seconds(), &fired);
    hpe_js_observers_pump(engine->js);
    if (fired) {
        hpe_engine_flush(engine, 0); /* only relayout if a timer touched the DOM */
        hpe_engine_refresh_status(engine);
    }
    return fired || caret_repaint || anim_active || smooth_active || bubble_active;
}

/**
 * @brief 派发一次鼠标按下 / 抬起 / Deliver a mouse press/release
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     x X 坐标（窗口坐标）/ X coordinate in window space
 * @param[in]     y Y 坐标（窗口坐标）/ Y coordinate in window space
 * @param[in]     button 鼠标按键（0 = 左键）/ Mouse button (0 = left)
 * @param[in]     down 按下为 1、抬起为 0 / 1 when pressed, 0 when released
 *
 * @return 页面发生变更返回 1（引擎已重排，窗口应重绘），否则 0 / 1 when the page mutated (the engine already relaid-out and the window should repaint), otherwise 0
 *
 * @note 等价于修饰键掩码为 0 的 `hpe_engine_mouse_event_mods` / Equivalent to calling `hpe_engine_mouse_event_mods` with a zero modifier mask
 *
 * @see hpe_engine_mouse_event_mods
 */
int hpe_engine_mouse_event(HpeEngine *engine, int x, int y, int button, int down)
{
    return hpe_engine_mouse_event_mods(engine, x, y, button, down, 0);
}

/**
 * @brief 带修饰键地派发一次鼠标按下 / 抬起 / Deliver a mouse press/release with modifiers
 *
 * @param[in,out] engine 引擎实例，NULL 或无盒树时返回 0 / Engine instance, returns 0 when NULL or without a box tree
 * @param[in]     x X 坐标（窗口坐标）/ X coordinate in window space
 * @param[in]     y Y 坐标（窗口坐标）/ Y coordinate in window space
 * @param[in]     button 鼠标按键（当前未使用）/ Mouse button (currently unused)
 * @param[in]     down 按下为 1、抬起为 0 / 1 when pressed, 0 when released
 * @param[in]     mods 修饰键掩码 / Modifier mask
 *
 * @return 触发监听器或使地址栏失焦返回 1，否则 0 / 1 when a listener fired or the address bar was blurred, otherwise 0
 *
 * @note 落在地址栏条带内或拖选进行中时交给地址栏；点击页面使地址栏失焦；抬起时依次派发 `mousedown`/`mouseup`/`click`，并按记录的变更做惰性 flush / Points inside the chrome strip or an in-progress drag go to the address bar; clicking the page blurs the bar; a release dispatches `mousedown`/`mouseup`/`click` in turn and lazily flushes the recorded mutations
 *
 * @see hpe_engine_mouse_event
 */
/**
 * @brief 跟踪 `:active` 指针下的元素 / Track the `:active` element under the pointer
 *
 * @param[in,out] engine 引擎实例，提供活动元素槽 / Engine instance, supplies the active-element slot
 * @param[in,out] node 指针当前所在的节点 / The node currently under the pointer
 * @param[in]     down 按下为 1、抬起为 0 / 1 when pressed, 0 when released
 *
 * @return 活动元素发生变化返回 1（调用方据此重级联），否则 0 / 1 when the active element changed (so the caller recascades), otherwise 0
 *
 * @note 按下时把 `active` 标记从旧元素移到 `node`，抬起时清除该标记 / A press moves the `active` flag from the old element to `node`, a release clears it
 */
static int mouse_track_active(HpeEngine *engine, HpeDomNode *node, int down)
{
    if (down) {
        if (node == engine->active_node)
            return 0;
        if (engine->active_node)
            engine->active_node->active = 0;
        engine->active_node = node;
        node->active = 1;
        return 1;
    }
    if (engine->active_node) {
        engine->active_node->active = 0;
        engine->active_node = NULL;
        return 1;
    }
    return 0;
}

/**
 * @brief 点击 `<summary>` 时切换所属 `<details>` 并派发 toggle 事件 / Toggle the owning `<details>` on a summary click and fire toggle events
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in,out] node 被点击的节点 / The clicked node
 *
 * @return 有默认行为发生返回 1（调用方据此 flush）/ 1 when a default action ran (so the caller flushes)
 */
static int details_click(HpeEngine *engine, HpeDomNode *node)
{
    HpeDomNode *details = hpe_details_owner(node);
    HpeJsEventInit init = {0};
    int prevented = 0, was_open = 0;

    if (!details || !engine->js)
        return 0;
    was_open = hpe_details_is_open(details);
    memset(&init, 0, sizeof(init));
    init.new_state = was_open ? "closed" : "open";
    hpe_js_dom_dispatch_cancelable(engine->js, details, "beforetoggle", &init, &prevented);
    if (prevented)
        return 1; /* a handler ran (even though it vetoed the state change) */
    hpe_details_toggle(details);
    memset(&init, 0, sizeof(init));
    init.new_state = was_open ? "closed" : "open";
    hpe_js_dom_dispatch_ex(engine->js, details, "toggle", &init);
    return 1;
}

/* Press dispatches `mousedown`; release dispatches `mouseup` then `click`.
 * The click's form-control default behaviour (toggle, radio group, submit /
 * reset, select cycling, label forwarding) runs after the event dispatch. */

/**
 * @brief 记录一次可能的拖放起点 / Record a possible drag-and-drop origin
 */
static void drag_press(HpeEngine *engine, HpeDomNode *node, int x, int y)
{
    const char *draggable = NULL;
    engine->drag_node = NULL;
    engine->drag_active = 0;
    engine->drag_allowed = 0;
    if (!engine->js)
        return;
    draggable = hpe_dom_attr(node, "draggable");
    if (!draggable || strcmp(draggable, "true"))
        return;
    engine->drag_node = node;
    engine->drag_start_x = x;
    engine->drag_start_y = y;
}

/**
 * @brief 在移动中启动/推进 HTML 拖放 / Start or advance an HTML drag on pointer move
 */
static void drag_move(HpeEngine *engine, int x, int y)
{
    int dx = 0, dy = 0;
    if (!engine->drag_node || !engine->js)
        return;
    dx = x - engine->drag_start_x;
    dy = y - engine->drag_start_y;
    if (!engine->drag_active) {
        if (!hpe_drag_threshold_reached(dx, dy))
            return;
        hpe_js_dom_drag_data_clear(engine->js);
        engine->drag_active = 1;
        hpe_engine_drag_event(engine, engine->drag_start_x, engine->drag_start_y, 0);
    }
    if (engine->drag_active)
        hpe_engine_drag_event(engine, x, y, 1);
}

/**
 * @brief 派发一次鼠标按下/抬起的全部事件 / Dispatch the full sequence of events for one mouse press or release
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in,out] node 鼠标下的命中节点 / The hit node under the pointer
 * @param[in]     x X 坐标（窗口坐标）/ X coordinate in window space
 * @param[in]     y Y 坐标（窗口坐标）/ Y coordinate in window space
 * @param[in]     button 鼠标按键（0 左、2 右）/ Mouse button (0 left, 2 right)
 * @param[in]     down 按下为 1、抬起为 0 / 1 when pressed, 0 when released
 * @param[in]     mods 修饰键掩码 / Modifier mask
 *
 * @return 有事件监听器或默认行为发生返回 1，否则 0 / 1 when any listener or default action ran, otherwise 0
 *
 * @note 按下派发 `pointerdown`/`mousedown` 并记录拖拽起点；右键改走 `contextmenu`；抬起依次派发 `pointerup`/`mouseup`/`click` 及表单、`<summary>` 默认行为，拖拽进行中则派发 `drop`/`dragend` / A press dispatches `pointerdown`/`mousedown` and records a drag origin; the right button goes to `contextmenu`; a release dispatches `pointerup`/`mouseup`/`click` plus the form and `<summary>` default behaviours, or `drop`/`dragend` while a drag is in progress
 */
static int mouse_dispatch_events(HpeEngine *engine, HpeDomNode *node, int x, int y,
                                 int button, int down, int mods)
{
    int fired = 0;
    int py = y - engine->chrome_h;
    if (down) {
        if (button == 2) {
            int prevented = 0;
            return hpe_engine_contextmenu(engine, x, y, button, mods, &prevented);
        }
        pointer_dispatch(engine, "pointerdown", x, y, button, 1 << (button & 7),
                         1, "mouse", mods, 0, NULL);
        if (hpe_js_dom_dispatch(engine->js, node, "mousedown", x, py))
            fired = 1;
        drag_press(engine, node, x, y);
        return fired;
    }
    if (engine->drag_active) {
        if (engine->drag_allowed)
            hpe_engine_drag_event(engine, x, y, 2);
        hpe_engine_drag_event(engine, x, y, 3);
        engine->drag_active = 0;
        engine->drag_node = NULL;
        return 1;
    }
    pointer_dispatch(engine, "pointerup", x, y, button, 0, 1, "mouse", mods, 0, NULL);
    if (hpe_js_dom_dispatch(engine->js, node, "mouseup", x, py))
        fired = 1;
    if (button == 0) {
        if (hpe_js_dom_dispatch(engine->js, node, "click", x, py))
            fired = 1;
        if (node->tag && (!strcmp(node->tag, "audio") || !strcmp(node->tag, "video")) &&
            node->box) {
            const HpeBox *bb = (const HpeBox *)node->box;
            HpeRect r = bb->content_box;
            if (hpe_media_click(node, x - r.x, py + engine->scroll_y - r.y, r.w, r.h))
                fired = 1;
        }
        if (hpe_form_click(engine, node, x, py))
            fired = 1;
        if (details_click(engine, node))
            fired = 1;
    }
    return fired;
}

/**
 * @brief 把一次页面按压/抬起喂给选区模块 / Feed one page press/release into the selection module
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     x X 坐标（窗口坐标）/ X coordinate in window space
 * @param[in]     y Y 坐标（窗口坐标）/ Y coordinate in window space
 * @param[in]     down 按下为 1、抬起为 0 / 1 when pressed, 0 when released
 * @param[in]     mods 修饰键掩码 / Modifier mask
 *
 * @return 选区状态发生变化返回 1，否则 0 / 1 when the selection changed, otherwise 0
 *
 * @note 按下开始/折叠/扩展选区，抬起只结束拖拽；变化处标记整帧重绘 / A press starts, collapses or extends the selection, a release only ends the drag; changes mark a full repaint
 *
 * @see hpe_sel_mouse_down hpe_sel_mouse_up
 */
static int sel_mouse_feed(HpeEngine *engine, int x, int y, int down, int mods)
{
    if (down) {
        if (hpe_sel_mouse_down(engine, x, y, mods)) {
            if (engine->dirty == HPE_DIRTY_NONE)
                engine->dirty = HPE_DIRTY_FULL;
            return 1;
        }
        return 0;
    }
    hpe_sel_mouse_up(engine);
    return 0;
}

/**
 * @brief 带修饰键地派发一次鼠标按下 / 抬起 / Deliver a mouse press/release with modifiers
 *
 * @param[in,out] engine 引擎实例，NULL 或无盒树时返回 0 / Engine instance, returns 0 when NULL or without a box tree
 * @param[in]     x X 坐标（窗口坐标）/ X coordinate in window space
 * @param[in]     y Y 坐标（窗口坐标）/ Y coordinate in window space
 * @param[in]     button 鼠标按键（当前未使用）/ Mouse button (currently unused)
 * @param[in]     down 按下为 1、抬起为 0 / 1 when pressed, 0 when released
 * @param[in]     mods 修饰键掩码 / Modifier mask
 *
 * @return 触发监听器或使地址栏失焦返回 1，否则 0 / 1 when a listener fired or the address bar was blurred, otherwise 0
 *
 * @note 落在地址栏条带内或拖选进行中时交给地址栏；点击页面使地址栏失焦；抬起时依次派发 `mousedown`/`mouseup`/`click`，并按记录的变更做惰性 flush / Points inside the chrome strip or an in-progress drag go to the address bar; clicking the page blurs the bar; a release dispatches `mousedown`/`mouseup`/`click` in turn and lazily flushes the recorded mutations
 *
 * @see hpe_engine_mouse_event
 */
int hpe_engine_mouse_event_mods(HpeEngine *engine, int x, int y, int button, int down, int mods)
{
    HpeDomNode *node = NULL;
    int fired = 0;
    int blurred = 0;
    int sel_changed = 0;
    int active_changed = 0;

    if (!engine || !engine->root)
        return 0;
    page_cursor_update(engine, x, y);
    /* any page press dismisses the transient validation bubble */
    if (down)
        hope_bubble_dismiss(engine);

    /* the page scrollbar is chrome: it takes precedence over the page */
    if (page_scrollbar_mouse(engine, x, y, down))
        return 1;

    /* clicks inside the chrome strip focus the address bar instead of the page */
    if (engine->chrome_h > 0 && (y < engine->chrome_h || engine->addr_drag))
        return hpe_chrome_mouse(engine, x, y, down, mods);
    if (engine->chrome_h > 0 && engine->addr_focus) {
        engine->addr_focus = 0; /* clicking the page leaves the address bar */
        engine->ime_comp_len = 0;
        if (engine->dirty == HPE_DIRTY_NONE)
            engine->dirty = HPE_DIRTY_CHROME;
        blurred = 1;
    }
    /* page text selection: a press starts or collapses it, a release ends the
     * drag; Shift+click extends an existing selection */
    sel_changed = button == 0 ? sel_mouse_feed(engine, x, y, down, mods) : 0;
    if (!engine->js)
        return blurred || sel_changed;

    node = node_from_hit(engine, x, y);
    if (!node)
        return blurred;
    if (button == 0 && down && hpe_editable_is(node))
        hpe_engine_set_focus(engine, node);
    active_changed = button == 0 ? mouse_track_active(engine, node, down) : 0;
    fired = mouse_dispatch_events(engine, node, x, y, button, down, mods);

    if (active_changed)
        hpe_engine_relayout(engine); /* :active is a selector, recascade */
    if (fired || active_changed) {
        /* the handlers may have changed the DOM; only do the work their
         * mutations call for (a click that toggles a colour skips layout) */
        hpe_engine_flush(engine, 0);
        hpe_engine_refresh_status(engine);
    }
    return fired || blurred || active_changed;
}

/**
 * @brief 测试钩子：对指定 id 的元素触发一次点击 / Test hook: fire a click on the element with the given id
 *
 * @param[in,out] engine 引擎实例，无 JS 上下文时返回 0 / Engine instance, returns 0 without a JS context
 * @param[in]     id 目标元素的 id / id of the target element
 *
 * @return 找到并派发了事件返回 1，否则 0 / 1 when the element was found and the events dispatched, otherwise 0
 *
 * @note 由 `HOPE_TEST_CLICK` 使用；用广度优先遍历按 id 找元素，再依次派发 `mousedown`/`mouseup`/`click` 并 flush，无需窗口即可走真实事件路径 / Used by `HOPE_TEST_CLICK`; finds the element by id with a breadth-first walk, then dispatches `mousedown`/`mouseup`/`click` and flushes, exercising the real event path without a window
 *
 * @see run_test_hooks
 */
static int click_element_by_id(HpeEngine *engine, const char *id)
{
    HpeDomNode **queue = NULL;
    int qh = 0, qt = 0, qcap = HPE_MEDIUM_BUF;
    HpeDomNode *found = NULL;
    HpeDomNode *n = engine->doc;

    if (!engine->js || !id || !*id)
        return 0;
    queue = (HpeDomNode **)malloc(sizeof(HpeDomNode *) * (size_t)qcap);
    if (!queue)
        return 0;
    queue[qt++] = n;
    while (qh < qt) {
        HpeDomNode *cur = queue[qh++];
        HpeDomNode *c = NULL;
        for (c = cur->first_child; c; c = c->next_sibling) {
            if (c->type == HPE_NODE_ELEMENT) {
                const char *aid = hpe_dom_attr(c, "id");
                if (aid && strcmp(aid, id) == 0) {
                    found = c;
                    break;
                }
                if (qt < qcap)
                    queue[qt++] = c;
            }
        }
        if (found)
            break;
    }
    free(queue);
    if (!found)
        return 0;
    hpe_js_dom_dispatch(engine->js, found, "mousedown", 0, 0);
    hpe_js_dom_dispatch(engine->js, found, "mouseup", 0, 0);
    hpe_js_dom_dispatch(engine->js, found, "click", 0, 0);
    /* the click's form-control default behaviour runs on the same path the
     * real mouse takes (toggle, radio group, select cycling, submit / reset) */
    hpe_form_click(engine, found, 0, 0);
    details_click(engine, found);
    hpe_engine_flush(engine, 0);
    hpe_engine_refresh_status(engine);
    return 1;
}

/**
 * @brief 按广度优先遍历找 id 元素 / Find an element by id with a breadth-first walk
 */
static HpeDomNode *find_element_by_id(HpeEngine *engine, const char *id)
{
    HpeDomNode **queue = NULL;
    int qh = 0, qt = 0, qcap = HPE_MEDIUM_BUF;
    HpeDomNode *found = NULL;
    HpeDomNode *n = engine->doc;

    if (!id || !*id)
        return NULL;
    queue = (HpeDomNode **)malloc(sizeof(HpeDomNode *) * (size_t)qcap);
    if (!queue)
        return NULL;
    queue[qt++] = n;
    while (qh < qt) {
        HpeDomNode *cur = queue[qh++];
        HpeDomNode *c = NULL;
        for (c = cur->first_child; c; c = c->next_sibling) {
            if (c->type == HPE_NODE_ELEMENT) {
                const char *aid = hpe_dom_attr(c, "id");
                if (aid && strcmp(aid, id) == 0) {
                    found = c;
                    break;
                }
                if (qt < qcap)
                    queue[qt++] = c;
            }
        }
        if (found)
            break;
    }
    free(queue);
    return found;
}

/**
 * @brief 测试钩子：聚焦控件并逐字符输入 / Test hook: focus a control and type text
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     spec `id:text`（text 为 UTF-8 文本）/ `id:text` (text is UTF-8)
 *
 * @note 由 `HOPE_TEST_FORM_TYPE` 使用；聚焦后把每个码点作为可打印键事件喂给引擎，
 *       走真实编辑路径（插入 + `input` 事件）/ Used by `HOPE_TEST_FORM_TYPE`; after
 *       focusing, every code point is fed to the engine as a printable key event,
 *       exercising the real edit path (insert plus `input` events)
 */
static void type_into_by_id(HpeEngine *engine, const char *spec)
{
    char id[128] = {0};
    const char *text = NULL;
    HpeDomNode *node = NULL;
    const char *p = NULL;

    if (!engine->js || !spec || !(text = strchr(spec, ':')))
        return;
    snprintf(id, sizeof(id), "%.*s", (int)(text - spec), spec);
    node = find_element_by_id(engine, id);
    if (!node)
        return;
    hpe_form_focus_notify(engine, node);
    for (p = text + 1; *p;) {
        uint32_t cp = 0;
        int n = hpe_utf8_next(p, &cp);
        if (n <= 0)
            break;
        hpe_engine_key_event(engine, 0, (int)cp, 0, 0, 0);
        p += n;
    }
}

/**
 * @brief 测试钩子：打印控件状态快照 / Test hook: print a control state snapshot
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     id 目标控件 id / id of the target control
 *
 * @note 由 `HOPE_TEST_FORM_SNAP` 使用；输出 `FORM-SNAP <id> value=<v> checked=<0|1>
 *       disabled=<0|1>` 供无头断言 / Used by `HOPE_TEST_FORM_SNAP`; prints
 *       `FORM-SNAP <id> value=<v> checked=<0|1> disabled=<0|1>` for headless asserts
 */
static void form_snap_by_id(HpeEngine *engine, const char *id)
{
    HpeDomNode *node = find_element_by_id(engine, id);
    char val[256] = {0};

    if (!node)
        return;
    hpe_form_value_get(node, val, (int)sizeof(val));
    printf("FORM-SNAP %s value=%s checked=%d disabled=%d\n", id, val,
           hpe_dom_attr(node, "checked") ? 1 : 0, hpe_dom_attr(node, "disabled") ? 1 : 0);
}

/**
 * @brief 测试钩子：把指定 id 元素的文本内容打印到 stdout / Test hook: print the text content of the element with the given id to stdout
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     id 目标元素的 id，空则直接返回 / id of the target element, returns early when empty
 *
 * @note 由 `HOPE_TEST_TEXT` 使用；深度优先收集子树文本后换行输出，找不到 id 时打印 `<no element id=...>`；供无头运行断言脚本对 DOM 的修改 / Used by `HOPE_TEST_TEXT`; concatenates the subtree's text and prints it followed by a newline, printing `<no element id=...>` when the id is absent; lets headless runs assert script-driven DOM updates
 *
 * @see run_test_hooks
 */
static void print_text_by_id(HpeEngine *engine, const char *id)
{
    HpeDomNode *stack[256] = {0};
    int sp = 0;
    HpeDomNode *n = engine->doc;

    if (!id || !*id)
        return;
    stack[sp++] = n;
    while (sp > 0) {
        HpeDomNode *cur = stack[--sp];
        HpeDomNode *c = NULL;
        if (cur->type == HPE_NODE_ELEMENT) {
            const char *aid = hpe_dom_attr(cur, "id");
            if (aid && strcmp(aid, id) == 0) {
                /* found: print own subtree text */
                HpeDomNode *tstack[256] = {0};
                int tsp = 0;
                tstack[tsp++] = cur;
                while (tsp > 0) {
                    HpeDomNode *t = tstack[--tsp];
                    HpeDomNode *tc = NULL;
                    if (t->type == HPE_NODE_TEXT && t->text)
                        fprintf(stdout, "%s", t->text);
                    for (tc = t->first_child; tc; tc = tc->next_sibling)
                        if (tsp < HPE_SMALL_BUF)
                            tstack[tsp++] = tc;
                }
                fprintf(stdout, "\n");
                return;
            }
        }
        for (c = cur->first_child; c; c = c->next_sibling)
            if (sp < HPE_SMALL_BUF)
                stack[sp++] = c;
    }
    fprintf(stdout, "<no element id=%s>\n", id);
}
