/* Hope UI Engine - custom elements registry (v0.35)
 *
 * `customElements.define(name, ctor, {observedAttributes:[...]})` 保存构造器，
 * 为已存在/新建的同名元素调用构造器并把实例绑成 DOM 元素宿主，从而让
 * `this.attachShadow()` / `this.innerHTML` 在构造器里可用。
 * Stores constructors, upgrades matching elements and binds each instance as a
 * DOM element host so `attachShadow()` and `innerHTML` work inside constructors.
 */
#include "js/hpe_js_custom.h"

#include <stdio.h>
#include <string.h>

#include "js/hpe_js_dom.h"
#include "js/hpe_js_internal.h"

/* 最多注册的自定义元素数 / Maximum registered custom elements */
#define HPE_CUSTOM_MAX 32
/* 标签名缓冲 / Tag-name buffer */
#define HPE_CUSTOM_NAME_MAX 64
/* 每个元素最多观察的属性数 / Maximum observed attributes per element */
#define HPE_CUSTOM_OBS_MAX 8

typedef struct {
    char name[HPE_CUSTOM_NAME_MAX];
    JsValue ctor;
    char observed[HPE_CUSTOM_OBS_MAX][HPE_CUSTOM_NAME_MAX];
    int observed_count;
} HpeCustomDef;

static HpeCustomDef g_defs[HPE_CUSTOM_MAX] = {0};
static int g_def_count = 0;

/**
 * @brief 按标签名查注册项 / Find a definition by tag name
 *
 * @param[in] tag 标签名 / Tag name
 *
 * @return 注册项或 NULL / The definition or NULL
 */
static HpeCustomDef *custom_find(const char *tag)
{
    int i = 0;
    if (!tag)
        return NULL;
    for (i = 0; i < g_def_count; i++) {
        if (!strcmp(g_defs[i].name, tag))
            return &g_defs[i];
    }
    return NULL;
}

/**
 * @brief 判断 JsValue 是否是可调用函数 / Test whether a value is a callable function
 *
 * @param[in] v 待测试值 / Value to test
 *
 * @return 可调用返回 1 / 1 when callable
 */
static int custom_callable(JsValue v)
{
    return v.t == JS_OBJ && v.obj &&
           (v.obj->kind == JS_OBJ_FUNC || v.obj->kind == JS_OBJ_NATIVE);
}

/**
 * @brief 从 options 读取 observedAttributes / Read observedAttributes from the options object
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     opts 选项对象 / Options object
 * @param[out]    def 目标注册项 / Definition to fill
 */
static void custom_observed(HpeJs *js, JsValue opts, HpeCustomDef *def)
{
    JsValue arr = {0};
    int i = 0;
    if (opts.t != JS_OBJ || !opts.obj)
        return;
    arr = js_obj_get(js, opts.obj, "observedAttributes");
    if (arr.t != JS_OBJ || !arr.obj)
        return;
    for (i = 0; i < HPE_CUSTOM_OBS_MAX; i++) {
        JsValue item = js_obj_get(js, arr.obj, "length");
        char key[32] = {0};
        const char *v = NULL;
        if ((double)i >= js_to_number(js, item))
            break;
        snprintf(key, sizeof(key), "%d", i);
        v = js_to_string(js, js_obj_get(js, arr.obj, key));
        if (v && *v)
            snprintf(def->observed[def->observed_count++], HPE_CUSTOM_NAME_MAX, "%s", v);
    }
}

/**
 * @brief 在实例上调用一个生命周期方法 / Call one lifecycle method on the instance
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] inst 实例对象 / Instance object
 * @param[in]     name 方法名 / Method name
 * @param[in]     args 参数 / Arguments
 * @param[in]     argc 参数个数 / Argument count
 */
static void custom_call(HpeJs *js, JsObj *inst, const char *name, JsValue *args, int argc)
{
    JsValue cb = js_get_prop(js, NULL, js_objval(inst), name, 0);
    if (custom_callable(cb))
        hpe_js_call(js, cb, js_objval(inst), args, argc);
}

/**
 * @brief `customElements.define()` 实现 / Implementation of `customElements.define()`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv this 值 / this value
 * @param[in]     args 参数 / Arguments
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 未使用 / Unused
 *
 * @return undefined / undefined
 */
