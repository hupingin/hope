/* Hope UI Engine - JavaScript DOM traversal bridge (v0.28) */
#ifndef HPE_JS_TRAVERSAL_H
#define HPE_JS_TRAVERSAL_H

#include "dom/hpe_dom.h"
#include "js/hpe_js.h"

/**
 * @brief 实现 `document.createNodeIterator` / Implementation of `document.createNodeIterator`
 *
 * @param[in,out] js  JS 运行时上下文 / JS runtime context
 * @param[in,out] doc 文档根节点（无 root 实参时作默认根）/ Document root, used as the default root
 * @param[in]     args 实参：root / whatToShow / filter / Arguments: root, whatToShow, filter
 * @param[in]     argc 实参个数 / Argument count
 *
 * @return 新建的 NodeIterator 对象 / The newly created NodeIterator object
 *
 * @note 遍历状态存于普通 JS 对象属性，随 JS GC 生命周期管理，C 侧无独立分配 / Traversal state lives in plain JS object properties and follows the JS GC lifetime; there is no separate C allocation
 *
 * @see hpe_js_create_tree_walker
 */
JsValue hpe_js_create_node_iterator(HpeJs *js, HpeDomNode *doc, JsValue *args, int argc);

/**
 * @brief 实现 `document.createTreeWalker` / Implementation of `document.createTreeWalker`
 *
 * @param[in,out] js  JS 运行时上下文 / JS runtime context
 * @param[in,out] doc 文档根节点（无 root 实参时作默认根）/ Document root, used as the default root
 * @param[in]     args 实参：root / whatToShow / filter / Arguments: root, whatToShow, filter
 * @param[in]     argc 实参个数 / Argument count
 *
 * @return 新建的 TreeWalker 对象 / The newly created TreeWalker object
 *
 * @note 与 NodeIterator 共用遍历核心，仅暴露的导航方法不同 / Shares the traversal core with NodeIterator; only the exposed navigation methods differ
 *
 * @see hpe_js_create_node_iterator
 */
JsValue hpe_js_create_tree_walker(HpeJs *js, HpeDomNode *doc, JsValue *args, int argc);

/**
 * @brief 构造 `NodeFilter` 常量对象 / Build the `NodeFilter` constants object
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 *
 * @return 含 FILTER_* 与 SHOW_* 常量的普通对象 / A plain object holding the FILTER_* and SHOW_* constants
 *
 * @note 由 `install_window_builtins` 同时挂到 `window` 与全局对象 / Installed on both `window` and the global object by `install_window_builtins`
 */
JsValue hpe_js_node_filter_object(HpeJs *js);

#endif /* HPE_JS_TRAVERSAL_H */
