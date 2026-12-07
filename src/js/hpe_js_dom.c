/* Hope UI Engine - javascript DOM bridge implementation */
#include "js/hpe_js_dom.h"
#include "js/hpe_js_canvas.h"
#include "js/hpe_js_custom.h"
#include "js/hpe_js_form_api.h"
#include "js/hpe_js_traversal.h"
#include "js/hpe_js_observer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "css/hpe_css.h"
#include "html/hpe_html.h"
#include "html/hpe_html_media.h"
#include "html/hpe_html_picture.h"
#include "js/hpe_js_internal.h"
#include "js/hpe_js_mutation.h"
#include "js/hpe_js_selection.h"
#include "layout/hpe_layout.h"


typedef struct {
    char *s;
    size_t len;
    size_t cap;
} SB;

/**
 * @brief 初始化一个小型字符串缓冲 / Initialise a small string builder
 *
 * @param[in,out] sb 待初始化的字符串缓冲 / String builder to initialise
 *
 * @note 初始容量 256 字节，调用方随后须用 `sb_free` 释放 / Starts at 256 bytes; release it later with `sb_free`
 *
 * @see sb_add, sb_free
 */
static void sb_init(SB *sb)
{
    sb->cap = HPE_JS_STRBUF_INIT;
    sb->len = 0;
    sb->s = (char *)malloc(sb->cap);
    sb->s[0] = '\0';
}

/**
 * @brief 向字符串缓冲追加 n 字节 / Append n bytes to the string builder
 *
 * @param[out]    sb 字符串缓冲 / String builder
 * @param[in]     s 源字节 / Source bytes
 * @param[in]     n 追加的字节数 / Number of bytes to append
 *
 * @note 容量不足时反复翻倍并 realloc / Capacity is doubled (via realloc) until it fits
 */
static void sb_add(SB *sb, const char *s, size_t n)
{
    if (sb->len + n + 1 > sb->cap) {
        while (sb->len + n + 1 > sb->cap)
            sb->cap *= 2;
        sb->s = (char *)realloc(sb->s, sb->cap);
    }
    memcpy(sb->s + sb->len, s, n);
    sb->len += n;
    sb->s[sb->len] = '\0';
}

/**
 * @brief 释放字符串缓冲 / Free the string builder
 *
 * @param[in,out] sb 待释放的字符串缓冲 / String builder to release
 *
 * @note 释放后把内部指针置 `NULL` / The internal pointer is set to `NULL`
 */
static void sb_free(SB *sb)
{
    free(sb->s);
    sb->s = NULL;
}


static const HpeJsHostVt g_element_vt;
static const HpeJsHostVt g_style_vt;
static const HpeJsHostVt g_document_vt;
static const HpeJsHostVt g_fragment_vt;
static const HpeJsHostVt g_text_vt;

/* Focus is owned by the engine: `el.focus()` reports the target through this
 * hook and the engine mirrors it onto `engine->focus_node` (which drives the
 * `:focus` selector and a relayout). The current element is remembered so
 * `document.activeElement` can report it without reaching into the engine. */
static void (*g_focus_hook)(void *ud, HpeDomNode *node);
static void *g_focus_hook_ud = NULL;
static HpeDomNode *g_active_element = NULL;

/* the reporting slot a cancelable dispatch shares with its preventDefault
 * native; nested cancelable dispatches share it (documented in the header) */
static int *g_prevented_out = NULL;

/* Browsers force a layout before answering geometry queries, so an element a
 * script just built already has a box. The engine owns the layout pass, so the
 * geometry getters ask it to lay out through this hook first. */
static void (*g_layout_hook)(void *ud);
static void *g_layout_hook_ud = NULL;

/* `getBoundingClientRect` reports viewport coordinates, so it needs the viewport
 * size and the current scroll offsets. Same hook idea as the layout one. */
static void (*g_viewport_hook)(void *ud, float *w, float *h, float *sx, float *sy);
static void *g_viewport_hook_ud = NULL;

/* scroll / document.write hooks (v0.28): JS reports these to the engine */
static void (*g_scroll_hook)(void *ud, HpeDomNode *node, int kind, float x, float y);
static void *g_scroll_hook_ud = NULL;
static float (*g_scroll_getter)(void *ud, HpeDomNode *node, int axis);
static void *g_scroll_getter_ud = NULL;
static void (*g_write_hook)(void *ud, const char *text);
static void *g_write_hook_ud = NULL;
/* validity-report hook (批次 H): reportValidity() failure reports to the engine */
static void (*g_validity_hook)(void *ud, HpeDomNode *node, const char *msg);
static void *g_validity_hook_ud = NULL;
/* the element currently in fullscreen (mirrors the engine's top layer) */
static HpeDomNode *g_fullscreen_element = NULL;
static void (*g_fullscreen_hook)(void *ud, HpeDomNode *node, int kind);
static void *g_fullscreen_hook_ud = NULL;

/* Pointer capture (v0.29): `setPointerCapture` is mirrored into this small table
 * so the engine can redirect later pointer events without a reverse dependency. */
#define HPE_CAPTURE_MAX 8
typedef struct HpeCaptureEntry {
    HpeDomNode *node;
    int pointer_id;
} HpeCaptureEntry;
static HpeCaptureEntry g_captures[HPE_CAPTURE_MAX] = {0};

/**
 * @brief 查找捕获某指针的元素 / Find the element capturing a pointer
 */
static HpeDomNode *capture_find(int pointer_id)
{
    int i = 0;
    for (i = 0; i < HPE_CAPTURE_MAX; i++)
        if (g_captures[i].node && g_captures[i].pointer_id == pointer_id)
            return g_captures[i].node;
    return NULL;
}

/**
 * @brief 移除指针捕获记录 / Remove a pointer-capture record
 */
static void capture_remove(int pointer_id, const HpeDomNode *node)
{
    int i = 0;
    for (i = 0; i < HPE_CAPTURE_MAX; i++) {
        if (!g_captures[i].node || g_captures[i].pointer_id != pointer_id)
            continue;
        if (node && g_captures[i].node != node)
            continue;
        g_captures[i].node = NULL;
        g_captures[i].pointer_id = 0;
    }
}

/**
 * @brief 设置或释放指针捕获 / Set or release a pointer capture
 */
static void capture_set(HpeDomNode *node, int pointer_id, int on)
{
    int i = 0;
    capture_remove(pointer_id, NULL);
    if (!on || !node)
        return;
    for (i = 0; i < HPE_CAPTURE_MAX; i++) {
        if (g_captures[i].node)
            continue;
        g_captures[i].node = node;
        g_captures[i].pointer_id = pointer_id;
        return;
    }
}

/* The drag DataTransfer is anchored on a hidden global property rather than a
 * static pointer, so the conservative GC can always reach it. */
#define HPE_DT_GLOBAL "__hpe_data_transfer"
#define HPE_DT_PREFIX "_data_"

/**
 * @brief 从 DataTransfer 读取一种格式的数据 / Read one format from a DataTransfer
 */
static JsValue dt_get_data(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    char key[64] = {0};
    HPE_UNUSED(ud);
    if (argc < 1 || thisv.t != JS_OBJ || !thisv.obj)
        return js_string(js, "");
    snprintf(key, sizeof(key), "%s%s", HPE_DT_PREFIX, js_to_string(js, args[0]));
    return js_string(js, js_to_string(js, js_obj_get(js, thisv.obj, key)));
}

static void transfer_type_add(HpeJs *js, JsObj *dt, const char *fmt);

/**
 * @brief 向 DataTransfer 写入一种格式的数据 / Write one format into a DataTransfer
 */
static JsValue dt_set_data(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    char key[64] = {0};
    const char *fmt = NULL;
    HPE_UNUSED(ud);
    if (argc < 2 || thisv.t != JS_OBJ || !thisv.obj)
        return js_undef();
    fmt = js_to_string(js, args[0]);
    snprintf(key, sizeof(key), "%s%s", HPE_DT_PREFIX, fmt);
    js_obj_set(js, thisv.obj, key, js_string(js, js_to_string(js, args[1])));
    transfer_type_add(js, thisv.obj, fmt);
    return js_undef();
}

/**
 * @brief 清空 DataTransfer 的一种或全部格式 / Clear one or all DataTransfer formats
 */
static JsValue dt_clear_data(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    JsValue types = {0};
    char key[64] = {0}, full[96] = {0};
    int i = 0, n = 0;
    HPE_UNUSED(ud);
    if (thisv.t != JS_OBJ || !thisv.obj)
        return js_undef();
    if (argc > 0) {
        snprintf(full, sizeof(full), "%s%s", HPE_DT_PREFIX, js_to_string(js, args[0]));
        js_obj_delete(js, thisv.obj, full);
        return js_undef();
    }
    types = js_obj_get(js, thisv.obj, "_types");
    if (types.t != JS_OBJ || !types.obj)
        return js_undef();
    n = (int)js_to_number(js, js_obj_get(js, types.obj, "length"));
    for (i = 0; i < n; i++) {
        snprintf(key, sizeof(key), "%d", i);
        snprintf(full, sizeof(full), "%s%s", HPE_DT_PREFIX,
                 js_to_string(js, js_obj_get(js, types.obj, key)));
        js_obj_delete(js, thisv.obj, full);
    }
    return js_undef();
}

/**
 * @brief 把一个格式名追加到 DataTransfer.types / Append a format name to DataTransfer.types
 */
static void transfer_type_add(HpeJs *js, JsObj *dt, const char *fmt)
{
    JsValue v = js_obj_get(js, dt, "_types");
    JsObj *arr = (v.t == JS_OBJ && v.obj) ? v.obj : js_array_new(js);
    int n = (int)js_to_number(js, js_obj_get(js, arr, "length"));
    char key[32] = {0};
    int i = 0;
    for (i = 0; i < n; i++) {
        snprintf(key, sizeof(key), "%d", i);
        if (!strcmp(js_to_string(js, js_obj_get(js, arr, key)), fmt))
            return;
    }
    snprintf(key, sizeof(key), "%d", n);
    js_obj_set(js, arr, key, js_string(js, fmt));
    js_obj_set(js, arr, "length", js_num((double)(n + 1)));
    js_obj_set(js, dt, "types", js_objval(arr));
}

/**
 * @brief 向 DataTransfer 的某个数组属性追加一项 / Append an item to a DataTransfer array
 */
static void transfer_array_append(HpeJs *js, JsObj *dt, const char *prop, JsValue value)
{
    JsValue v = js_obj_get(js, dt, prop);
    JsObj *arr = (v.t == JS_OBJ && v.obj) ? v.obj : js_array_new(js);
    int n = (int)js_to_number(js, js_obj_get(js, arr, "length"));
    char key[32] = {0};
    snprintf(key, sizeof(key), "%d", n);
    js_obj_set(js, arr, key, value);
    js_obj_set(js, arr, "length", js_num((double)(n + 1)));
    js_obj_set(js, dt, prop, js_objval(arr));
}

/**
 * @brief 构造并锚定本次拖放的 DataTransfer / Build and anchor the drag DataTransfer
 */
static JsObj *transfer_create(HpeJs *js)
{
    static const struct { const char *name; JsNativeFn fn; } methods[] = {
        { "getData", dt_get_data },
        { "setData", dt_set_data },
        { "clearData", dt_clear_data },
        { NULL, NULL }
    };
    JsObj *o = js_object_new(js);
    int i = 0;
    o->class_name = "DataTransfer";
    for (i = 0; methods[i].name; i++)
        js_obj_set(js, o, methods[i].name,
                   js_objval(js_native_new(js, methods[i].fn, NULL)));
    js_obj_set(js, o, "dropEffect", js_string(js, "none"));
    js_obj_set(js, o, "effectAllowed", js_string(js, "all"));
    js_obj_set(js, o, "files", js_objval(js_array_new(js)));
    js_obj_set(js, o, "types", js_objval(js_array_new(js)));
    js_obj_set(js, o, "_types", js_objval(js_array_new(js)));
    js_obj_set(js, js->global_obj, HPE_DT_GLOBAL, js_objval(o));
    return o;
}

/**
 * @brief 取本次拖放操作共享的 `DataTransfer` 对象 / Get the `DataTransfer` shared by the current drag
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 *
 * @return 挂在全局对象上的 `DataTransfer` 宿主对象；`js` 为 `NULL` 时返回 `NULL` / The `DataTransfer` host object anchored on the global object, or `NULL` when `js` is `NULL`
 *
 * @note 对象首次访问时创建并挂到全局隐藏属性上 / Created on first access and anchored to a hidden global property
 */
JsObj *hpe_js_dom_drag_data(HpeJs *js)
{
    JsValue v = {0};
    if (!js)
        return NULL;
    v = js_obj_get(js, js->global_obj, HPE_DT_GLOBAL);
    if (v.t == JS_OBJ && v.obj)
        return v.obj;
    return transfer_create(js);
}

/**
 * @brief 清空当前 `DataTransfer` 的文件与格式数据 / Clear the current `DataTransfer`'s files and format data
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 *
 * @note 同时把 `dropEffect` 复位为 `none` / `dropEffect` is also reset to `none`
 */
void hpe_js_dom_drag_data_clear(HpeJs *js)
{
    JsObj *dt = hpe_js_dom_drag_data(js);
    if (!dt)
        return;
    dt_clear_data(js, js_objval(dt), NULL, 0, NULL);
    js_obj_set(js, dt, "files", js_objval(js_array_new(js)));
    js_obj_set(js, dt, "types", js_objval(js_array_new(js)));
    js_obj_set(js, dt, "_types", js_objval(js_array_new(js)));
    js_obj_set(js, dt, "dropEffect", js_string(js, "none"));
}

/**
 * @brief 向当前 `DataTransfer.files` 追加一个路径 / Append a path to the current `DataTransfer.files`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     path 本地文件路径（UTF-8）/ A local file path in UTF-8
 *
 * @note 同时写入 `text/uri-list` 格式，使 `getData('text/uri-list')` 可用；`js` 或 `path` 为 `NULL` 时直接返回 / Also fills the `text/uri-list` format so `getData('text/uri-list')` works; returns early when `js` or `path` is `NULL`
 */
void hpe_js_dom_drag_data_add_file(HpeJs *js, const char *path)
{
    JsObj *dt = NULL;
    char key[64] = {0};
    if (!js || !path)
        return;
    dt = hpe_js_dom_drag_data(js);
    transfer_array_append(js, dt, "files", js_string(js, path));
    transfer_type_add(js, dt, "Files");
    snprintf(key, sizeof(key), "%s%s", HPE_DT_PREFIX, "text/uri-list");
    js_obj_set(js, dt, key, js_string(js, path));
    transfer_type_add(js, dt, "text/uri-list");
}

/**
 * @brief 查询指定指针当前被哪个元素捕获 / Query which element currently captures a pointer
 *
 * @param[in,out] js JS 运行时上下文（未使用）/ JS runtime context (unused)
 * @param[in]     pointer_id 指针标识 / Pointer identity
 *
 * @return 捕获元素；未捕获返回 `NULL` / The capturing element, or `NULL` when none
 *
 * @note 引擎派发 pointermove/up 时先查此表，把事件重定向到捕获元素 / The engine consults this table when dispatching pointermove/up and redirects to the capture target
 */
HpeDomNode *hpe_js_dom_capture_target(HpeJs *js, int pointer_id)
{
    HPE_UNUSED(js);
    return capture_find(pointer_id);
}

/**
 * @brief 请求引擎立即排版 / Ask the engine to lay out right now
 *
 * @note 未注册回调时不做任何事 / Does nothing when no callback is registered
 */
static void ensure_layout(void)
{
    if (g_layout_hook)
        g_layout_hook(g_layout_hook_ud);
}

/**
 * @brief 读取视口尺寸与滚动偏移 / Read the viewport size and scroll offsets
 *
 * @param[out] w 视口宽 / Viewport width
 * @param[out] h 视口高 / Viewport height
 * @param[out] sx 水平滚动偏移 / Horizontal scroll offset
 * @param[out] sy 垂直滚动偏移 / Vertical scroll offset
 *
 * @note 未注册回调时留 0，此时 `getBoundingClientRect` 与文档坐标一致 / Left at 0 without a callback, in which case `getBoundingClientRect` matches document coordinates
 */
static void read_viewport(float *w, float *h, float *sx, float *sy)
{
    *w = 0.0f;
    *h = 0.0f;
    *sx = 0.0f;
    *sy = 0.0f;
    if (g_viewport_hook)
        g_viewport_hook(g_viewport_hook_ud, w, h, sx, sy);
}

/**
 * @brief 求 `position:sticky` 盒在当前滚动下的纵向吸附位移 / Vertical sticky shift for an element's box
 *
 * @param[in] box 元素盒 / The element's box
 * @param[in] scroll_y 页面纵向滚动偏移 / Page vertical scroll offset
 * @param[in] port_h 视口高度 / Viewport height
 *
 * @return 位移像素；非 sticky 盒或无钳制时为 0 / Shift in pixels, 0 for non-sticky boxes or when no clamp applies
 *
 * @note 绘制阶段用同一份判定，所以 `getBoundingClientRect` 报出的位置与屏幕上看到的
 *       位置一致（浏览器也是先吸附再报几何）。
 *       The paint pass uses the same rule, so `getBoundingClientRect` reports the
 *       on-screen position rather than the pre-clamp document position, which is what
 *       browsers do too.
 *
 * @see hpe_layout_sticky_delta
 */
static float box_sticky_shift(HpeBox *box, float scroll_y, float port_h)
{
    if (box->style.position != HPE_POS_STICKY)
        return 0.0f;
    return hpe_layout_sticky_delta(box, scroll_y, port_h);
}

/* Per-node event listener chain. It is declared here rather than in the events
 * section because the DOM-method bindings (further up than that section) need
 * to read and unlink listeners too. */
typedef struct JsListener {
    char *type;
    JsValue handler;
    int via_on;  /* added through an onclick-style property (one per type) */
    int capture; /* listen during the capture phase */
    int once;    /* detach itself after the first dispatch */
    struct JsListener *next;
} JsListener;

/**
 * @brief 取节点上的监听器链表头 / Get the head of a node's listener list
 *
 * @param[in,out] node DOM 节点 / DOM node
 *
 * @return 监听器链表头，可能为 `NULL` / The listener list head, possibly `NULL`
 */
static JsListener *node_listeners(HpeDomNode *node)
{
    return (JsListener *)node->listeners;
}

/**
 * @brief 把 DOM 节点包装成宿主值 / Wrap a DOM node in a host value
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 要包装的节点 / Node to wrap
 *
 * @return 包装该节点的 JsValue；`node` 为 `NULL` 时返回 `null` / A JsValue wrapping the node; `null` when `node` is `NULL`
 *
 * @note DocumentFragment 用 fragment 虚表，其余用 element 虚表 / A fragment uses the fragment vtable, everything else the element vtable
 *
 * @see arg_node
 */
static JsValue node_value(HpeJs *js, HpeDomNode *node)
{
    if (!node)
        return js_null();
    if (node->type == HPE_NODE_FRAGMENT)
        return js_make_host(js, node, HPE_HOST_FRAGMENT, &g_fragment_vt);
    if (node->type == HPE_NODE_TEXT)
        return js_make_host(js, node, HPE_HOST_TEXT, &g_text_vt);
    if (node->type == HPE_NODE_DOCUMENT)
        /* 文档根走 document vt，否则 ownerDocument 等返回的包装没有 nodeType/方法 /
         * document roots use the document vt, else ownerDocument wrappers lack
         * nodeType and methods */
        return js_make_host(js, node, HPE_HOST_DOCUMENT, &g_document_vt);
    return js_make_host(js, node, HPE_HOST_ELEMENT, &g_element_vt);
}

/**
 * @brief 从实参解包出 DOM 节点 / Unwrap a DOM node from an argument
 *
 * @param[in]     v 待解包的 JS 值 / JS value to unwrap
 *
 * @return 节点指针（element 或 fragment 宿主），否则 `NULL` / The node pointer (element or fragment host), or `NULL`
 *
 * @see node_value
 */
static HpeDomNode *arg_node(JsValue v)
{
    HpeDomNode *n = (HpeDomNode *)js_host_ptr(v, HPE_HOST_ELEMENT);
    if (!n)
        n = (HpeDomNode *)js_host_ptr(v, HPE_HOST_FRAGMENT);
    if (!n)
        n = (HpeDomNode *)js_host_ptr(v, HPE_HOST_TEXT);
    return n;
}

/**
 * @brief node_value 的公开包装，供 MutationObserver 复用 / Public wrapper over node_value, reused by the MutationObserver bridge
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 要包装的节点 / Node to wrap
 *
 * @return 包装该节点的 JsValue；`node` 为 `NULL` 时返回 `null` / A JsValue wrapping the node; `null` when `node` is `NULL`
 *
 * @see node_value
 */
JsValue hpe_js_dom_node_value(HpeJs *js, HpeDomNode *node)
{
    return node_value(js, node);
}

/**
 * @brief 取第 idx 个实参并转成字符串 / Convert the idx-th argument to a string
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in]     idx 实参下标 / Argument index
 *
 * @return 新分配的字符串；下标越界时返回 `NULL` / Newly allocated string, or `NULL` when the index is out of range
 */
static char *arg_string(HpeJs *js, JsValue *args, int argc, int idx)
{
    if (idx >= argc)
        return NULL;
    return js_to_string(js, args[idx]);
}

/**
 * @brief 解析 `addEventListener` 的第三参选项 / Read the options argument of `addEventListener`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in]     idx 选项所在下标 / Index of the options argument
 * @param[out]    capture 接收捕获标志 / Receives the capture flag
 * @param[out]    once 接收一次性标志 / Receives the once flag
 *
 * @note 第三参既可以是布尔（旧式 `capture`），也可以是 `{ capture, once }` 对象 / The third argument may be a boolean (legacy `capture`) or a `{ capture, once }` object
 */
static void option_flags(HpeJs *js, JsValue *args, int argc, int idx, int *capture, int *once)
{
    JsValue o = idx < argc ? args[idx] : js_undef();
    *capture = 0;
    *once = 0;
    if (o.t == JS_BOOL || o.t == JS_NUM) {
        *capture = js_truthy(o);
    } else if (o.t == JS_OBJ) {
        *capture = js_truthy(js_obj_get(js, o.obj, "capture"));
        *once = js_truthy(js_obj_get(js, o.obj, "once"));
    }
}

/* defined with the window builtins below; declared here for the history and
 * storage helpers, which build their objects earlier in the file */
static void set_prop(HpeJs *js, JsObj *o, const char *k, JsValue v);
static JsValue nat(HpeJs *js, JsNativeFn fn, void *ud);

/* defined in the events section below; declared here so the method dispatcher can use it */
static void listener_append_ex(HpeJs *js, HpeDomNode *node, const char *type, JsValue handler,
                               int via_on, int capture, int once);
static void listener_append(HpeJs *js, HpeDomNode *node, const char *type, JsValue handler,
                            int via_on);
/* event helpers used by the DOM-method bindings, which sit above their definitions */
static JsValue native_noop(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud);
static JsValue native_stop_propagation(HpeJs *js, JsValue thisv, JsValue *args, int argc,
                                       void *ud);
static int propagation_stopped(HpeJs *js, JsValue ev);
static JsValue native_prevent_default(HpeJs *js, JsValue thisv, JsValue *args, int argc,
                                      void *ud);
/* scroll API, defined below; declared here for the DOM-method table */
static JsValue dm_scroll_into_view(HpeJs *js, HpeDomNode *node, JsValue *args, int argc);

/**
 * @brief 把 camelCase 的 JS 属性名转成连字符小写的 CSS 名 / Convert a camelCase JS property name to a dashed lowercase CSS name
 *
 * @param[in]     jsname JS 侧属性名 / Property name on the JS side
 * @param[out]    out 目标缓冲区 / Destination buffer
 * @param[in]     out_size 接收缓冲区容量（字节）/ Capacity of the output buffer in bytes
 *
 * @note 每个大写字母展开为 `-` 加小写；输出始终以 NUL 结尾 / Each uppercase letter becomes `-` plus its lowercase; the output is NUL-terminated
 */
static void css_name_from_js(const char *jsname, char *out, size_t out_size)
{
    size_t o = 0, i = 0;
    for (i = 0; jsname[i] && o + 2 < out_size; i++) {
        char c = jsname[i];
        if (c >= 'A' && c <= 'Z') {
            out[o++] = '-';
            out[o++] = (char)(c - 'A' + 'a');
        } else {
            out[o++] = c;
        }
    }
    out[o] = '\0';
}

/**
 * @brief 递归收集子树中的文本 / Recursively collect the text of a subtree
 *
 * @param[in,out] node 子树根节点 / Subtree root node
 * @param[out]    sb 字符串缓冲 / String builder
 *
 * @note 只拼接文本节点，仅对元素节点递归 / Only text nodes are appended, and only elements are recursed
 */

static void collect_text(HpeDomNode *node, SB *sb)
{
    HpeDomNode *child = NULL;
    for (child = node->first_child; child; child = child->next_sibling) {
        if (child->type == HPE_NODE_TEXT) {
            if (child->text)
                sb_add(sb, child->text, strlen(child->text));
        } else if (child->type == HPE_NODE_ELEMENT) {
            collect_text(child, sb);
        }
    }
}

/**
 * @brief 把节点序列化成 HTML 文本 / Serialise a node as HTML text
 *
 * @param[in,out] node DOM 节点 / DOM node
 * @param[out]    sb 字符串缓冲 / String builder
 *
 * @note 文本节点原样输出；元素输出开始/结束标签与全部属性（属性值不转义）/ Text nodes are emitted verbatim; elements emit their open/close tags and every attribute (values are not escaped)
 */
static void serialize_node(HpeDomNode *node, SB *sb)
{
    int i = 0;
    if (node->type == HPE_NODE_TEXT) {
        if (node->text)
            sb_add(sb, node->text, strlen(node->text));
        return;
    }
    if (node->type != HPE_NODE_ELEMENT)
        return;
    sb_add(sb, "<", 1);
    sb_add(sb, node->tag, strlen(node->tag));
    for (i = 0; i < node->attr_count; i++) {
        /* the engine's form reset snapshots are implementation details: they
         * must not leak into `innerHTML` (nor into `outerHTML` serialisations) */
        if (!strcmp(node->attrs[i].name, "data-defval") ||
            !strcmp(node->attrs[i].name, "data-defchk") ||
            !strcmp(node->attrs[i].name, "data-defsel"))
            continue;
        sb_add(sb, " ", 1);
        sb_add(sb, node->attrs[i].name, strlen(node->attrs[i].name));
        sb_add(sb, "=\"", 2);
        sb_add(sb, node->attrs[i].value, strlen(node->attrs[i].value));
        sb_add(sb, "\"", 1);
    }
    sb_add(sb, ">", 1);
    {
        HpeDomNode *child;
        for (child = node->first_child; child; child = child->next_sibling)
            serialize_node(child, sb);
    }
    sb_add(sb, "</", 2);
    sb_add(sb, node->tag, strlen(node->tag));
    sb_add(sb, ">", 1);
}

/**
 * @brief 取元素的 textContent / Read an element's `textContent`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 *
 * @return 子树文本拼接成的 JS 字符串 / A JS string holding the concatenated subtree text
 *
 * @see collect_text
 */
