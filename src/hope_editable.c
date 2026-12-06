/* Hope UI Engine - contenteditable default editing actions (v0.35)
 *
 * 子集：只编辑焦点元素内的第一个（或选区所在的）文本节点，按 UTF-8 码点边界
 * 插入/删除，编辑后派发 `input` 与 document 上的 `selectionchange`。
 * Subset: edits the first (or selected) text node inside the focused element,
 * inserts/erases on UTF-8 code-point boundaries and fires `input` plus a
 * document-level `selectionchange`.
 */
#include "hope_editable.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/hpe_util.h"
#include "js/hpe_js_dom.h"

/* 编辑缓冲区上限 / Editing buffer capacity */
#define HPE_EDIT_BUF_MAX 2048

/**
 * @brief 判断节点是否可编辑 / Test whether a node is contenteditable
 *
 * @param[in] node DOM 节点 / DOM node
 *
 * @return 非 false 的 contenteditable 返回 1 / 1 when `contenteditable` is not false
 */
int hpe_editable_is(const HpeDomNode *node)
{
    const char *v = NULL;
    if (!node || node->type != HPE_NODE_ELEMENT)
        return 0;
    v = hpe_dom_attr(node, "contenteditable");
    if (!v)
        return 0;
    return strcmp(v, "false") && strcmp(v, "0") && strcmp(v, "inherit");
}

/**
 * @brief 求光标前一个 UTF-8 码点的字节偏移 / Byte offset of the previous code point
 *
 * @param[in] s 文本 / Text
 * @param[in] off 当前偏移 / Current offset
 *
 * @return 前一码点起点 / Start of the previous code point
 */
static int edit_prev(const char *s, int off)
{
    int p = off - 1;
    while (p > 0 && ((unsigned char)s[p] & 0xC0u) == 0x80u)
        p--;
    return p < 0 ? 0 : p;
}

/**
 * @brief 求光标后一个 UTF-8 码点的字节偏移 / Byte offset of the next code point
 *
 * @param[in] s 文本 / Text
 * @param[in] off 当前偏移 / Current offset
 * @param[in] len 文本长度 / Text length
 *
 * @return 下一码点后的偏移 / Offset after the next code point
 */
static int edit_next(const char *s, int off, int len)
{
    int p = off;
    if (p >= len)
        return off;
    while (p < len && ((unsigned char)s[p] & 0xC0u) == 0x80u)
        p++;
    return p + 1 <= len ? p + 1 : len;
}

/**
 * @brief 节点是否位于可编辑元素内 / Test whether a node is inside an editable element
 *
 * @param[in] node 待测试节点 / Node to test
 * @param[in] host 可编辑元素 / Editable element
 *
 * @return 位于其内返回 1 / 1 when the node is inside the host
 */
static int edit_in_host(const HpeDomNode *node, const HpeDomNode *host)
{
    for (; node; node = node->parent)
        if (node == host)
            return 1;
    return 0;
}

/**
 * @brief 求当前编辑的文本节点与偏移 / Resolve the text node and caret offset
 *
 * @param[in] engine 引擎实例 / Engine instance
 * @param[out] out 接收文本节点 / Receives the text node
 * @param[out] off 接收偏移 / Receives the byte offset
 *
 * @return 找到返回 1，否则 0 / 1 when found, 0 otherwise
 */
static int edit_text_at(const HpeEngine *engine, HpeDomNode **out, int *off)
{
    HpeDomNode *n = NULL;
    *off = 0;
    if (edit_in_host(engine->sel_focus.node, engine->focus_node)) {
        *out = engine->sel_focus.node;
        *off = engine->sel_focus.off;
        return 1;
    }
    for (n = engine->focus_node->first_child; n; n = n->next_sibling) {
        if (n->type == HPE_NODE_TEXT) {
            *out = n;
            *off = n->text ? (int)strlen(n->text) : 0;
            return 1;
        }
    }
    return 0;
}

/**
 * @brief 替换文本节点内容并同步选区 / Replace a text node's content and move the caret
 *
 * @param[in,out] node 文本节点 / Text node
 * @param[in] text 新内容 / New content
 */
static void edit_apply(HpeDomNode *node, const char *text)
{
    size_t n = strlen(text);
    char *buf = (char *)hpe_alloc(n + 1);
    if (!buf)
        return;
    memcpy(buf, text, n + 1);
    if (node->text)
        hpe_free(node->text);
    node->text = buf;
    return;
}

/**
 * @brief 派发编辑事件 / Fire the edit events
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 */
static void edit_events(HpeEngine *engine)
{
    if (!engine->js)
        return;
    hpe_js_dom_dispatch(engine->js, engine->focus_node, "input", 0, 0);
    hpe_js_dom_dispatch(engine->js, engine->doc, "selectionchange", 0, 0);
}

/**
 * @brief 处理焦点可编辑元素的键盘默认行为 / Apply a key's default action on the focused editable
 *
 * @param[in,out] engine 引擎实例 / Engine instance
 * @param[in]     vk 虚拟键码 / Virtual key code
 * @param[in]     printable 可打印码点 / Printable code point
 * @param[in]     mods 修饰键掩码 / Modifier mask
 *
 * @return 文本被修改返回 1，否则 0 / 1 when the text changed, 0 otherwise
 */
int hpe_editable_key(HpeEngine *engine, int vk, int printable, int mods)
{
    HpeDomNode *text = NULL;
    char buf[HPE_EDIT_BUF_MAX] = {0};
    int off = 0, len = 0, changed = 0;
    if (!engine || !engine->focus_node || (mods & HPE_MOD_CTRL) != 0 ||
        !hpe_editable_is(engine->focus_node) || !edit_text_at(engine, &text, &off))
        return 0;
    snprintf(buf, sizeof(buf), "%s", text->text ? text->text : "");
    len = (int)strlen(buf);
    if (printable > 0 && off >= 0 && off <= len && len < HPE_EDIT_BUF_MAX - 8) {
        char ins[8] = {0};
        int n = hpe_utf8_encode(printable, ins);
        ins[n] = '\0';
        memmove(buf + off + n, buf + off, (size_t)(len - off) + 1);
        memcpy(buf + off, ins, (size_t)n);
        off += n;
        changed = 1;
    } else if (vk == HPE_KEY_BACKSPACE && off > 0) {
        int prev = edit_prev(buf, off);
        memmove(buf + prev, buf + off, (size_t)(len - off) + 1);
        off = prev;
        changed = 1;
    } else if (vk == HPE_KEY_DELETE && off < len) {
        int next = edit_next(buf, off, len);
        memmove(buf + off, buf + next, (size_t)(len - next) + 1);
        changed = 1;
    }
    if (!changed)
        return 0;
    edit_apply(text, buf);
    engine->sel_anchor.node = text;
    engine->sel_anchor.off = off;
    engine->sel_focus.node = text;
    engine->sel_focus.off = off;
    edit_events(engine);
    return 1;
}
