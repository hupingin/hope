/* Hope UI Engine - JavaScript DOM traversal bridge (v0.28) */
#include "js/hpe_js_traversal.h"

#include <stdint.h>
#include <string.h>

#include "js/hpe_js_dom.h"
#include "js/hpe_js_internal.h"

/** TreeWalker 原生方法操作码 / Opcodes for the TreeWalker native methods */
enum {
    W_NEXT = 0,
    W_PREV,
    W_PARENT,
    W_FIRST_CHILD,
    W_LAST_CHILD,
    W_NEXT_SIB,
    W_PREV_SIB
};

/** 方法名 -> 操作码的绑定项 / One method-name to opcode binding */
typedef struct {
    const char *name;
    int code;
} MethodDef;

static JsValue iter_step(HpeJs *js, JsObj *self, int dir);

/**
 * @brief 从 JS 宿主值解出 DOM 节点 / Unwrap a DOM node from a JS host value
 *
 * @param[in] v 待解包的 JS 值 / JS value to unwrap
 *
 * @return 节点指针；非节点宿主返回 `NULL` / The node pointer, or `NULL` for a non-node host
 *
 * @note 兼容 element / text / fragment / document 四种宿主包装 / Accepts the element, text, fragment and document host wrappers
 *
 * @see hpe_js_dom_node_value
 */
static HpeDomNode *host_node(JsValue v)
{
    HpeDomNode *n = (HpeDomNode *)js_host_ptr(v, HPE_HOST_ELEMENT);
    if (!n)
        n = (HpeDomNode *)js_host_ptr(v, HPE_HOST_TEXT);
    if (!n)
        n = (HpeDomNode *)js_host_ptr(v, HPE_HOST_FRAGMENT);
    if (!n)
        n = (HpeDomNode *)js_host_ptr(v, HPE_HOST_DOCUMENT);
    return n;
}

/**
 * @brief 把节点类型映射为 `whatToShow` 位 / Map a node type to its `whatToShow` bit
 *
 * @param[in] n DOM 节点 / DOM node
 *
 * @return 对应的 SHOW_* 位掩码 / The matching SHOW_* bit mask
 *
 * @note 引擎没有注释节点类型，SHOW_COMMENT 无对应位 / The engine has no comment node type, so SHOW_COMMENT has no matching bit
 */
static unsigned node_mask(HpeDomNode *n)
{
    switch (n->type) {
    case HPE_NODE_DOCUMENT: return HPE_SHOW_DOCUMENT;
    case HPE_NODE_ELEMENT:  return HPE_SHOW_ELEMENT;
    case HPE_NODE_TEXT:     return HPE_SHOW_TEXT;
    case HPE_NODE_FRAGMENT: return HPE_SHOW_DOCUMENT_FRAGMENT;
    default: break;
    }
    return 0u;
}

/**
 * @brief 调用用户过滤器并取回判定码 / Invoke the user filter and return its decision code
 *
 * @param[in,out] js     JS 运行时上下文 / JS runtime context
 * @param[in]     filter 过滤器（函数或带 acceptNode 的对象）/ Filter: a function or an object with acceptNode
 * @param[in]     n      待判定的节点 / Node being tested
 *
 * @return 1=FILTER_ACCEPT / 2=FILTER_REJECT / 3=FILTER_SKIP；无过滤器时返回 1 / The filter code, or 1 when no usable filter was supplied
 *
 * @note 过滤器抛出的异常沿用解释器的 longjmp 传播 / Exceptions from the filter propagate through the interpreter's longjmp
 *
 * @see node_accept
 */
static int filter_code(HpeJs *js, JsValue filter, HpeDomNode *n)
{
    JsValue fn = filter;
    JsValue arg = {0}, r = {0};
    if (filter.t == JS_OBJ && filter.obj && !js_is_callable(fn))
        fn = js_obj_get(js, filter.obj, "acceptNode");
    if (!js_is_callable(fn))
        return 1;
    arg = hpe_js_dom_node_value(js, n);
    r = js_invoke(js, fn, js_undef(), &arg, 1, 0);
    return (int)js_to_number(js, r);
}