static JsValue element_get_text(HpeJs *js, HpeDomNode *node)
{
    SB sb = {0};
    JsValue v = {0};
    sb_init(&sb);
    collect_text(node, &sb);
    v = js_string_len(js, sb.s, sb.len);
    sb_free(&sb);
    return v;
}

/**
 * @brief 取元素子树的 innerHTML / Read an element's `innerHTML`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 *
 * @return 子节点序列化后的 JS 字符串 / A JS string holding the serialised child nodes
 *
 * @note 不含元素自身的标签 / The element's own tag is not included
 *
 * @see serialize_node
 */
static JsValue element_get_html(HpeJs *js, HpeDomNode *node)
{
    SB sb = {0};
    JsValue v = {0};
    HpeDomNode *child = NULL;
    sb_init(&sb);
    for (child = node->first_child; child; child = child->next_sibling)
        serialize_node(child, &sb);
    v = js_string_len(js, sb.s, sb.len);
    sb_free(&sb);
    return v;
}

/**
 * @brief 删除全部子节点并追加一个文本节点 / Replace every child with a single text node
 *
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     text 新文本；`NULL` 按空串处理 / New text; `NULL` is treated as empty
 *
 * @note 逐个 detach 子节点，使 MutationObserver 与引擎脏标记能看到删除 / Children are detached one by one so the mutation sink sees the removals
 */
static void node_replace_children_with_text(HpeDomNode *node, const char *text)
{
    HpeDomNode *child = NULL, *next = NULL;
    /* detach each child first so the mutation sink sees the removals
     * (MutationObserver + engine dirty tracking); appending notifies the add. */
    for (child = node->first_child; child; child = next) {
        next = child->next_sibling;
        hpe_dom_detach(child);
        hpe_dom_free(child);
    }
    hpe_dom_append(node, hpe_dom_text(text ? text : ""));
}

/**
 * @brief 解析 HTML 片段并替换元素的子节点 / Parse an HTML fragment and replace the element's children
 *
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     html HTML 文本；`NULL` 按空串处理 / HTML text; `NULL` is treated as empty
 *
 * @note 先清空原有子节点，再把解析结果体节点的子节点搬入 / Existing children are cleared first, then the parsed body's children are moved in
 *
 * @see node_replace_children_with_text
 */
static void node_set_inner_html(HpeDomNode *node, const char *html)
{
    HpeDomNode *frag = NULL;
    HpeDomNode *body = NULL;
    HpeDomNode *child = NULL, *next = NULL;

    node_replace_children_with_text(node, "");
    frag = hpe_html_parse(html ? html : "", html ? strlen(html) : 0);
    body = hpe_dom_find_tag(frag, "body");
    for (child = body ? body->first_child : NULL; child; child = next) {
        next = child->next_sibling;
        hpe_dom_detach(child);
        hpe_dom_append(node, child);
    }
    hpe_dom_free(frag);
}
/* ---------------- querySelector ---------------- */



/**
 * @brief 按文档顺序收集子树中的元素 / Collect the elements of a subtree in document order
 *
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] out 可增长的元素数组 / Growable element array
 * @param[in,out] cap 数组当前容量 / Current array capacity
 * @param[in]     count 已收集的元素个数 / Number of elements already collected
 *
 * @return 收集到的元素总数 / Total number of elements collected
 *
 * @note 不含 `node` 自身；数组按需倍增 / `node` itself is excluded; the array doubles on demand
 */
static int collect_elements(HpeDomNode *node, HpeDomNode ***out, int *cap, int count)
{
    HpeDomNode *child = NULL;
    for (child = node->first_child; child; child = child->next_sibling) {
        if (child->type != HPE_NODE_ELEMENT)
            continue;
        if (count >= *cap) {
            *cap = *cap ? *cap * 2 : HPE_JS_HOTBUF_INIT;
            *out = (HpeDomNode **)realloc(*out, sizeof(HpeDomNode *) * (size_t)*cap);
        }
        (*out)[count++] = child;
        count = collect_elements(child, out, cap, count);
    }
    return count;
}

/**
 * @brief querySelector/querySelectorAll 的共用实现 / Shared implementation of querySelector and querySelectorAll
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in]     all 非 0 时返回全部匹配 / Non-zero to return every match
 *
 * @return `all` 非 0 时返回匹配元素数组，否则返回首个匹配元素或 `null` / An array of matches when `all` is set, else the first match or `null`
 *
 * @note 选择器为空时：`all` 返回空数组，否则返回 `null` / On an empty selector: an empty array when `all`, otherwise `null`
 *
 * @see dm_query_selector, dm_query_selector_all
 */
static JsValue query_selector_impl(HpeJs *js, HpeDomNode *node, JsValue *args, int argc,
                                   int all)
{
    char *sel = arg_string(js, args, argc, 0);
    HpeDomNode **elems = NULL;
    int cap = 0, count = 0, i = 0;
    JsValue result = {0};

    if (!sel || !*sel) {
        if (all)
            return js_objval(js_array_new(js));
        return js_null();
    }
    count = collect_elements(node, &elems, &cap, 0);
    if (all) {
        JsObj *arr = js_array_new(js);
        char key[32] = {0};
        int n = 0;
        for (i = 0; i < count; i++) {
            if (hpe_css_selector_matches(elems[i], sel, strlen(sel))) {
                snprintf(key, sizeof(key), "%d", n++);
                js_obj_set(js, arr, key, node_value(js, elems[i]));
            }
        }
        js_obj_set(js, arr, "length", js_num((double)n));
        result = js_objval(arr);
    } else {
        result = js_null();
        for (i = 0; i < count; i++) {
            if (hpe_css_selector_matches(elems[i], sel, strlen(sel))) {
                result = node_value(js, elems[i]);
                break;
            }
        }
    }
    free(elems);
    return result;
}


typedef struct {
    HpeDomNode *node;
    char *method;
} DomMth;

/**
 * @brief 广度优先查找指定 id 的首个元素 / Breadth-first search for the first element with the given id
 *
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     id 标识符 / Identifier
 *
 * @return 匹配的元素，未找到时返回 `NULL` / The matching element, or `NULL` when none is found
 */
static HpeDomNode *dom_find_by_id(HpeDomNode *node, const char *id)
{
    HpeDomNode **queue = NULL;
    int qh = 0, qt = 0, qcap = HPE_JS_WORKQ_INIT;
    HpeDomNode *found = NULL;

    queue = (HpeDomNode **)malloc(sizeof(HpeDomNode *) * (size_t)qcap);
    if (!queue)
        return NULL;
    queue[qt++] = node;
    while (qh < qt) {
        HpeDomNode *n = queue[qh++];
        HpeDomNode *cur = NULL;
        for (cur = n->first_child; cur; cur = cur->next_sibling) {
            if (cur->type != HPE_NODE_ELEMENT)
                continue;
            const char *aid = hpe_dom_attr(cur, "id");
            if (aid && strcmp(aid, id) == 0) {
                found = cur;
                break;
            }
            if (qt < qcap)
                queue[qt++] = cur;
        }
        if (found)
            break;
    }
    free(queue);
    return found;
}

typedef JsValue (*DomMethodFn)(HpeJs *js, HpeDomNode *node, JsValue *args, int argc);

/**
 * @brief `element.setPointerCapture(id)` 的实现 / Implementation of `setPointerCapture`
 */
static JsValue dm_set_pointer_capture(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    int id = argc > 0 ? (int)js_to_number(js, args[0]) : 0;
    HPE_UNUSED(js);
    if (node)
        capture_set(node, id, 1);
    return js_undef();
}

/**
 * @brief `element.releasePointerCapture(id)` 的实现 / Implementation of `releasePointerCapture`
 */
static JsValue dm_release_pointer_capture(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    int id = argc > 0 ? (int)js_to_number(js, args[0]) : 0;
    HPE_UNUSED(js);
    capture_remove(id, node);
    return js_undef();
}

/**
 * @brief `element.hasPointerCapture(id)` 的实现 / Implementation of `hasPointerCapture`
 */
static JsValue dm_has_pointer_capture(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    int id = argc > 0 ? (int)js_to_number(js, args[0]) : 0;
    HPE_UNUSED(js);
    return js_bool(capture_find(id) == node);
}

/**
 * @brief `getElementById` 的实现 / Implementation of `getElementById`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 找到的元素宿主值，否则 `null` / The element host value, else `null`
 *
 * @see dom_find_by_id
 */
static JsValue dm_get_element_by_id(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    char *id = arg_string(js, args, argc, 0);
    HpeDomNode *found = NULL;
    if (!id)
        return js_null();
    found = dom_find_by_id(node, id);
    return found ? node_value(js, found) : js_null();
}

/**
 * @brief `createElement` 的实现 / Implementation of `createElement`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 新元素的宿主值；标签为空时返回 `null` / Host value of the new element, or `null` for an empty tag
 */
static JsValue dm_create_element(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    char *tag = arg_string(js, args, argc, 0);
    HPE_UNUSED(node);
    HpeDomNode *el = NULL;
    if (!tag || !*tag)
        return js_null();
    el = hpe_dom_element(tag);
    hpe_custom_upgrade(js, el);
    return el->custom ? js_objval((JsObj *)el->custom) : node_value(js, el);
}

/**
 * @brief `createElementNS` 的实现 / Implementation of `createElementNS`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 新元素的宿主值；标签为空时返回 `null` / Host value of the new element, or `null` for an empty tag
 *
 * @note 命名空间被忽略，只取标签名（SVG 子元素按标签绘制）/ The namespace is ignored; only the tag name matters (SVG children are drawn by tag name)
 */
static JsValue dm_create_element_ns(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    /* namespace is irrelevant for our element model (SVG children are
     * drawn by tag name); only the tag matters */
    char *tag = arg_string(js, args, argc, 1);
    HPE_UNUSED(node);
    HpeDomNode *el = NULL;
    if (!tag || !*tag)
        return js_null();
    el = hpe_dom_element(tag);
    hpe_custom_upgrade(js, el);
    return el->custom ? js_objval((JsObj *)el->custom) : node_value(js, el);
}

/**
 * @brief `createDocumentFragment` 的实现 / Implementation of `createDocumentFragment`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 新文档片段的宿主值 / Host value of the new document fragment
 */
static JsValue dm_create_fragment(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HPE_UNUSED(node);
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    return node_value(js, hpe_dom_fragment());
}

/**
 * @brief `createTextNode` 的实现 / Implementation of `createTextNode`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点（未使用）/ DOM node (unused)
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 新文本节点的宿主值 / Host value of the new text node
 *
 * @note 文本经 `String(...)` 转换，与浏览器一致 / The text is coerced through `String(...)`, matching browsers
 */
static JsValue dm_create_text_node(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    const char *text = "";
    HPE_UNUSED(node);
    if (argc > 0)
        text = js_to_string(js, args[0]);
    return node_value(js, hpe_dom_text(text));
}

/**
 * @brief 拼接 `document.write` / `writeln` 的实参并交给引擎 / Join the arguments of `document.write` / `writeln` and hand the text to the engine
 *
 * @param[in,out] js      JS 运行时上下文 / JS runtime context
 * @param[in]     args    实参数组 / Actual arguments
 * @param[in]     argc    实参个数 / Argument count
 * @param[in]     newline 1 表示 `writeln`（末尾补换行）/ 1 for `writeln`, which appends a newline
 *
 * @note 引擎侧把文本当作 HTML 片段解析后插到当前脚本节点之前 / The engine parses the text as an HTML fragment and inserts it before the current script node
 *
 * @see dm_document_write dm_document_writeln hpe_js_dom_set_write_hook
 */
static void write_args(HpeJs *js, JsValue *args, int argc, int newline)
{
    SB sb = {0};
    int i = 0;
    if (!g_write_hook)
        return;
    sb_init(&sb);
    for (i = 0; i < argc; i++) {
        const char *s = js_to_string(js, args[i]);
        sb_add(&sb, s, strlen(s));
    }
    if (newline)
        sb_add(&sb, "\n", 1);
    g_write_hook(g_write_hook_ud, sb.s);
    sb_free(&sb);
}

/**
 * @brief `document.write` 的实现 / Implementation of `document.write`
 *
 * @param[in,out] js   JS 运行时上下文 / JS runtime context
 * @param[in,out] node 文档节点（未使用）/ Document node (unused)
 * @param[in]     args 实参数组 / Actual arguments
 * @param[in]     argc 实参个数 / Argument count
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 *
 * @see write_args
 */
static JsValue dm_document_write(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HPE_UNUSED(node);
    write_args(js, args, argc, 0);
    return js_undef();
}

/**
 * @brief `document.writeln` 的实现 / Implementation of `document.writeln`
 *
 * @param[in,out] js   JS 运行时上下文 / JS runtime context
 * @param[in,out] node 文档节点（未使用）/ Document node (unused)
 * @param[in]     args 实参数组 / Actual arguments
 * @param[in]     argc 实参个数 / Argument count
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 *
 * @see write_args
 */
static JsValue dm_document_writeln(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HPE_UNUSED(node);
    write_args(js, args, argc, 1);
    return js_undef();
}

/**
 * @brief `removeChild` 的实现 / Implementation of `removeChild`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 *
 * @note 仅当子节点确属该父节点时才 detach / The child is detached only when it really belongs to this parent
 */
static JsValue dm_remove_child(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HpeDomNode *child = argc > 0 ? arg_node(args[0]) : NULL;
    HPE_UNUSED(js);
    if (child && child->parent == node) {
        hpe_custom_lifecycle(js, child, 0);
        hpe_dom_detach(child);
    }
    return js_undef();
}

/**
 * @brief `cloneNode` 的实现 / Implementation of `cloneNode`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 克隆出的节点宿主值 / Host value of the cloned node
 */
static JsValue dm_clone_node(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    int deep = argc > 0 && js_truthy(args[0]);
    return node_value(js, hpe_dom_clone(node, deep));
}

/**
 * @brief `hasChildNodes` 的实现 / Implementation of `hasChildNodes`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 存在子节点返回 `true`，否则 `false` / `true` when a child exists, otherwise `false`
 */
static JsValue dm_has_child_nodes(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HPE_UNUSED(js);
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    return js_bool(node->first_child != NULL);
}

/**
 * @brief `insertBefore` 的实现 / Implementation of `insertBefore`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 插入的子节点宿主值；子节点为空时返回 `null` / Host value of the inserted child, or `null` when the child is absent
 */
static JsValue dm_insert_before(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HpeDomNode *child = argc > 0 ? arg_node(args[0]) : NULL;
    HpeDomNode *ref = argc > 1 ? arg_node(args[1]) : NULL;
    HPE_UNUSED(js);
    if (!child)
        return js_null();
    hpe_dom_insert_before(node, child, ref);
    return node_value(js, child);
}

/**
 * @brief `replaceChild` 的实现 / Implementation of `replaceChild`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 被替换掉的旧节点宿主值；旧节点为空时返回 `null` / Host value of the replaced old node, or `null` when it is absent
 */
static JsValue dm_replace_child(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HpeDomNode *newc = argc > 0 ? arg_node(args[0]) : NULL;
    HpeDomNode *oldc = argc > 1 ? arg_node(args[1]) : NULL;
    HPE_UNUSED(js);
    if (!oldc)
        return js_null();
    return node_value(js, hpe_dom_replace_child(node, newc, oldc));
}

/**
 * @brief `getAttribute` 的实现 / Implementation of `getAttribute`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 属性值字符串，不存在时返回 `null` / The attribute value string, or `null` when absent
 */
static JsValue dm_get_attribute(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    char *name = arg_string(js, args, argc, 0);
    const char *v = name ? hpe_dom_attr(node, name) : NULL;
    return v ? js_string(js, v) : js_null();
}

/**
 * @brief `setAttribute` 的实现 / Implementation of `setAttribute`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 *
 * @note 属性值缺失时写入空串 / An absent value is stored as the empty string
 */
static JsValue dm_set_attribute(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    char *name = arg_string(js, args, argc, 0);
    char *value = arg_string(js, args, argc, 1);
    char old_buf[256] = {0};
    const char *old_attr = name ? hpe_dom_attr(node, name) : NULL;
    if (old_attr)
        snprintf(old_buf, sizeof(old_buf), "%s", old_attr);
    if (name)
        hpe_dom_set_attr(node, name, value ? value : "");
    if (name)
        hpe_custom_attr_changed(js, node, name, old_attr ? old_buf : NULL, value ? value : "");
    return js_undef();
}

/**
 * @brief `removeAttribute` 的实现 / Implementation of `removeAttribute`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 */
static JsValue dm_remove_attribute(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    char *name = arg_string(js, args, argc, 0);
    HPE_UNUSED(js);
    if (name)
        hpe_dom_remove_attr(node, name);
    return js_undef();
}

/**
 * @brief `hasAttribute` 的实现 / Implementation of `hasAttribute`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 属性存在返回 `true`，否则 `false` / `true` when the attribute exists, otherwise `false`
 */
static JsValue dm_has_attribute(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    char *name = arg_string(js, args, argc, 0);
    return js_bool(name && hpe_dom_attr(node, name) != NULL);
}

/**
 * @brief `appendChild` 的实现 / Implementation of `appendChild`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 追加的子节点宿主值；子节点为空时返回 `null` / Host value of the appended child, or `null` when the child is absent
 */
static JsValue dm_append_child(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HpeDomNode *child = argc > 0 ? arg_node(args[0]) : NULL;
    if (child) {
        hpe_dom_append(node, child);
        hpe_custom_upgrade(js, child);
        hpe_custom_lifecycle(js, child, 1);
        return child->custom ? js_objval((JsObj *)child->custom) : node_value(js, child);
    }
    return js_null();
}

/**
 * @brief `remove` 的实现：把自己从父节点上摘除 / Implementation of `remove`: detach this node from its parent
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 */
static JsValue dm_remove_self(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HPE_UNUSED(js);
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    hpe_dom_detach(node);
    return js_undef();
}

/**
 * @brief `querySelector` 的实现 / Implementation of `querySelector`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 首个匹配元素的宿主值，无匹配或空选择器时返回 `null` / Host value of the first match, or `null` when nothing matches or the selector is empty
 *
 * @see query_selector_impl
 */
static JsValue dm_query_selector(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    return query_selector_impl(js, node, args, argc, 0);
}

/**
 * @brief `querySelectorAll` 的实现 / Implementation of `querySelectorAll`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 匹配元素组成的数组 / An array of the matching elements
 *
 * @see query_selector_impl
 */
static JsValue dm_query_selector_all(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    return query_selector_impl(js, node, args, argc, 1);
}

/**
 * @brief `addEventListener` 的实现 / Implementation of `addEventListener`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 *
 * @note 事件类型为空时不注册 / Nothing is registered for an empty event type
 *
 * @see listener_append
 */
static JsValue dm_add_event_listener(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    char *type = arg_string(js, args, argc, 0);
    JsValue handler = argc > 1 ? args[1] : js_undef();
    int capture = 0, once = 0;
    option_flags(js, args, argc, 2, &capture, &once);
    if (type && *type)
        listener_append_ex(js, node, type, handler, 0, capture, once);
    return js_undef();
}

/**
 * @brief 从节点上摘除匹配的监听器 / Unlink a matching listener from a node
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     type 事件类型 / Event type
 * @param[in]     handler 待移除的处理函数 / The handler to remove
 *
 * @note 按类型与处理函数比对，移除链表中首个命中项 / Compares type and handler, removing the first match in the list
 *
 * @see dm_remove_event_listener
 */
static void listener_remove(HpeJs *js, HpeDomNode *node, const char *type, JsValue handler)
{
    JsListener *head = node_listeners(node);
    JsListener **pp = &head;
    while (*pp) {
        JsListener *l = *pp;
        if (!l->via_on && !strcmp(l->type, type) &&
            js_values_equal(js, l->handler, handler, 0)) {
            *pp = l->next;
            node->listeners = head;
            return;
        }
        pp = &l->next;
    }
}

/**
 * @brief `removeEventListener` 的实现 / Implementation of `removeEventListener`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 *
 * @note 空类型或缺少处理函数时不做任何事 / Nothing happens for an empty type or a missing handler
 *
 * @see listener_remove
 */
static JsValue dm_remove_event_listener(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    const char *type = argc > 0 ? js_to_string(js, args[0]) : NULL;
    JsValue handler = argc > 1 ? args[1] : js_undef();
    if (type && *type)
        listener_remove(js, node, type, handler);
    return js_undef();
}

/**
 * @brief `click()` 的实现 / Implementation of `click()`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组（未使用）/ Actual argument array (unused)
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 *
 * @note 走引擎的事件派发路径，因此同样冒泡到祖先上的监听器 / Dispatches through the engine's event path, so listeners on ancestors see it bubble
 *
 * @see hpe_js_dom_dispatch
 */
static JsValue dm_click(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    if (node && node->type == HPE_NODE_ELEMENT)
        hpe_js_dom_dispatch(js, node, "click", 0, 0);
    return js_undef();
}

/**
 * @brief `getBoundingClientRect()` 的实现 / Implementation of `getBoundingClientRect()`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组（未使用）/ Actual argument array (unused)
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 形如 `{x, y, top, right, bottom, left, width, height}` 的矩形对象 / A rectangle object shaped like `{x, y, top, right, bottom, left, width, height}`
 *
 * @note 先强制排版，再把文档坐标减去滚动偏移换算成视口坐标；无盒时返回全 0 矩形 / Forces layout first, then maps document coordinates onto the viewport by subtracting the scroll offsets; a node without a box yields an all-zero rectangle
 */
static JsValue dm_get_bounding_client_rect(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HpeBox *box = NULL;
    JsObj *r = NULL;
    float sx = 0.0f, sy = 0.0f;
    double x = 0.0, y = 0.0, w = 0.0, h = 0.0;
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    ensure_layout();
    box = node ? (HpeBox *)node->box : NULL;
    if (box) {
        float vw = 0.0f, vh = 0.0f;
        read_viewport(&vw, &vh, &sx, &sy);
        HPE_UNUSED(vw);
        x = (double)box->border_box.x - (double)sx;
        y = (double)box->border_box.y - (double)sy + (double)box_sticky_shift(box, sy, vh);
        w = (double)box->border_box.w;
        h = (double)box->border_box.h;
    }
    r = js_object_new(js);
    set_prop(js, r, "x", js_num(x));
    set_prop(js, r, "y", js_num(y));
    set_prop(js, r, "left", js_num(x));
    set_prop(js, r, "top", js_num(y));
    set_prop(js, r, "right", js_num(x + w));
    set_prop(js, r, "bottom", js_num(y + h));
    set_prop(js, r, "width", js_num(w));
    set_prop(js, r, "height", js_num(h));
    return js_objval(r);
}

/**
 * @brief 读取元素的视口矩形 / Read an element's viewport-space rectangle
 *
 * @param[in,out] js   JS 运行时上下文（未使用）/ JS runtime context (unused)
 * @param[in]     node 目标元素 / Target element
 * @param[out]    x    左边界 / Left edge
 * @param[out]    y    上边界 / Top edge
 * @param[out]    w    宽度 / Width
 * @param[out]    h    高度 / Height
 *
 * @return 元素已有盒时返回 1 / 1 when the element has a layout box
 *
 * @note 观察者在每帧读取它；读取前强制布局 / Observers read it once per frame; layout is forced first
 *
 * @see hpe_js_dom_viewport dm_get_bounding_client_rect
 */
int hpe_js_dom_node_rect(HpeJs *js, HpeDomNode *node, float *x, float *y, float *w, float *h)
{
    HpeBox *box = NULL;
    float sx = 0.0f, sy = 0.0f, vw = 0.0f, vh = 0.0f;
    HPE_UNUSED(js);
    *x = *y = *w = *h = 0.0f;
    if (!node)
        return 0;
    ensure_layout();
    box = (HpeBox *)node->box;
    if (!box)
        return 0;
    read_viewport(&vw, &vh, &sx, &sy);
    *x = box->border_box.x - sx;
    *y = box->border_box.y - sy + box_sticky_shift(box, sy, vh);
    *w = box->border_box.w;
    *h = box->border_box.h;
    return 1;
}

/**
 * @brief 读取视口尺寸 / Read the viewport size
 *
 * @param[in,out] js JS 运行时上下文（未使用）/ JS runtime context (unused)
 * @param[out]    w  视口宽度 / Viewport width
 * @param[out]    h  视口高度 / Viewport height
 *
 * @see hpe_js_dom_node_rect
 */
void hpe_js_dom_viewport(HpeJs *js, float *w, float *h)
{
    float sx = 0.0f, sy = 0.0f;
    HPE_UNUSED(js);
    read_viewport(w, h, &sx, &sy);
}

/**
 * @brief `element.requestFullscreen()` 的实现 / Implementation of `element.requestFullscreen()`
 *
 * @param[in,out] js   JS 运行时上下文（未使用）/ JS runtime context (unused)
 * @param[in,out] node 请求全屏的元素 / Element requesting fullscreen
 * @param[in]     args 实参数组（未使用）/ Actual arguments (unused)
 * @param[in]     argc 实参个数（未使用）/ Argument count (unused)
 *
 * @return 总是返回 `undefined`（规范为 Promise）/ Always returns `undefined` (the spec returns a Promise)
 *
 * @note 切换目标时先让引擎恢复旧元素的样式 / When switching targets the engine first restores the previous element's style
 */
static JsValue dm_request_fullscreen(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HPE_UNUSED(js);
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    if (g_fullscreen_element && g_fullscreen_element != node && g_fullscreen_hook)
        g_fullscreen_hook(g_fullscreen_hook_ud, g_fullscreen_element, 1);
    g_fullscreen_element = node;
    if (g_fullscreen_hook)
        g_fullscreen_hook(g_fullscreen_hook_ud, node, 0);
    return js_undef();
}

/**
 * @brief `document.exitFullscreen()` 的实现 / Implementation of `document.exitFullscreen()`
 *
 * @param[in,out] js   JS 运行时上下文（未使用）/ JS runtime context (unused)
 * @param[in,out] node 文档节点（未使用）/ Document node (unused)
 * @param[in]     args 实参数组（未使用）/ Actual arguments (unused)
 * @param[in]     argc 实参个数（未使用）/ Argument count (unused)
 *
 * @return 总是返回 `undefined`（规范为 Promise）/ Always returns `undefined` (the spec returns a Promise)
 */
static JsValue dm_exit_fullscreen(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HpeDomNode *prev = g_fullscreen_element;
    HPE_UNUSED(js);
    HPE_UNUSED(node);
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    g_fullscreen_element = NULL;
    if (prev && g_fullscreen_hook)
        g_fullscreen_hook(g_fullscreen_hook_ud, prev, 1);
    return js_undef();
}

/**
 * @brief 从一个普通对象里读字段 / Read a field off a plain object
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     o 源对象 / Source object
 * @param[in]     name 字段名 / Field name
 * @param[in]     fallback 缺失时的默认值 / Value used when the field is absent
 *
 * @return 字段值或默认值 / The field value, or the fallback
 */
static JsValue obj_field(HpeJs *js, JsObj *o, const char *name, JsValue fallback)
{
    JsValue v = {0};
    if (!o)
        return fallback;
    v = js_obj_get(js, o, name);
    return v.t == JS_UNDEF ? fallback : v;
}

