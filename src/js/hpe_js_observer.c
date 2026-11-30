/* Hope UI Engine - JavaScript ResizeObserver / IntersectionObserver bridge (v0.28) */
#include "js/hpe_js_observer.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "dom/hpe_dom.h"
#include "js/hpe_js_dom.h"
#include "js/hpe_js_internal.h"

/** 一个被观察目标及其上次快照 / One observed target and its last reported snapshot */
typedef struct ObsEntry {
    HpeDomNode *target;
    float x, y, w, h;
    float ratio;
    int intersecting;
    int primed;   /* 1 once the initial report has been delivered */
    int changed;  /* set by the scan, consumed by delivery */
    struct ObsEntry *next;
} ObsEntry;

/** 一个观察者实例 / One observer instance */
typedef struct Observer {
    JsValue callback;
    JsValue self_obj;
    int kind;      /* 0 = ResizeObserver, 1 = IntersectionObserver */
    float threshold;
    ObsEntry *head;
    int disconnected;
    struct Observer *next;
} Observer;

/** 解释器级观察者链表 / Interpreter-wide observer list */
typedef struct {
    Observer *head;
} ObsState;

/** 防止回调里再次触发帧泵 / Guard against a callback re-entering the frame pump */
static int g_pumping = 0;

/**
 * @brief 取（按需创建）解释器级观察者状态 / Get, creating on demand, the interpreter's observer state
 *
 * @param[in,out] js     JS 运行时上下文 / JS runtime context
 * @param[in]     create 1 表示缺失时创建 / 1 to create the state when absent
 *
 * @return 状态块；`js` 为空或不允许创建且尚未创建时返回 `NULL` / The state block, or `NULL` for a null `js` or when creation is not allowed
 *
 * @note 状态与条目均从 JS arena 分配，随上下文整体释放 / The state and its entries come from the JS arena and are released with the context
 */
static ObsState *obs_state(HpeJs *js, int create)
{
    ObsState *st = NULL;
    if (!js)
        return NULL;
    if (!js->observer_state && create) {
        st = (ObsState *)hpe_js_alloc(js, sizeof(ObsState));
        memset(st, 0, sizeof(*st));
        js->observer_state = st;
    }
    return (ObsState *)js->observer_state;
}

/**
 * @brief 计算元素矩形与视口的相交比例 / Compute the intersection ratio of an element rect with the viewport
 *
 * @param[in]  x  元素左边界 / Element left edge
 * @param[in]  y  元素上边界 / Element top edge
 * @param[in]  w  元素宽度 / Element width
 * @param[in]  h  元素高度 / Element height
 * @param[in]  vw 视口宽度 / Viewport width
 * @param[in]  vh 视口高度 / Viewport height
 * @param[out] hit 收到 1 表示矩形与视口有交集 / Set to 1 when the rect overlaps the viewport
 *
 * @return 相交面积占元素面积的比例 / The overlapping fraction of the element's area
 *
 * @note root 固定为视口；不支持自定义 root / rootMargin / The root is always the viewport; custom root and rootMargin are unsupported
 */
static float ratio_of(float x, float y, float w, float h, float vw, float vh, int *hit)
{
    float ix0 = x > 0.0f ? x : 0.0f, iy0 = y > 0.0f ? y : 0.0f;
    float ix1 = x + w < vw ? x + w : vw, iy1 = y + h < vh ? y + h : vh;
    float area = (ix1 - ix0) * (iy1 - iy0);
    *hit = (ix1 > ix0 && iy1 > iy0 && w > 0.0f && h > 0.0f);
    return (*hit && w * h > 0.0f) ? area / (w * h) : 0.0f;
}

/**
 * @brief 扫描 ResizeObserver 的目标尺寸 / Scan the targets of a ResizeObserver
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] o  观察者 / Observer
 *
 * @note 首次观察或宽高变化时标记待投递 / Marks an entry as changed on the first observation or whenever width/height differ
 *
 * @see hpe_js_observers_pump
 */