/**
 * @brief 判定一个节点是否应被遍历返回 / Test whether a node should be returned by the traversal
 *
 * @param[in,out] js     JS 运行时上下文 / JS runtime context
 * @param[in,out] self   遍历对象（提供 whatToShow 与 filter）/ Traversal object supplying whatToShow and filter
 * @param[in]     n      待判定的节点 / Node being tested
 * @param[out]    reject 收到 1 表示 FILTER_REJECT（需跳过子树）/ Set to 1 for FILTER_REJECT, meaning the subtree must be skipped
 *
 * @return 接受返回 1，跳过返回 0 / 1 when accepted, 0 when skipped
 *
 * @see filter_code scan_visible
 */
static int node_accept(HpeJs *js, JsObj *self, HpeDomNode *n, int *reject)
{
    JsValue what = js_obj_get(js, self, "whatToShow");
    JsValue filter = js_obj_get(js, self, "filter");
    unsigned mask = (unsigned)js_to_number(js, what);
    int code = 0;
    *reject = 0;
    if (!(node_mask(n) & mask))
        return 0;
    code = filter_code(js, filter, n);
    if (code == 2)
        *reject = 1;
    return code == 1;
}

/**
 * @brief 取文档前序遍历的下一个节点 / Get the next node in document (pre-order) sequence
 *
 * @param[in] root 遍历根（不越出）/ Traversal root, never crossed
 * @param[in] cur  当前节点 / Current node
 *
 * @return 下一个节点；到达末尾返回 `NULL` / The next node, or `NULL` at the end
 *
 * @see tree_prev
 */
static HpeDomNode *tree_next(HpeDomNode *root, HpeDomNode *cur)
{
    HpeDomNode *n = NULL;
    if (!cur)
        return NULL;
    if (cur->first_child)
        return cur->first_child;
    for (n = cur; n && n != root; n = n->parent)
        if (n->next_sibling)
            return n->next_sibling;
    return NULL;
}

/**
 * @brief 取某个节点的前一个兄弟 / Get a node's previous sibling
 *
 * @param[in] n 目标节点 / Target node
 *
 * @return 前兄弟；无则返回 `NULL` / The previous sibling, or `NULL` when there is none
 *
 * @note 节点结构只存 next_sibling，故从父节点头遍历 / The node struct stores only next_sibling, so the parent's child list is scanned
 *
 * @see tree_prev
 */
static HpeDomNode *prev_sibling(HpeDomNode *n)
{
    HpeDomNode *c = NULL, *prev = NULL;
    if (!n || !n->parent)
        return NULL;
    for (c = n->parent->first_child; c; c = c->next_sibling) {
        if (c == n)
            return prev;
        prev = c;
    }
    return NULL;
}

/**
 * @brief 取文档前序遍历的上一个节点 / Get the previous node in document (pre-order) sequence
 *
 * @param[in] root 遍历根（不越出）/ Traversal root, never crossed
 * @param[in] cur  当前节点 / Current node
 *
 * @return 上一个节点；到达开头返回 `NULL` / The previous node, or `NULL` at the beginning
 *
 * @see tree_next prev_sibling
 */
static HpeDomNode *tree_prev(HpeDomNode *root, HpeDomNode *cur)
{
    HpeDomNode *s = NULL;
    if (!cur || cur == root)
        return NULL;
    s = prev_sibling(cur);
    if (!s)
        return cur->parent;
    while (s->last_child)
        s = s->last_child;
    return s;
}

/**
 * @brief 判断节点是否位于某祖先子树内 / Test whether a node lies inside an ancestor's subtree
 *
 * @param[in] n   待判断节点 / Node to test
 * @param[in] anc 祖先节点 / Ancestor node
 *
 * @return 是后代（含自身）返回 1 / 1 when `n` is `anc` or one of its descendants
 *
 * @see first_child_visible last_child_visible
 */
static int is_under(HpeDomNode *n, HpeDomNode *anc)
{
    HpeDomNode *p = NULL;
    for (p = n; p; p = p->parent)
        if (p == anc)
            return 1;
    return 0;
}

/**
 * @brief 跳过某节点的整棵子树，返回其后第一个节点 / Skip a node's whole subtree and return the first node after it
 *
 * @param[in] root 遍历根 / Traversal root
 * @param[in] n    被拒绝的节点 / The rejected node
 *
 * @return 子树之后的节点；无则返回 `NULL` / The first node after the subtree, or `NULL` when there is none
 *
 * @see scan_visible
 */