/**
 * @brief `dispatchEvent(ev)` 的实现 / Implementation of `dispatchEvent(ev)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组，`args[0]` 为事件对象 / Argument array, `args[0]` being the event object
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 未被 `preventDefault` 取消返回 `true` / `true` unless `preventDefault` was called
 *
 * @note 接受任何带 `type` 的对象（`new Event(...)` 或字面量），字段与
 *       `addEventListener` 收到的事件对象一致；走完整事件流（捕获 + 冒泡）
 *       Accepts any object with a `type` (a `new Event(...)` or an object literal); the fields match the event object `addEventListener` sees, and the full capture-plus-bubble flow runs
 *
 * @see hpe_js_dom_dispatch_ex
 */
/**
 * @brief 把脚本事件对象的字段搬进派发数据 / Copy a script event object's fields into dispatch data
 */
static void event_init_from_obj(HpeJs *js, JsObj *src, const char *type,
                                HpeJsEventInit *init)
{
    JsValue v = {0};
    /* `bubbles` defaults to false in the DOM; enter/leave never bubble. */
    init->no_bubble = !strcmp(type, "mouseenter") || !strcmp(type, "mouseleave") ||
                      !strcmp(type, "pointerenter") || !strcmp(type, "pointerleave") ||
                      !js_truthy(obj_field(js, src, "bubbles", js_bool(0)));
    init->client_x = (int)js_to_number(js, obj_field(js, src, "clientX", js_num(0)));
    init->client_y = (int)js_to_number(js, obj_field(js, src, "clientY", js_num(0)));
    init->delta_x = (int)js_to_number(js, obj_field(js, src, "deltaX", js_num(0)));
    init->delta_y = (int)js_to_number(js, obj_field(js, src, "deltaY", js_num(0)));
    init->delta_z = (int)js_to_number(js, obj_field(js, src, "deltaZ", js_num(0)));
    init->delta_mode = (int)js_to_number(js, obj_field(js, src, "deltaMode", js_num(0)));
    init->button = (int)js_to_number(js, obj_field(js, src, "button", js_num(0)));
    init->buttons = (int)js_to_number(js, obj_field(js, src, "buttons", js_num(0)));
    init->pointer_id = (int)js_to_number(js, obj_field(js, src, "pointerId", js_num(0)));
    init->is_primary = js_truthy(obj_field(js, src, "isPrimary", js_bool(0)));
    init->key_code = (int)js_to_number(js, obj_field(js, src, "keyCode", js_num(0)));
    init->ctrl = js_truthy(obj_field(js, src, "ctrlKey", js_bool(0)));
    init->shift = js_truthy(obj_field(js, src, "shiftKey", js_bool(0)));
    init->alt = js_truthy(obj_field(js, src, "altKey", js_bool(0)));
    init->meta = js_truthy(obj_field(js, src, "metaKey", js_bool(0)));
    v = obj_field(js, src, "pointerType", js_undef());
    if (v.t == JS_STR)
        init->pointer_type = js_to_string(js, v);
    v = obj_field(js, src, "data", js_undef());
    if (v.t == JS_STR)
        init->data = js_to_string(js, v);
    v = js_obj_get(js, src, "dataTransfer");
    if (v.t == JS_OBJ && v.obj)
        init->data_transfer = v.obj;
}

/**
 * @brief `dispatchEvent` 原生实现 / Native body of `dispatchEvent`
 *
 * @details 从实参对象取出 `type` 并按名复制事件字段，随后调用 hpe_js_dom_dispatch_ex 冒泡派发。
 *          It reads `type` from the argument object, copies the event fields by name, and dispatches through hpe_js_dom_dispatch_ex.
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 事件目标节点 / The event target node
 * @param[in,out] args 实参数组，`args[0]` 为事件对象 / Argument array whose `args[0]` is the event object
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 始终返回 `true` / Always returns `true`
 *
 * @note 此路径派发的事件不可取消，故无论处理函数做什么都返回 `true`（与规范默认一致）；`node` 为空或首个实参不是对象时也返回 `true` / An event dispatched this way is not cancelable, so the result is `true` regardless of the handlers (matching the spec's default); `true` is also returned when `node` is empty or the first argument is not an object
 */
static JsValue dm_dispatch_event(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    JsObj *src = NULL;
    JsValue tv = {0};
    HpeJsEventInit init = {0};
    char type[64] = {0};
    if (!node || argc < 1 || args[0].t != JS_OBJ || !args[0].obj)
        return js_bool(1);
    src = args[0].obj;
    tv = js_obj_get(js, src, "type");
    snprintf(type, sizeof(type), "%s", js_to_string(js, tv));
    memset(&init, 0, sizeof(init));
    event_init_from_obj(js, src, type, &init);
    hpe_js_dom_dispatch_ex(js, node, type, &init);
    /* A dispatched event is never cancelable here, so `dispatchEvent` returns
     * true whatever the handlers did (matching the spec's default). */
    HPE_UNUSED(propagation_stopped(js, args[0]));
    return js_bool(1);
}

/**
 * @brief `Event` 构造器 / The `Event` constructor
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值（未使用）/ The `this` value (unused)
 * @param[in,out] args 实参数组：`[type, init]` / Argument array: `[type, init]`
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 未使用 / Unused
 *
 * @return 事件对象 / The event object
 *
 * @note 只复制 `dispatchEvent` 会读的那些字段，其余按 `null`/`false` 补齐；
 *       `bubbles` 与 DOM 一致默认为 `false`，需要冒泡时传 `{ bubbles: true }`
 *       Copies only the fields `dispatchEvent` reads; the rest default to `null`/`false`.
 *       `bubbles` defaults to `false` as in the DOM, so pass `{ bubbles: true }` to propagate.
 *
 * @see dm_dispatch_event
 */
/**
 * @brief 把构造器 init 字典里的事件字段复制出来 / Copy event fields from a constructor init dictionary
 */
static void event_ctor_fields(HpeJs *js, JsObj *o, JsObj *init)
{
    static const char *nums[] = {
        "clientX", "clientY", "deltaX", "deltaY", "deltaZ", "deltaMode",
        "button", "buttons", "pointerId", "keyCode", "screenX", "screenY", NULL
    };
    static const char *bools[] = {
        "ctrlKey", "shiftKey", "altKey", "metaKey", "isPrimary", "repeat", NULL
    };
    static const char *strs[] = {
        "key", "code", "pointerType", "data", NULL
    };
    int i = 0;
    for (i = 0; nums[i]; i++)
        js_obj_set(js, o, nums[i], obj_field(js, init, nums[i], js_num(0)));
    for (i = 0; bools[i]; i++)
        js_obj_set(js, o, bools[i],
                   js_bool(js_truthy(obj_field(js, init, bools[i], js_bool(0)))));
    for (i = 0; strs[i]; i++)
        js_obj_set(js, o, strs[i], obj_field(js, init, strs[i], js_string(js, "")));
    js_obj_set(js, o, "dataTransfer", obj_field(js, init, "dataTransfer", js_null()));
}

/**
 * @brief 事件族构造器的原生实现 / Native body shared by the event-family constructors
 *
 * @details 新建一个对象，写入 `type`/`target`/`currentTarget`，按 init 字典读取 `bubbles` 与 `cancelable`，复制其余字段并挂上 `preventDefault` 与两个停止传播方法。
 *          A fresh object is created with `type`/`target`/`currentTarget`, `bubbles` and `cancelable` are read from the init dictionary, the remaining fields are copied, and `preventDefault` plus the two stop-propagation methods are attached.
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值（未使用）/ The `this` value (unused)
 * @param[in,out] args 实参数组：`[type, init]` / Argument array: `[type, init]`
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 类名（字符串指针），为 `NULL` 时用 `Event` / The class name as a string pointer, defaulting to `Event` when `NULL`
 *
 * @return 新建的事件对象 / The newly built event object
 *
 * @note 只复制 `dispatchEvent` 会读的那些字段，其余按 `null`/`false` 补齐 / Copies only the fields `dispatchEvent` reads; the rest default to `null`/`false`
 *
 * @see dm_dispatch_event event_object_init
 */
static JsValue native_event_ctor(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    JsObj *o = js_object_new(js);
    JsObj *init = (argc > 1 && args[1].t == JS_OBJ) ? args[1].obj : NULL;
    HPE_UNUSED(thisv);
    o->class_name = ud ? (const char *)ud : "Event";
    js_obj_set(js, o, "type", argc > 0 ? args[0] : js_string(js, ""));
    js_obj_set(js, o, "target", js_null());
    js_obj_set(js, o, "currentTarget", js_null());
    js_obj_set(js, o, "bubbles", js_bool(js_truthy(obj_field(js, init, "bubbles", js_bool(0)))));
    js_obj_set(js, o, "cancelable",
               js_bool(js_truthy(obj_field(js, init, "cancelable", js_bool(0)))));
    event_ctor_fields(js, o, init);
    js_obj_set(js, o, "preventDefault", js_objval(js_native_new(js, native_noop, NULL)));
    js_obj_set(js, o, "stopPropagation",
               js_objval(js_native_new(js, native_stop_propagation, NULL)));
    js_obj_set(js, o, "stopImmediatePropagation",
               js_objval(js_native_new(js, native_stop_propagation, NULL)));
    return js_objval(o);
}

/**
 * @brief 安装事件族构造器 / Install the event-family constructors
 *
 * @note 各构造器只差类名，字段由 init 字典按名复制，`dispatchEvent` 也按名读取 /
 *       The constructors differ only in class name; fields are copied by name from
 *       the init dictionary and `dispatchEvent` reads them by name too
 */
static void install_event_constructors(HpeJs *js)
{
    static const char *classes[] = {
        "Event", "MouseEvent", "PointerEvent", "WheelEvent",
        "CompositionEvent", "DragEvent", NULL
    };
    int i = 0;
    for (i = 0; classes[i]; i++)
        js_obj_set(js, js->global_obj, classes[i],
                   js_objval(js_native_new(js, native_event_ctor, (void *)classes[i])));
}

/**
 * @brief `focus()` 的实现 / Implementation of `focus()`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组（未使用）/ Actual argument array (unused)
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 *
 * @note 只处理元素节点；把焦点经钩子交给引擎 / Only element nodes qualify; the target is handed to the engine through the hook
 */
static JsValue dm_focus(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HPE_UNUSED(js);
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    if (node && node->type == HPE_NODE_ELEMENT) {
        g_active_element = node;
        if (g_focus_hook)
            g_focus_hook(g_focus_hook_ud, node);
    }
    return js_undef();
}

/**
 * @brief `blur()` 的实现 / Implementation of `blur()`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in,out] args 实参数组（未使用）/ Actual argument array (unused)
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 *
 * @note 仅在自身为当前焦点时清除 / Only clears when the node itself is focused
 */
static JsValue dm_blur(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HPE_UNUSED(js);
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    if (g_active_element == node) {
        g_active_element = NULL;
        if (g_focus_hook)
            g_focus_hook(g_focus_hook_ud, NULL);
    }
    return js_undef();
}


/* the engine-side hook running form.submit() / form.reset() semantics */
static void (*g_form_hook)(void *ud, HpeDomNode *form, int kind);
static void *g_form_hook_ud = NULL;

/* kind codes for the form hook */
#define HPE_FORM_HOOK_SUBMIT 0 /* `form.submit()`: action navigation, no events */
#define HPE_FORM_HOOK_RESET 1  /* `form.reset()`: restore the default snapshots */

/**
 * @brief `form.submit()` 的实现 / Implementation of `form.submit()`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node form 元素 / The form element
 * @param[in,out] args 实参数组（未使用）/ Actual argument array (unused)
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 *
 * @note 按规范绕过 `submit` 事件与校验，直接交给引擎钩子（action 为本地文件时跳转）/
 *       Per spec it bypasses the `submit` event and validation, going straight to the
 *       engine hook (which navigates when an `action` is set)
 */
static JsValue dm_submit(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    /* the engine subset also fires `formdata` for the programmatic submit so
     * scripts can snapshot entries through new FormData(event.target) */
    hpe_js_dom_dispatch(js, node, "formdata", 0, 0);
    if (g_form_hook)
        g_form_hook(g_form_hook_ud, node, HPE_FORM_HOOK_SUBMIT);
    return js_undef();
}

/**
 * @brief `form.reset()` 的实现 / Implementation of `form.reset()`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node form 元素 / The form element
 * @param[in,out] args 实参数组（未使用）/ Actual argument array (unused)
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 *
 * @note 先派发可取消的 `reset` 事件，未取消时经引擎钩子恢复默认值快照 /
 *       A cancelable `reset` event fires first; when not prevented the engine hook
 *       restores the default snapshots
 */
static JsValue dm_reset(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HpeJsEventInit init = {0};
    int prevented = 0;

    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    memset(&init, 0, sizeof(init));
    hpe_js_dom_dispatch_cancelable(js, node, "reset", &init, &prevented);
    if (!prevented && g_form_hook)
        g_form_hook(g_form_hook_ud, node, HPE_FORM_HOOK_RESET);
    return js_undef();
}

/**
 * @brief `checkValidity()` 的实现 / Implementation of `checkValidity()`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 目标控件 / The target control
 * @param[in,out] args 实参数组（未使用）/ Actual argument array (unused)
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 满足约束返回 `true` / `true` when the constraints hold
 *
 * @note 已实现子集：`required` 且当前值为空串 → 不满足（同时派发 `invalid`）；
 *       其余约束类型尚未实现 / Implemented subset: `required` with an empty current
 *       value fails (an `invalid` event fires); other constraint types are not yet
 *       implemented
 */
static JsValue dm_check_validity(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HpeJsEventInit init = {0};
    int prevented = 0;
    HpeValidity v = {0};

    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    v = hpe_form_validity(node);
    if (!hpe_form_validity_ok(&v)) {
        memset(&init, 0, sizeof(init));
        hpe_js_dom_dispatch_cancelable(js, node, "invalid", &init, &prevented);
        return js_bool(0);
    }
    return js_bool(1);
}

/**
 * @brief `reportValidity()` 的实现 / Implementation of `reportValidity()`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 目标控件 / The target control
 * @param[in,out] args 实参数组（未使用）/ Actual arguments (unused)
 * @param[in] argc 参数个数 / Argument count
 *
 * @return 满足约束返回 `true` / `true` when the constraints hold
 */
static JsValue dm_report_validity(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HpeJsEventInit init = {0};
    int prevented = 0;
    HpeValidity v = {0};
    char msg[HPE_VALID_MSG_MAX] = {0};

    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    v = hpe_form_validity(node);
    if (hpe_form_validity_ok(&v))
        return js_bool(1);
    memset(&init, 0, sizeof(init));
    hpe_js_dom_dispatch_cancelable(js, node, "invalid", &init, &prevented);
    /* 批次 H：校验失败时把 validationMessage 报给引擎绘制气泡 /
     * Batch H: report the validationMessage to the engine, which paints the bubble */
    hpe_form_validation_message(node, &v, msg, sizeof(msg));
    if (g_validity_hook)
        g_validity_hook(g_validity_hook_ud, node, msg);
    return js_bool(0);
}

/**
 * @brief `validity` 读取器 / The `validity` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 目标控件 / The target control
 * @param[in] prop 属性名（未使用）/ Property name (unused)
 *
 * @return ValidityState 对象 / A ValidityState object
 */
static JsValue eg_validity(HpeJs *js, HpeDomNode *node, const char *prop)
{
    JsObj *o = js_object_new(js);
    HpeValidity v = {0};
    HPE_UNUSED(prop);
    v = hpe_form_validity(node);
    js_obj_set(js, o, "valueMissing", js_bool(v.value_missing != 0));
    js_obj_set(js, o, "typeMismatch", js_bool(v.type_mismatch != 0));
    js_obj_set(js, o, "patternMismatch", js_bool(v.pattern_mismatch != 0));
    js_obj_set(js, o, "tooShort", js_bool(v.too_short != 0));
    js_obj_set(js, o, "tooLong", js_bool(v.too_long != 0));
    js_obj_set(js, o, "rangeUnderflow", js_bool(v.range_under != 0));
    js_obj_set(js, o, "rangeOverflow", js_bool(v.range_over != 0));
    js_obj_set(js, o, "stepMismatch", js_bool(v.step_mismatch != 0));
    js_obj_set(js, o, "valid", js_bool(hpe_form_validity_ok(&v) != 0));
    return js_objval(o);
}

/**
 * @brief `validationMessage` 读取器 / The `validationMessage` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 目标控件 / The target control
 * @param[in] prop 属性名（未使用）/ Property name (unused)
 *
 * @return 校验提示文本 / The validation message
 */
static JsValue eg_validation_message(HpeJs *js, HpeDomNode *node, const char *prop)
{
    char msg[HPE_VALID_MSG_MAX] = {0};
    HpeValidity v = {0};
    HPE_UNUSED(prop);
    v = hpe_form_validity(node);
    hpe_form_validation_message(node, &v, msg, sizeof(msg));
    return js_string(js, msg);
}


/* the engine-side hook keeps the modal top-layer node in sync */
static void (*g_dialog_hook)(void *ud, HpeDomNode *dialog, int kind);
static void *g_dialog_hook_ud = NULL;

#define HPE_DIALOG_HOOK_SHOW 0      /* show(): refresh state, non-modal */
#define HPE_DIALOG_HOOK_SHOWMODAL 1 /* showModal(): refresh state, modal top layer */
#define HPE_DIALOG_HOOK_CLOSE 2     /* close(): drop modal state, fire close event */

/**
 * @brief 打开 `<dialog>`（`show()` / `showModal()` 共用）/ Open a `<dialog>` (shared by show/showModal)
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 目标 `<dialog>` / The target `<dialog>`
 * @param[in]     modal `showModal()` 为 1，`show()` 为 0 / 1 for showModal, 0 for show
 *
 * @return `undefined` / `undefined`
 *
 * @note 先置 `open` 属性（触发重排），再经引擎钩子同步模态层 / Sets `open` (triggering reflow), then syncs the modal layer through the engine hook
 */
static JsValue dialog_open(HpeJs *js, HpeDomNode *node, int modal)
{
    HPE_UNUSED(js);
    if (!node || (node->tag && strcmp(node->tag, "dialog")))
        return js_undef();
    if (!hpe_dom_attr(node, "open"))
        hpe_dom_set_attr(node, "open", "");
    if (g_dialog_hook)
        g_dialog_hook(g_dialog_hook_ud, node, modal ? HPE_DIALOG_HOOK_SHOWMODAL
                                                    : HPE_DIALOG_HOOK_SHOW);
    return js_undef();
}

/**
 * @brief `dialog.show()` 的实现 / Implementation of `dialog.show()`
 */
static JsValue dm_dialog_show(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    return dialog_open(js, node, 0);
}

/**
 * @brief `dialog.showModal()` 的实现 / Implementation of `dialog.showModal()`
 */
static JsValue dm_dialog_show_modal(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    return dialog_open(js, node, 1);
}

/**
 * @brief `dialog.close()` 的实现 / Implementation of `dialog.close()`
 *
 * @note 移除 `open` 属性后经引擎钩子派发 `close` 事件 / Removes `open`, then fires `close` through the engine hook
 */
static JsValue dm_dialog_close(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    if (!node || (node->tag && strcmp(node->tag, "dialog")))
        return js_undef();
    hpe_dom_remove_attr(node, "open");
    if (g_dialog_hook)
        g_dialog_hook(g_dialog_hook_ud, node, HPE_DIALOG_HOOK_CLOSE);
    return js_undef();
}

/**
 * @brief `HTMLMediaElement.play()` / `play()` on a media element
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 媒体节点 / Media node
 * @param[in]     args 参数（忽略）/ Arguments (ignored)
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return undefined（本子集不返回 Promise）/ undefined (no Promise in this subset)
 */
static JsValue dm_media_play(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HpeMediaState *st = NULL;
    HPE_UNUSED(js);
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    st = hpe_media_state(node, 1);
    if (st) {
        if (st->ended) {
            st->ended = 0;
            st->current_time = 0.0;
        }
        st->paused = 0;
    }
    return js_undef();
}

/**
 * @brief `HTMLMediaElement.pause()` / `pause()` on a media element
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 媒体节点 / Media node
 * @param[in]     args 参数（忽略）/ Arguments (ignored)
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return undefined / undefined
 */
static JsValue dm_media_pause(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HpeMediaState *st = NULL;
    HPE_UNUSED(js);
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    st = hpe_media_state(node, 1);
    if (st)
        st->paused = 1;
    return js_undef();
}

/**
 * @brief `Element.attachShadow()` — create a shadow root on the element
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 宿主元素 / Host element
 * @param[in]     args 参数（mode 本子集忽略）/ Arguments (mode ignored in this subset)
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 新 shadow root 的宿主对象，重复调用返回 undefined / The new shadow root host, or undefined when one exists
 */
static JsValue dm_attach_shadow(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HpeDomNode *root = NULL;
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    if (!node || node->type != HPE_NODE_ELEMENT || node->shadow_root)
        return js_undef();
    root = hpe_dom_fragment();
    root->parent = node; /* the fragment points back at its host for :host and slot */
    node->shadow_root = root;
    return node_value(js, root);
}

/* method-name -> handler registry; the dispatch below is pure table lookup so
 * adding a DOM method is a one-line table edit, not a new branch. */
static const struct {
    const char *name;
    DomMethodFn fn;
} dom_method_table[] = {
    { "getElementById",         dm_get_element_by_id },
    { "createElement",          dm_create_element },
    { "createElementNS",        dm_create_element_ns },
    { "createDocumentFragment", dm_create_fragment },
    { "createTextNode",         dm_create_text_node },
    { "removeChild",            dm_remove_child },
    { "cloneNode",              dm_clone_node },
    { "hasChildNodes",          dm_has_child_nodes },
    { "insertBefore",           dm_insert_before },
    { "replaceChild",           dm_replace_child },
    { "getAttribute",           dm_get_attribute },
    { "setAttribute",           dm_set_attribute },
    { "removeAttribute",        dm_remove_attribute },
    { "hasAttribute",           dm_has_attribute },
    { "appendChild",            dm_append_child },
    { "remove",                 dm_remove_self },
    { "querySelector",          dm_query_selector },
    { "querySelectorAll",       dm_query_selector_all },
    { "addEventListener",       dm_add_event_listener },
    { "removeEventListener",    dm_remove_event_listener },
    { "click",                  dm_click },
    { "getBoundingClientRect",  dm_get_bounding_client_rect },
    { "dispatchEvent",          dm_dispatch_event },
    { "focus",                  dm_focus },
    { "blur",                   dm_blur },
    { "submit",                 dm_submit },
    { "reset",                  dm_reset },
    { "checkValidity",          dm_check_validity },
    { "reportValidity",         dm_report_validity },
    { "show",                   dm_dialog_show },
    { "showModal",              dm_dialog_show_modal },
    { "close",                  dm_dialog_close },
    { "play",                   dm_media_play },
    { "pause",                  dm_media_pause },
    { "attachShadow",           dm_attach_shadow },
    { "getContext",             hpe_js_canvas_get_context },
    { "scrollIntoView",         dm_scroll_into_view },
    { "write",                  dm_document_write },
    { "writeln",                dm_document_writeln },
    { "createNodeIterator",     hpe_js_create_node_iterator },
    { "createTreeWalker",       hpe_js_create_tree_walker },
    { "requestFullscreen",      dm_request_fullscreen },
    { "exitFullscreen",         dm_exit_fullscreen },
    { "setPointerCapture",      dm_set_pointer_capture },
    { "releasePointerCapture",  dm_release_pointer_capture },
    { "hasPointerCapture",      dm_has_pointer_capture },
    { NULL, NULL }
};

/**
 * @brief DOM 方法绑定对象的统一入口 / Common entry point for bound DOM method objects
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this（未使用）/ The `this` value (unused)
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 指向 DomMth 的绑定信息 / Binding info pointing at the `DomMth`
 *
 * @return 查表命中的方法返回值；未命中时返回 `undefined` / The matched method's result, or `undefined` when the name is unknown
 *
 * @note 纯查表分派，新增方法只需在表中加一行 / Dispatch is a pure table lookup, so adding a method is a one-line table edit
 *
 * @see bind_dom_method, method_is
 */
static JsValue dom_method_dispatch(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    DomMth *m = (DomMth *)ud;
    int i = 0;
    HPE_UNUSED(thisv);
    for (i = 0; dom_method_table[i].name; i++) {
        if (strcmp(m->method, dom_method_table[i].name) == 0)
            return dom_method_table[i].fn(js, m->node, args, argc);
    }
    return js_undef();
}

/**
 * @brief 把某个 DOM 方法绑定成原生函数对象 / Bind one DOM method as a native function object
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     method 方法名 / Method name
 *
 * @return 绑定到该节点的方法函数值 / A function value bound to this node
 *
 * @note 绑定信息从 js arena 分配 / The binding info is allocated from the JS arena
 *
 * @see dom_method_dispatch
 */
static JsValue bind_dom_method(HpeJs *js, HpeDomNode *node, const char *method)
{
    DomMth *m = (DomMth *)hpe_js_alloc(js, sizeof(DomMth));
    m->node = node;
    m->method = hpe_js_strdup(js, method);
    return js_objval(js_native_new(js, dom_method_dispatch, m));
}

/**
 * @brief 判断属性名是否是受支持的 DOM 方法 / Test whether a property name is a supported DOM method
 *
 * @param[in]     prop 属性名 / Property name
 *
 * @return 是方法名返回 1，否则 0 / 1 when it is a method name, otherwise 0
 *
 * @see dom_method_dispatch
 */
static int method_is(const char *prop)
{
    return !strcmp(prop, "getElementById") || !strcmp(prop, "createElement") ||
           !strcmp(prop, "createElementNS") || !strcmp(prop, "createDocumentFragment") ||
           !strcmp(prop, "createTextNode") ||
           !strcmp(prop, "getAttribute") || !strcmp(prop, "setAttribute") ||
           !strcmp(prop, "removeAttribute") || !strcmp(prop, "hasAttribute") ||
           !strcmp(prop, "appendChild") || !strcmp(prop, "removeChild") ||
           !strcmp(prop, "insertBefore") || !strcmp(prop, "replaceChild") ||
           !strcmp(prop, "cloneNode") || !strcmp(prop, "hasChildNodes") ||
           !strcmp(prop, "remove") || !strcmp(prop, "querySelector") ||
           !strcmp(prop, "querySelectorAll") || !strcmp(prop, "addEventListener") ||
           !strcmp(prop, "removeEventListener") || !strcmp(prop, "click") ||
           !strcmp(prop, "getBoundingClientRect") || !strcmp(prop, "dispatchEvent") ||
           !strcmp(prop, "focus") || !strcmp(prop, "blur") ||
           !strcmp(prop, "submit") || !strcmp(prop, "reset") ||
           !strcmp(prop, "checkValidity") || !strcmp(prop, "reportValidity") ||
           !strcmp(prop, "show") ||
           !strcmp(prop, "showModal") || !strcmp(prop, "close") ||
           !strcmp(prop, "play") || !strcmp(prop, "pause") ||
           !strcmp(prop, "attachShadow") ||
           !strcmp(prop, "getContext") || !strcmp(prop, "scrollIntoView") ||
           !strcmp(prop, "write") || !strcmp(prop, "writeln") ||
           !strcmp(prop, "createNodeIterator") || !strcmp(prop, "createTreeWalker") ||
           !strcmp(prop, "requestFullscreen") || !strcmp(prop, "exitFullscreen") ||
           !strcmp(prop, "setPointerCapture") || !strcmp(prop, "releasePointerCapture") ||
           !strcmp(prop, "hasPointerCapture");
}
/* ---------------- events ---------------- */