static void scan_resize(HpeJs *js, Observer *o)
{
    ObsEntry *e = NULL;
    for (e = o->head; e; e = e->next) {
        float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
        hpe_js_dom_node_rect(js, e->target, &x, &y, &w, &h);
        if (!e->primed || w != e->w || h != e->h)
            e->changed = 1;
        e->x = x; e->y = y; e->w = w; e->h = h;
        e->primed = 1;
    }
}

/**
 * @brief 扫描 IntersectionObserver 的目标相交状态 / Scan the targets of an IntersectionObserver
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] o  观察者 / Observer
 *
 * @note 仅在首次或跨越 threshold 时标记，忽略比例的微小抖动 / Only the first observation and threshold crossings are reported; small ratio jitter is ignored
 *
 * @see ratio_of
 */
static void scan_intersection(HpeJs *js, Observer *o)
{
    ObsEntry *e = NULL;
    float vw = 0.0f, vh = 0.0f;
    hpe_js_dom_viewport(js, &vw, &vh);
    for (e = o->head; e; e = e->next) {
        int hit = 0, now = 0;
        float r = 0;
        hpe_js_dom_node_rect(js, e->target, &e->x, &e->y, &e->w, &e->h);
        r = ratio_of(e->x, e->y, e->w, e->h, vw, vh, &hit);
        now = hit && r >= o->threshold;
        if (!e->primed || now != e->intersecting)
            e->changed = 1;
        e->intersecting = now;
        e->ratio = r;
        e->primed = 1;
    }
}

/**
 * @brief 判断观察者是否有待投递条目 / Test whether an observer has pending entries
 *
 * @param[in] o 观察者 / Observer
 *
 * @return 有变化返回 1 / 1 when at least one entry changed
 */
static int has_changes(const Observer *o)
{
    const ObsEntry *e = NULL;
    for (e = o->head; e; e = e->next)
        if (e->changed)
            return 1;
    return 0;
}

/**
 * @brief 构造一个 DOMRect 风格对象 / Build a DOMRect-shaped object
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     x  左边界 / Left edge
 * @param[in]     y  上边界 / Top edge
 * @param[in]     w  宽度 / Width
 * @param[in]     h  高度 / Height
 *
 * @return 带 x/y/left/top/right/bottom/width/height 的普通对象 / A plain object with x, y, left, top, right, bottom, width and height
 */
static JsValue rect_object(HpeJs *js, float x, float y, float w, float h)
{
    JsObj *r = js_object_new(js);
    js_obj_set(js, r, "x", js_num(x));
    js_obj_set(js, r, "y", js_num(y));
    js_obj_set(js, r, "left", js_num(x));
    js_obj_set(js, r, "top", js_num(y));
    js_obj_set(js, r, "right", js_num(x + w));
    js_obj_set(js, r, "bottom", js_num(y + h));
    js_obj_set(js, r, "width", js_num(w));
    js_obj_set(js, r, "height", js_num(h));
    return js_objval(r);
}

/**
 * @brief 构造 `borderBoxSize` / `contentBoxSize` 数组 / Build a `borderBoxSize` / `contentBoxSize` array
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     w  行向尺寸 / Inline size
 * @param[in]     h  块向尺寸 / Block size
 *
 * @return 含一个 `{inlineSize, blockSize}` 元素的数组 / An array holding one `{inlineSize, blockSize}` element
 */
static JsValue size_array(HpeJs *js, float w, float h)
{
    JsObj *a = js_array_new(js);
    JsObj *one = js_object_new(js);
    js_obj_set(js, one, "inlineSize", js_num(w));
    js_obj_set(js, one, "blockSize", js_num(h));
    js_obj_set(js, a, "0", js_objval(one));
    js_obj_set(js, a, "length", js_num(1));
    return js_objval(a);
}