static HpeDomNode *skip_subtree(HpeDomNode *root, HpeDomNode *n)
{
    HpeDomNode *p = NULL;
    for (p = n; p && p != root; p = p->parent)
        if (p->next_sibling)
            return p->next_sibling;
    return NULL;
}

/**
 * @brief 沿指定方向扫描第一个可见节点 / Scan for the first visible node in a direction
 *
 * @param[in,out] js    JS 运行时上下文 / JS runtime context
 * @param[in,out] self  遍历对象 / Traversal object
 * @param[in]     root  遍历根 / Traversal root
 * @param[in]     start 起点（自身不计入）/ Starting node, which itself is not tested
 * @param[in]     dir   1 向前、-1 向后 / 1 for forward, -1 for backward
 *
 * @return 第一个通过 whatToShow 与 filter 的节点 / The first node passing whatToShow and the filter
 *
 * @note FILTER_REJECT 在向前方向会跳过整棵子树；guard 防止畸形树导致死循环 / A forward FILTER_REJECT skips the whole subtree; the guard bounds malformed trees
 *
 * @see node_accept tree_next tree_prev
 */
static HpeDomNode *scan_visible(HpeJs *js, JsObj *self, HpeDomNode *root,
                                HpeDomNode *start, int dir)
{
    HpeDomNode *cur = start;
    int guard = 0;
    while (guard++ < 100000) {
        HpeDomNode *n = dir > 0 ? tree_next(root, cur) : tree_prev(root, cur);
        int reject = 0;
        if (!n)
            return NULL;
        cur = n;
        if (node_accept(js, self, n, &reject))
            return n;
        if (dir > 0 && reject) {
            HpeDomNode *skip = skip_subtree(root, n);
            if (!skip)
                return NULL;
            cur = tree_prev(root, skip);
            if (!cur)
                return NULL;
        }
    }
    return NULL;
}

/**
 * @brief 沿父链找第一个可见祖先 / Find the first visible ancestor along the parent chain
 *
 * @param[in,out] js   JS 运行时上下文 / JS runtime context
 * @param[in,out] self 遍历对象 / Traversal object
 * @param[in]     root 遍历根 / Traversal root
 * @param[in]     cur  当前节点 / Current node
 *
 * @return 可见祖先；无则返回 `NULL` / The visible ancestor, or `NULL` when there is none
 *
 * @see walker_method
 */
static HpeDomNode *ancestor_visible(HpeJs *js, JsObj *self, HpeDomNode *root,
                                    HpeDomNode *cur)
{
    HpeDomNode *p = cur ? cur->parent : NULL;
    int reject = 0;
    while (p) {
        if (node_accept(js, self, p, &reject))
            return p;
        if (p == root)
            return NULL;
        p = p->parent;
    }
    return NULL;
}

/**
 * @brief 找当前节点子树内第一个可见节点 / Find the first visible node inside the current node's subtree
 *
 * @param[in,out] js   JS 运行时上下文 / JS runtime context
 * @param[in,out] self 遍历对象 / Traversal object
 * @param[in]     root 遍历根 / Traversal root
 * @param[in]     cur  当前节点 / Current node
 *
 * @return 第一个可见后代；无则返回 `NULL` / The first visible descendant, or `NULL` when there is none
 *
 * @see first_child_visible_impl scan_visible
 */
static HpeDomNode *first_child_visible(HpeJs *js, JsObj *self, HpeDomNode *root,
                                       HpeDomNode *cur)
{
    HpeDomNode *found = NULL;
    if (!cur || !cur->first_child)
        return NULL;
    found = scan_visible(js, self, root, cur, 1);
    return (found && is_under(found, cur)) ? found : NULL;
}

/**
 * @brief 找当前节点子树内最后一个可见节点 / Find the last visible node inside the current node's subtree
 *
 * @param[in,out] js   JS 运行时上下文 / JS runtime context
 * @param[in,out] self 遍历对象 / Traversal object
 * @param[in]     root 遍历根 / Traversal root
 * @param[in]     cur  当前节点 / Current node
 *
 * @return 最后一个可见后代；无则返回 `NULL` / The last visible descendant, or `NULL` when there is none
 *
 * @note 线性扫描子树，guard 防止畸形树导致死循环 / Scans the subtree linearly; the guard bounds malformed trees
 *
 * @see tree_next
 */