/**
 * @brief 把 `on*` 属性名映射成事件类型名 / Map an `on*` property name to its event type name
 *
 * @param[in]     prop 属性名 / Property name
 *
 * @return 对应的事件类型串（如 `click`）；否则 `NULL` / The matching event type (e.g. `click`), or `NULL`
 *
 * @note 支持鼠标、指针进出、键盘、滚轮与 `scroll`；`onmousemove` 等未列出的类型不识别 / Recognises mouse, pointer-enter/leave, keyboard, wheel and `scroll` types; types not listed (such as `onmousemove`) are not recognised
 */
static const char *on_prop_event(const char *prop)
{
    static const char *evts[] = {
        "click",     "mousedown", "mouseup", "mousemove",  "mouseover", "mouseout",
        "mouseenter", "mouseleave", "keydown", "keyup",     "keypress",  "wheel",
        "scroll",    "input", "change", "submit", "reset", "invalid", "formdata",
        "pointerdown", "pointermove", "pointerup", "pointerenter", "pointerleave",
        "pointercancel", "contextmenu", "dragstart", "dragover", "drop", "dragend",
        "compositionstart", "compositionupdate", "compositionend", NULL
    };
    int i = 0;
    if (prop[0] != 'o' || prop[1] != 'n')
        return NULL;
    for (i = 0; evts[i]; i++)
        if (!strcmp(prop + 2, evts[i]))
            return evts[i];
    return NULL;
}

/**
 * @brief 在节点上登记一个事件监听器 / Store an event listener on a node
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     type 事件类型 / Event type
 * @param[in]     handler 处理函数 / Handler function
 * @param[in]     via_on 经 `on*` 属性登记为 1 / 1 when added through an `on*` property
 * @param[in]     capture 捕获阶段监听为 1 / 1 to listen during the capture phase
 * @param[in]     once 只触发一次为 1 / 1 to detach after the first dispatch
 *
 * @note `via_on` 会替换同类型的旧监听；handler 为 `null`/`undefined` 时只做删除 / A `via_on` handler replaces any previous one of the same type; a `null`/`undefined` handler only removes
 *
 * @see on_handler_get, dm_add_event_listener
 */
static void listener_append_ex(HpeJs *js, HpeDomNode *node, const char *type, JsValue handler,
                               int via_on, int capture, int once)
{
    JsListener *head = node_listeners(node);
    JsListener *l = NULL;
    if (via_on) {
        JsListener **pp = &head;
        while (*pp) {
            JsListener *cur = *pp;
            if (cur->via_on && !strcmp(cur->type, type)) {
                *pp = cur->next;
                break;
            }
            pp = &cur->next;
        }
    }
    if (handler.t == JS_UNDEF || handler.t == JS_NULL) {
        node->listeners = head;
        return;
    }
    /* listeners fire in registration order (DOM spec), so append at the tail
     * rather than pushing onto the head */
    l = (JsListener *)hpe_js_alloc(js, sizeof(JsListener));
    l->type = hpe_js_strdup(js, type);
    l->handler = handler;
    l->via_on = via_on;
    l->capture = capture;
    l->once = once;
    l->next = NULL;
    if (head) {
        JsListener *tail = head;
        while (tail->next)
            tail = tail->next;
        tail->next = l;
    } else {
        head = l;
    }
    node->listeners = head;
}

/**
 * @brief 在节点上登记一个事件监听器（冒泡阶段，长期有效）/ Store a bubbling, persistent listener
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     type 事件类型 / Event type
 * @param[in]     handler 处理函数 / Handler function
 * @param[in]     via_on 经 `on*` 属性登记为 1 / 1 when added through an `on*` property
 *
 * @note `listener_append_ex` 的薄封装，供 `on*` 属性与默认监听使用 / A thin wrapper over `listener_append_ex` for `on*` properties and default listeners
 */
static void listener_append(HpeJs *js, HpeDomNode *node, const char *type, JsValue handler,
                            int via_on)
{
    listener_append_ex(js, node, type, handler, via_on, 0, 0);
}

/**
 * @brief 取某类型经 `on*` 登记的监听器 / Read the `on*` handler registered for a type
 *
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     type 事件类型 / Event type
 *
 * @return 对应的处理函数；没有时返回 `null` / The handler function, or `null` when none is set
 */
static JsValue on_handler_get(HpeDomNode *node, const char *type)
{
    JsListener *l = NULL;
    for (l = node_listeners(node); l; l = l->next)
        if (l->via_on && !strcmp(l->type, type))
            return l->handler;
    return js_null();
}

/**
 * @brief 什么都不做的原生函数 / A native function that does nothing
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据 / Opaque user data passed through to the host
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 *
 * @note 用作 `reload`/`scrollTo` 等空实现 / Used as the empty implementation for `reload`, `scrollTo` and friends
 */
static JsValue native_noop(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HPE_UNUSED(js);
    HPE_UNUSED(thisv);
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    HPE_UNUSED(ud);
    return js_undef();
}
/* ---- scroll API (v0.28) ---- */



/**
 * @brief `scrollTo` / `scrollBy` 的实现（kind 由 ud 传入）/ Implementation of scrollTo/scrollBy
 */
static JsValue dom_scroll_xy(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    int kind = (int)(intptr_t)ud;
    float x = argc > 0 ? (float)js_to_number(js, args[0]) : 0.0f;
    float y = argc > 1 ? (float)js_to_number(js, args[1]) : 0.0f;
    HPE_UNUSED(thisv);
    if (g_scroll_hook)
        g_scroll_hook(g_scroll_hook_ud, NULL, kind, x, y);
    return js_undef();
}

/**
 * @brief 读取文档滚动偏移 / Read the document scroll offset
 */
static JsValue dom_scroll_offset(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    int axis = (int)(intptr_t)ud;
    HPE_UNUSED(js);
    HPE_UNUSED(thisv);
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    if (g_scroll_getter)
        return js_num(g_scroll_getter(g_scroll_getter_ud, NULL, axis));
    return js_num(0.0);
}

/**
 * @brief 读取元素的 scrollTop / scrollLeft / Read an element's scrollTop/scrollLeft
 */
static JsValue eg_scroll_offset(HpeJs *js, HpeDomNode *node, const char *prop)
{
    int axis = prop[6] == 'T' ? 1 : 0; /* scrollTop vs scrollLeft */
    HPE_UNUSED(js);
    if (g_scroll_getter)
        return js_num(g_scroll_getter(g_scroll_getter_ud, node, axis));
    return js_num(0.0);
}

/**
 * @brief `element.scrollIntoView()` 的实现 / Implementation of element.scrollIntoView()
 */
static JsValue dm_scroll_into_view(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    if (g_scroll_hook)
        g_scroll_hook(g_scroll_hook_ud, node, 2, 0.0f, 0.0f);
    HPE_UNUSED(js);
    return js_undef();
}

/**
 * @brief 在事件对象上记录停止传播标志 / Record a stop-propagation flag on the event object
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 事件对象 / The event object
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据 / Opaque user data passed through to the host
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 *
 * @note `stopPropagation` 与 `stopImmediatePropagation` 共用此实现 / Both `stopPropagation` and `stopImmediatePropagation` share this implementation
 *
 * @see propagation_stopped
 */
static JsValue native_stop_propagation(HpeJs *js, JsValue thisv, JsValue *args, int argc,
                                       void *ud)
{
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    HPE_UNUSED(ud);
    if (thisv.t == JS_OBJ && thisv.obj)
        js_obj_set(js, thisv.obj, "_stopped", js_bool(1));
    return js_undef();
}

/**
 * @brief 检查事件对象是否已请求停止传播 / Test whether the event object asked to stop propagation
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     ev 事件对象 / Event object
 *
 * @return 已停止返回 1，否则 0 / 1 when stopped, otherwise 0
 *
 * @see native_stop_propagation
 */
static int propagation_stopped(HpeJs *js, JsValue ev)
{
    JsValue v = {0};
    if (ev.t != JS_OBJ || !ev.obj)
        return 0;
    v = js_obj_get(js, ev.obj, "_stopped");
    return v.t == JS_BOOL && v.num != 0.0;
}

/**
 * @brief 构造一个事件对象 / Build an event object
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     type 事件类型 / Event type
 * @param[in]     x 客户端 X 坐标 / Client X coordinate
 * @param[in]     y 客户端 Y 坐标 / Client Y coordinate
 * @param[in,out] target 事件目标节点 / Event target node
 *
 * @return 带有 type/clientX/clientY/target 及方法的事件对象 / An event object carrying type/clientX/clientY/target plus methods
 *
 * @note 同时挂上 `preventDefault`（空实现）与两个停止传播方法 / Also attaches `preventDefault` (a no-op) and the two stop-propagation methods
 */
static JsValue event_object(HpeJs *js, const char *type, int x, int y, HpeDomNode *target)
{
    JsObj *o = js_object_new(js);
    js_obj_set(js, o, "type", js_string(js, type));
    js_obj_set(js, o, "clientX", js_num((double)x));
    js_obj_set(js, o, "clientY", js_num((double)y));
    js_obj_set(js, o, "target", node_value(js, target));
    js_obj_set(js, o, "preventDefault",
               js_objval(js_native_new(js, g_prevented_out ? native_prevent_default : native_noop,
                                       NULL)));
    js_obj_set(js, o, "stopPropagation",
               js_objval(js_native_new(js, native_stop_propagation, NULL)));
    js_obj_set(js, o, "stopImmediatePropagation",
               js_objval(js_native_new(js, native_stop_propagation, NULL)));
    return js_objval(o);
}

/**
 * @brief 给事件对象补上类型专属字段 / Add the type-specific fields to an event object
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] o 事件对象 / The event object
 * @param[in]     type 事件类型 / The event type
 * @param[in]     init 附加数据，可为 `NULL` / Extra data, may be `NULL`
 *
 * @note 三种事件族各写各的字段：指针（坐标/修饰键/`relatedTarget`）、
 *       键盘（`key`/`code`/`keyCode`/`repeat`/修饰键）、滚轮（`deltaX/deltaY/deltaMode`）；
 *       引擎自己产生的事件都冒泡（`bubbles: true`），与浏览器一致
 *       Each of the three families writes only its own fields: pointer (coordinates, modifiers, `relatedTarget`), keyboard (`key`/`code`/`keyCode`/`repeat`, modifiers) and wheel (`deltaX/deltaY/deltaMode`); engine-generated events all bubble (`bubbles: true`), as in a browser
 *
 * @see event_object hpe_js_dom_dispatch_ex
 */
/**
 * @brief 写入 PointerEvent/MouseEvent 字段 / Write PointerEvent and MouseEvent fields
 */
static void event_init_pointer_fields(HpeJs *js, JsObj *o, const HpeJsEventInit *init)
{
    js_obj_set(js, o, "button", js_num((double)init->button));
    js_obj_set(js, o, "buttons", js_num((double)init->buttons));
    js_obj_set(js, o, "pointerId", js_num((double)init->pointer_id));
    js_obj_set(js, o, "pointerType",
               js_string(js, init->pointer_type ? init->pointer_type : "mouse"));
    js_obj_set(js, o, "isPrimary", js_bool(init->is_primary ? 1 : 0));
}

/**
 * @brief 写入 WheelEvent 与 composition/drag 专属字段 / Write wheel, composition and drag fields
 */
static void event_init_extra_fields(HpeJs *js, JsObj *o, const char *type,
                                    const HpeJsEventInit *init)
{
    int is_wheel = !strcmp(type, "wheel") || !strcmp(type, "mousewheel");
    if (is_wheel) {
        js_obj_set(js, o, "deltaX", js_num((double)init->delta_x));
        js_obj_set(js, o, "deltaY", js_num((double)init->delta_y));
        js_obj_set(js, o, "deltaZ", js_num((double)init->delta_z));
        js_obj_set(js, o, "deltaMode", js_num((double)init->delta_mode));
    }
    if (!strncmp(type, "composition", 11))
        js_obj_set(js, o, "data", js_string(js, init->data ? init->data : ""));
    if (!strncmp(type, "drag", 4) || !strcmp(type, "drop"))
        js_obj_set(js, o, "dataTransfer",
                   init->data_transfer ? js_objval(init->data_transfer) : js_null());
}

/**
 * @brief 把事件初始化结构写入事件对象 / Write an event-init structure onto an event object
 *
 * @details 写入冒泡标志、坐标、修饰键与 `relatedTarget`，按事件类型加写指针字段、wheel/composition/drag 字段、按键字段以及 toggle 的 `newState`。
 *          It writes the bubble flag, coordinates, modifiers and `relatedTarget`, then adds pointer, wheel/composition/drag, keyboard and toggle-`newState` fields according to the event type.
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] o 目标事件对象 / Target event object
 * @param[in]     type 事件类型 / Event type
 * @param[in]     init 事件初始化数据；为 `NULL` 时直接返回 / Event-init data; returns immediately when `NULL`
 *
 * @note `bubbles` 由 `init->no_bubble` 取反得到 / `bubbles` is the negation of `init->no_bubble`
 *
 * @see event_init_pointer_fields event_init_extra_fields hpe_js_dom_dispatch_ex
 */
static void event_object_init(HpeJs *js, JsObj *o, const char *type, const HpeJsEventInit *init)
{
    int is_key = !strncmp(type, "key", 3);
    int is_toggle = !strcmp(type, "toggle") || !strcmp(type, "beforetoggle");
    if (!init)
        return;
    js_obj_set(js, o, "bubbles", js_bool(init->no_bubble ? 0 : 1));
    js_obj_set(js, o, "clientX", js_num((double)init->client_x));
    js_obj_set(js, o, "clientY", js_num((double)init->client_y));
    js_obj_set(js, o, "ctrlKey", js_bool(init->ctrl ? 1 : 0));
    js_obj_set(js, o, "shiftKey", js_bool(init->shift ? 1 : 0));
    js_obj_set(js, o, "altKey", js_bool(init->alt ? 1 : 0));
    js_obj_set(js, o, "metaKey", js_bool(init->meta ? 1 : 0));
    js_obj_set(js, o, "relatedTarget",
               init->related ? node_value(js, init->related) : js_null());
    if (hpe_event_is_pointer_like(type))
        event_init_pointer_fields(js, o, init);
    event_init_extra_fields(js, o, type, init);
    if (is_key) {
        js_obj_set(js, o, "key", js_string(js, init->key ? init->key : ""));
        js_obj_set(js, o, "code", js_string(js, init->code ? init->code : ""));
        js_obj_set(js, o, "keyCode", js_num((double)init->key_code));
        js_obj_set(js, o, "which", js_num((double)init->key_code));
        js_obj_set(js, o, "repeat", js_bool(init->repeat ? 1 : 0));
    }
    if (is_toggle)
        js_obj_set(js, o, "newState", js_string(js, init->new_state ? init->new_state : ""));
}

/**
 * @brief 从目标节点向上冒泡派发事件 / Dispatch an event by bubbling from the target upwards
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] target 事件目标节点 / Event target node
 * @param[in]     type 事件类型 / Event type
 * @param[in]     clientX 客户端 X 坐标 / Client X coordinate
 * @param[in]     clientY 客户端 Y 坐标 / Client Y coordinate
 *
 * @return 至少调用过一个处理函数时返回 1，否则 0 / 1 when at least one handler ran, otherwise 0
 *
 * @note 每层更新 `currentTarget`；处理函数调用 `stopPropagation` 后立即停止 / `currentTarget` is updated per level; dispatch stops as soon as a handler requests it
 *
 * @see event_object, listener_append
 */
/* which listeners a dispatch pass may run */
#define FIRE_CAPTURE 1
#define FIRE_BUBBLE 2

/**
 * @brief 在单层节点上触发监听器 / Fire the listeners attached to one node
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 当前目标节点 / The current target node
 * @param[in]     type 事件类型 / Event type
 * @param[in]     mask 本趟允许的监听器种类（`FIRE_CAPTURE`/`FIRE_BUBBLE` 的位或）/ Listener kinds this pass may run (bitwise OR of `FIRE_CAPTURE`/`FIRE_BUBBLE`)
 * @param[in,out] ev 事件对象 / The event object
 * @param[in,out] fired 累计触发计数，命中即置 1 / Running fired counter, set to 1 on any hit
 *
 * @return 已请求停止传播返回 1 / 1 when a handler asked to stop propagation
 *
 * @note `once` 监听器在调用前摘除，链表以指向指针的方式推进以免悬空 / A `once` listener is unlinked before it runs, and the list is advanced through a pointer-to-pointer so nothing dangles
 */
static int fire_on_node(HpeJs *js, HpeDomNode *node, const char *type, int mask, JsValue ev,
                        int *fired)
{
    JsListener *head = node_listeners(node);
    JsListener **pp = &head;
    JsValue args[1] = {0};
    args[0] = ev;
    js_obj_set(js, ev.obj, "currentTarget", node_value(js, node));
    while (*pp) {
        JsListener *l = *pp;
        int kind = l->capture ? FIRE_CAPTURE : FIRE_BUBBLE;
        if (strcmp(l->type, type) || !(mask & kind)) {
            pp = &l->next;
            continue;
        }
        if (l->once) {
            JsValue h = l->handler;
            *pp = l->next; /* unlink before the call; pp already points at the successor */
            node->listeners = head;
            hpe_js_call(js, h, node_value(js, node), args, 1);
        } else {
            hpe_js_call(js, l->handler, node_value(js, node), args, 1);
            pp = &l->next;
        }
        *fired = 1;
        if (propagation_stopped(js, ev))
            return 1;
    }
    return 0;
}

/**
 * @brief 从目标节点向上冒泡派发事件 / Dispatch an event by bubbling from the target upwards
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] target 事件目标节点 / Event target node
 * @param[in]     type 事件类型 / Event type
 * @param[in]     clientX 客户端 X 坐标 / Client X coordinate
 * @param[in]     clientY 客户端 Y 坐标 / Client Y coordinate
 *
 * @return 至少调用过一个处理函数时返回 1，否则 0 / 1 when at least one handler ran, otherwise 0
 *
 * @note 完整的 DOM 事件流：祖先链先自根向下跑捕获阶段，再自目标向上跑冒泡阶段；
 *       目标节点自身两种监听器按注册顺序一起跑（规范里的 AT_TARGET），
 *       `currentTarget` 逐层更新，处理函数调用 `stopPropagation` 后立即停止
 *       The full DOM event flow: the ancestor chain runs capture root-downwards, then bubbling runs target-upwards; on the target itself both kinds run in registration order (the spec's AT_TARGET); `currentTarget` is updated per level and dispatch stops as soon as a handler requests it
 *
 * @see event_object, fire_on_node
 */
int hpe_js_dom_dispatch(HpeJs *js, HpeDomNode *target, const char *type, int clientX,
                        int clientY)
{
    HpeJsEventInit init = {0};
    int r = 0;
    memset(&init, 0, sizeof(init));
    init.client_x = clientX;
    init.client_y = clientY;
    r = hpe_js_dom_dispatch_ex(js, target, type, &init);
    return r;
}

/**
 * @brief 派发一个带附加数据的事件 / Dispatch an event carrying extra data
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] target 事件目标节点 / Event target node
 * @param[in]     type 事件类型 / Event type
 * @param[in]     init 附加数据，可为 `NULL` / Extra data, may be `NULL`
 *
 * @return 至少调用过一个处理函数时返回 1，否则 0 / 1 when at least one handler ran, otherwise 0
 *
 * @note 与 `hpe_js_dom_dispatch` 共用同一条事件流，只是事件对象上多写一批字段 / Shares the same event flow as `hpe_js_dom_dispatch`, only writing more fields onto the event object
 *
 * @see event_object_init
 */
int hpe_js_dom_dispatch_ex(HpeJs *js, HpeDomNode *target, const char *type,
                           const HpeJsEventInit *init)
{
    HpeDomNode *chain[64] = {0};
    HpeDomNode *node = target;
    int depth = 0, i = 0, fired = 0;
    JsValue args[1] = {0};
    if (!js || !target)
        return 0;
    args[0] = event_object(js, type, init ? init->client_x : 0, init ? init->client_y : 0,
                           target);
    event_object_init(js, args[0].obj, type, init);
    /* build the ancestor chain so the capture phase can run root-first */
    while (node && depth < (int)(sizeof(chain) / sizeof(chain[0]))) {
        chain[depth++] = node;
        node = node->parent;
    }
    for (i = depth - 1; i >= 1; i--)
        if (fire_on_node(js, chain[i], type, FIRE_CAPTURE, args[0], &fired))
            return fired;
    /* target first (both kinds), then the ancestors bubble-only */
    if (fire_on_node(js, chain[0], type, FIRE_CAPTURE | FIRE_BUBBLE, args[0], &fired))
        return fired;
    /* `dispatchEvent(new Event(t, { bubbles: false }))` stops after the target
     * (its capture pass over the ancestors already ran, as the spec requires) */
    if (init && init->no_bubble)
        return fired;
    for (i = 1; i < depth; i++)
        if (fire_on_node(js, chain[i], type, FIRE_BUBBLE, args[0], &fired))
            return fired;
    return fired;
}

/**
 * @brief 派发一个可取消事件并回报默认行为是否被阻止 / Dispatch a cancelable event and report whether the default was prevented
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] target 事件目标节点 / The event target node
 * @param[in]     type 事件类型名（如 `submit` / `reset`）/ The event type name
 * @param[in]     init 附加数据；传 `NULL` 表示全默认 / Extra data, or `NULL` for all defaults
 * @param[out]    prevented 处理函数调用 `preventDefault` 时置 1，可为 `NULL` / Set to 1 when a handler called `preventDefault`, may be `NULL`
 *
 * @return 有处理函数被调用返回 1，`js` 或 `target` 为 `NULL` 时返回 0 / 1 when any handler was invoked, 0 when `js` or `target` is `NULL`
 *
 * @note 事件对象带真正生效的 `preventDefault()`；嵌套的取消派发共享同一回报槽 / The event object carries a working `preventDefault()`; nested cancelable dispatches share one reporting slot
 *
 * @see hpe_js_dom_dispatch_ex native_prevent_default
 */
int hpe_js_dom_dispatch_cancelable(HpeJs *js, HpeDomNode *target, const char *type,
                                   const HpeJsEventInit *init, int *prevented)
{
    HpeJsEventInit full = {0};
    int saved_prevented = 0;
    int r = 0;

    if (!js || !target)
        return 0;
    memset(&full, 0, sizeof(full));
    if (init)
        full = *init;
    if (prevented)
        *prevented = 0;
    g_prevented_out = prevented ? prevented : &saved_prevented;
    r = hpe_js_dom_dispatch_ex(js, target, type, &full);
    g_prevented_out = NULL;
    return r;
}

/**
 * @brief 可取消事件的 `preventDefault()` 实现 / The `preventDefault()` native of a cancelable event
 */
static JsValue native_prevent_default(HpeJs *js, JsValue thisv, JsValue *args, int argc,
                                      void *ud)
{
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    HPE_UNUSED(ud);
    if (g_prevented_out)
        *g_prevented_out = 1;
    if (thisv.t == JS_OBJ && thisv.obj)
        js_obj_set(js, thisv.obj, "_prevented", js_bool(1));
    return js_undef();
}

/**
 * @brief 只在目标节点上触发、不传播的事件 / Dispatch an event on the target only, without propagation
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] target 事件目标节点 / Event target node
 * @param[in]     type 事件类型 / Event type
 * @param[in]     init 附加数据，可为 `NULL` / Extra data, may be `NULL`
 *
 * @return 至少调用过一个处理函数时返回 1，否则 0 / 1 when at least one handler ran, otherwise 0
 *
 * @note `mouseenter` / `mouseleave` 按规范不冒泡，因此只跑目标自身的监听器 / `mouseenter` and `mouseleave` do not bubble per spec, so only the target's own listeners run
 *
 * @see hpe_js_dom_dispatch_ex
 */
int hpe_js_dom_dispatch_self(HpeJs *js, HpeDomNode *target, const char *type,
                             const HpeJsEventInit *init)
{
    JsValue ev = {0};
    int fired = 0;
    if (!js || !target)
        return 0;
    ev = event_object(js, type, init ? init->client_x : 0, init ? init->client_y : 0, target);
    event_object_init(js, ev.obj, type, init);
    fire_on_node(js, target, type, FIRE_CAPTURE | FIRE_BUBBLE, ev, &fired);
    return fired;
}


/**
 * @brief 取元素标签名并转成大写 / Read an element's tag name uppercased
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 *
 * @return 大写标签名的 JS 字符串 / A JS string holding the uppercased tag name
 *
 * @note 模拟 HTML 文档中浏览器报告大写元素名的行为 / Mimics how browsers uppercase element names in HTML documents
 */