/**
 * @brief 构造一条 ResizeObserverEntry / Build one ResizeObserverEntry
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     e  目标快照 / Target snapshot
 *
 * @return 含 target / contentRect / borderBoxSize / contentBoxSize 的对象 / An object with target, contentRect, borderBoxSize and contentBoxSize
 */
static JsValue resize_entry(HpeJs *js, const ObsEntry *e)
{
    JsObj *o = js_object_new(js);
    js_obj_set(js, o, "target", hpe_js_dom_node_value(js, e->target));
    js_obj_set(js, o, "contentRect", rect_object(js, e->x, e->y, e->w, e->h));
    js_obj_set(js, o, "borderBoxSize", size_array(js, e->w, e->h));
    js_obj_set(js, o, "contentBoxSize", size_array(js, e->w, e->h));
    return js_objval(o);
}

/**
 * @brief 构造一条 IntersectionObserverEntry / Build one IntersectionObserverEntry
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     e  目标快照 / Target snapshot
 * @param[in]     vw 视口宽度 / Viewport width
 * @param[in]     vh 视口高度 / Viewport height
 *
 * @return 含 target / isIntersecting / intersectionRatio / 三个矩形的对象 / An object with target, isIntersecting, intersectionRatio and three rects
 *
 * @note `intersectionRect` 按相交比例近似给出 / `intersectionRect` is approximated from the intersection ratio
 */
static JsValue intersection_entry(HpeJs *js, const ObsEntry *e, float vw, float vh)
{
    JsObj *o = js_object_new(js);
    float ix = e->x > 0.0f ? e->x : 0.0f, iy = e->y > 0.0f ? e->y : 0.0f;
    float iw = e->intersecting ? e->w * e->ratio : 0.0f;
    float ih = e->intersecting ? e->h * e->ratio : 0.0f;
    js_obj_set(js, o, "target", hpe_js_dom_node_value(js, e->target));
    js_obj_set(js, o, "isIntersecting", js_bool(e->intersecting));
    js_obj_set(js, o, "intersectionRatio", js_num(e->ratio));
    js_obj_set(js, o, "boundingClientRect", rect_object(js, e->x, e->y, e->w, e->h));
    js_obj_set(js, o, "rootBounds", rect_object(js, 0.0f, 0.0f, vw, vh));
    js_obj_set(js, o, "intersectionRect", rect_object(js, ix, iy, iw, ih));
    js_obj_set(js, o, "time", js_num(0));
    return js_objval(o);
}

/**
 * @brief 把变化条目打包并调用观察者回调 / Pack changed entries and invoke the observer callback
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] o  观察者 / Observer
 *
 * @note 回调同步执行；已投递的条目清除 changed 标志 / The callback runs synchronously and delivered entries have their changed flag cleared
 */
static void deliver(HpeJs *js, Observer *o)
{
    JsObj *arr = js_array_new(js);
    JsValue args[2] = {0};
    ObsEntry *e = NULL;
    float vw = 0.0f, vh = 0.0f;
    int n = 0;
    hpe_js_dom_viewport(js, &vw, &vh);
    for (e = o->head; e; e = e->next) {
        char key[16] = {0};
        if (!e->changed)
            continue;
        snprintf(key, sizeof(key), "%d", n++);
        js_obj_set(js, arr, key, o->kind == 0 ? resize_entry(js, e)
                                              : intersection_entry(js, e, vw, vh));
        e->changed = 0;
    }
    js_obj_set(js, arr, "length", js_num((double)n));
    args[0] = js_objval(arr);
    args[1] = o->self_obj;
    if (js_is_callable(o->callback))
        hpe_js_call(js, o->callback, js_undef(), args, 2);
}

/**
 * @brief `observe(target)` 的实现 / Implementation of `observe(target)`
 *
 * @param[in,out] js    JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this（未使用）/ The `this` value (unused)
 * @param[in]     args  实参数组 / Actual arguments
 * @param[in]     argc  实参个数 / Argument count
 * @param[in]     ud    观察者指针 / The observer pointer
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 *
 * @note 重复观察同一节点会被忽略；条目从 JS arena 分配 / Duplicate targets are ignored; entries come from the JS arena
 */