static HpeDomNode *last_child_visible(HpeJs *js, JsObj *self, HpeDomNode *root,
                                      HpeDomNode *cur)
{
    HpeDomNode *n = cur, *last = NULL;
    int guard = 0;
    if (!cur)
        return NULL;
    while (guard++ < 100000) {
        HpeDomNode *nx = tree_next(root, n);
        int reject = 0;
        if (!nx || !is_under(nx, cur))
            break;
        n = nx;
        if (node_accept(js, self, n, &reject))
            last = n;
    }
    return last;
}

/**
 * @brief 找当前节点的可见兄弟 / Find a visible sibling of the current node
 *
 * @param[in,out] js   JS 运行时上下文 / JS runtime context
 * @param[in,out] self 遍历对象 / Traversal object
 * @param[in]     root 遍历根 / Traversal root
 * @param[in]     cur  当前节点 / Current node
 * @param[in]     dir  1 向后、-1 向前 / 1 for the next sibling, -1 for the previous one
 *
 * @return 可见兄弟；离开父节点范围或无结果时返回 `NULL` / The visible sibling, or `NULL` when the parent's scope is left
 *
 * @see tree_next tree_prev
 */
static HpeDomNode *sibling_visible(HpeJs *js, JsObj *self, HpeDomNode *root,
                                   HpeDomNode *cur, int dir)
{
    HpeDomNode *n = cur;
    int guard = 0;
    if (!cur || !cur->parent)
        return NULL;
    while (guard++ < 100000) {
        HpeDomNode *nx = dir > 0 ? tree_next(root, n) : tree_prev(root, n);
        int reject = 0;
        if (!nx)
            return NULL;
        n = nx;
        if (n->parent == cur->parent && node_accept(js, self, n, &reject))
            return n;
        if (!is_under(n, cur->parent))
            return NULL;
    }
    return NULL;
}

/**
 * @brief 把方法表安装为对象的原生函数属性 / Install a method table as native function properties
 *
 * @param[in,out] js    JS 运行时上下文 / JS runtime context
 * @param[in,out] o     目标对象 / Target object
 * @param[in]     defs  方法名与操作码表 / Method name and opcode table
 * @param[in]     fn    统一的原生分发函数 / Shared native dispatcher
 *
 * @see make_traversal
 */
static void install_methods(HpeJs *js, JsObj *o, const MethodDef *defs, JsNativeFn fn)
{
    int i = 0;
    for (i = 0; defs[i].name; i++)
        js_obj_set(js, o, defs[i].name,
                   js_objval(js_native_new(js, fn, (void *)(intptr_t)defs[i].code)));
}

/**
 * @brief NodeIterator 的 nextNode / previousNode / detach / NodeIterator's nextNode, previousNode and detach
 *
 * @param[in,out] js    JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this（遍历对象）/ The traversal object
 * @param[in]     args  实参数组（未使用）/ Arguments (unused)
 * @param[in]     argc  实参个数（未使用）/ Argument count (unused)
 * @param[in]     ud    方向码：1 向前、-1 向后、0 为 detach / Direction code: 1 forward, -1 backward, 0 for detach
 *
 * @return 命中的节点；到达边界或 detach 返回 `null` / `undefined` / The matched node, or `null` at the boundary and `undefined` for detach
 *
 * @see iter_step
 */
static JsValue iter_method(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    int dir = (int)(intptr_t)ud;
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    if (thisv.t != JS_OBJ || !thisv.obj)
        return js_null();
    if (dir == 0)
        return js_undef();
    return iter_step(js, thisv.obj, dir);
}

/**
 * @brief 推进一次 NodeIterator 引用点 / Advance a NodeIterator's reference point once
 *
 * @param[in,out] js   JS 运行时上下文 / JS runtime context
 * @param[in,out] self 遍历对象 / Traversal object
 * @param[in]     dir  1 为 nextNode、-1 为 previousNode / 1 for nextNode, -1 for previousNode
 *
 * @return 命中的节点；无更多节点返回 `null` / The matched node, or `null` when exhausted
 *
 * @note 首次调用按 pointerBeforeReferenceNode 决定是否先检查 root 自身 / The first call checks the root itself according to pointerBeforeReferenceNode
 *
 * @see iter_method scan_visible
 */