static JsValue custom_define(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCustomDef *def = NULL;
    const char *name = NULL;
    HPE_UNUSED(thisv);
    HPE_UNUSED(ud);
    if (argc < 2 || g_def_count >= HPE_CUSTOM_MAX)
        return js_undef();
    name = js_to_string(js, args[0]);
    if (!name || !strchr(name, '-'))
        return js_undef();
    if (!name || custom_find(name))
        return js_undef();
    def = &g_defs[g_def_count++];
    snprintf(def->name, sizeof(def->name), "%s", name);
    def->ctor = args[1];
    /* `observedAttributes` may live on the options object or on the
     * constructor itself (the usual static-getter form) */
    custom_observed(js, argc > 2 ? args[2] : args[1], def);
    {
        JsValue doc = js_obj_get(js, js->global_obj, "document");
        if (doc.t == JS_OBJ && doc.obj && doc.obj->kind == JS_OBJ_HOST)
            hpe_custom_upgrade_tree(js, (HpeDomNode *)doc.obj->host_ptr);
    }
    return js_undef();
}

/**
 * @brief 升级一个元素（若其标签已注册）/ Upgrade one element when its tag is registered
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 元素节点 / Element node
 */
void hpe_custom_upgrade(HpeJs *js, HpeDomNode *node)
{
    HpeCustomDef *def = NULL;
    JsObj *inst = NULL;
    JsValue proto = {0};
    if (!node || node->type != HPE_NODE_ELEMENT || node->custom)
        return;
    def = custom_find(node->tag);
    if (!def || !custom_callable(def->ctor))
        return;
    /* the constructor's `this` must already be the element, so create the
     * element host first and give it the constructor's prototype */
    inst = js_host_new(js, node, HPE_HOST_ELEMENT, hpe_js_dom_element_vt());
    if (!inst)
        return;
    proto = js_get_prop(js, NULL, def->ctor, "prototype", 0);
    if (proto.t == JS_OBJ && proto.obj)
        inst->proto = proto.obj;
    node->custom = inst;
    hpe_js_call(js, def->ctor, js_objval(inst), NULL, 0);
    if (node->parent)
        hpe_custom_lifecycle(js, node, 1);
}

/**
 * @brief 触发连接/断开生命周期 / Fire the connected/disconnected lifecycle
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 元素节点 / Element node
 * @param[in]     connected 1 = connectedCallback，0 = disconnectedCallback
 */
void hpe_custom_lifecycle(HpeJs *js, HpeDomNode *node, int connected)
{
    JsObj *inst = NULL;
    if (!node || !node->custom)
        return;
    inst = (JsObj *)node->custom;
    custom_call(js, inst, connected ? "connectedCallback" : "disconnectedCallback", NULL, 0);
}

/**
 * @brief 触发属性变化回调 / Fire attributeChangedCallback when observed
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 元素节点 / Element node
 * @param[in]     name 属性名 / Attribute name
 * @param[in]     old_v 旧值 / Old value
 * @param[in]     new_v 新值 / New value
 */
void hpe_custom_attr_changed(HpeJs *js, HpeDomNode *node, const char *name,
                             const char *old_v, const char *new_v)
{
    HpeCustomDef *def = NULL;
    JsValue args[3] = {{0}};
    int i = 0;
    if (!node || !node->custom || !node->tag || !name)
        return;
    def = custom_find(node->tag);
    if (!def)
        return;
    for (i = 0; i < def->observed_count; i++)
        if (!strcmp(def->observed[i], name))
            break;
    if (i >= def->observed_count)
        return;
    args[0] = js_string(js, name);
    args[1] = js_string(js, old_v ? old_v : "");
    args[2] = js_string(js, new_v ? new_v : "");
    custom_call(js, (JsObj *)node->custom, "attributeChangedCallback", args, 3);
}

/**
 * @brief 升级子树中已注册的自定义元素 / Upgrade registered elements in a subtree
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] root 子树根 / Subtree root
 */
void hpe_custom_upgrade_tree(HpeJs *js, HpeDomNode *root)
{
    HpeDomNode *child = NULL;
    if (!root)
        return;
    hpe_custom_upgrade(js, root);
    for (child = root->first_child; child; child = child->next_sibling)
        hpe_custom_upgrade_tree(js, child);
}

/**
 * @brief 建 `customElements` 全局对象 / Build the `customElements` global object
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 *
 * @return 带 `define()` 方法的普通对象 / A plain object carrying `define()`
 */
JsValue hpe_custom_registry(HpeJs *js)
{
    JsObj *o = js_object_new(js);
    js_obj_set(js, o, "define", js_objval(js_native_new(js, custom_define, NULL)));
    return js_objval(o);
}

/**
 * @brief 换页时清空注册表 / Clear the registry on a new document
 */
void hpe_custom_reset(void)
{
    memset(g_defs, 0, sizeof(g_defs));
    g_def_count = 0;
}