static JsValue obs_observe(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    Observer *o = (Observer *)ud;
    HpeDomNode *n = NULL;
    ObsEntry *e = NULL;
    HPE_UNUSED(thisv);
    if (!o || argc < 1)
        return js_undef();
    n = (HpeDomNode *)js_host_ptr(args[0], HPE_HOST_ELEMENT);
    if (!n)
        return js_undef();
    for (e = o->head; e; e = e->next)
        if (e->target == n)
            return js_undef();
    e = (ObsEntry *)hpe_js_alloc(js, sizeof(ObsEntry));
    memset(e, 0, sizeof(*e));
    e->target = n;
    e->next = o->head;
    o->head = e;
    o->disconnected = 0;
    return js_undef();
}

/**
 * @brief `unobserve(target)` 的实现 / Implementation of `unobserve(target)`
 *
 * @param[in,out] js    JS 运行时上下文（未使用）/ JS runtime context (unused)
 * @param[in]     thisv 调用时的 this（未使用）/ The `this` value (unused)
 * @param[in]     args  实参数组 / Actual arguments
 * @param[in]     argc  实参个数 / Argument count
 * @param[in]     ud    观察者指针 / The observer pointer
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 *
 * @note 条目只从链表摘除，内存随 JS 上下文整体释放 / The entry is only unlinked; its memory is released with the JS context
 */
static JsValue obs_unobserve(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    Observer *o = (Observer *)ud;
    HpeDomNode *n = NULL;
    ObsEntry **pp = NULL;
    HPE_UNUSED(js);
    HPE_UNUSED(thisv);
    if (!o || argc < 1)
        return js_undef();
    n = (HpeDomNode *)js_host_ptr(args[0], HPE_HOST_ELEMENT);
    if (!n)
        return js_undef();
    pp = &o->head;
    while (*pp) {
        if ((*pp)->target == n) {
            *pp = (*pp)->next;
            break;
        }
        pp = &(*pp)->next;
    }
    return js_undef();
}

/**
 * @brief `disconnect()` 的实现 / Implementation of `disconnect()`
 *
 * @param[in,out] js    JS 运行时上下文（未使用）/ JS runtime context (unused)
 * @param[in]     thisv 调用时的 this（未使用）/ The `this` value (unused)
 * @param[in]     args  实参数组（未使用）/ Actual arguments (unused)
 * @param[in]     argc  实参个数（未使用）/ Argument count (unused)
 * @param[in]     ud    观察者指针 / The observer pointer
 *
 * @return 总是返回 `undefined` / Always returns `undefined`
 */
static JsValue obs_disconnect(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    Observer *o = (Observer *)ud;
    HPE_UNUSED(js);
    HPE_UNUSED(thisv);
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    if (o) {
        o->disconnected = 1;
        o->head = NULL;
    }
    return js_undef();
}

/**
 * @brief `takeRecords()` 的实现（本引擎同步投递，恒为空）/ Implementation of `takeRecords()` (always empty because delivery is synchronous here)
 *
 * @param[in,out] js    JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this（未使用）/ The `this` value (unused)
 * @param[in]     args  实参数组（未使用）/ Actual arguments (unused)
 * @param[in]     argc  实参个数（未使用）/ Argument count (unused)
 * @param[in]     ud    观察者指针（未使用）/ The observer pointer (unused)
 *
 * @return 长度为 0 的数组 / An empty array
 */
static JsValue obs_take_records(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    JsObj *a = js_array_new(js);
    HPE_UNUSED(thisv);
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    HPE_UNUSED(ud);
    js_obj_set(js, a, "length", js_num(0));
    return js_objval(a);
}