static JsValue iter_step(HpeJs *js, JsObj *self, int dir)
{
    HpeDomNode *root = host_node(js_obj_get(js, self, "root"));
    HpeDomNode *ref = host_node(js_obj_get(js, self, "referenceNode"));
    JsValue before_v = js_obj_get(js, self, "pointerBeforeReferenceNode");
    HpeDomNode *found = NULL;
    int before = js_to_number(js, before_v) != 0.0;
    int reject = 0;
    if (!root || !ref)
        return js_null();
    if ((dir > 0 && before) || (dir < 0 && !before)) {
        js_obj_set(js, self, "pointerBeforeReferenceNode", js_bool(dir < 0));
        if (node_accept(js, self, ref, &reject))
            found = ref;
        else
            found = scan_visible(js, self, root, ref, dir);
    } else {
        found = scan_visible(js, self, root, ref, dir);
    }
    if (!found)
        return js_null();
    js_obj_set(js, self, "referenceNode", hpe_js_dom_node_value(js, found));
    js_obj_set(js, self, "pointerBeforeReferenceNode", js_bool(dir < 0));
    return hpe_js_dom_node_value(js, found);
}

/**
 * @brief TreeWalker 的树导航方法统一入口 / Shared entry point for TreeWalker's tree-navigation methods
 *
 * @param[in,out] js    JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this（遍历对象）/ The traversal object
 * @param[in]     args  实参数组（未使用）/ Arguments (unused)
 * @param[in]     argc  实参个数（未使用）/ Argument count (unused)
 * @param[in]     ud    W_* 操作码 / A W_* opcode
 *
 * @return 命中的节点（并更新 currentNode）；无结果返回 `null` / The matched node with currentNode updated, or `null`
 *
 * @see scan_visible ancestor_visible sibling_visible
 */
static JsValue walker_method(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    int mode = (int)(intptr_t)ud;
    JsObj *self = NULL;
    HpeDomNode *root = NULL, *cur = NULL, *found = NULL;
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    if (thisv.t != JS_OBJ || !thisv.obj)
        return js_null();
    self = thisv.obj;
    root = host_node(js_obj_get(js, self, "root"));
    cur = host_node(js_obj_get(js, self, "currentNode"));
    if (!root || !cur)
        return js_null();
    switch (mode) {
    case W_NEXT:        found = scan_visible(js, self, root, cur, 1); break;
    case W_PREV:        found = scan_visible(js, self, root, cur, -1); break;
    case W_PARENT:      found = ancestor_visible(js, self, root, cur); break;
    case W_FIRST_CHILD: found = first_child_visible(js, self, root, cur); break;
    case W_LAST_CHILD:  found = last_child_visible(js, self, root, cur); break;
    case W_NEXT_SIB:    found = sibling_visible(js, self, root, cur, 1); break;
    default:            found = sibling_visible(js, self, root, cur, -1); break;
    }
    if (!found)
        return js_null();
    js_obj_set(js, self, "currentNode", hpe_js_dom_node_value(js, found));
    return hpe_js_dom_node_value(js, found);
}

/**
 * @brief 构造一个 NodeIterator 或 TreeWalker 对象 / Build a NodeIterator or TreeWalker object
 *
 * @param[in,out] js       JS 运行时上下文 / JS runtime context
 * @param[in,out] doc      文档根节点（默认 root）/ Document root, used as the default root
 * @param[in]     args     实参：root / whatToShow / filter / Arguments: root, whatToShow, filter
 * @param[in]     argc     实参个数 / Argument count
 * @param[in]     is_walker 1 构造 TreeWalker，0 构造 NodeIterator / 1 for TreeWalker, 0 for NodeIterator
 *
 * @return 新建的遍历对象 / The newly created traversal object
 *
 * @note root / whatToShow / filter 与引用点都存为普通属性，由 GC 统一管理 / root, whatToShow, filter and the reference point are plain properties managed by the GC
 *
 * @see install_methods
 */
