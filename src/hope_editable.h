/* Hope UI Engine - contenteditable default editing actions (v0.35) */
#ifndef HPE_EDITABLE_H
#define HPE_EDITABLE_H

#include "dom/hpe_dom.h"
#include "hope_internal.h"

/**
 * @brief 判断节点是否可编辑 / Test whether a node is contenteditable
 *
 * @param[in] node DOM 节点 / DOM node
 *
 * @return `contenteditable` 非 false 返回 1 / 1 when `contenteditable` is not false
 */
int hpe_editable_is(const HpeDomNode *node);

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
int hpe_editable_key(HpeEngine *engine, int vk, int printable, int mods);

#endif /* HPE_EDITABLE_H */
