#include "js/hpe_js_form_api.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/hpe_util.h"
#include "js/hpe_js_dom.h"
#include "js/hpe_js_internal.h"

/* FormData 条目上限 / Cap for FormData entries */
#define HPE_FORMDATA_MAX 64

/**
 * @brief 判断字符串是否是合法 email / Test whether a string looks like an email
 *
 * @param[in] s 待检查字符串 / String to check
 *
 * @return 合法返回 1 / 1 when valid
 */
static int valid_email(const char *s)
{
    const char *at = NULL;
    if (!s || !*s)
        return 1;
    at = strchr(s, '@');
    if (!at || at == s || !at[1])
        return 0;
    return strchr(at + 1, '@') == NULL && strchr(at + 1, '.') != NULL;
}

/**
 * @brief 判断字符串是否是合法 URL / Test whether a string looks like an absolute URL
 *
 * @param[in] s 待检查字符串 / String to check
 *
 * @return 合法返回 1 / 1 when valid
 */
static int valid_url(const char *s)
{
    if (!s || !*s)
        return 1;
    return strstr(s, "://") != NULL || !strncmp(s, "http:", 5) || !strncmp(s, "https:", 6);
}

/**
 * @brief 递归收集子树文本 / Collect the concatenated text of a subtree
 *
 * @param[in] n 当前节点 / Current node
 * @param[out] out 输出缓冲 / Output buffer
 * @param[in] cap 缓冲容量 / Buffer capacity
 */
static void node_text_into(const HpeDomNode *n, char *out, size_t cap)
{
    size_t used = 0;
    if (!n || cap < 2)
        return;
    used = strlen(out);
    if (n->type == HPE_NODE_TEXT && n->text) {
        size_t remain = cap - used - 1;
        size_t add = strlen(n->text);
        if (add > remain)
            add = remain;
        memcpy(out + used, n->text, add);
        out[used + add] = '\0';
    }
    for (n = n->first_child; n; n = n->next_sibling)
        node_text_into(n, out, cap);
}

/**
 * @brief 取控件当前的字符串值 / Get the current string value of a control
 *
 * @param[in] node 控件节点 / Control node
 * @param[out] out 输出缓冲 / Output buffer
 * @param[in] cap 缓冲容量 / Buffer capacity
 */
static void control_value(const HpeDomNode *node, char *out, size_t cap)
{
    const char *v = NULL;
    HpeDomNode *c = NULL;
    char txt[512] = {0};

    if (!node) {
        out[0] = '\0';
        return;
    }
    if (node->tag && !strcmp(node->tag, "select")) {
        for (c = node->first_child; c; c = c->next_sibling) {
            if (c->type != HPE_NODE_ELEMENT || !c->tag || strcmp(c->tag, "option"))
                continue;
            if (hpe_dom_attr(c, "selected")) {
                v = hpe_dom_attr(c, "value");
                if (!v) {
                    node_text_into(c, txt, sizeof(txt));
                    v = txt;
                }
                break;
            }
        }
    } else if (node->tag && (!strcmp(node->tag, "textarea") || !strcmp(node->tag, "output"))) {
        node_text_into(node, txt, sizeof(txt));
        v = txt;
    } else {
        v = hpe_dom_attr(node, "value");
    }
    snprintf(out, cap, "%s", v ? v : "");
}

/**
 * @brief 校验 number 控件的格式与 min/max / Check number format and min/max bounds
 *
 * @param[in] node 控件节点 / Control node
 * @param[in] val 当前值 / Current value
 * @param[in,out] v 校验状态 / Validation state
 */
static void validity_number(const HpeDomNode *node, const char *val, HpeValidity *v)
{
    char *end = NULL;
    double x = 0;
    const char *s = NULL;
    x = strtod(val, &end);
    if (end == val || *end) {
        v->type_mismatch = 1;
        return;
    }
    s = hpe_dom_attr(node, "min");
    if (s && x < atof(s))
        v->range_under = 1;
    s = hpe_dom_attr(node, "max");
    if (s && x > atof(s))
        v->range_over = 1;
}

