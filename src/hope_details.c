/* Hope UI Engine - <details>/<summary> and <dialog> semantics (see hope_details.h) */
#include "hope_details.h"

#include <string.h>

/* the single dialog acting as a modal top layer; NULL when none is open */
static HpeDomNode *g_modal_dialog = NULL;

/**
 * @brief 判断节点是否为 `<summary>` 元素 / Test whether a node is a `<summary>` element
 *
 * @param[in]     node 待判断的 DOM 节点 / DOM node to test
 *
 * @return 是 `<summary>` 元素返回 1，否则 0 / 1 when the node is a `<summary>` element, otherwise 0
 */
int hpe_details_is_summary(const HpeDomNode *node)
{
    return node && node->type == HPE_NODE_ELEMENT && node->tag &&
           !strcmp(node->tag, "summary");
}

/**
 * @brief 由节点回溯找到其所属的 `<details>` / Find the `<details>` owning a node
 *
 * @details 沿父链向上查找：命中 `<summary>` 时返回其所属 `<details>`，否则在爬过 `<details>` 后即判定不属于任何展开控件。
 *          Walks the parent chain: on hitting a `<summary>` it returns the enclosing `<details>`, and stops with no owner once it climbs past a `<details>`.
 *
 * @param[in]     node 起始节点（通常是点击命中的节点）/ Starting node, usually the click target
 *
 * @return 所属 `<details>` 节点，无则 `NULL` / The owning `<details>` node, or `NULL`
 */
HpeDomNode *hpe_details_owner(HpeDomNode *node)
{
    HpeDomNode *n = NULL;
    /* only a click on the <summary> (or inside it) toggles; clicking the
     * <details> content area must not, matching browser behaviour */
    for (n = node; n; n = n->parent) {
        if (hpe_details_is_summary(n)) {
            HpeDomNode *p = n->parent;
            return (p && p->type == HPE_NODE_ELEMENT && p->tag &&
                    !strcmp(p->tag, "details")) ? p : NULL;
        }
        /* stop if we climbed past the owning details without seeing a summary */
        if (n->type == HPE_NODE_ELEMENT && n->tag && !strcmp(n->tag, "details"))
            return NULL;
    }
    return NULL;
}

/**
 * @brief 判断 `<details>` 是否处于展开状态 / Test whether a `<details>` is open
 *
 * @param[in]     details 目标 `<details>` 节点 / Target `<details>` node
 *
 * @return 带 `open` 属性返回 1，否则 0 / 1 when the `open` attribute is present, otherwise 0
 */
int hpe_details_is_open(const HpeDomNode *details)
{
    return details && hpe_dom_attr(details, "open") != NULL;
}

/**
 * @brief 切换 `<details>` 的展开 / 收起状态 / Toggle a `<details>` open state
 *
 * @param[in,out] details 目标 `<details>` 节点，其 `open` 属性被改写 / Target `<details>` node whose `open` attribute is rewritten
 *
 * @return 切换前为展开返回 1，否则 0 / 1 when it was open before the toggle, otherwise 0
 *
 * @note 实际重排由属性变更后的引擎刷新完成 / The actual reflow is driven by the engine flush after the attribute change
 */
int hpe_details_toggle(HpeDomNode *details)
{
    int was_open = 0;
    if (!details)
        return 0;
    was_open = hpe_details_is_open(details);
    if (was_open)
        hpe_dom_remove_attr(details, "open");
    else
        hpe_dom_set_attr(details, "open", "");
    return was_open;
}

/**
 * @brief 判断节点是否为 `<dialog>` 元素 / Test whether a node is a `<dialog>` element
 *
 * @param[in]     node 待判断的 DOM 节点 / DOM node to test
 *
 * @return 是 `<dialog>` 元素返回 1，否则 0 / 1 when the node is a `<dialog>` element, otherwise 0
 */
int hpe_dialog_is(const HpeDomNode *node)
{
    return node && node->type == HPE_NODE_ELEMENT && node->tag &&
           !strcmp(node->tag, "dialog");
}

/**
 * @brief 登记当前模态顶层 dialog / Register the current modal top-layer dialog
 *
 * @details 同一时刻只保存一个模态 dialog，传 `NULL` 表示无模态层。
 *          Only one modal dialog is remembered at a time; passing `NULL` clears the modal layer.
 *
 * @param[in]     dialog 作为模态顶层的 `<dialog>`，`NULL` 表示清除 / The `<dialog>` acting as modal top layer, `NULL` to clear
 *
 * @see hpe_dialog_modal
 */
void hpe_dialog_set_modal(HpeDomNode *dialog)
{
    g_modal_dialog = dialog;
}

/**
 * @brief 取当前模态顶层 dialog / Get the current modal top-layer dialog
 *
 * @return 当前模态 `<dialog>`，无则为 `NULL` / The current modal `<dialog>`, or `NULL`
 *
 * @see hpe_dialog_set_modal
 */
HpeDomNode *hpe_dialog_modal(void)
{
    return g_modal_dialog;
}