static JsValue make_traversal(HpeJs *js, HpeDomNode *doc, JsValue *args, int argc,
                              int is_walker)
{
    static const MethodDef iter_m[] = {
        {"nextNode", 1}, {"previousNode", -1}, {"detach", 0}, {NULL, 0}
    };
    static const MethodDef walk_m[] = {
        {"parentNode", W_PARENT}, {"firstChild", W_FIRST_CHILD},
        {"lastChild", W_LAST_CHILD}, {"nextSibling", W_NEXT_SIB},
        {"previousSibling", W_PREV_SIB}, {"nextNode", W_NEXT},
        {"previousNode", W_PREV}, {NULL, 0}
    };
    JsObj *o = js_object_new(js);
    JsValue root = argc > 0 ? args[0] : hpe_js_dom_node_value(js, doc);
    JsValue what = argc > 1 ? args[1] : js_undef();
    JsValue filter = argc > 2 ? args[2] : js_null();
    js_obj_set(js, o, "root", root);
    js_obj_set(js, o, "whatToShow", what.t == JS_UNDEF ? js_num(HPE_JS_UINT32_MASK) : what);
    js_obj_set(js, o, "filter", filter);
    if (is_walker) {
        install_methods(js, o, walk_m, walker_method);
        js_obj_set(js, o, "currentNode", root);
    } else {
        install_methods(js, o, iter_m, iter_method);
        js_obj_set(js, o, "referenceNode", root);
        js_obj_set(js, o, "pointerBeforeReferenceNode", js_bool(1));
    }
    return js_objval(o);
}

/**
 * @brief 实现 `document.createNodeIterator` / Implementation of `document.createNodeIterator`
 *
 * @param[in,out] js   JS 运行时上下文 / JS runtime context
 * @param[in,out] doc  文档根节点 / Document root node
 * @param[in]     args 实参：root / whatToShow / filter / Arguments: root, whatToShow, filter
 * @param[in]     argc 实参个数 / Argument count
 *
 * @return 新建的 NodeIterator 对象 / The newly created NodeIterator object
 *
 * @see make_traversal
 */
JsValue hpe_js_create_node_iterator(HpeJs *js, HpeDomNode *doc, JsValue *args, int argc)
{
    return make_traversal(js, doc, args, argc, 0);
}

/**
 * @brief 实现 `document.createTreeWalker` / Implementation of `document.createTreeWalker`
 *
 * @param[in,out] js   JS 运行时上下文 / JS runtime context
 * @param[in,out] doc  文档根节点 / Document root node
 * @param[in]     args 实参：root / whatToShow / filter / Arguments: root, whatToShow, filter
 * @param[in]     argc 实参个数 / Argument count
 *
 * @return 新建的 TreeWalker 对象 / The newly created TreeWalker object
 *
 * @see make_traversal
 */
JsValue hpe_js_create_tree_walker(HpeJs *js, HpeDomNode *doc, JsValue *args, int argc)
{
    return make_traversal(js, doc, args, argc, 1);
}

/**
 * @brief 构造 `NodeFilter` 常量对象 / Build the `NodeFilter` constants object
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 *
 * @return 含 FILTER_* 与 SHOW_* 常量的普通对象 / A plain object holding the FILTER_* and SHOW_* constants
 *
 * @note 常量按 DOM 规范数值给出；引擎无注释节点类型，故不提供 SHOW_COMMENT / Values follow the DOM spec; SHOW_COMMENT is omitted because the engine has no comment node type
 */
JsValue hpe_js_node_filter_object(HpeJs *js)
{
    JsObj *o = js_object_new(js);
    js_obj_set(js, o, "FILTER_ACCEPT", js_num(1));
    js_obj_set(js, o, "FILTER_REJECT", js_num(2));
    js_obj_set(js, o, "FILTER_SKIP", js_num(3));
    js_obj_set(js, o, "SHOW_ALL", js_num(HPE_JS_UINT32_MASK));
    js_obj_set(js, o, "SHOW_ELEMENT", js_num(1));
    js_obj_set(js, o, "SHOW_TEXT", js_num(4));
    js_obj_set(js, o, "SHOW_DOCUMENT", js_num(HPE_SHOW_DOCUMENT));
    js_obj_set(js, o, "SHOW_DOCUMENT_FRAGMENT", js_num(HPE_SHOW_DOCUMENT_FRAGMENT));
    return js_objval(o);
}
