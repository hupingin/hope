/* Hope UI Engine - custom elements registry (v0.35) */
#ifndef HPE_JS_CUSTOM_H
#define HPE_JS_CUSTOM_H

#include "dom/hpe_dom.h"
#include "js/hpe_js.h"

/**
 * @brief 建 `customElements` 全局对象 / Build the `customElements` global object
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 *
 * @return 带 `define()` 方法的普通对象 / A plain object carrying `define()`
 */
JsValue hpe_custom_registry(HpeJs *js);

/** 换页时清空注册表 / Clear the registry when a new document loads */
void hpe_custom_reset(void);

/**
 * @brief 升级子树中已注册的自定义元素 / Upgrade registered elements in a subtree
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] root 子树根 / Subtree root
 */
void hpe_custom_upgrade_tree(HpeJs *js, HpeDomNode *root);

/**
 * @brief 升级一个元素（若其标签已注册）/ Upgrade one element when its tag is registered
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 元素节点 / Element node
 */
void hpe_custom_upgrade(HpeJs *js, HpeDomNode *node);

/**
 * @brief 触发连接/断开生命周期 / Fire the connected/disconnected lifecycle
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 元素节点 / Element node
 * @param[in]     connected 1 = connectedCallback，0 = disconnectedCallback / Callback selector
 */
void hpe_custom_lifecycle(HpeJs *js, HpeDomNode *node, int connected);

/**
 * @brief 触发属性变化回调 / Fire attributeChangedCallback when the attribute is observed
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 元素节点 / Element node
 * @param[in]     name 属性名 / Attribute name
 * @param[in]     old_v 旧值（可为 NULL）/ Old value, possibly NULL
 * @param[in]     new_v 新值（可为 NULL）/ New value, possibly NULL
 */
void hpe_custom_attr_changed(HpeJs *js, HpeDomNode *node, const char *name,
                             const char *old_v, const char *new_v);

#endif /* HPE_JS_CUSTOM_H */