/**
 * @brief 构造一个 ResizeObserver / IntersectionObserver / Construct a ResizeObserver or IntersectionObserver
 *
 * @param[in,out] js    JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this（未使用）/ The `this` value (unused)
 * @param[in]     args  实参：callback / options / Arguments: callback, options
 * @param[in]     argc  实参个数 / Argument count
 * @param[in]     ud    类型码：0 尺寸、1 相交 / Kind code: 0 for resize, 1 for intersection
 *
 * @return 新观察者对象 / The new observer object
 *
 * @note `threshold` 只取标量数值，数组阈值与自定义 root 未实现 / Only a scalar numeric threshold is supported; array thresholds and custom roots are not
 */
static JsValue observer_ctor(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    ObsState *st = obs_state(js, 1);
    Observer *ob = NULL;
    JsObj *self = js_object_new(js);
    HPE_UNUSED(thisv);
    if (!st)
        return js_undef();
    ob = (Observer *)hpe_js_alloc(js, sizeof(Observer));
    memset(ob, 0, sizeof(*ob));
    ob->kind = (int)(intptr_t)ud;
    ob->callback = argc > 0 ? args[0] : js_undef();
    ob->self_obj = js_objval(self);
    if (ob->kind == 1 && argc > 1 && args[1].t == JS_OBJ && args[1].obj) {
        JsValue t = js_obj_get(js, args[1].obj, "threshold");
        if (t.t == JS_NUM)
            ob->threshold = (float)t.num;
    }
    ob->next = st->head;
    st->head = ob;
    js_obj_set(js, self, "observe", js_objval(js_native_new(js, obs_observe, ob)));
    js_obj_set(js, self, "unobserve", js_objval(js_native_new(js, obs_unobserve, ob)));
    js_obj_set(js, self, "disconnect", js_objval(js_native_new(js, obs_disconnect, ob)));
    js_obj_set(js, self, "takeRecords", js_objval(js_native_new(js, obs_take_records, ob)));
    return js_objval(self);
}

/**
 * @brief 注册 `ResizeObserver` 与 `IntersectionObserver` 构造函数 / Register the `ResizeObserver` and `IntersectionObserver` constructors
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 *
 * @see observer_ctor
 */
void hpe_js_observer_install(HpeJs *js)
{
    JsObj *ro = NULL, *io = NULL;
    if (!js)
        return;
    ro = js_native_new(js, observer_ctor, (void *)(intptr_t)0);
    io = js_native_new(js, observer_ctor, (void *)(intptr_t)1);
    js_obj_set(js, ro, "name", js_string(js, "ResizeObserver"));
    js_obj_set(js, io, "name", js_string(js, "IntersectionObserver"));
    js_obj_set(js, js->global_obj, "ResizeObserver", js_objval(ro));
    js_obj_set(js, js->global_obj, "IntersectionObserver", js_objval(io));
}

/**
 * @brief 检查所有观察者的目标几何并投递变化回调 / Check every observer's targets and deliver change callbacks
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 *
 * @see scan_resize scan_intersection deliver
 */
void hpe_js_observers_pump(HpeJs *js)
{
    ObsState *st = obs_state(js, 0);
    Observer *o = NULL;
    if (!st || g_pumping)
        return;
    g_pumping = 1;
    for (o = st->head; o; o = o->next) {
        if (o->disconnected)
            continue;
        if (o->kind == 0)
            scan_resize(js, o);
        else
            scan_intersection(js, o);
        if (has_changes(o))
            deliver(js, o);
    }
    g_pumping = 0;
}

/**
 * @brief 摘除某 JS 上下文的全部观察者 / Drop every observer belonging to a JS context
 *
 * @param[in,out] js 即将销毁的 JS 上下文 / The JS context about to be destroyed
 *
 * @note 必须在 `hpe_js_destroy` 之前调用 / Must run before `hpe_js_destroy`
 */
void hpe_js_observers_reset(HpeJs *js)
{
    ObsState *st = obs_state(js, 0);
    if (st)
        st->head = NULL;
}