/**
 * @brief 计算控件的约束校验状态 / Compute the constraint-validation state of a control
 *
 * @param[in] node 控件节点 / Control node
 *
 * @return 各校验标志 / The validation flags
 */
HpeValidity hpe_form_validity(const HpeDomNode *node)
{
    HpeValidity v = {0};
    char val[512] = {0};
    const char *type = NULL;
    const char *pat = NULL;
    int n = 0;

    if (!node)
        return v;
    control_value(node, val, sizeof(val));
    if (hpe_dom_attr(node, "required")) {
        if (node->tag && !strcmp(node->tag, "input")) {
            type = hpe_dom_attr(node, "type");
            if (type && !strcmp(type, "checkbox")) {
                if (!hpe_dom_attr(node, "checked"))
                    v.value_missing = 1;
            } else if (!val[0]) {
                v.value_missing = 1;
            }
        } else if (!val[0]) {
            v.value_missing = 1;
        }
    }
    type = hpe_dom_attr(node, "type");
    if (val[0] && type) {
        if (!strcmp(type, "email") && !valid_email(val))
            v.type_mismatch = 1;
        if (!strcmp(type, "url") && !valid_url(val))
            v.type_mismatch = 1;
        if (!strcmp(type, "number"))
            validity_number(node, val, &v);
    }
    pat = hpe_dom_attr(node, "pattern");
    if (pat && val[0] && strcmp(pat, val))
        v.pattern_mismatch = 1;
    n = (int)strlen(val);
    {
        const char *s = hpe_dom_attr(node, "minlength");
        if (s && n < atoi(s))
            v.too_short = 1;
        s = hpe_dom_attr(node, "maxlength");
        if (s && n > atoi(s))
            v.too_long = 1;
    }
    return v;
}

/**
 * @brief 判断控件是否满足全部约束 / Test whether a control satisfies all constraints
 *
 * @param[in] v 校验状态 / Validation state
 *
 * @return 满足返回 1 / 1 when valid
 */
int hpe_form_validity_ok(const HpeValidity *v)
{
    if (!v)
        return 1;
    return !(v->value_missing || v->type_mismatch || v->pattern_mismatch || v->too_short ||
             v->too_long || v->range_under || v->range_over || v->step_mismatch);
}

/**
 * @brief 取控件的校验提示文本 / Get the validation message of a control
 *
 * @param[in] node 控件节点 / Control node
 * @param[in] v 校验状态 / Validation state
 * @param[out] out 输出缓冲 / Output buffer
 * @param[in] cap 缓冲容量 / Buffer capacity
 */
void hpe_form_validation_message(const HpeDomNode *node, const HpeValidity *v,
                                 char *out, size_t cap)
{
    if (v && v->value_missing) {
        snprintf(out, cap, "Please fill out this field.");
        return;
    }
    if (v && v->type_mismatch) {
        snprintf(out, cap, "Please enter a valid value.");
        return;
    }
    if (v && (v->pattern_mismatch || v->too_short || v->too_long)) {
        snprintf(out, cap, "Please match the requested format.");
        return;
    }
    if (v && (v->range_under || v->range_over || v->step_mismatch)) {
        snprintf(out, cap, "Value must be within the allowed range.");
        return;
    }
    {
        const char *custom = node ? hpe_dom_attr(node, "data-validation-message") : NULL;
        snprintf(out, cap, "%s", custom ? custom : "");
    }
}

/**
 * @brief 收集表单内的控件 / Collect controls inside a form subtree
 *
 * @param[in] n 当前节点 / Current node
 * @param[out] names 名称数组 / Name array
 * @param[out] values 值数组 / Value array
 * @param[in,out] count 当前计数 / Current count
 * @param[in] cap 数组容量 / Array capacity
 */