static JsValue element_upper_tag(HpeJs *js, HpeDomNode *node)
{
    /* browsers report element names uppercased for HTML documents */
    const char *t = node->tag ? node->tag : "";
    char upper[64] = {0};
    size_t u = 0;
    while (t[u] && u + 1 < sizeof(upper)) {
        char c = t[u];
        upper[u] = (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
        u++;
    }
    upper[u] = '\0';
    return js_string(js, upper);
}

/**
 * @brief 取属性值，缺失时返回空串 / Read an attribute value, falling back to the empty string
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     attr 属性名 / Attribute name
 *
 * @return 属性值的 JS 字符串；缺失时为空串 / A JS string with the attribute value, or the empty string when absent
 */
static JsValue element_attr_str(HpeJs *js, HpeDomNode *node, const char *attr)
{
    const char *v = hpe_dom_attr(node, attr);
    return js_string(js, v ? v : "");
}

/**
 * @brief 取元素的 clientWidth/clientHeight / Read an element's `clientWidth`/`clientHeight`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop `clientWidth` 或 `clientHeight` / Either `clientWidth` or `clientHeight`
 *
 * @return 布局后的内容区宽度或高度；无盒时返回 0 / The laid-out content width or height, or 0 without a box
 *
 * @note 浏览器在此会强制布局；本引擎用元素到盒的反向指针取已布局尺寸 / Browsers force layout here; the engine reads the laid-out size via the element-to-box back pointer
 */
static JsValue element_client_size(HpeJs *js, HpeDomNode *node, const char *prop)
{
    /* browsers force a layout here; we keep element -> box back pointers
     * (set by hpe_layout_build) so the value is the laid-out content size */
    HpeBox *box = NULL;
    double v = 0.0;
    ensure_layout();
    box = (HpeBox *)node->box;
    if (box)
        v = (double)(prop[6] == 'W' ? box->content_box.w : box->content_box.h);
    return js_num(v);
}

typedef JsValue (*ElemGetFn)(HpeJs *js, HpeDomNode *node, const char *prop);

/**
 * @brief `nodeType` 读取器，元素固定返回 1 / `nodeType` getter, always 1 for elements
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop CSS 属性名 / CSS property name
 *
 * @return 数值 1（ELEMENT_NODE）/ The number 1 (ELEMENT_NODE)
 */
static JsValue eg_node_type(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(node);
    HPE_UNUSED(prop);
    return js_num(1); /* ELEMENT_NODE */
}

/**
 * @brief `ownerDocument` 读取器，沿父链走到文档根 / `ownerDocument` getter, walk parents to the document root
 *
 * @param[in,out] js   JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop CSS 属性名 / CSS property name
 *
 * @return 文档根节点值；无父链时为 `null` / The document root value, or `null` when unparented
 */
static JsValue eg_owner_document(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(prop);
    while (node && node->parent)
        node = node->parent;
    return node ? node_value(js, node) : js_null();
}

/**
 * @brief `tagName`/`nodeName` 读取器 / `tagName`/`nodeName` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop CSS 属性名 / CSS property name
 *
 * @return 大写标签名的 JS 字符串 / A JS string with the uppercased tag name
 *
 * @see element_upper_tag
 */
static JsValue eg_tag_name(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(prop);
    return element_upper_tag(js, node);
}

/**
 * @brief `id` 读取器 / `id` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop CSS 属性名 / CSS property name
 *
 * @return `id` 属性值的 JS 字符串 / A JS string with the `id` attribute
 */
static JsValue eg_id(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(prop);
    return element_attr_str(js, node, "id");
}

/**
 * @brief `className` 读取器 / `className` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop CSS 属性名 / CSS property name
 *
 * @return `class` 属性值的 JS 字符串 / A JS string with the `class` attribute
 */
static JsValue eg_class_name(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(prop);
    return element_attr_str(js, node, "class");
}

/**
 * @brief `<img>.currentSrc` 读取器 / The `<img>.currentSrc` getter
 *
 * @details 返回 `<picture>/<source>` 与 `srcset` 按当前视口选中的 URL，其他元素返回空串。
 *          读取前强制排版一次，确保候选选择与本轮视口一致。
 *          Returns the URL chosen from `<picture>/<source>` and `srcset` for the
 *          current viewport, or an empty string on other elements; layout is
 *          forced first so the selection matches the current viewport.
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop 属性名 / Property name
 *
 * @return 选中 URL 的 JS 字符串 / A JS string with the selected URL
 *
 * @see hpe_html_picture_src
 */
static JsValue eg_current_src(HpeJs *js, HpeDomNode *node, const char *prop)
{
    const char *src = NULL;
    HPE_UNUSED(prop);
    ensure_layout();
    if (node->tag && !strcmp(node->tag, "img"))
        src = hpe_html_picture_src(node, 0, 1.0f);
    else if (node->tag && (!strcmp(node->tag, "audio") || !strcmp(node->tag, "video")))
        src = hpe_dom_attr(node, "src");
    return js_string(js, src ? src : "");
}

/**
 * @brief 媒体数值属性读取器 / Numeric media-property getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop `duration` / `currentTime` / `volume` / Property name
 *
 * @return 数值，非媒体元素返回 0 / The value, or 0 on non-media elements
 */
static JsValue eg_media_number(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HpeMediaState *st = hpe_media_state(node, 1);
    double v = 0.0;
    if (st) {
        if (!strcmp(prop, "duration"))
            v = st->duration;
        else if (!strcmp(prop, "currentTime"))
            v = st->current_time;
        else
            v = st->volume;
    }
    return js_num(v);
}

/**
 * @brief 媒体布尔属性读取器 / Boolean media-property getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop `paused` 或 `ended` / Property name
 *
 * @return 布尔值，非媒体元素返回 false / The flag, or false on non-media elements
 */
static JsValue eg_media_flag(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HpeMediaState *st = hpe_media_state(node, 1);
    int v = 0;
    if (st)
        v = !strcmp(prop, "paused") ? st->paused : st->ended;
    return js_bool(v != 0);
}

/**
 * @brief `Element.shadowRoot` getter / The `Element.shadowRoot` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop 属性名 / Property name
 *
 * @return shadow root 的宿主对象，未挂载返回 null / The shadow root host, or null
 */
static JsValue eg_shadow_root(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(prop);
    if (!node || !node->shadow_root)
        return js_null();
    return node_value(js, node->shadow_root);
}

/**
 * @brief `textContent` 读取器 / `textContent` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop CSS 属性名 / CSS property name
 *
 * @return 子树文本拼接成的 JS 字符串 / A JS string holding the concatenated subtree text
 */
static JsValue eg_text_content(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(prop);
    return element_get_text(js, node);
}

/**
 * @brief `innerHTML` 读取器 / `innerHTML` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop CSS 属性名 / CSS property name
 *
 * @return 子节点序列化后的 JS 字符串 / A JS string holding the serialised children
 */
static JsValue eg_inner_html(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(prop);
    return element_get_html(js, node);
}

/**
 * @brief `style` 读取器，返回样式宿主对象 / `style` getter, returning a style host object
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop CSS 属性名 / CSS property name
 *
 * @return 绑定到该节点的 style 宿主值 / A style host value bound to this node
 */
static JsValue eg_style(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(prop);
    return js_make_host(js, node, HPE_HOST_STYLE, &g_style_vt);
}

/**
 * @brief `firstChild` 读取器 / `firstChild` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop CSS 属性名 / CSS property name
 *
 * @return 首个子节点的宿主值，没有时返回 `null` / Host value of the first child, or `null` when there is none
 */
static JsValue eg_first_child(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(prop);
    return node->first_child ? node_value(js, node->first_child) : js_null();
}

/**
 * @brief `nextSibling` 读取器 / `nextSibling` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop CSS 属性名 / CSS property name
 *
 * @return 下一个兄弟节点的宿主值，没有时返回 `null` / Host value of the next sibling, or `null` when there is none
 */
static JsValue eg_next_sibling(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(prop);
    return node->next_sibling ? node_value(js, node->next_sibling) : js_null();
}

/**
 * @brief `parentNode` 读取器 / `parentNode` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop CSS 属性名 / CSS property name
 *
 * @return 父节点的宿主值，没有时返回 `null` / Host value of the parent, or `null` when there is none
 */
static JsValue eg_parent_node(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(prop);
    return node->parent ? node_value(js, node->parent) : js_null();
}

/**
 * @brief `clientWidth`/`clientHeight` 读取器 / `clientWidth`/`clientHeight` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop CSS 属性名 / CSS property name
 *
 * @return 布局后的内容区尺寸 / The laid-out content size
 *
 * @see element_client_size
 */
static JsValue eg_client_size(HpeJs *js, HpeDomNode *node, const char *prop)
{
    return element_client_size(js, node, prop);
}
/* ---------------- geometry ---------------- */



/**
 * @brief `offsetWidth`/`offsetHeight` 读取器 / `offsetWidth`/`offsetHeight` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop 属性名 / Property name
 *
 * @return 布局后的边框盒宽度或高度；无盒时返回 0 / The laid-out border-box width or height, or 0 without a box
 *
 * @note 浏览器报告的是边框盒尺寸 / Browsers report the border-box size
 */
static JsValue eg_offset_size(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HpeBox *box = NULL;
    float v = 0.0f;
    ensure_layout();
    box = (HpeBox *)node->box;
    if (box)
        v = prop[6] == 'W' ? box->border_box.w : box->border_box.h;
    return js_num((double)v);
}

/**
 * @brief `offsetLeft`/`offsetTop` 读取器 / `offsetLeft`/`offsetTop` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop 属性名 / Property name
 *
 * @return 边框盒左上角在文档坐标中的位置；无盒时返回 0 / The border box's top-left in document coordinates, or 0 without a box
 *
 * @note 本引擎以文档坐标近似，与 `offsetParent` 为 body 的情形一致 / The engine approximates with document coordinates, matching the common case where the offset parent is the body
 */
static JsValue eg_offset_pos(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HpeBox *box = NULL;
    float v = 0.0f;
    ensure_layout();
    box = (HpeBox *)node->box;
    if (box)
        v = prop[6] == 'L' ? box->border_box.x : box->border_box.y;
    return js_num((double)v);
}

/**
 * @brief `innerText` 读取器 / `innerText` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop 属性名 / Property name
 *
 * @return 子树可见文本 / The subtree's visible text
 *
 * @note 本引擎不区分渲染文本与源码文本，与 `textContent` 等价 / The engine renders source text, so this matches `textContent`
 */
static JsValue eg_inner_text(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(prop);
    return element_get_text(js, node);
}
/* ---------------- traversal ---------------- */



/**
 * @brief 构造一个子节点快照数组 / Build a snapshot array of a node's children
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 父节点 / Parent node
 * @param[in]     elements_only 只收元素节点为 1 / 1 to keep only element children
 *
 * @return 覆写 `length` 的 JS 数组 / A JS array with an overwritten `length`
 *
 * @note 每次读取都新建快照 / A fresh snapshot on every read
 */
static JsValue node_children_array(HpeJs *js, HpeDomNode *node, int elements_only)
{
    JsObj *arr = js_array_new(js);
    HpeDomNode *c = NULL;
    char key[32] = {0};
    int n = 0;
    for (c = node->first_child; c; c = c->next_sibling) {
        if (elements_only && c->type != HPE_NODE_ELEMENT)
            continue;
        snprintf(key, sizeof(key), "%d", n++);
        js_obj_set(js, arr, key, node_value(js, c));
    }
    js_obj_set(js, arr, "length", js_num((double)n));
    return js_objval(arr);
}

/**
 * @brief `children` 读取器（仅元素）/ `children` getter (elements only)
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop 属性名 / Property name
 *
 * @return 元素子节点数组 / The element-children array
 */
static JsValue eg_children(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(prop);
    return node_children_array(js, node, 1);
}

/**
 * @brief `childNodes` 读取器（含文本）/ `childNodes` getter (text included)
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop 属性名 / Property name
 *
 * @return 全部子节点数组 / The full child-node array
 */
static JsValue eg_child_nodes(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(prop);
    return node_children_array(js, node, 0);
}

/**
 * @brief 取下一个元素兄弟 / Find the next element sibling
 *
 * @param[in,out] node DOM 节点 / DOM node
 *
 * @return 下一个元素兄弟，没有时 `NULL` / The next element sibling, or `NULL`
 */
static HpeDomNode *next_element(HpeDomNode *node)
{
    HpeDomNode *c = NULL;
    for (c = node->next_sibling; c; c = c->next_sibling)
        if (c->type == HPE_NODE_ELEMENT)
            return c;
    return NULL;
}

/**
 * @brief 取上一个元素兄弟 / Find the previous element sibling
 *
 * @param[in,out] node DOM 节点 / DOM node
 *
 * @return 上一个元素兄弟，没有时 `NULL` / The previous element sibling, or `NULL`
 *
 * @note DOM 节点只存后继指针，故从头遍历父的子链 / Nodes keep only a forward pointer, so the parent's list is walked from the head
 */
static HpeDomNode *prev_element(HpeDomNode *node)
{
    HpeDomNode *p = node->parent, *c = NULL, *last = NULL;
    if (!p)
        return NULL;
    for (c = p->first_child; c && c != node; c = c->next_sibling)
        if (c->type == HPE_NODE_ELEMENT)
            last = c;
    return last;
}

/**
 * @brief `nextElementSibling` 读取器 / `nextElementSibling` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop 属性名 / Property name
 *
 * @return 下一个元素兄弟的宿主值 / The host value of the next element sibling
 *
 * @see next_element
 */
static JsValue eg_next_element_sibling(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HpeDomNode *n = next_element(node);
    HPE_UNUSED(prop);
    return n ? node_value(js, n) : js_null();
}

/**
 * @brief `previousElementSibling` 读取器 / `previousElementSibling` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop 属性名 / Property name
 *
 * @return 上一个元素兄弟的宿主值 / The host value of the previous element sibling
 *
 * @see prev_element
 */
static JsValue eg_prev_element_sibling(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HpeDomNode *n = prev_element(node);
    HPE_UNUSED(prop);
    return n ? node_value(js, n) : js_null();
}

/**
 * @brief `firstElementChild` 读取器 / `firstElementChild` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop 属性名 / Property name
 *
 * @return 首个元素子节点 / The first element child
 */
static JsValue eg_first_element_child(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HpeDomNode *c = node->first_child;
    HPE_UNUSED(prop);
    while (c && c->type != HPE_NODE_ELEMENT)
        c = c->next_sibling;
    return c ? node_value(js, c) : js_null();
}

/**
 * @brief `lastElementChild` 读取器 / `lastElementChild` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop 属性名 / Property name
 *
 * @return 末个元素子节点 / The last element child
 */
static JsValue eg_last_element_child(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HpeDomNode *c = NULL, *last = NULL;
    HPE_UNUSED(prop);
    for (c = node->first_child; c; c = c->next_sibling)
        if (c->type == HPE_NODE_ELEMENT)
            last = c;
    return last ? node_value(js, last) : js_null();
}

/**
 * @brief `parentElement` 读取器 / `parentElement` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 节点 / DOM node
 * @param[in]     prop 属性名 / Property name
 *
 * @return 父元素（父非元素时为 `null`）/ The parent element, or `null` when the parent is not an element
 */
static JsValue eg_parent_element(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HpeDomNode *p = node->parent;
    HPE_UNUSED(prop);
    return (p && p->type == HPE_NODE_ELEMENT) ? node_value(js, p) : js_null();
}
/* ---------------- classList / dataset ---------------- */



/**
 * @brief 判断空白分隔的记号列表中是否含某记号 / Test whether a whitespace-separated token list contains a token
 *
 * @param[in] list 记号列表（可为 `NULL`）/ Token list, may be `NULL`
 * @param[in] name 待查记号 / Token to look for
 *
 * @return 命中返回 1 / 1 when present
 */
static int class_token_present(const char *list, const char *name)
{
    size_t n = name ? strlen(name) : 0;
    const char *p = list;
    if (!list || !n)
        return 0;
    while (*p) {
        const char *s = NULL;
        size_t len = 0;
        while (*p == ' ' || *p == '\t' || *p == '\n')
            p++;
        s = p;
        while (*p && *p != ' ' && *p != '\t' && *p != '\n')
            p++;
        len = (size_t)(p - s);
        if (len == n && !strncmp(s, name, n))
            return 1;
    }
    return 0;
}

/**
 * @brief 向 `class` 属性追加一个记号 / Append one token to the `class` attribute
 *
 * @param[in,out] node 元素 / Element
 * @param[in]     name 记号 / Token
 */
static void class_attr_add(HpeDomNode *node, const char *name)
{
    const char *cur = hpe_dom_attr(node, "class");
    char buf[1024] = {0};
    if (!name || !*name || class_token_present(cur, name))
        return;
    if (cur && *cur)
        snprintf(buf, sizeof(buf), "%s %s", cur, name);
    else
        snprintf(buf, sizeof(buf), "%s", name);
    hpe_dom_set_attr(node, "class", buf);
}

/**
 * @brief 从 `class` 属性移除一个记号 / Remove one token from the `class` attribute
 *
 * @param[in,out] node 元素 / Element
 * @param[in]     name 记号 / Token
 *
 * @note 移除后为空则删掉整个属性 / The attribute is removed once nothing is left
 */
static void class_attr_remove(HpeDomNode *node, const char *name)
{
    const char *cur = hpe_dom_attr(node, "class");
    char buf[1024] = {0};
    const char *p = NULL;
    size_t o = 0, n = name ? strlen(name) : 0;
    if (!cur || !n)
        return;
    for (p = cur; *p;) {
        const char *s = NULL;
        size_t len = 0;
        while (*p == ' ' || *p == '\t' || *p == '\n')
            p++;
        s = p;
        while (*p && *p != ' ' && *p != '\t' && *p != '\n')
            p++;
        len = (size_t)(p - s);
        if (len == 0)
            break;
        if (len == n && !strncmp(s, name, n))
            continue;
        if (o)
            buf[o++] = ' ';
        if (o + len < sizeof(buf)) {
            memcpy(buf + o, s, len);
            o += len;
        }
    }
    buf[o] = '\0';
    if (o == 0)
        hpe_dom_remove_attr(node, "class");
    else
        hpe_dom_set_attr(node, "class", buf);
}

/**
 * @brief `classList.add(...names)` / `classList.add(...names)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this（未使用）/ The `this` value (unused)
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 元素节点 / The element node
 *
 * @return `undefined` / `undefined`
 */
static JsValue cl_add(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeDomNode *node = (HpeDomNode *)ud;
    int i = 0;
    HPE_UNUSED(thisv);
    for (i = 0; i < argc; i++)
        class_attr_add(node, js_to_string(js, args[i]));
    return js_undef();
}

/**
 * @brief `classList.remove(...names)` / `classList.remove(...names)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this（未使用）/ The `this` value (unused)
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 元素节点 / The element node
 *
 * @return `undefined` / `undefined`
 */
static JsValue cl_remove(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeDomNode *node = (HpeDomNode *)ud;
    int i = 0;
    HPE_UNUSED(thisv);
    for (i = 0; i < argc; i++)
        class_attr_remove(node, js_to_string(js, args[i]));
    return js_undef();
}

/**
 * @brief `classList.contains(name)` / `classList.contains(name)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this（未使用）/ The `this` value (unused)
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 元素节点 / The element node
 *
 * @return 含该记号返回 1 / 1 when the token is present
 */
static JsValue cl_contains(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeDomNode *node = (HpeDomNode *)ud;
    const char *name = argc > 0 ? js_to_string(js, args[0]) : "";
    HPE_UNUSED(thisv);
    return js_bool(class_token_present(hpe_dom_attr(node, "class"), name));
}

/**
 * @brief `classList.toggle(name)` / `classList.toggle(name)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this（未使用）/ The `this` value (unused)
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 元素节点 / The element node
 *
 * @return 切换后的存在性 / Whether the token is present after toggling
 */
static JsValue cl_toggle(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeDomNode *node = (HpeDomNode *)ud;
    const char *name = argc > 0 ? js_to_string(js, args[0]) : "";
    int has = 0;
    HPE_UNUSED(thisv);
    if (!name || !*name)
        return js_bool(0);
    has = class_token_present(hpe_dom_attr(node, "class"), name);
    if (has)
        class_attr_remove(node, name);
    else
        class_attr_add(node, name);
    return js_bool(!has);
}

/**
 * @brief `classList` 读取器 / `classList` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 元素 / DOM element
 * @param[in]     prop 属性名 / Property name
 *
 * @return 带 `add`/`remove`/`contains`/`toggle`/`length` 的 `classList` 对象 / A `classList` object carrying `add`/`remove`/`contains`/`toggle`/`length`
 *
 * @note 每次读取新建对象，方法以元素为闭包 / A fresh object per read, with the element captured as the methods' closure
 */
static JsValue eg_class_list(HpeJs *js, HpeDomNode *node, const char *prop)
{
    JsObj *o = js_object_new(js);
    const char *cls = NULL;
    const char *p = NULL;
    int n = 0;
    HPE_UNUSED(prop);
    js_obj_set(js, o, "add", js_objval(js_native_new(js, cl_add, node)));
    js_obj_set(js, o, "remove", js_objval(js_native_new(js, cl_remove, node)));
    js_obj_set(js, o, "contains", js_objval(js_native_new(js, cl_contains, node)));
    js_obj_set(js, o, "toggle", js_objval(js_native_new(js, cl_toggle, node)));
    cls = hpe_dom_attr(node, "class");
    p = cls ? cls : "";
    while (*p) {
        const char *s = NULL;
        char tok[128] = {0};
        char key[32] = {0};
        size_t len = 0;
        while (*p == ' ' || *p == '\t' || *p == '\n')
            p++;
        s = p;
        while (*p && *p != ' ' && *p != '\t' && *p != '\n')
            p++;
        len = (size_t)(p - s);
        if (len == 0)
            break;
        if (len >= sizeof(tok))
            len = sizeof(tok) - 1;
        memcpy(tok, s, len);
        tok[len] = '\0';
        snprintf(key, sizeof(key), "%d", n++);
        js_obj_set(js, o, key, js_string(js, tok));
    }
    js_obj_set(js, o, "length", js_num((double)n));
    return js_objval(o);
}

/**
 * @brief 把 camelCase 的 `dataset` 键转成 `data-*` 属性名 / Convert a camelCase `dataset` key into a `data-*` attribute name
 *
 * @param[in]     prop camelCase 键 / The camelCase key
 * @param[out]    out 目标缓冲 / Destination buffer
 * @param[in]     n `out` 的容量 / Capacity of `out`
 *
 * @note 大写字母前插 `-` 并转小写 / Inserts a `-` before an uppercase letter and lowercases it
 */
static void dataset_kebab(const char *prop, char *out, size_t n)
{
    const char *p = NULL;
    size_t o = (size_t)snprintf(out, n, "data-");
    for (p = prop; *p && o + 3 < n; p++) {
        if (*p >= 'A' && *p <= 'Z') {
            out[o++] = '-';
            out[o++] = (char)(*p - 'A' + 'a');
        } else {
            out[o++] = *p;
        }
    }
    out[o] = '\0';
}

/**
 * @brief dataset 宿主的属性读取虚函数 / Property-get virtual for the dataset host
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     target 元素节点指针 / The element node
 * @param[in]     prop camelCase 键 / The camelCase key
 * @param[out]    out 接收读取结果的值 / Receives the read value
 *
 * @return 属性存在返回 1，否则 0（落回原型）/ 1 when the attribute exists, otherwise 0 (falls through to the prototype)
 */
static int dataset_vt_get(HpeJs *js, void *target, const char *prop, JsValue *out)
{
    HpeDomNode *node = (HpeDomNode *)target;
    char attr[160] = {0};
    const char *v = NULL;
    if (!node)
        return 0;
    dataset_kebab(prop, attr, sizeof(attr));
    v = hpe_dom_attr(node, attr);
    if (!v)
        return 0;
    *out = js_string(js, v);
    return 1;
}

/**
 * @brief dataset 宿主的属性写入虚函数 / Property-set virtual for the dataset host
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     target 元素节点指针 / The element node
 * @param[in]     prop camelCase 键 / The camelCase key
 * @param[in]     value 待写入的值 / Value to write
 *
 * @return 已处理返回 1 / Always 1
 */
static int dataset_vt_set(HpeJs *js, void *target, const char *prop, JsValue value)
{
    HpeDomNode *node = (HpeDomNode *)target;
    char attr[160] = {0};
    if (!node)
        return 0;
    dataset_kebab(prop, attr, sizeof(attr));
    hpe_dom_set_attr(node, attr, js_to_string(js, value));
    return 1;
}

static const HpeJsHostVt g_dataset_vt = {dataset_vt_get, dataset_vt_set};

static void select_set_value(HpeDomNode *select, const char *value);

/**
 * @brief `dataset` 读取器 / `dataset` getter
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node DOM 元素 / DOM element
 * @param[in]     prop 属性名 / Property name
 *
 * @return 绑定该元素的 dataset 宿主值 / The dataset host value bound to this element
 */
static JsValue eg_dataset(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(prop);
    return js_make_host(js, node, HPE_HOST_DATASET, &g_dataset_vt);
}
/* ---------------- form control properties (v0.23) ---------------- */



/**
 * @brief 读 input 的 type 属性（缺省 text）/ Read an input's `type` (defaulting to `text`)
 */
static const char *form_input_type(HpeDomNode *node)
{
    const char *t = hpe_dom_attr(node, "type");
    return (t && *t) ? t : "text";
}

/**
 * @brief 判断标签是否为表单控件 / Test whether a tag is a form control
 */
static int tag_is_form_control(const char *tag)
{
    return tag && (!strcmp(tag, "input") || !strcmp(tag, "select") ||
                   !strcmp(tag, "textarea") || !strcmp(tag, "button") ||
                   !strcmp(tag, "fieldset") || !strcmp(tag, "output") ||
                   !strcmp(tag, "progress") || !strcmp(tag, "meter"));
}

/**
 * @brief 在子树中收集控件 / Collect the form controls within a subtree
 */
static void collect_controls(HpeDomNode *n, JsObj *arr, HpeJs *js, int *count)
{
    char key[32] = {0};
    while (n) {
        if (n->type == HPE_NODE_ELEMENT && tag_is_form_control(n->tag)) {
            snprintf(key, sizeof(key), "%d", *count);
            js_obj_set(js, arr, key, node_value(js, n));
            (*count)++;
        }
        if (n->first_child)
            collect_controls(n->first_child, arr, js, count);
        n = n->next_sibling;
    }
}

/**
 * @brief 按标签收集子树元素 / Collect subtree elements by tag
 */
static void collect_by_tag(HpeDomNode *n, const char *tag, JsObj *arr, HpeJs *js, int *count)
{
    char key[32] = {0};
    while (n) {
        if (n->type == HPE_NODE_ELEMENT && n->tag && !strcmp(n->tag, tag)) {
            snprintf(key, sizeof(key), "%d", *count);
            js_obj_set(js, arr, key, node_value(js, n));
            (*count)++;
        }
        if (n->first_child)
            collect_by_tag(n->first_child, tag, arr, js, count);
        n = n->next_sibling;
    }
}

/**
 * @brief `value` 读取器 / The `value` getter
 *
 * @details input 族读 `value` 属性；select 读选中 option 的 `value`（或其文本）；
 *          textarea / output / progress / meter 读子树文本。
 *          The input family reads the `value` attribute; `select` reads the selected
 *          option's `value` (or its text); `textarea` / `output` / `progress` / `meter`
 *          read the subtree text.
 */
static JsValue eg_value(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HpeDomNode *c = NULL;
    const char *v = NULL;

    HPE_UNUSED(prop);
    if (node->tag && !strcmp(node->tag, "select")) {
        for (c = node->first_child; c; c = c->next_sibling) {
            if (c->type != HPE_NODE_ELEMENT || !c->tag || strcmp(c->tag, "option"))
                continue;
            if (hpe_dom_attr(c, "selected")) {
                v = hpe_dom_attr(c, "value");
                if (v)
                    return js_string(js, v);
                return element_get_text(js, c);
            }
        }
        return js_string(js, "");
    }
    if (node->tag && (!strcmp(node->tag, "textarea") || !strcmp(node->tag, "output") ||
                      !strcmp(node->tag, "progress") || !strcmp(node->tag, "meter")))
        return element_get_text(js, node);
    v = hpe_dom_attr(node, "value");
    return js_string(js, v ? v : "");
}

/**
 * @brief `checked` 读取器 / The `checked` getter
 */
static JsValue eg_checked(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(js);
    HPE_UNUSED(prop);
    return js_bool(hpe_dom_attr(node, "checked") != NULL);
}

/**
 * @brief `disabled` 读取器 / The `disabled` getter
 */
static JsValue eg_disabled(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(js);
    HPE_UNUSED(prop);
    return js_bool(hpe_dom_attr(node, "disabled") != NULL);
}

/**
 * @brief `open` 读取器（`<details>` / `<dialog>`）/ The `open` getter
 */
static JsValue eg_open(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(js);
    HPE_UNUSED(prop);
    return js_bool(hpe_dom_attr(node, "open") != NULL);
}

/**
 * @brief `type` 读取器 / The `type` getter
 */
static JsValue eg_type(HpeJs *js, HpeDomNode *node, const char *prop)
{
    HPE_UNUSED(js);
    HPE_UNUSED(prop);
    if (node->tag && !strcmp(node->tag, "input"))
        return js_string(js, form_input_type(node));
    return element_upper_tag(js, node);
}

/**
 * @brief `defaultValue` 读取器 / The `defaultValue` getter
 */
static JsValue eg_default_value(HpeJs *js, HpeDomNode *node, const char *prop)
{
    const char *v = NULL;

    HPE_UNUSED(prop);
    v = hpe_dom_attr(node, "data-defval");
    if (!v && node->tag && !strcmp(node->tag, "textarea"))
        return element_get_text(js, node);
    if (!v)
        v = hpe_dom_attr(node, "value");
    return js_string(js, v ? v : "");
}

/**
 * @brief `defaultChecked` 读取器 / The `defaultChecked` getter
 */
static JsValue eg_default_checked(HpeJs *js, HpeDomNode *node, const char *prop)
{
    const char *v = hpe_dom_attr(node, "data-defchk");

    HPE_UNUSED(js);
    HPE_UNUSED(prop);
    if (!v)
        v = hpe_dom_attr(node, "checked");
    return js_bool(v != NULL && v[0] == '1');
}

/**
 * @brief `form.elements` 读取器 / The `form.elements` getter
 */
static JsValue eg_form_elements(HpeJs *js, HpeDomNode *node, const char *prop)
{
    JsObj *arr = js_array_new(js);
    int count = 0;

    HPE_UNUSED(prop);
    collect_controls(node->first_child, arr, js, &count);
    js_obj_set(js, arr, "length", js_num((double)count));
    return js_objval(arr);
}

/**
 * @brief 标签名到 DOM 接口构造器名的映射表 / Tag name to DOM interface constructor name map
 *
 * @note 按规范 `element.constructor` 返回节点对应的接口构造函数；引擎未内置接口类，
 *       但宿主脚本可能在全局上定义（如兼容垫片），故读取时按表查全局。
 *       Per spec, `element.constructor` returns the node's interface constructor.
 *       The engine has no built-in interface classes, but host scripts may define
 *       them on the global object (compat shims), so the getter looks them up.
 */
static const struct {
    const char *tag;
    const char *iface;
} k_tag_iface_table[] = {
    { "html",     "HTMLHtmlElement" },     { "head",    "HTMLHeadElement" },
    { "body",     "HTMLBodyElement" },     { "div",     "HTMLDivElement" },
    { "span",     "HTMLSpanElement" },     { "input",   "HTMLInputElement" },
    { "textarea", "HTMLTextAreaElement" }, { "button",  "HTMLButtonElement" },
    { "form",     "HTMLFormElement" },     { "select",  "HTMLSelectElement" },
    { "option",   "HTMLOptionElement" },   { "optgroup","HTMLOptGroupElement" },
    { "img",      "HTMLImageElement" },    { "a",       "HTMLAnchorElement" },
    { "p",        "HTMLParagraphElement" },{ "ul",      "HTMLUListElement" },
    { "ol",       "HTMLOListElement" },    { "li",      "HTMLLIElement" },
    { "label",    "HTMLLabelElement" },    { "canvas",  "HTMLCanvasElement" },
    { "table",    "HTMLTableElement" },    { "iframe",  "HTMLIFrameElement" },
    { "script",   "HTMLScriptElement" },   { "style",   "HTMLStyleElement" },
    { "link",     "HTMLLinkElement" },     { "audio",   "HTMLAudioElement" },
    { "video",    "HTMLVideoElement" },    { "dialog",  "HTMLDialogElement" },
    { "template", "HTMLTemplateElement" }, { "section", "HTMLElement" },
    { "article",  "HTMLElement" },         { "aside",   "HTMLElement" },
    { "nav",      "HTMLElement" },         { "header",  "HTMLElement" },
    { "footer",   "HTMLElement" },         { "main",    "HTMLElement" },
    { "h1",       "HTMLHeadingElement" },  { "h2",      "HTMLHeadingElement" },
    { "h3",       "HTMLHeadingElement" },  { "h4",      "HTMLHeadingElement" },
    { "h5",       "HTMLHeadingElement" },  { "h6",      "HTMLHeadingElement" },
    { NULL, NULL }
};

/**
 * @brief `constructor` 读取器：返回节点对应的 DOM 接口构造函数 / The `constructor` getter
 *
 * @param[in,out] js   JS 运行时上下文 / JS runtime context
 * @param[in]     node 元素节点 / Element node
 * @param[in]     prop 属性名（恒为 "constructor"，未使用）/ Property name (always
 *                     "constructor", unused)
 *
 * @return 全局上存在的接口构造函数，退化到 `HTMLElement`，都没有则 `undefined`
 *         / The interface constructor found on the global object, falling back
 *         to `HTMLElement`, or `undefined` when neither exists
 */
static JsValue eg_constructor(HpeJs *js, HpeDomNode *node, const char *prop)
{
    const char *iface = NULL;
    int i = 0;

    HPE_UNUSED(prop);
    for (i = 0; k_tag_iface_table[i].tag; i++) {
        if (node->tag && !strcmp(node->tag, k_tag_iface_table[i].tag)) {
            iface = k_tag_iface_table[i].iface;
            break;
        }
    }
    if (iface) {
        JsValue v = js_obj_get(js, js->global_obj, iface);
        if (v.t != JS_UNDEF && v.t != JS_NULL)
            return v;
    }
    {
        JsValue v = js_obj_get(js, js->global_obj, "HTMLElement");
        if (v.t != JS_UNDEF && v.t != JS_NULL)
            return v;
    }
    return js_undef();
}

static const struct {
    const char *name;
    ElemGetFn fn;
} elem_get_table[] = {
    { "nodeType",     eg_node_type },
    { "constructor",  eg_constructor },
    { "ownerDocument", eg_owner_document },
    { "tagName",      eg_tag_name },
    { "nodeName",     eg_tag_name },
    { "id",           eg_id },
    { "className",    eg_class_name },
    { "currentSrc",  eg_current_src },
    { "duration",    eg_media_number },
    { "currentTime", eg_media_number },
    { "volume",      eg_media_number },
    { "paused",      eg_media_flag },
    { "ended",       eg_media_flag },
    { "shadowRoot",  eg_shadow_root },
    { "textContent",  eg_text_content },
    { "innerHTML",    eg_inner_html },
    { "style",        eg_style },
    { "firstChild",   eg_first_child },
    { "nextSibling",  eg_next_sibling },
    { "parentNode",   eg_parent_node },
    { "clientWidth",  eg_client_size },
    { "clientHeight", eg_client_size },
    { "offsetWidth",  eg_offset_size },
    { "offsetHeight", eg_offset_size },
    { "offsetLeft",   eg_offset_pos },
    { "offsetTop",    eg_offset_pos },
    { "innerText",    eg_inner_text },
    { "children",     eg_children },
    { "childNodes",   eg_child_nodes },
    { "firstElementChild",    eg_first_element_child },
    { "lastElementChild",     eg_last_element_child },
    { "nextElementSibling",   eg_next_element_sibling },
    { "previousElementSibling", eg_prev_element_sibling },
    { "parentElement",        eg_parent_element },
    { "classList",    eg_class_list },
    { "dataset",      eg_dataset },
    { "value",          eg_value },
    { "checked",        eg_checked },
    { "disabled",       eg_disabled },
    { "type",           eg_type },
    { "validity",       eg_validity },
    { "validationMessage", eg_validation_message },
    { "defaultValue",   eg_default_value },
    { "defaultChecked", eg_default_checked },
    { "elements",       eg_form_elements },
    { "open",           eg_open },
    { "scrollTop",      eg_scroll_offset },
    { "scrollLeft",     eg_scroll_offset },
    { NULL, NULL }
};

/**
 * @brief 元素宿主的属性读取虚函数 / Property-get virtual for element hosts
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     target 元素宿主逐个的 DOM 节点指针 / DOM node behind the element host
 * @param[in]     prop 属性名 / Property name
 * @param[out]    out 接收读取结果的值 / Receives the read value
 *
 * @return 已处理返回 1，未识别返回 0 / 1 when handled, 0 when the property is unknown
 *
 * @note 顺序为 `<template>.content`、属性表、方法绑定、`on*` 处理函数 / Order: `<template>.content`, the property table, method binding, then `on*` handlers
 *
 * @see element_vt_set, bind_dom_method
 */
static int element_vt_get(HpeJs *js, void *target, const char *prop, JsValue *out)
{
    HpeDomNode *node = (HpeDomNode *)target;
    int i = 0;
    if (!node || node->type != HPE_NODE_ELEMENT)
        return 0;
    if (!strcmp(prop, "content") && node->tag && !strcmp(node->tag, "template")) {
        /* <template>.content: the detached fragment holding its children */
        *out = node_value(js, hpe_dom_children_root(node));
        return 1;
    }
    for (i = 0; elem_get_table[i].name; i++) {
        if (!strcmp(prop, elem_get_table[i].name)) {
            *out = elem_get_table[i].fn(js, node, prop);
            return 1;
        }
    }
    if (method_is(prop)) {
        *out = bind_dom_method(js, node, prop);
        return 1;
    }
    if (prop[0] == 'o' && prop[1] == 'n') {
        const char *ev = on_prop_event(prop);
        if (ev) {
            *out = on_handler_get(node, ev);
            return 1;
        }
    }
    return 0;
}

/**
 * @brief 写入表单控件相关属性 / Write a form-control property
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 元素节点 / Element node
 * @param[in]     prop 属性名 / Property name
 * @param[in]     value 待写入的值 / Value to write
 *
 * @return 已处理返回 1，未识别返回 0 / 1 when handled, 0 otherwise
 */
static int element_vt_set_form(HpeJs *js, HpeDomNode *node, const char *prop, JsValue value)
{
    if (!strcmp(prop, "scrollTop") || !strcmp(prop, "scrollLeft")) {
        float v = (float)js_to_number(js, value);
        if (g_scroll_hook)
            g_scroll_hook(g_scroll_hook_ud, node,
                          prop[6] == 'T' ? 3 : 4, v, v);
        return 1;
    }
    if (!strcmp(prop, "open")) {
        if (js_truthy(value))
            hpe_dom_set_attr(node, "open", "");
        else
            hpe_dom_remove_attr(node, "open");
        if (g_dialog_hook && node->tag && !strcmp(node->tag, "dialog"))
            g_dialog_hook(g_dialog_hook_ud, node,
                          hpe_dom_attr(node, "open") ? HPE_DIALOG_HOOK_SHOW
                                                     : HPE_DIALOG_HOOK_CLOSE);
        return 1;
    }
    if (!strcmp(prop, "value")) {
        if (node->tag && !strcmp(node->tag, "textarea"))
            node_replace_children_with_text(node, js_to_string(js, value));
        else if (node->tag && !strcmp(node->tag, "select"))
            select_set_value(node, js_to_string(js, value));
        else
            hpe_dom_set_attr(node, "value", js_to_string(js, value));
        return 1;
    }
    if (!strcmp(prop, "checked")) {
        if (js_truthy(value))
            hpe_dom_set_attr(node, "checked", "");
        else
            hpe_dom_remove_attr(node, "checked");
        return 1;
    }
    if (!strcmp(prop, "disabled")) {
        if (js_truthy(value))
            hpe_dom_set_attr(node, "disabled", "");
        else
            hpe_dom_remove_attr(node, "disabled");
        return 1;
    }
    return 0;
}

/**
 * @brief 元素宿主的属性写入虚函数 / Property-set virtual for element hosts
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     target 元素宿主背后的 DOM 节点指针 / DOM node behind the element host
 * @param[in]     prop 属性名 / Property name
 * @param[in]     value 待写入的值 / Value to write
 *
 * @return 已处理返回 1，未识别返回 0 / 1 when handled, 0 when the property is unknown
 *
 * @note 处理 `textContent`/`innerHTML`/`style`/`id`/`className` 与 `on*` 属性 / Handles `textContent`, `innerHTML`, `style`, `id`, `className` and `on*` properties
 */
static int element_vt_set(HpeJs *js, void *target, const char *prop, JsValue value)
{
    HpeDomNode *node = (HpeDomNode *)target;
    if (!node || node->type != HPE_NODE_ELEMENT)
        return 0;
    if (!strcmp(prop, "textContent")) {
        node_replace_children_with_text(node, js_to_string(js, value));
        return 1;
    }
    if (!strcmp(prop, "innerHTML")) {
        node_set_inner_html(node, js_to_string(js, value));
        return 1;
    }
    if (!strcmp(prop, "style")) {
        hpe_dom_set_attr(node, "style", js_to_string(js, value));
        return 1;
    }
    if (!strcmp(prop, "id")) {
        hpe_dom_set_attr(node, "id", js_to_string(js, value));
        return 1;
    }
    if (!strcmp(prop, "className")) {
        hpe_dom_set_attr(node, "class", js_to_string(js, value));
        return 1;
    }
    if (element_vt_set_form(js, node, prop, value))
        return 1;
    if (prop[0] == 'o' && prop[1] == 'n') {
        const char *ev = on_prop_event(prop);
        if (ev) {
            listener_append(js, node, ev, value, 1);
            return 1;
        }
    }
    return 0;
}

static const HpeJsHostVt g_element_vt = {element_vt_get, element_vt_set};

/**
 * @brief 取元素宿主的属性虚表 / Get the element host vtable
 *
 * @return 元素宿主虚表 / The element host vtable
 */
const HpeJsHostVt *hpe_js_dom_element_vt(void)
{
    return &g_element_vt;
}

/**
 * @brief 把 select 的选中标记移到匹配值的 option / Move a select's selection onto the option matching a value
 *
 * @details 先按 option 的 `value` 属性匹配，再按 option 文本匹配；都没有时保持不变。
 *          Matching tries the option's `value` attribute first, then the option text;
 *          when nothing matches the selection stays put.
 */
static void select_set_value(HpeDomNode *select, const char *value)
{
    HpeDomNode *c = NULL;
    for (c = select->first_child; c; c = c->next_sibling) {
        const char *ov = NULL;
        if (c->type != HPE_NODE_ELEMENT || !c->tag || strcmp(c->tag, "option"))
            continue;
        ov = hpe_dom_attr(c, "value");
        if ((ov && !strcmp(ov, value)) || (!ov && c->text && !strcmp(c->text, value))) {
            HpeDomNode *o = NULL;
            for (o = select->first_child; o; o = o->next_sibling) {
                if (o->type == HPE_NODE_ELEMENT && o->tag && !strcmp(o->tag, "option")) {
                    if (o == c)
                        hpe_dom_set_attr(o, "selected", "");
                    else
                        hpe_dom_remove_attr(o, "selected");
                }
            }
            return;
        }
    }
}

/**
 * @brief 文档片段宿主的属性读取虚函数 / Property-get virtual for document-fragment hosts
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     target 片段宿主背后的 DOM 节点指针 / DOM node behind the fragment host
 * @param[in]     prop 属性名 / Property name
 * @param[out]    out 接收读取结果的值 / Receives the read value
 *
 * @return 已处理返回 1，未识别返回 0 / 1 when handled, 0 when the property is unknown
 *
 * @note `nodeType` 为 11；`childNodes`/`children` 每次读取都构造一次快照 / `nodeType` is 11; `childNodes`/`children` build a snapshot on each read
 *
 * @see fragment_vt_set
 */
static int fragment_vt_get(HpeJs *js, void *target, const char *prop, JsValue *out)
{
    HpeDomNode *node = (HpeDomNode *)target;
    if (!node || node->type != HPE_NODE_FRAGMENT)
        return 0;
    if (!strcmp(prop, "nodeType")) {
        *out = js_num(11); /* DOCUMENT_FRAGMENT_NODE */
        return 1;
    }
    if (!strcmp(prop, "childNodes") || !strcmp(prop, "children")) {
        /* a live-ish snapshot built on each read; enough for len/iteration */
        JsObj *arr = js_array_new(js);
        HpeDomNode *c = NULL;
        char key[32] = {0};
        int n = 0;
        for (c = node->first_child; c; c = c->next_sibling) {
            snprintf(key, sizeof(key), "%d", n++);
            js_obj_set(js, arr, key, node_value(js, c));
        }
        js_obj_set(js, arr, "length", js_num((double)n));
        *out = js_objval(arr);
        return 1;
    }
    if (!strcmp(prop, "firstChild")) {
        *out = node->first_child ? node_value(js, node->first_child) : js_null();
        return 1;
    }
    if (!strcmp(prop, "nextSibling")) {
        *out = node->next_sibling ? node_value(js, node->next_sibling) : js_null();
        return 1;
    }
    if (!strcmp(prop, "parentNode")) {
        *out = node->parent ? node_value(js, node->parent) : js_null();
        return 1;
    }
    if (!strcmp(prop, "textContent")) {
        *out = element_get_text(js, node);
        return 1;
    }
    if (!strcmp(prop, "innerHTML")) {
        *out = element_get_html(js, node);
        return 1;
    }
    if (method_is(prop)) {
        *out = bind_dom_method(js, node, prop);
        return 1;
    }
    return 0;
}

/**
 * @brief 文档片段宿主的属性写入虚函数 / Property-set virtual for document-fragment hosts
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     target 片段宿主背后的 DOM 节点指针 / DOM node behind the fragment host
 * @param[in]     prop 属性名 / Property name
 * @param[in]     value 待写入的值 / Value to write
 *
 * @return 已处理返回 1，未识别返回 0 / 1 when handled, 0 when the property is unknown
 *
 * @note 仅处理 `textContent` 与 `innerHTML` / Only `textContent` and `innerHTML` are handled
 */
static int fragment_vt_set(HpeJs *js, void *target, const char *prop, JsValue value)
{
    HpeDomNode *node = (HpeDomNode *)target;
    if (!node || node->type != HPE_NODE_FRAGMENT)
        return 0;
    if (!strcmp(prop, "textContent")) {
        node_replace_children_with_text(node, js_to_string(js, value));
        return 1;
    }
    if (!strcmp(prop, "innerHTML")) {
        node_set_inner_html(node, js_to_string(js, value));
        return 1;
    }
    return 0;
}

static const HpeJsHostVt g_fragment_vt = {fragment_vt_get, fragment_vt_set};

/**
 * @brief 文本节点宿主的属性读取虚函数 / Property-get virtual for text-node hosts
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     target 文本宿主背后的 DOM 节点指针 / DOM node behind the text host
 * @param[in]     prop 属性名 / Property name
 * @param[out]    out 接收读取结果的值 / Receives the read value
 *
 * @return 已处理返回 1，未识别返回 0 / 1 when handled, 0 when the property is unknown
 *
 * @note 文本节点没有子节点、属性或布局盒，只有 `data` 与树的链接 / A text node has no children, attributes or layout box -- only `data` and its tree links
 *
 * @see text_vt_set
 */
static int text_vt_get(HpeJs *js, void *target, const char *prop, JsValue *out)
{
    HpeDomNode *node = (HpeDomNode *)target;
    const char *data = NULL;
    if (!node || node->type != HPE_NODE_TEXT)
        return 0;
    data = node->text ? node->text : "";
    if (!strcmp(prop, "nodeType")) {
        *out = js_num(3); /* TEXT_NODE */
        return 1;
    }
    if (!strcmp(prop, "nodeName") || !strcmp(prop, "tagName")) {
        *out = js_string(js, "#text");
        return 1;
    }
    if (!strcmp(prop, "data") || !strcmp(prop, "nodeValue") || !strcmp(prop, "textContent") ||
        !strcmp(prop, "innerText")) {
        *out = js_string(js, data);
        return 1;
    }
    if (!strcmp(prop, "length")) {
        *out = js_num((double)strlen(data));
        return 1;
    }
    if (!strcmp(prop, "parentNode") || !strcmp(prop, "parentElement")) {
        *out = node->parent ? node_value(js, node->parent) : js_null();
        return 1;
    }
    if (!strcmp(prop, "nextSibling") || !strcmp(prop, "nextElementSibling")) {
        *out = node->next_sibling ? node_value(js, node->next_sibling) : js_null();
        return 1;
    }
    if (!strcmp(prop, "firstChild") || !strcmp(prop, "lastChild") ||
        !strcmp(prop, "firstElementChild") || !strcmp(prop, "lastElementChild")) {
        *out = js_null();
        return 1;
    }
    if (method_is(prop)) {
        *out = bind_dom_method(js, node, prop);
        return 1;
    }
    return 0;
}

/**
 * @brief 文本节点宿主的属性写入虚函数 / Property-set virtual for text-node hosts
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     target 文本宿主背后的 DOM 节点指针 / DOM node behind the text host
 * @param[in]     prop 属性名 / Property name
 * @param[in]     value 待写入的值 / Value to write
 *
 * @return 已处理返回 1，未识别返回 0 / 1 when handled, 0 when the property is unknown
 */
static int text_vt_set(HpeJs *js, void *target, const char *prop, JsValue value)
{
    HpeDomNode *node = (HpeDomNode *)target;
    char *text = NULL;
    if (!node || node->type != HPE_NODE_TEXT)
        return 0;
    if (strcmp(prop, "data") && strcmp(prop, "nodeValue") && strcmp(prop, "textContent") &&
        strcmp(prop, "innerText"))
        return 0;
    text = js_to_string(js, value);
    hpe_dom_set_text(node, text);
    return 1;
}

static const HpeJsHostVt g_text_vt = {text_vt_get, text_vt_set};

/**
 * @brief style 宿主的属性读取虚函数 / Property-get virtual for style hosts
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     target 样式宿主背后的 DOM 节点指针 / DOM node behind the style host
 * @param[in]     prop 属性名 / Property name
 * @param[out]    out 接收读取结果的值 / Receives the read value
 *
 * @return 始终返回 1 / Always returns 1
 *
 * @note camelCase 属性名转成 CSS 名后查内联样式，缺失返回空串 / The camelCase name is converted to a CSS name and looked up in the inline style; absent values give the empty string
 *
 * @see style_vt_set, css_name_from_js
 */
static int style_vt_get(HpeJs *js, void *target, const char *prop, JsValue *out)
{
    HpeDomNode *node = (HpeDomNode *)target;
    char cssname[64] = {0};
    char val[512] = {0};
    if (!node)
        return 0;
    css_name_from_js(prop, cssname, sizeof(cssname));
    if (hpe_css_inline_get(node, cssname, val, sizeof(val))) {
        *out = js_string(js, val);
        return 1;
    }
    *out = js_string(js, "");
    return 1;
}

/**
 * @brief style 宿主的属性写入虚函数 / Property-set virtual for style hosts
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     target 样式宿主背后的 DOM 节点指针 / DOM node behind the style host
 * @param[in]     prop 属性名 / Property name
 * @param[in]     value 待写入的值 / Value to write
 *
 * @return 节点为空返回 0，否则返回 1 / 0 when the node is absent, otherwise 1
 *
 * @note 写入内联样式表 / Writes into the inline style table
 */
static int style_vt_set(HpeJs *js, void *target, const char *prop, JsValue value)
{
    HpeDomNode *node = (HpeDomNode *)target;
    char cssname[64] = {0};
    char *v = NULL;
    if (!node)
        return 0;
    css_name_from_js(prop, cssname, sizeof(cssname));
    v = js_to_string(js, value);
    hpe_css_inline_set(node, cssname, v);
    return 1;
}

static const HpeJsHostVt g_style_vt = {style_vt_get, style_vt_set};

/**
 * @brief `document` 的节点与树查找类属性读取 / Node and tree-lookup properties of `document`
 *
 * @param[in,out] js   JS 运行时上下文 / JS runtime context
 * @param[in]     doc  文档根节点 / Document root node
 * @param[in]     prop 属性名 / Property name
 * @param[out]    out  接收读取结果 / Receives the read value
 *
 * @return 已处理返回 1，未识别返回 0 / 1 when handled, 0 when unknown
 *
 * @note 覆盖 `nodeType`/`ownerDocument`/`body`/`head`/`documentElement`/
 *       `activeElement`/`fullscreenElement`/`fullscreenEnabled` / Covers
 *       `nodeType`, `ownerDocument`, `body`, `head`, `documentElement`,
 *       `activeElement`, `fullscreenElement` and `fullscreenEnabled`
 */
static int document_vt_get_node(HpeJs *js, HpeDomNode *doc, const char *prop, JsValue *out)
{
    if (!strcmp(prop, "nodeType")) {
        *out = js_num(9); /* DOCUMENT_NODE，React 等库以此识别文档根 / DOCUMENT_NODE */
        return 1;
    }
    if (!strcmp(prop, "ownerDocument")) {
        /* 文档根的 ownerDocument 按规范是 null（而非自身或 undefined） */
        *out = js_null();
        return 1;
    }
    if (!strcmp(prop, "body")) {
        *out = node_value(js, hpe_dom_find_tag(doc, "body"));
        return 1;
    }
    if (!strcmp(prop, "head")) {
        *out = node_value(js, hpe_dom_find_tag(doc, "head"));
        return 1;
    }
    if (!strcmp(prop, "documentElement")) {
        *out = node_value(js, hpe_dom_find_tag(doc, "html"));
        return 1;
    }
    if (!strcmp(prop, "activeElement")) {
        *out = g_active_element ? node_value(js, g_active_element) : js_null();
        return 1;
    }
    if (!strcmp(prop, "fullscreenElement")) {
        *out = g_fullscreen_element ? node_value(js, g_fullscreen_element) : js_null();
        return 1;
    }
    if (!strcmp(prop, "fullscreenEnabled")) {
        *out = js_bool(1);
        return 1;
    }
    return 0;
}

/**
 * @brief document 宿主的属性读取虚函数 / Property-get virtual for the document host
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     target 文档根节点指针 / Document root node
 * @param[in]     prop 属性名 / Property name
 * @param[out]    out 接收读取结果的值 / Receives the read value
 *
 * @return 已处理返回 1，未识别返回 0 / 1 when handled, 0 when the property is unknown
 *
 * @note `body`/`head`/`documentElement` 按标签查找；随后是方法绑定与 `on*` / `body`/`head`/`documentElement` are looked up by tag, followed by method binding and `on*`
 *
 * @see document_vt_set
 */
static int document_vt_get(HpeJs *js, void *target, const char *prop, JsValue *out)
{
    HpeDomNode *doc = (HpeDomNode *)target;
    if (!doc)
        return 0;
    if (document_vt_get_node(js, doc, prop, out))
        return 1;
    if (!strcmp(prop, "forms")) {
        JsObj *arr = js_array_new(js);
        int count = 0;
        collect_by_tag(doc, "form", arr, js, &count);
        js_obj_set(js, arr, "length", js_num((double)count));
        *out = js_objval(arr);
        return 1;
    }
    if (method_is(prop)) {
        *out = bind_dom_method(js, doc, prop);
        return 1;
    }
    if (prop[0] == 'o' && prop[1] == 'n') {
        const char *ev = on_prop_event(prop);
        if (ev) {
            *out = on_handler_get(doc, ev);
            return 1;
        }
    }
    return 0;
}

/**
 * @brief document 宿主的属性写入虚函数 / Property-set virtual for the document host
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     target 文档根节点指针 / Document root node
 * @param[in]     prop 属性名 / Property name
 * @param[in]     value 待写入的值 / Value to write
 *
 * @return 已处理返回 1，未识别返回 0 / 1 when handled, 0 when the property is unknown
 *
 * @note `title` 写入 head 中的 title 元素；`on*` 登记监听 / `title` writes into the title element within head; `on*` registers a listener
 */
static int document_vt_set(HpeJs *js, void *target, const char *prop, JsValue value)
{
    HpeDomNode *doc = (HpeDomNode *)target;
    if (!doc)
        return 0;
    if (!strcmp(prop, "title")) {
        HpeDomNode *head = hpe_dom_find_tag(doc, "head");
        HpeDomNode *title = head ? hpe_dom_find_tag(head, "title") : NULL;
        char *text = js_to_string(js, value);
        if (title)
            node_replace_children_with_text(title, text);
        return 1;
    }
    if (prop[0] == 'o' && prop[1] == 'n') {
        const char *ev = on_prop_event(prop);
        if (ev) {
            listener_append(js, doc, ev, value, 1);
            return 1;
        }
    }
    return 0;
}

static const HpeJsHostVt g_document_vt = {document_vt_get, document_vt_set};

/**
 * @brief `location.toString` 实现，返回 `href` / Implementation of `location.toString`, returning `href`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据 / Opaque user data passed through to the host
 *
 * @return `href` 字段的字符串形式 / The `href` field as a string
 */
static JsValue loc_toString(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    HPE_UNUSED(ud);
    return js_string(js, js_to_string(js, js_obj_get(js, thisv.obj, "href")));
}


/* The engine is a local single-document viewer: there is no navigation stack
 * and no origin to scope storage to. `history` therefore records no entries and
 * the two storage areas are one process-wide string map, which is what a page
 * needs to persist a preference while it runs. Both are deliberately bounded so
 * a runaway loop in a page cannot grow memory without limit. */
#define HPE_HISTORY_MAX 64
#define HPE_STORAGE_MAX 128
#define HPE_HISTORY_URL_MAX 512

static struct {
    int count;
    int index;
    char url[HPE_HISTORY_MAX][HPE_HISTORY_URL_MAX];
} g_history;

/* The script-visible `history` object, kept so `pushState` can refresh the
 * `length`/`state` mirrors that a page reads back. */
static JsObj *g_history_obj = NULL;

static struct {
    char key[64];
    char value[256];
} g_storage[2][HPE_STORAGE_MAX]; /* [0] = localStorage, [1] = sessionStorage */

/* Forward declarations: the method table below binds these, and `storage_vt_get`
 * calls `storage_count`, both before the definitions further down the file. */
static JsValue storage_get_item(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud);
static JsValue storage_set_item(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud);
static JsValue storage_remove_item(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud);
static JsValue storage_clear(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud);
static JsValue storage_key_at(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud);
static const char *storage_key_at_index(int area, int idx);
static int storage_count(int area);

/**
 * @brief 取存储区中某个键的下标 / Find the slot holding a storage key
 *
 * @param[in] area 0 表示 `localStorage`，1 表示 `sessionStorage` / 0 for `localStorage`, 1 for `sessionStorage`
 * @param[in] key 键 / The key
 *
 * @return 命中下标，未命中返回 -1 / The slot index, or -1 on a miss
 */
static int storage_slot(int area, const char *key)
{
    int i = 0;
    if (!key)
        return -1;
    for (i = 0; i < HPE_STORAGE_MAX; i++)
        if (g_storage[area][i].key[0] && !strcmp(g_storage[area][i].key, key))
            return i;
    return -1;
}

/**
 * @brief 取存储区中一个空闲槽 / Find a free slot in a storage area
 *
 * @param[in] area 0 表示 `localStorage`，1 表示 `sessionStorage` / 0 for `localStorage`, 1 for `sessionStorage`
 *
 * @return 空闲下标，写满返回 -1 / A free index, or -1 when the area is full
 */
static int storage_free(int area)
{
    int i = 0;
    for (i = 0; i < HPE_STORAGE_MAX; i++)
        if (!g_storage[area][i].key[0])
            return i;
    return -1;
}

/* The storage methods are exposed from the getter rather than stored on the
 * host object: a host property write goes through `storage_vt_set`, which would
 * try to persist "setItem" as a key. Names are checked before the key lookup so
 * a page storing a key literally called "getItem" still reaches the key. */
static const struct {
    const char *name;
    JsNativeFn fn;
    int area; /* -1: applies to both areas */
} storage_methods[] = {
    {"getItem", storage_get_item, -1},     {"setItem", storage_set_item, -1},
    {"removeItem", storage_remove_item, -1}, {"clear", storage_clear, -1},
    {"key", storage_key_at, -1},
};

/**
 * @brief `localStorage`/`sessionStorage` 宿主的属性读取虚函数 / Property-get virtual for the storage hosts
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     target `g_storage` 的行指针 / Pointer to a row of `g_storage`
 * @param[in]     prop 键名或方法名 / A key name or a method name
 * @param[out]    out 接收读取结果的值 / Receives the read value
 *
 * @return 命中返回 1 / 1 on a hit
 *
 * @note 方法名先于键名匹配；`length` 实时统计键数 / Method names match before keys; `length` reports the live key count
 */
static int storage_vt_get(HpeJs *js, void *target, const char *prop, JsValue *out)
{
    int area = (int)(size_t)((char *)target - (char *)g_storage) / (int)sizeof(g_storage[0]);
    size_t m = 0;
    int i = 0;
    for (m = 0; m < sizeof(storage_methods) / sizeof(storage_methods[0]); m++) {
        if (!strcmp(prop, storage_methods[m].name)) {
            *out = nat(js, storage_methods[m].fn, (void *)(size_t)area);
            return 1;
        }
    }
    if (!strcmp(prop, "length")) {
        *out = js_num((double)storage_count(area));
        return 1;
    }
    i = storage_slot(area, prop);
    if (i < 0)
        return 0;
    *out = js_string(js, g_storage[area][i].value);
    return 1;
}

/**
 * @brief `localStorage`/`sessionStorage` 宿主的属性写入虚函数 / Property-set virtual for the storage hosts
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     target `g_storage` 的行指针 / Pointer to a row of `g_storage`
 * @param[in]     prop 键名 / The key
 * @param[in]     value 待写入的值 / Value to write
 *
 * @return 总是返回 1 / Always 1
 *
 * @note 写满时静默忽略，与超出配额的浏览器行为一致 / A full area is silently ignored, matching a browser over quota
 */
static int storage_vt_set(HpeJs *js, void *target, const char *prop, JsValue value)
{
    int area = (int)(size_t)((char *)target - (char *)g_storage) / (int)sizeof(g_storage[0]);
    int i = storage_slot(area, prop);
    if (i < 0) {
        i = storage_free(area);
        if (i < 0)
            return 1;
        snprintf(g_storage[area][i].key, sizeof(g_storage[area][i].key), "%s", prop);
    }
    snprintf(g_storage[area][i].value, sizeof(g_storage[area][i].value), "%s",
             js_to_string(js, value));
    return 1;
}

static const HpeJsHostVt g_storage_vt = {storage_vt_get, storage_vt_set};

/**
 * @brief 取宿主背后的存储区号 / Read the storage area index behind a host
 *
 * @param[in] ud 存储区号编码成的用户数据 / The area index encoded as user data
 *
 * @return 0 表示 `localStorage`，1 表示 `sessionStorage` / 0 for `localStorage`, 1 for `sessionStorage`
 */
static int storage_area_of(void *ud)
{
    return (int)(size_t)ud;
}

/**
 * @brief `storage.getItem(key)` / `storage.getItem(key)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值（未使用）/ The `this` value (unused)
 * @param[in,out] args 实参数组，`args[0]` 为键 / Argument array, `args[0]` being the key
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 存储区号 / The storage area index
 *
 * @return 键对应的值；不存在时返回 `null` / The value, or `null` when the key is absent
 */
static JsValue storage_get_item(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    const char *key = argc > 0 ? js_to_string(js, args[0]) : NULL;
    int area = storage_area_of(ud);
    int i = storage_slot(area, key);
    HPE_UNUSED(thisv);
    return i >= 0 ? js_string(js, g_storage[area][i].value) : js_null();
}

/**
 * @brief `storage.setItem(key, value)` / `storage.setItem(key, value)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值（未使用）/ The `this` value (unused)
 * @param[in,out] args 实参数组：`[键, 值]` / Argument array: `[key, value]`
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 存储区号 / The storage area index
 *
 * @return 恒为 `undefined` / Always `undefined`
 */
static JsValue storage_set_item(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    const char *key = argc > 0 ? js_to_string(js, args[0]) : NULL;
    const char *val = argc > 1 ? js_to_string(js, args[1]) : "";
    int area = storage_area_of(ud);
    int i = 0;
    HPE_UNUSED(thisv);
    if (!key)
        return js_undef();
    i = storage_slot(area, key);
    if (i < 0) {
        i = storage_free(area);
        if (i < 0)
            return js_undef();
        snprintf(g_storage[area][i].key, sizeof(g_storage[area][i].key), "%s", key);
    }
    snprintf(g_storage[area][i].value, sizeof(g_storage[area][i].value), "%s", val ? val : "");
    return js_undef();
}

/**
 * @brief `storage.removeItem(key)` / `storage.removeItem(key)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值（未使用）/ The `this` value (unused)
 * @param[in,out] args 实参数组，`args[0]` 为键 / Argument array, `args[0]` being the key
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 存储区号 / The storage area index
 *
 * @return 恒为 `undefined` / Always `undefined`
 */
static JsValue storage_remove_item(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    const char *key = argc > 0 ? js_to_string(js, args[0]) : NULL;
    int area = storage_area_of(ud);
    int i = storage_slot(area, key);
    HPE_UNUSED(thisv);
    if (i >= 0)
        g_storage[area][i].key[0] = '\0';
    return js_undef();
}

/**
 * @brief `storage.clear()` / `storage.clear()`
 *
 * @param[in,out] js JS 运行时上下文（未使用）/ JS runtime context (unused)
 * @param[in]     thisv 调用时的 this 值（未使用）/ The `this` value (unused)
 * @param[in,out] args 实参数组（未使用）/ Argument array (unused)
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 存储区号 / The storage area index
 *
 * @return 恒为 `undefined` / Always `undefined`
 */
static JsValue storage_clear(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    int area = storage_area_of(ud);
    int i = 0;
    HPE_UNUSED(js);
    HPE_UNUSED(thisv);
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    for (i = 0; i < HPE_STORAGE_MAX; i++)
        g_storage[area][i].key[0] = '\0';
    return js_undef();
}

/**
 * @brief 构造一个存储区宿主对象 / Build one storage-area host object
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     area 0 表示 `localStorage`，1 表示 `sessionStorage` / 0 for `localStorage`, 1 for `sessionStorage`
 *
 * @return 挂好 `getItem`/`setItem`/`removeItem`/`clear` 的宿主值 / The host value carrying `getItem`/`setItem`/`removeItem`/`clear`
 *
 * @note 属性读写走 `g_storage_vt`，因此 `localStorage.foo = 1` 与 `setItem("foo", 1)` 等价 / Property access goes through `g_storage_vt`, so `localStorage.foo = 1` behaves like `setItem("foo", 1)`
 */
static JsValue make_storage(HpeJs *js, int area)
{
    void *target = (void *)&g_storage[area];
    /* methods and `length` come from `storage_vt_get`, so nothing is stored on
     * the host object itself (a host property write is a data write) */
    return js_make_host(js, target, HPE_HOST_STORAGE, &g_storage_vt);
}

/**
 * @brief 统计存储区中的键数 / Count the keys in a storage area
 *
 * @param[in] area 0 表示 `localStorage`，1 表示 `sessionStorage` / 0 for `localStorage`, 1 for `sessionStorage`
 *
 * @return 已用槽数 / The number of used slots
 */
static int storage_count(int area)
{
    int i = 0, n = 0;
    for (i = 0; i < HPE_STORAGE_MAX; i++)
        if (g_storage[area][i].key[0])
            n++;
    return n;
}

/**
 * @brief 取存储区中第 n 个键名 / Read the n-th key of a storage area
 *
 * @param[in] area 0 表示 `localStorage`，1 表示 `sessionStorage` / 0 for `localStorage`, 1 for `sessionStorage`
 * @param[in] idx 键下标 / Key index
 *
 * @return 键名，越界返回 `NULL` / The key name, or `NULL` when out of range
 */
static const char *storage_key_at_index(int area, int idx)
{
    int i = 0, n = 0;
    for (i = 0; i < HPE_STORAGE_MAX; i++) {
        if (!g_storage[area][i].key[0])
            continue;
        if (n == idx)
            return g_storage[area][i].key;
        n++;
    }
    return NULL;
}

/**
 * @brief `storage.key(n)` / `storage.key(n)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值（未使用）/ The `this` value (unused)
 * @param[in,out] args 实参数组，`args[0]` 为下标 / Argument array, `args[0]` being the index
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 存储区号 / The storage area index
 *
 * @return 该下标的键名；越界返回 `null` / The key at that index, or `null` when out of range
 */
static JsValue storage_key_at(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    int idx = argc > 0 ? (int)js_to_number(js, args[0]) : 0;
    const char *k = storage_key_at_index(storage_area_of(ud), idx);
    HPE_UNUSED(thisv);
    return k ? js_string(js, k) : js_null();
}

/**
 * @brief `history.pushState(state, title, url)` / `history.pushState(state, title, url)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值（未使用）/ The `this` value (unused)
 * @param[in,out] args 实参数组：`[state, title, url]` / Argument array: `[state, title, url]`
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 未使用 / Unused
 *
 * @return 恒为 `undefined` / Always `undefined`
 *
 * @note 引擎不导航，因此只把 URL 压入内部记录栈并同步 `length`/`state` / The engine does not navigate, so the URL is pushed onto an internal record stack and `length`/`state` are kept in sync
 */
static JsValue history_push(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    int replace = (int)(size_t)ud; /* 1 for `replaceState`, 0 for `pushState` */
    const char *url = argc > 2 ? js_to_string(js, args[2]) : NULL;
    HPE_UNUSED(thisv);
    if (url) {
        if (replace) {
            if (g_history.count > 0)
                snprintf(g_history.url[g_history.count - 1], HPE_HISTORY_URL_MAX, "%s", url);
        } else if (g_history.count < HPE_HISTORY_MAX) {
            snprintf(g_history.url[g_history.count], HPE_HISTORY_URL_MAX, "%s", url);
            g_history.count++;
        }
    }
    g_history.index = g_history.count;
    if (g_history_obj) { /* keep the script-visible mirrors live */
        set_prop(js, g_history_obj, "length", js_num((double)g_history.count));
        set_prop(js, g_history_obj, "state", argc > 0 ? args[0] : js_null());
    }
    return js_undef();
}

/**
 * @brief 向文档节点派发导航类事件 / Dispatch a navigation event on the document node
 */
static void nav_dispatch(HpeJs *js, const char *type)
{
    HpeJsEventInit init = {0};
    if (!js || !js->dom_document)
        return;
    memset(&init, 0, sizeof(init));
    init.no_bubble = 1;
    hpe_js_dom_dispatch_self(js, (HpeDomNode *)js->dom_document, type, &init);
}

/**
 * @brief `history.back/forward/go` 的实现，触发 `popstate` / Implementation of history navigation, firing popstate
 */
static JsValue history_nav(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    int kind = (int)(intptr_t)ud; /* 0 = back, 1 = forward, 2 = go */
    int delta = 0;
    HPE_UNUSED(thisv);
    delta = kind == 2 ? (argc > 0 ? (int)js_to_number(js, args[0]) : 0)
                      : (kind == 0 ? -1 : 1);
    g_history.index += delta;
    if (g_history.index < 0)
        g_history.index = 0;
    if (g_history.index >= g_history.count)
        g_history.index = g_history.count - 1;
    nav_dispatch(js, "popstate");
    return js_undef();
}

/**
 * @brief `location.hash` 读取器 / Reader for location.hash
 */
static JsValue loc_hash_get(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    JsValue v = {0};
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    HPE_UNUSED(ud);
    v = thisv.t == JS_OBJ && thisv.obj ? js_obj_get(js, thisv.obj, "_hash") : js_undef();
    return v.t == JS_UNDEF ? js_string(js, "") : v;
}

/**
 * @brief `location.hash` 写入器，变化时触发 `hashchange` / Writer for location.hash, firing hashchange on change
 */
static JsValue loc_hash_set(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    char buf[512] = {0};
    JsValue old = {0};
    HPE_UNUSED(ud);
    old = loc_hash_get(js, thisv, NULL, 0, NULL);
    snprintf(buf, sizeof(buf), "%s", argc > 0 ? js_to_string(js, args[0]) : "");
    if (thisv.t == JS_OBJ && thisv.obj)
        js_obj_set(js, thisv.obj, "_hash", js_string(js, buf));
    if (strcmp(js_to_string(js, old), buf))
        nav_dispatch(js, "hashchange");
    return js_undef();
}

/**
 * @brief 把 window 的监听器转接到文档节点 / Route window listeners onto the document node
 */
static JsValue win_add_listener(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HPE_UNUSED(thisv);
    return dm_add_event_listener(js, (HpeDomNode *)ud, args, argc);
}

/**
 * @brief 把 window 的监听器移除转接到文档节点 / Route window listener removal onto the document node
 */
static JsValue win_remove_listener(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HPE_UNUSED(thisv);
    return dm_remove_event_listener(js, (HpeDomNode *)ud, args, argc);
}

/**
 * @brief 构造并注册 `history` 与两个存储区对象 / Build and register `history` and the two storage areas
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] win `window` 宿主对象 / The `window` host object
 *
 * @note `back`/`forward`/`go` 在无导航的引擎里更新历史游标并派发 `popstate` / `back`/`forward`/`go` update the history cursor and dispatch popstate in this navigation-less engine
 */
static void install_history_storage(HpeJs *js, JsObj *win)
{
    JsObj *hist = js_object_new(js);
    JsValue local = make_storage(js, 0);
    JsValue session = make_storage(js, 1);

    /* The document that is loading is itself a history entry, so `length`
     * starts at 1, as in every browser. */
    if (g_history.count == 0)
        g_history.count = 1;
    g_history.index = g_history.count;

    hist->class_name = "History";
    set_prop(js, hist, "length", js_num((double)g_history.count));
    set_prop(js, hist, "state", js_null());
    set_prop(js, hist, "scrollRestoration", js_string(js, "auto"));
    set_prop(js, hist, "pushState", nat(js, history_push, NULL));
    set_prop(js, hist, "replaceState", nat(js, history_push, (void *)(size_t)1));
    set_prop(js, hist, "back", nat(js, history_nav, (void *)(intptr_t)0));
    set_prop(js, hist, "forward", nat(js, history_nav, (void *)(intptr_t)1));
    set_prop(js, hist, "go", nat(js, history_nav, (void *)(intptr_t)2));

    g_history_obj = hist;
    set_prop(js, win, "history", js_objval(hist));
    set_prop(js, win, "localStorage", local);
    set_prop(js, win, "sessionStorage", session);
    js_obj_set(js, js->global_obj, "history", js_objval(hist));
    js_obj_set(js, js->global_obj, "localStorage", local);
    js_obj_set(js, js->global_obj, "sessionStorage", session);
}

/**
 * @brief 把长度值格式化成 CSS 文本 / Format a length value as CSS text
 *
 * @param[in]     l 长度值 / The length value
 * @param[out]    out 目标缓冲 / Destination buffer
 * @param[in]     n `out` 的容量 / Capacity of `out`
 *
 * @note `auto` 直接输出关键字，`%` 带百分号，其余按 `px` / `auto` prints the keyword, `%` keeps the percent sign, everything else is `px`
 */
static void len_to_css(HpeLength l, char *out, size_t n)
{
    switch (l.unit) {
    case HPE_LEN_AUTO:
        snprintf(out, n, "auto");
        break;
    case HPE_LEN_PCT:
        snprintf(out, n, "%g%%", (double)l.value);
        break;
    case HPE_LEN_EM:
        snprintf(out, n, "%gem", (double)l.value);
        break;
    case HPE_LEN_REM:
        snprintf(out, n, "%grem", (double)l.value);
        break;
    case HPE_LEN_VW:
        snprintf(out, n, "%gvw", (double)l.value);
        break;
    case HPE_LEN_VH:
        snprintf(out, n, "%gvh", (double)l.value);
        break;
    default:
        snprintf(out, n, "%gpx", (double)l.value);
        break;
    }
}

/* Colour / length / keyword computed-style readers, keyed by CSS property name.
 * The style comes from the box the layout pass resolved for the element. */

/**
 * @brief 把 `HpeDisplay` 枚举还原成 `display` 关键字 / Map an `HpeDisplay` enum back to its `display` keyword
 *
 * @param[in]     d `HpeDisplay` 枚举值 / The `HpeDisplay` enum value
 *
 * @return 对应的 CSS 关键字；越界时返回 `block` / The matching CSS keyword, or `block` when out of range
 *
 * @note 按枚举序号索引，顺序须与 `src/css/hpe_css.h` 保持一致（`HPE_DISPLAY_BLOCK` 为 1 而非 0）/ Indexed by enum order, which must track `src/css/hpe_css.h` (`HPE_DISPLAY_BLOCK` is 1, not 0)
 *
 * @see position_css contain_css will_change_css
 */
static const char *display_css(int d)
{
    static const char *names[] = {"inline",       "block",        "none",
                                  "inline-block", "flex",         "grid",
                                  "table",        "table-row",    "table-cell",
                                  "table-row-group", "table-caption", "flow-root"};
    return (d >= 0 && d < (int)(sizeof(names) / sizeof(names[0]))) ? names[d] : "block";
}

/**
 * @brief 把 `HpePosition` 枚举还原成 `position` 关键字 / Map an `HpePosition` enum back to its `position` keyword
 *
 * @param[in]     p `HpePosition` 枚举值 / The `HpePosition` enum value
 *
 * @return 对应的 CSS 关键字；未列举时返回 `static` / The matching CSS keyword, or `static` for anything else
 *
 * @note 关键字集合无法按数组下标映射，故用分支给出 / A keyword set cannot be indexed by array slot, so branches are used
 *
 * @see display_css
 */
static const char *position_css(HpePosition p)
{
    switch (p) {
    case HPE_POS_RELATIVE:
        return "relative";
    case HPE_POS_ABSOLUTE:
        return "absolute";
    case HPE_POS_FIXED:
        return "fixed";
    case HPE_POS_STICKY:
        return "sticky";
    default:
        return "static";
    }
}

/**
 * @brief 把 `contain` 位掩码还原成关键字 / Map a `contain` bit mask back to a keyword
 *
 * @param[in]     mask `contain` 位掩码 / The `contain` bit mask
 *
 * @return 首个命中的关键字；`mask` 为 0 时返回 `none` / The first keyword that hits, or `none` when `mask` is 0
 *
 * @note 顺序镜像 `src/css/hpe_css.h`；简写形式取首个命中的位即可满足页面读取的计算值 / The order mirrors `src/css/hpe_css.h`; taking the first bit present is enough for the computed value a page can read
 */
static const char *contain_css(int mask)
{
    if (mask == 0)
        return "none";
    if (mask & HPE_CONTAIN_SIZE)
        return "size";
    if (mask & HPE_CONTAIN_LAYOUT)
        return "layout";
    if (mask & HPE_CONTAIN_PAINT)
        return "paint";
    if (mask & HPE_CONTAIN_STYLE)
        return "style";
    return "none";
}

/**
 * @brief 把 `will-change` 位掩码还原成关键字 / Map a `will-change` bit mask back to a keyword
 *
 * @param[in]     mask `will-change` 位掩码 / The `will-change` bit mask
 *
 * @return 首个命中的关键字；`mask` 为 0 时返回初始值 `auto` / The first keyword that hits, or the initial `auto` when `mask` is 0
 *
 * @see contain_css
 */
static const char *will_change_css(int mask)
{
    if (mask & HPE_WILL_TRANSFORM)
        return "transform";
    if (mask & HPE_WILL_OPACITY)
        return "opacity";
    if (mask & HPE_WILL_SCROLL_POSITION)
        return "scroll-position";
    if (mask & HPE_WILL_CONTENTS)
        return "contents";
    return "auto";
}

/**
 * @brief 把一层背景图像写成 CSS 文本 / Render one background image layer as CSS text
 *
 * @param[in]     bg 背景图层 / Background layer
 * @param[in,out] out 目标缓冲 / Destination buffer
 * @param[in]     n `out` 的容量 / Capacity of `out`
 *
 * @note 渐变按 `kind` 给出函数名与色标个数，`url()` 给出原始参数 / Gradients report
 *       their function name and stop count, `url()` reports its raw argument
 *
 * @see background_image_css
 */
static void bg_layer_css(const HpeBackground *bg, char *out, size_t n)
{
    if (bg->kind == HPE_BG_URL)
        snprintf(out, n, "url(\"%s\")", bg->url);
    else if (bg->kind == HPE_BG_LINEAR_GRADIENT)
        snprintf(out, n, "linear-gradient(%d stops)", bg->stop_count);
    else if (bg->kind == HPE_BG_RADIAL_GRADIENT)
        snprintf(out, n, "radial-gradient(%d stops)", bg->stop_count);
    else if (bg->kind == HPE_BG_CONIC_GRADIENT)
        snprintf(out, n, "conic-gradient(%d stops)", bg->stop_count);
    else
        snprintf(out, n, "none");
}

/**
 * @brief 取关键字类属性的计算值 / Read a keyword-valued computed property
 *
 * @param[in]     s  已解算样式 / The resolved style
 * @param[in]     prop CSS 属性名 / CSS property name
 * @param[out]    out 目标缓冲 / Destination buffer
 * @param[in]     n `out` 的容量 / Capacity of `out`
 *
 * @return 识别并写入返回 1，未识别返回 0 / 1 when written, 0 for an unknown property
 *
 * @note 这些属性的值都是有限关键字集合，与尺寸/颜色类属性的数值格式化分开处理
 *       / These properties take a bounded keyword set, so they are kept apart from
 *       the numeric formatting used by sizes and colours.
 */
static int computed_keyword_value(const HpeStyle *s, const char *prop, char *out, size_t n)
{
    if (!strcmp(prop, "display"))
        snprintf(out, n, "%s", display_css((int)s->display));
    else if (!strcmp(prop, "position"))
        snprintf(out, n, "%s", position_css(s->position));
    else if (!strcmp(prop, "background-image") || !strcmp(prop, "background")) {
        /* the first layer, then any stacked layers after a top-level comma */
        size_t used = 0;
        int i = 0;
        bg_layer_css(&s->background_image, out, n);
        used = strlen(out);
        for (i = 0; i < s->bg_layer_count && i < (int)(sizeof(s->bg_layers) / sizeof(s->bg_layers[0])); i++) {
            char one[96] = {0};
            bg_layer_css(&s->bg_layers[i].image, one, sizeof(one));
            if (used + strlen(one) + 3 >= n)
                break;
            out[used++] = ',';
            out[used++] = ' ';
            snprintf(out + used, n - used, "%s", one);
            used += strlen(one);
        }
    } else if (!strcmp(prop, "contain"))
        snprintf(out, n, "%s", contain_css(s->contain));
    else if (!strcmp(prop, "isolation"))
        snprintf(out, n, "%s", s->isolate ? "isolate" : "auto");
    else if (!strcmp(prop, "will-change"))
        snprintf(out, n, "%s", will_change_css(s->will_change));
    else
        return 0;
    return 1;
}

/**
 * @brief 把 outline-style 枚举写成 CSS 关键字 / Render an outline style as CSS text
 *
 * @param[in] style 枚举值 / Enum value
 *
 * @return 关键字 / The CSS keyword
 */
static const char *v35_outline_style_css(int style)
{
    if (style == HPE_OUTLINE_SOLID)
        return "solid";
    if (style == HPE_OUTLINE_DASHED)
        return "dashed";
    if (style == HPE_OUTLINE_DOTTED)
        return "dotted";
    if (style == HPE_OUTLINE_DOUBLE)
        return "double";
    return "none";
}

/**
 * @brief 把混合模式写成 CSS 关键字 / Render a blend mode as CSS text
 *
 * @param[in] mode 枚举值 / Enum value
 *
 * @return 关键字 / The CSS keyword
 */
static const char *v35_blend_css(int mode)
{
    static const char *names[] = {
        "normal", "multiply", "screen", "overlay", "darken", "lighten",
        "color-dodge", "color-burn", "hard-light", "soft-light",
        "difference", "exclusion", "hue", "saturation", "color", "luminosity"
    };
    if (mode < 0 || mode >= (int)(sizeof(names) / sizeof(names[0])))
        return "normal";
    return names[mode];
}

/**
 * @brief 读取 v0.35 新增属性的计算值 / Read computed values of the v0.35 properties
 *
 * @param[in] s 计算样式 / Computed style
 * @param[in] prop CSS 属性名 / CSS property name
 * @param[out] out 目标缓冲 / Destination buffer
 * @param[in] n 容量 / Capacity
 *
 * @return 识别返回 1 / 1 when recognised
 */
static int computed_v35_value(const HpeStyle *s, const char *prop, char *out, size_t n)
{
    if (!strcmp(prop, "outline-width"))
        snprintf(out, n, "%gpx", (double)s->outline.width);
    else if (!strcmp(prop, "outline-style"))
        snprintf(out, n, "%s", v35_outline_style_css(s->outline.style));
    else if (!strcmp(prop, "outline-color"))
        snprintf(out, n, "rgb(%d, %d, %d)", s->outline.color.r, s->outline.color.g, s->outline.color.b);
    else if (!strcmp(prop, "outline-offset"))
        snprintf(out, n, "%gpx", (double)s->outline.offset);
    else if (!strcmp(prop, "mix-blend-mode"))
        snprintf(out, n, "%s", v35_blend_css(s->blend_mode));
    else if (!strcmp(prop, "column-count"))
        snprintf(out, n, "%d", s->columns.count);
    else if (!strcmp(prop, "column-gap"))
        snprintf(out, n, "%gpx", (double)(s->set3 & HPE_PROP3_COLUMNS ? s->columns.gap : s->gap));
    else if (!strcmp(prop, "clip-path"))
        snprintf(out, n, "%s", s->clip_path.kind == 2 ? "circle(50% at 50% 50%)" : "none");
    else if (!strcmp(prop, "filter"))
        snprintf(out, n, "%s", s->filter.count > 0 ? "brightness(0.5)" : "none");
    else
        return 0;
    return 1;
}

/**
 * @brief 取盒尺寸类的计算值 / Read a box-metric computed value
 *
 * @param[in,out] box 已排版的盒 / The laid-out box
 * @param[in]     prop CSS 属性名 / CSS property name
 * @param[out]    out 目标缓冲 / Destination buffer
 * @param[in]     n `out` 的容量 / Capacity of `out`
 *
 * @return 识别并写入返回 1 / 1 when written
 *
 * @note 数值型属性（尺寸、颜色、字号、透明度）以及方向性的长度属性都在此处理 / Numeric properties (sizes, colours, font metrics, opacity) and the directional length properties are handled here
 */
static int computed_box_value(HpeBox *box, const char *prop, char *out, size_t n)
{
    HpeStyle *s = &box->style;
    static const struct {
        const char *name;
        int which; /* 0 = margin, 1 = padding */
    } sides[] = {
        {"margin-top", 0}, {"margin-right", 0}, {"margin-bottom", 0}, {"margin-left", 0},
        {"padding-top", 1}, {"padding-right", 1}, {"padding-bottom", 1}, {"padding-left", 1},
    };
    size_t i = 0;
    if (computed_v35_value(s, prop, out, n))
        return 1;
    if (computed_keyword_value(s, prop, out, n))
        return 1;
    if (!strcmp(prop, "width")) {
        snprintf(out, n, "%gpx", (double)box->content_box.w);
    } else if (!strcmp(prop, "height")) {
        snprintf(out, n, "%gpx", (double)box->content_box.h);
    } else if (!strcmp(prop, "color")) {
        snprintf(out, n, "rgb(%d, %d, %d)", s->color.r, s->color.g, s->color.b);
    } else if (!strcmp(prop, "background-color")) {
        snprintf(out, n, "rgba(%d, %d, %d, %g)", s->background.r, s->background.g,
                 s->background.b, (double)s->background.a / HPE_CHANNEL_MAXF);
    } else if (!strcmp(prop, "font-size")) {
        snprintf(out, n, "%gpx", (double)s->font_size);
    } else if (!strcmp(prop, "font-weight")) {
        snprintf(out, n, "%d", s->font_weight);
    } else if (!strcmp(prop, "opacity")) {
        snprintf(out, n, "%g", (double)s->opacity);
    } else if (!strcmp(prop, "border-radius")) {
        snprintf(out, n, "%gpx", (double)s->border_radius);
    } else if (!strncmp(prop, "border-", 7) && strstr(prop, "width")) {
        snprintf(out, n, "%gpx", (double)s->border_w[0]);
    } else {
        for (i = 0; i < sizeof(sides) / sizeof(sides[0]); i++) {
            if (!strcmp(prop, sides[i].name)) {
                HpeLength l = sides[i].which ? s->padding[i % 4] : s->margin[i % 4];
                len_to_css(l, out, n);
                return 1;
            }
        }
        return 0;
    }
    return 1;
}

/**
 * @brief 取一个属性的计算值文本 / Read the computed value of one property as text
 *
 * @param[in,out] node DOM 元素 / DOM element
 * @param[in]     prop CSS 属性名（小写，连字符）/ CSS property name (lowercase, hyphenated)
 * @param[out]    out 目标缓冲 / Destination buffer
 * @param[in]     n `out` 的容量 / Capacity of `out`
 *
 * @return 识别并写入返回 1，未识别返回 0 / 1 when written, 0 when the property is unknown
 *
 * @note 优先读盒上已解算的样式，无盒时回退到内联样式 / Reads the laid-out box style first, falling back to the inline style without a box
 *
 * @see computed_box_value
 */
static int computed_value(HpeDomNode *node, const char *prop, char *out, size_t n)
{
    HpeBox *box = (HpeBox *)node->box;
    if (prop[0] == '-' && prop[1] == '-' && box)
        return hpe_css_style_custom_value(&box->style, prop, out, n);
    if (!box)
        return hpe_css_inline_get(node, prop, out, n);
    return computed_box_value(box, prop, out, n);
}

/* defined just below; declared here so the computed-style host can bind it */
static JsValue computed_get_property_value(HpeJs *js, JsValue thisv, JsValue *args, int argc,
                                           void *ud);

/**
 * @brief 计算样式宿主的属性读取虚函数 / Property-get virtual for the computed-style host
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     target 元素节点指针 / The element node
 * @param[in]     prop 属性名（可为 camelCase）/ Property name, possibly camelCase
 * @param[out]    out 接收读取结果的值 / Receives the read value
 *
 * @return 总是返回 1 / Always returns 1
 *
 * @note camelCase 先规范成 CSS 名再查；未知属性返回空串 / camelCase is normalised to the CSS name first; unknown properties give the empty string
 */
static int computed_vt_get(HpeJs *js, void *target, const char *prop, JsValue *out)
{
    HpeDomNode *node = (HpeDomNode *)target;
    char name[64] = {0};
    char val[96] = {0};
    if (node && !strcmp(prop, "getPropertyValue")) {
        *out = js_objval(js_native_new(js, computed_get_property_value, node));
        return 1;
    }
    if (node && !strcmp(prop, "item")) {
        *out = js_objval(js_native_new(js, computed_get_property_value, node));
        return 1;
    }
    if (node && (!strcmp(prop, "setProperty") || !strcmp(prop, "removeProperty"))) {
        *out = js_objval(js_native_new(js, native_noop, NULL));
        return 1;
    }
    if (node) {
        css_name_from_js(prop, name, sizeof(name));
        if (computed_value(node, name, val, sizeof(val))) {
            *out = js_string(js, val);
            return 1;
        }
    }
    *out = js_string(js, "");
    return 1;
}

static const HpeJsHostVt g_computed_vt = {computed_vt_get, NULL};

/**
 * @brief `getComputedStyle` 的 `getPropertyValue` 实现 / `getPropertyValue` on a computed-style object
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this（未使用）/ The `this` value (unused)
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 元素节点 / The element node
 *
 * @return 该属性的计算值文本 / The computed value text
 */
static JsValue computed_get_property_value(HpeJs *js, JsValue thisv, JsValue *args, int argc,
                                           void *ud)
{
    HpeDomNode *node = (HpeDomNode *)ud;
    const char *prop = argc > 0 ? js_to_string(js, args[0]) : "";
    char name[64] = {0};
    char val[96] = {0};
    HPE_UNUSED(thisv);
    ensure_layout();
    css_name_from_js(prop, name, sizeof(name));
    if (node && computed_value(node, name, val, sizeof(val)))
        return js_string(js, val);
    return js_string(js, "");
}

/**
 * @brief `window.getComputedStyle(el)` 的实现 / Implementation of `window.getComputedStyle(el)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this（未使用）/ The `this` value (unused)
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ Opaque user data (unused)
 *
 * @return 绑定该元素的计算样式宿主 / A computed-style host bound to the element
 *
 * @note 属性读取直接反映布局时解算的样式；未知元素返回空宿主 / Property reads reflect the styles the layout pass resolved; an unknown element yields an empty host
 */
static JsValue dom_get_computed_style(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeDomNode *node = argc > 0 ? arg_node(args[0]) : NULL;
    JsValue host = {0};
    HPE_UNUSED(thisv);
    HPE_UNUSED(ud);
    ensure_layout();
    host = js_make_host(js, node, HPE_HOST_COMPUTED, &g_computed_vt);
    js_set_prop(js, NULL, host, "getPropertyValue",
                js_objval(js_native_new(js, computed_get_property_value, node)), 0);
    return host;
}

/**
 * @brief `requestAnimationFrame` 的空实现 / Empty implementation of `requestAnimationFrame`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据 / Opaque user data passed through to the host
 *
 * @return 句柄 0 / The handle 0
 *
 * @note 回调不会被调度 / The callback is never scheduled
 */
static JsValue dom_raf(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HPE_UNUSED(thisv);
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    HPE_UNUSED(ud);
    return js_num(0.0);
}

/**
 * @brief 往对象上设置一个属性 / Set one property on an object
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] o 目标对象 / Target object
 * @param[in]     k 属性键 / Property key
 * @param[in]     v 属性值 / Property value
 *
 * @note `js_obj_set` 的薄封装 / A thin wrapper over `js_obj_set`
 */
static void set_prop(HpeJs *js, JsObj *o, const char *k, JsValue v)
{
    js_obj_set(js, o, k, v);
}

/**
 * @brief 把原生函数指针包成 JS 函数值 / Wrap a native function pointer as a JS function value
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     fn 原生函数指针 / Native function pointer
 * @param[in,out] ud 宿主回调透传的用户数据 / Opaque user data passed through to the host
 *
 * @return 包好的函数值 / The wrapped function value
 */
static JsValue nat(HpeJs *js, JsNativeFn fn, void *ud)
{
    return js_objval(js_native_new(js, fn, ud));
}

/**
 * @brief 把 window 的方法同时挂到裸全局，并镜像核心对象 / Expose window methods as bare globals too, and mirror the core objects
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] win `window` 宿主对象 / The `window` host object
 *
 * @note 浏览器里 `getComputedStyle(...)` 这类调用不需要 `window.` 前缀；反过来
 *       `window.console` / `window.performance` 也必须与裸全局是同一个对象。
 *       Calls such as `getComputedStyle(...)` need no `window.` prefix; conversely
 *       `window.console` and `window.performance` must name the same objects as the bare globals.
 *
 * @see install_window_builtins
 */
static void install_window_globals(HpeJs *js, JsObj *win)
{
    static const struct {
        const char *name;
        int kind; /* 0 = fixed fn, 1 = raf, 2 = scrollTo, 3 = scrollBy */
    } globals[] = {
        {"getComputedStyle", 0}, {"requestAnimationFrame", 1}, {"cancelAnimationFrame", 0},
        {"scrollTo", 2},         {"scrollBy", 3},              {"alert", 0},
        {"matchMedia", 0},
    };
    size_t i = 0;
    for (i = 0; i < sizeof(globals) / sizeof(globals[0]); i++) {
        JsNativeFn fn = {0};
        void *ud = NULL;
        JsValue v = {0};
        if (globals[i].kind == 1)
            fn = dom_raf;
        else if (globals[i].kind == 2 || globals[i].kind == 3) {
            fn = dom_scroll_xy;
            ud = (void *)(intptr_t)(globals[i].kind - 2); /* scrollTo=0, scrollBy=1 */
        } else if (!strcmp(globals[i].name, "getComputedStyle"))
            fn = dom_get_computed_style;
        else
            fn = native_noop;
        v = nat(js, fn, ud);
        set_prop(js, win, globals[i].name, v);
        js_obj_set(js, js->global_obj, globals[i].name, v);
    }
    /* the core installs these before the DOM bridge runs, so mirror them */
    set_prop(js, win, "console", js_obj_get(js, js->global_obj, "console"));
    set_prop(js, win, "performance", js_obj_get(js, js->global_obj, "performance"));
}

/**
 * @brief 安装 `NodeFilter` 常量对象 / Install the `NodeFilter` constants object
 *
 * @param[in,out] js  JS 运行时上下文 / JS runtime context
 * @param[in,out] win `window` 宿主对象 / The `window` host object
 *
 * @note 常量对象同时挂到 `window` 与全局对象，裸标识符与 `window.NodeFilter` 都可用 / The constants object is attached to both `window` and the global object, so bare identifiers and `window.NodeFilter` both work
 *
 * @see hpe_js_node_filter_object
 */
static void install_node_filter(HpeJs *js, JsObj *win)
{
    JsValue nf = hpe_js_node_filter_object(js);
    set_prop(js, win, "NodeFilter", nf);
    js_obj_set(js, js->global_obj, "NodeFilter", nf);
}

/**
 * @brief 填充 `location` 对象的属性与方法 / Populate the `location` object's properties and methods
 *
 * @param[in,out] js  JS 运行时上下文 / JS runtime context
 * @param[in,out] loc 空的 location 对象 / The empty location object
 *
 * @note 引擎无导航能力，`reload`/`replace`/`assign` 均为空实现 / The engine cannot
 *       navigate, so `reload`, `replace` and `assign` are no-ops
 */
static void install_location_props(HpeJs *js, JsObj *loc)
{
    set_prop(js, loc, "protocol", js_string(js, "file:"));
    set_prop(js, loc, "host", js_string(js, ""));
    set_prop(js, loc, "hostname", js_string(js, ""));
    set_prop(js, loc, "port", js_string(js, ""));
    set_prop(js, loc, "pathname", js_string(js, ""));
    set_prop(js, loc, "href", js_string(js, "file:"));
    set_prop(js, loc, "search", js_string(js, ""));
    js_obj_set_accessor(js, loc, "hash", nat(js, loc_hash_get, NULL),
                        nat(js, loc_hash_set, NULL));
    js_obj_set(js, loc, "_hash", js_string(js, ""));
    set_prop(js, loc, "reload", nat(js, native_noop, NULL));
    set_prop(js, loc, "replace", nat(js, native_noop, NULL));
    set_prop(js, loc, "assign", nat(js, native_noop, NULL));
    set_prop(js, loc, "toString", nat(js, loc_toString, NULL));
}

/**
 * @brief 填充 `navigator` 对象的属性 / Populate the `navigator` object's properties
 *
 * @param[in,out] js  JS 运行时上下文 / JS runtime context
 * @param[in,out] nav 空的 navigator 对象 / The empty navigator object
 */
static void install_navigator_props(HpeJs *js, JsObj *nav)
{
    set_prop(js, nav, "userAgent", js_string(js, "Hope/1.0 (local)"));
    set_prop(js, nav, "platform", js_string(js, "local"));
    set_prop(js, nav, "language", js_string(js, "zh-CN"));
}

/**
 * @brief 注册 location/navigator/window 等浏览器全局对象 / Register browser globals such as `location`, `navigator` and `window`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] document 文档根节点 / Document root node
 *
 * @note 引擎无网络也无导航，所有网络类方法都是空实现；只让检测这些对象的页面脚本继续运行 / The engine has no network or navigation, so network-ish methods are no-ops; this only keeps scripts that probe them running
 *
 * @see hpe_js_dom_install, set_prop, nat
 */
static void install_window_builtins(HpeJs *js, HpeDomNode *document)
{
    /* 按浏览器规范 `window === globalThis`：window 内建直接装在词法全局对象上，
     * `window` / `self` 属性自引用；独立 window 对象会让全局垫片写到词法环境外。
     * Per the browser spec `window === globalThis`: window builtins are installed
     * on the lexical global object itself, with `window` / `self` self-referencing;
     * a separate window object would divert global shims outside the lexical scope. */
    JsObj *win = js->global_obj;
    JsObj *loc = js_object_new(js);
    JsObj *nav = js_object_new(js);

    install_location_props(js, loc);
    install_navigator_props(js, nav);

    set_prop(js, win, "innerWidth", js_num(0.0));
    set_prop(js, win, "innerHeight", js_num(0.0));
    set_prop(js, win, "devicePixelRatio", js_num(1.0));
    /* 滚动偏移用访问器实时读取引擎状态 / Scroll offsets use accessors to read live engine state */
    js_obj_set_accessor(js, win, "pageXOffset", nat(js, dom_scroll_offset, (void *)(intptr_t)0), js_undef());
    js_obj_set_accessor(js, win, "pageYOffset", nat(js, dom_scroll_offset, (void *)(intptr_t)1), js_undef());
    js_obj_set_accessor(js, win, "scrollX", nat(js, dom_scroll_offset, (void *)(intptr_t)0), js_undef());
    js_obj_set_accessor(js, win, "scrollY", nat(js, dom_scroll_offset, (void *)(intptr_t)1), js_undef());
    set_prop(js, win, "location", js_objval(loc));
    set_prop(js, win, "navigator", js_objval(nav));
    /* window listeners share the document node so scroll/navigation events reach them */
    set_prop(js, win, "addEventListener", nat(js, win_add_listener, document));
    set_prop(js, win, "removeEventListener", nat(js, win_remove_listener, document));

    install_history_storage(js, win);

    js_obj_set(js, js->global_obj, "location", js_objval(loc));
    js_obj_set(js, js->global_obj, "navigator", js_objval(nav));
    js_obj_set(js, js->global_obj, "customElements", hpe_custom_registry(js));
    js_obj_set(js, js->global_obj, "FormData", hpe_js_formdata_ctor(js));
    js_obj_set(js, js->global_obj, "window", js_objval(win));
    js_obj_set(js, js->global_obj, "self", js_objval(win));
    install_event_constructors(js);
    install_node_filter(js, win);
    install_window_globals(js, win);
}

/**
 * @brief 安装 DOM 绑定、浏览器全局、定时器与 MutationObserver / Install the DOM bridge, browser globals, timers and the MutationObserver
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] document 文档根节点 / Document root node
 *
 * @note 把 `document` 注册为全局宿主，随后依次安装 window 内建、定时器与变更通知 / `document` is registered as a global host, then window builtins, timers and change notification are installed
 *
 * @see install_window_builtins
 */
void hpe_js_dom_install(HpeJs *js, HpeDomNode *document)
{
    /* the document tree roots the DOM listener chains for the GC */
    js->dom_document = document;
    hpe_js_set_global_host(js, "document", document, HPE_HOST_DOCUMENT, &g_document_vt);
    install_window_builtins(js, document);
    hpe_js_timers_install(js);
    /* DOM change notification: the sink forwards mutations to any observer */
    hpe_js_mutation_install(js);
    hpe_js_mutation_install_ctor(js);
    hpe_js_sel_install(js);
    hpe_js_observer_install(js);
}

/**
 * @brief 注册焦点变化回调 / Register the focus-change callback
 *
 * @param[in,out] js JS 运行时上下文（未使用）/ JS runtime context (unused)
 * @param[in]     fn 回调 / The callback
 * @param[in,out] ud 用户数据 / User data
 *
 * @see hpe_js_dom_active_element
 */
void hpe_js_dom_set_focus_hook(HpeJs *js, void (*fn)(void *ud, HpeDomNode *node), void *ud)
{
    HPE_UNUSED(js);
    g_focus_hook = fn;
    g_focus_hook_ud = ud;
}

/**
 * @brief 注册表单语义回调（`form.submit()` / `form.reset()` 的引擎侧行为）/ Register the form-semantics callback (the engine side of `form.submit()` / `form.reset()`)
 *
 * @param[in,out] fn 回调；`kind` 为 0（`submit` 绕过事件直接跳转 `action`）或 1（`reset` 恢复默认值）/ The callback; `kind` is 0 (`submit`: navigate to `action` bypassing events) or 1 (`reset`: restore the defaults)
 * @param[in,out] ud 用户数据 / User data
 */
void hpe_js_dom_set_form_hook(void (*fn)(void *ud, HpeDomNode *form, int kind), void *ud)
{
    g_form_hook = fn;
    g_form_hook_ud = ud;
}

/**
 * @brief 注册 `<dialog>` 语义回调（show/showModal/close 的引擎侧行为）/ Register the `<dialog>` semantics callback
 *
 * @param[in,out] fn 回调；`kind` 为 0（show）、1（showModal）或 2（close）/ The callback; `kind` is 0 (show), 1 (showModal) or 2 (close)
 * @param[in,out] ud 用户数据 / User data
 */
void hpe_js_dom_set_dialog_hook(void (*fn)(void *ud, HpeDomNode *dialog, int kind), void *ud)
{
    g_dialog_hook = fn;
    g_dialog_hook_ud = ud;
}

/**
 * @brief 注册滚动操作回调 / Register the scroll-operation callback
 *
 * @param[in,out] fn 回调；node 为 `NULL` 表示文档，否则为目标元素 / Callback; a `NULL` node means the document, otherwise the target element
 * @param[in,out] ud 用户数据 / User data
 *
 * @note kind: 0 = scrollTo(x,y)，1 = scrollBy(x,y)，2 = scrollIntoView(element)，3 = element.scrollTop=y，4 = element.scrollLeft=x / See the listed kinds
 */
void hpe_js_dom_set_scroll_hook(void (*fn)(void *ud, HpeDomNode *node, int kind, float x, float y),
                                void *ud)
{
    g_scroll_hook = fn;
    g_scroll_hook_ud = ud;
}

/**
 * @brief 注册校验报告回调 / Register the validity-report callback
 *
 * @param[in,out] fn 回调；node 为未通过约束的控件，msg 为 validationMessage 文本 / Callback; node is the failed control, msg its validationMessage
 * @param[in,out] ud 用户数据 / User data
 *
 * @note `reportValidity()` 约束未通过时调用一次，引擎据此绘制校验气泡 / Called once when `reportValidity()` fails its constraints; the engine paints the validation bubble from it
 */
void hpe_js_dom_set_validity_hook(void (*fn)(void *ud, HpeDomNode *node, const char *msg),
                                  void *ud)
{
    g_validity_hook = fn;
    g_validity_hook_ud = ud;
}

/**
 * @brief 注册滚动偏移读取回调 / Register the scroll-offset getter
 *
 * @param[in,out] fn 回调；axis 0 = 横向、1 = 纵向，node 为 `NULL` 表示文档 / Callback; axis 0 = x, 1 = y, and a `NULL` node means the document
 * @param[in,out] ud 用户数据 / User data
 */
void hpe_js_dom_set_scroll_getter(float (*fn)(void *ud, HpeDomNode *node, int axis), void *ud)
{
    g_scroll_getter = fn;
    g_scroll_getter_ud = ud;
}

/**
 * @brief 注册 `document.write` 回调 / Register the `document.write` callback
 *
 * @param[in,out] fn 回调，接收待写入的 HTML 文本 / Callback receiving the HTML text to write
 * @param[in,out] ud 用户数据 / User data
 */
void hpe_js_dom_set_write_hook(void (*fn)(void *ud, const char *text), void *ud)
{
    g_write_hook = fn;
    g_write_hook_ud = ud;
}

/**
 * @brief 注册 Fullscreen 状态回调 / Register the Fullscreen state callback
 *
 * @param[in]     fn 回调；kind 0 = 进入全屏、1 = 退出全屏 / Callback; kind 0 = enter, 1 = exit
 * @param[in,out] ud 用户数据 / User data
 *
 * @see dm_request_fullscreen dm_exit_fullscreen
 */
void hpe_js_dom_set_fullscreen_hook(void (*fn)(void *ud, HpeDomNode *node, int kind), void *ud)
{
    g_fullscreen_hook = fn;
    g_fullscreen_hook_ud = ud;
}

/**
 * @brief 注册“立即排版”回调 / Register the layout-now callback
 *
 * @param[in,out] js JS 运行时上下文（未使用）/ JS runtime context (unused)
 * @param[in]     fn 回调 / The callback
 * @param[in,out] ud 用户数据 / User data
 *
 * @see ensure_layout
 */
void hpe_js_dom_set_layout_hook(HpeJs *js, void (*fn)(void *ud), void *ud)
{
    HPE_UNUSED(js);
    g_layout_hook = fn;
    g_layout_hook_ud = ud;
}

/**
 * @brief 注册视口查询回调 / Register the viewport-query callback
 *
 * @param[in,out] js JS 运行时上下文（未使用）/ JS runtime context (unused)
 * @param[in]     fn 回调 / The callback
 * @param[in,out] ud 用户数据 / User data
 *
 * @see read_viewport
 */
void hpe_js_dom_set_viewport_hook(HpeJs *js,
                                  void (*fn)(void *ud, float *w, float *h, float *sx, float *sy),
                                  void *ud)
{
    HPE_UNUSED(js);
    g_viewport_hook = fn;
    g_viewport_hook_ud = ud;
}

/**
 * @brief 查询当前拥有 `:focus` 的元素 / Query the element that currently owns `:focus`
 *
 * @param[in,out] js JS 运行时上下文（未使用）/ JS runtime context (unused)
 *
 * @return 焦点元素，无焦点时返回 `NULL` / The focused element, or `NULL` when nothing is focused
 *
 * @see hpe_js_dom_set_focus_hook
 */
HpeDomNode *hpe_js_dom_active_element(HpeJs *js)
{
    HPE_UNUSED(js);
    return g_active_element;
}