static void form_collect(HpeDomNode *n, char names[][64], char values[][512],
                         int *count, int cap)
{
    while (n && *count < cap) {
        const char *name = NULL;
        if (n->type == HPE_NODE_ELEMENT && n->tag &&
            (!strcmp(n->tag, "input") || !strcmp(n->tag, "select") ||
             !strcmp(n->tag, "textarea")) && (name = hpe_dom_attr(n, "name")) != NULL) {
            snprintf(names[*count], sizeof(names[0]), "%s", name);
            control_value(n, values[*count], sizeof(values[0]));
            (*count)++;
        }
        if (n->first_child)
            form_collect(n->first_child, names, values, count, cap);
        n = n->next_sibling;
    }
}

/* FormData 宿主对象：持有参数数组 / FormData host object holding the entry arrays */
typedef struct HpeFormDataHost {
    char names[HPE_FORMDATA_MAX][64];
    char values[HPE_FORMDATA_MAX][512];
    int count;
} HpeFormDataHost;

/**
 * @brief FormData.get(name) / FormData.get(name)
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in] thisv this 值 / this value
 * @param[in] args 参数数组 / Arguments
 * @param[in] argc 参数个数 / Argument count
 * @param[in] ud 用户数据 / User data
 *
 * @return 首个同名控件的值，未找到返回 undefined / First matching value or undefined
 */
static JsValue formdata_get(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeFormDataHost *fd = (HpeFormDataHost *)ud;
    char *name = NULL;
    int i = 0;
    HPE_UNUSED(thisv);
    if (!fd || argc < 1)
        return js_undef();
    name = js_to_string(js, args[0]);
    if (!name)
        return js_undef();
    for (i = 0; i < fd->count; i++)
        if (!strcmp(fd->names[i], name))
            return js_string(js, fd->values[i]);
    return js_undef();
}

/**
 * @brief FormData.has(name) / FormData.has(name)
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in] thisv this 值 / this value
 * @param[in] args 参数数组 / Arguments
 * @param[in] argc 参数个数 / Argument count
 * @param[in] ud 用户数据 / User data
 *
 * @return 存在返回 true / true when present
 */
static JsValue formdata_has(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeFormDataHost *fd = (HpeFormDataHost *)ud;
    char *name = NULL;
    int i = 0;
    HPE_UNUSED(thisv);
    if (!fd || argc < 1)
        return js_bool(0);
    name = js_to_string(js, args[0]);
    if (!name)
        return js_bool(0);
    for (i = 0; i < fd->count; i++)
        if (!strcmp(fd->names[i], name))
            return js_bool(1);
    return js_bool(0);
}

/**
 * @brief FormData 构造器 / FormData constructor
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in] thisv this 值 / this value
 * @param[in] args 参数数组 / Arguments
 * @param[in] argc 参数个数 / Argument count
 * @param[in] ud 用户数据 / User data
 *
 * @return FormData 实例 / A FormData instance
 */
static JsValue formdata_ctor(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeFormDataHost *fd = (HpeFormDataHost *)hpe_calloc(1, sizeof(HpeFormDataHost));
    JsObj *o = js_object_new(js);
    HpeDomNode *form = NULL;
    HPE_UNUSED(thisv);
    HPE_UNUSED(ud);
    if (argc > 0)
        form = (HpeDomNode *)js_host_ptr(args[0], HPE_HOST_ELEMENT);
    if (form)
        form_collect(form->first_child, fd->names, fd->values, &fd->count, HPE_FORMDATA_MAX);
    js_obj_set(js, o, "get", js_objval(js_native_new(js, formdata_get, fd)));
    js_obj_set(js, o, "has", js_objval(js_native_new(js, formdata_has, fd)));
    return js_objval(o);
}

/**
 * @brief 注册 FormData 全局构造器 / Register the FormData global constructor
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 *
 * @return FormData 构造器值 / The FormData constructor
 */
JsValue hpe_js_formdata_ctor(HpeJs *js)
{
    return js_objval(js_native_new(js, formdata_ctor, NULL));
}
