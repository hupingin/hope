/* Hope UI Engine - JavaScript canvas 2D bridge (v0.27), see hpe_js_canvas.h */
#include "js/hpe_js_canvas.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/hpe_util.h"
#include "canvas/hpe_canvas.h"
#include "js/hpe_js_dom.h"
#include "js/hpe_js_internal.h"

/* the context host wraps the DOM node (surface is looked up on each call) */
static const HpeJsHostVt g_ctx_vt;

/**
 * @brief 取出上下文宿主包装的画布节点并标记重绘 / Fetch the canvas node wrapped by the context host and mark it dirty
 *
 * @param[in,out] js JS 运行时上下文（本函数未使用）/ JS runtime context (unused here)
 * @param[in]     thisv 接收者，即 `getContext` 返回的宿主对象 / Receiver, the host object returned by `getContext`
 *
 * @return 包装的 `HpeCanvas` 指针；不是画布上下文宿主时为 `NULL` / The wrapped `HpeCanvas`, or `NULL` when the receiver is not a canvas-context host
 *
 * @note 每次调用都执行 `hpe_canvas_notify()`，使无 DOM 变更的绘制也会触发重绘 / Every call runs `hpe_canvas_notify()`, so drawing without a DOM mutation still triggers a repaint
 */
static HpeCanvas *ctx_node(HpeJs *js, JsValue thisv)
{
    HpeCanvas *c = NULL;
    HPE_UNUSED(js);
    c = (HpeCanvas *)js_host_ptr(thisv, HPE_HOST_CANVAS_CTX);
    /* every 2D method touches its context: mark the canvas dirty so the
     * engine repaints even when drawing happened without a DOM mutation */
    hpe_canvas_notify();
    return c;
}
/* ---- argument helpers ---- */


/**
 * @brief 取第 i 个实参并转成 `float` / Read argument i as a `float`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in]     i 下标 / Index
 * @param[in]     fallback 参数缺失时的回退值 / Value returned when the argument is absent
 *
 * @return 第 i 个实参的数值；下标越界时返回 `fallback` / The numeric value of argument i, or `fallback` when the index is out of range
 */

static float argf(HpeJs *js, JsValue *args, int argc, int i, float fallback)
{
    if (i >= argc)
        return fallback;
    return (float)js_to_number(js, args[i]);
}

/**
 * @brief 取第 i 个实参并转成 `double` / Read argument i as a `double`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in]     i 下标 / Index
 * @param[in]     fallback 参数缺失时的回退值 / Value returned when the argument is absent
 *
 * @return 第 i 个实参的数值；下标越界时返回 `fallback` / The numeric value of argument i, or `fallback` when the index is out of range
 */
static double argd(HpeJs *js, JsValue *args, int argc, int i, double fallback)
{
    if (i >= argc)
        return fallback;
    return js_to_number(js, args[i]);
}
/* ---- 2D native methods ---- */


/**
 * @brief `fillRect(x, y, w, h)` 实现 / Implementation of `fillRect(x, y, w, h)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 四个坐标均用 `argf` 读取，缺省值为 0 / All four numbers go through `argf` with a default of 0
 */

static JsValue ctx_fill_rect(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    HPE_UNUSED(ud);
    if (c)
        hpe_canvas_fill_rect(c, argf(js, args, argc, 0, 0), argf(js, args, argc, 1, 0),
                             argf(js, args, argc, 2, 0), argf(js, args, argc, 3, 0));
    return js_undef();
}

/**
 * @brief `clearRect(x, y, w, h)` 实现 / Implementation of `clearRect(x, y, w, h)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 四个坐标均用 `argf` 读取，缺省值为 0 / All four numbers go through `argf` with a default of 0
 */
static JsValue ctx_clear_rect(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    HPE_UNUSED(ud);
    if (c)
        hpe_canvas_clear_rect(c, argf(js, args, argc, 0, 0), argf(js, args, argc, 1, 0),
                              argf(js, args, argc, 2, 0), argf(js, args, argc, 3, 0));
    return js_undef();
}

/**
 * @brief `strokeRect(x, y, w, h)` 实现 / Implementation of `strokeRect(x, y, w, h)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 四个坐标均用 `argf` 读取，缺省值为 0 / All four numbers go through `argf` with a default of 0
 */
static JsValue ctx_stroke_rect(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    HPE_UNUSED(ud);
    if (c)
        hpe_canvas_stroke_rect(c, argf(js, args, argc, 0, 0), argf(js, args, argc, 1, 0),
                               argf(js, args, argc, 2, 0), argf(js, args, argc, 3, 0));
    return js_undef();
}

/**
 * @brief 无参 2D 方法的统一入口，按 `ud` 分派 / Common entry for argument-less 2D methods, dispatched by `ud`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组（未使用）/ Actual argument array (unused)
 * @param[in]     argc 参数个数（未使用）/ Argument count (unused)
 * @param[in,out] ud 方法选择码：0 beginPath，1 closePath，2 fill，3 stroke，4 save，5 restore，6 resetTransform / Method selector: 0 beginPath, 1 closePath, 2 fill, 3 stroke, 4 save, 5 restore, 6 resetTransform
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 未知选择码不做任何操作 / An unknown selector performs no action
 */
static JsValue ctx_noarg(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    int kind = (int)(intptr_t)ud;
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    if (!c)
        return js_undef();
    if (kind == 0) hpe_canvas_begin_path(c);
    else if (kind == 1) hpe_canvas_close_path(c);
    else if (kind == 2) hpe_canvas_fill_path(c);
    else if (kind == 3) hpe_canvas_stroke_path(c);
    else if (kind == 4) hpe_canvas_save(c);
    else if (kind == 5) hpe_canvas_restore(c);
    else if (kind == 6) hpe_canvas_reset_transform(c);
    return js_undef();
}

/**
 * @brief `moveTo` 与 `lineTo` 的统一实现 / Common implementation of `moveTo` and `lineTo`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 选择码：0 为 moveTo，其余为 lineTo / Selector: 0 for moveTo, otherwise lineTo
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 前两个实参按 `argf` 读取为 x、y，缺省 0 / The first two arguments are read as x and y via `argf`, defaulting to 0
 */
static JsValue ctx_move_line(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    float x = argf(js, args, argc, 0, 0), y = argf(js, args, argc, 1, 0);
    HPE_UNUSED(ud);
    if (c) {
        if ((intptr_t)ud == 0) hpe_canvas_move_to(c, x, y);
        else hpe_canvas_line_to(c, x, y);
    }
    return js_undef();
}

/**
 * @brief `arc(x, y, r, start, end, ccw)` 实现 / Implementation of `arc(x, y, r, start, end, ccw)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 末角缺省为 `2π`；仅当实参超过 5 个且第 6 参为真值时按逆时针绘制 / The end angle defaults to `2π`; the counter-clockwise flag is honoured only when a 6th argument is present and truthy
 */
static JsValue ctx_arc(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    HPE_UNUSED(ud);
    if (c)
        hpe_canvas_arc(c, argf(js, args, argc, 0, 0), argf(js, args, argc, 1, 0),
                       argf(js, args, argc, 2, 0), argf(js, args, argc, 3, 0),
                       argf(js, args, argc, 4, (float)(2.0 * M_PI)),
                       argc > 5 && js_truthy(args[5]));
    return js_undef();
}

/**
 * @brief `translate(dx, dy)` 实现 / Implementation of `translate(dx, dy)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 两参按 `argf` 读取，缺省 0 / Both arguments are read via `argf`, defaulting to 0
 */
static JsValue ctx_translate(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    HPE_UNUSED(ud);
    if (c)
        hpe_canvas_translate(c, argf(js, args, argc, 0, 0), argf(js, args, argc, 1, 0));
    return js_undef();
}

/**
 * @brief `scale(sx, sy)` 实现 / Implementation of `scale(sx, sy)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 两参按 `argf` 读取，缺省均为 1 / Both arguments are read via `argf`, defaulting to 1
 */
static JsValue ctx_scale(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    HPE_UNUSED(ud);
    if (c)
        hpe_canvas_scale(c, argf(js, args, argc, 0, 1), argf(js, args, argc, 1, 1));
    return js_undef();
}

/**
 * @brief `rotate(angle)` 实现 / Implementation of `rotate(angle)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 角度以弧度计，缺省 0 / The angle is in radians and defaults to 0
 */
static JsValue ctx_rotate(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    HPE_UNUSED(ud);
    if (c)
        hpe_canvas_rotate(c, (float)argd(js, args, argc, 0, 0));
    return js_undef();
}

/**
 * @brief `setTransform(a, b, c, d, e, f)` 实现 / Implementation of `setTransform(a, b, c, d, e, f)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 六个分量按 `argf` 读取，缺省为单位矩阵 `1,0,0,1,0,0` / The six components are read via `argf`, defaulting to the identity `1,0,0,1,0,0`
 */
static JsValue ctx_set_transform(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    HPE_UNUSED(ud);
    if (c)
        hpe_canvas_set_transform(c, argf(js, args, argc, 0, 1), argf(js, args, argc, 1, 0),
                                 argf(js, args, argc, 2, 0), argf(js, args, argc, 3, 1),
                                 argf(js, args, argc, 4, 0), argf(js, args, argc, 5, 0));
    return js_undef();
}
/* ---- pixel methods ---- */


/**
 * @brief `getImageData(x, y, w, h)` 实现 / Implementation of `getImageData(x, y, w, h)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 形如 `{ width, height, data }` 的对象，`data` 为逐字节的类数组；无画布时返回 `null` / An object `{ width, height, data }` whose `data` is a byte-wise array-like, or `null` when there is no canvas
 *
 * @note 宽高为负时按 0 处理；字节缓冲用 `hpe_calloc` 分配后随即释放 / Negative width or height is clamped to 0; the byte buffer is allocated with `hpe_calloc` and freed before returning
 */

static JsValue ctx_get_image_data(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    JsObj *arr = NULL, *data = NULL;
    int x = 0, y = 0, w = 0, h = 0, i = 0, n = 0;
    uint8_t *buf = NULL;
    char key[32] = {0};
    HPE_UNUSED(ud);
    if (!c)
        return js_null();
    x = (int)argd(js, args, argc, 0, 0);
    y = (int)argd(js, args, argc, 1, 0);
    w = (int)argd(js, args, argc, 2, 0);
    h = (int)argd(js, args, argc, 3, 0);
    if (w < 0) w = 0;
    if (h < 0) h = 0;
    n = w * h * 4;
    buf = (uint8_t *)hpe_calloc((size_t)(n > 0 ? n : 1), 1);
    hpe_canvas_get_image_data(c, x, y, w, h, buf);
    data = js_array_new(js);
    for (i = 0; i < n; i++) {
        snprintf(key, sizeof(key), "%d", i);
        js_obj_set(js, data, key, js_num(buf[i]));
    }
    js_obj_set(js, data, "length", js_num(n));
    hpe_free(buf);
    arr = js_object_new(js);
    js_obj_set(js, arr, "width", js_num(w));
    js_obj_set(js, arr, "height", js_num(h));
    js_obj_set(js, arr, "data", js_objval(data));
    return js_objval(arr);
}

/**
 * @brief `putImageData(img, x, y)` 实现 / Implementation of `putImageData(img, x, y)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 首参须为带 `data` 的对象，且其 `width`/`height` 为正，否则直接返回 / The first argument must be an object with a `data` member and a positive `width`/`height`, otherwise the call returns immediately
 */
static JsValue ctx_put_image_data(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    JsValue img = {0}, data = {0};
    JsObj *imgobj = NULL;
    int x = 0, y = 0, w = 0, h = 0, i = 0, n = 0;
    uint8_t *buf = NULL;
    char key[32] = {0};
    HPE_UNUSED(ud);
    if (!c || argc < 1 || args[0].t != JS_OBJ || !args[0].obj)
        return js_undef();
    x = (int)argd(js, args, argc, 1, 0);
    y = (int)argd(js, args, argc, 2, 0);
    imgobj = args[0].obj;
    w = (int)js_to_number(js, js_obj_get(js, imgobj, "width"));
    h = (int)js_to_number(js, js_obj_get(js, imgobj, "height"));
    data = js_obj_get(js, imgobj, "data");
    img = data;
    HPE_UNUSED(img);
    if (w <= 0 || h <= 0 || data.t != JS_OBJ || !data.obj)
        return js_undef();
    n = w * h * 4;
    buf = (uint8_t *)hpe_calloc((size_t)n, 1);
    for (i = 0; i < n; i++) {
        snprintf(key, sizeof(key), "%d", i);
        buf[i] = (uint8_t)js_to_number(js, js_obj_get(js, data.obj, key));
    }
    hpe_canvas_put_image_data(c, x, y, w, h, buf);
    hpe_free(buf);
    return js_undef();
}
/* ---- style colour helpers ---- */


/**
 * @brief 把颜色格式化成 `#rrggbb` / Format a colour as `#rrggbb`
 *
 * @param[in]     c 待格式化的颜色 / Colour to format
 * @param[out]    out 接收结果的缓冲区 / Buffer that receives the text
 * @param[in]     n 输出缓冲容量（字节）/ Capacity of the output buffer in bytes
 *
 * @note 按 RGB 分量输出，忽略 alpha / Only the RGB components are written; alpha is ignored
 */

static void color_to_string(HpeColor c, char *out, size_t n)
{
    snprintf(out, n, "#%02x%02x%02x", c.r, c.g, c.b);
}
/* ---- context host vtable (fillStyle / strokeStyle / lineWidth / globalAlpha) ---- */


/**
 * @brief 读取上下文宿主属性 / Read a property of the context host
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] target 画布上下文指针 / The canvas context pointer
 * @param[in]     prop 属性名，仅支持 `fillStyle`、`strokeStyle`、`lineWidth`、`globalAlpha` / Property name; only `fillStyle`, `strokeStyle`, `lineWidth` and `globalAlpha` are supported
 * @param[out]    out 命中时接收属性值 / Receives the property value on a hit
 *
 * @return 属性受支持返回 1，否则返回 0 / 1 when the property is supported, otherwise 0
 *
 * @note `target` 为空或属性名未知时返回 0，且不写 `out` / Returns 0 without touching `out` when `target` is NULL or the name is unknown
 */

static int ctx_get_prop(HpeJs *js, void *target, const char *prop, JsValue *out)
{
    HpeCanvas *c = (HpeCanvas *)target;
    char buf[16] = {0};
    HPE_UNUSED(js);
    if (!c)
        return 0;
    if (!strcmp(prop, "fillStyle")) {
        color_to_string(c->fill_style, buf, sizeof(buf));
        *out = js_string(js, buf);
        return 1;
    }
    if (!strcmp(prop, "strokeStyle")) {
        color_to_string(c->stroke_style, buf, sizeof(buf));
        *out = js_string(js, buf);
        return 1;
    }
    if (!strcmp(prop, "lineWidth")) {
        *out = js_num(c->line_width);
        return 1;
    }
    if (!strcmp(prop, "globalAlpha")) {
        *out = js_num(c->global_alpha);
        return 1;
    }
    return 0;
}

/**
 * @brief 写入上下文宿主属性 / Write a property of the context host
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] target 画布上下文指针 / The canvas context pointer
 * @param[in]     prop 属性名，仅支持 `fillStyle`、`strokeStyle`、`lineWidth`、`globalAlpha` / Property name; only `fillStyle`, `strokeStyle`, `lineWidth` and `globalAlpha` are supported
 * @param[in]     value 待写入的值 / Value to store
 *
 * @return 属性受支持返回 1，否则返回 0 / 1 when the property is supported, otherwise 0
 *
 * @note 颜色属性的字符串解析失败时保持原值；`globalAlpha` 被夹在 0..1 / A colour string that fails to parse leaves the old value; `globalAlpha` is clamped to 0..1
 */
static int ctx_set_prop(HpeJs *js, void *target, const char *prop, JsValue value)
{
    HpeCanvas *c = (HpeCanvas *)target;
    HpeColor col = {0};
    if (!c)
        return 0;
    if (!strcmp(prop, "fillStyle") || !strcmp(prop, "strokeStyle")) {
        char *s = js_to_string(js, value);
        if (s && hpe_color_parse(s, &col)) {
            if (!strcmp(prop, "fillStyle")) c->fill_style = col;
            else c->stroke_style = col;
        }
        return 1;
    }
    if (!strcmp(prop, "lineWidth")) {
        c->line_width = (float)js_to_number(js, value);
        return 1;
    }
    if (!strcmp(prop, "globalAlpha")) {
        c->global_alpha = (float)js_to_number(js, value);
        if (c->global_alpha < 0.0f) c->global_alpha = 0.0f;
        if (c->global_alpha > 1.0f) c->global_alpha = 1.0f;
        return 1;
    }
    return 0;
}

static const HpeJsHostVt g_ctx_vt = {ctx_get_prop, ctx_set_prop};


typedef struct {
    const char *name;
    JsNativeFn fn;
    intptr_t ud;
} CtxMethod;

static const CtxMethod ctx_methods[] = {
    { "fillRect",       ctx_fill_rect,    0 },
    { "clearRect",      ctx_clear_rect,   0 },
    { "strokeRect",     ctx_stroke_rect,  0 },
    { "beginPath",      ctx_noarg,        0 },
    { "closePath",      ctx_noarg,        1 },
    { "fill",           ctx_noarg,        2 },
    { "stroke",         ctx_noarg,        3 },
    { "save",           ctx_noarg,        4 },
    { "restore",        ctx_noarg,        5 },
    { "resetTransform", ctx_noarg,        6 },
    { "moveTo",         ctx_move_line,    0 },
    { "lineTo",         ctx_move_line,    1 },
    { "arc",            ctx_arc,          0 },
    { "translate",      ctx_translate,    0 },
    { "scale",          ctx_scale,        0 },
    { "rotate",         ctx_rotate,       0 },
    { "setTransform",   ctx_set_transform, 0 },
    { "getImageData",   ctx_get_image_data, 0 },
    { "putImageData",   ctx_put_image_data, 0 },
    { NULL, NULL, 0 }
};

/**
 * @brief 实现 `canvas.getContext(kind)` / Implementation of `canvas.getContext(kind)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 接收者 DOM 节点 / The receiving DOM node
 * @param[in,out] args 实参数组，`args[0]` 为上下文类型 / Argument array; `args[0]` is the context kind
 * @param[in]     argc 参数个数 / Argument count
 *
 * @return 带 2D 方法表的宿主对象；节点非 `canvas`、类型不是 `2d`/`2d-context` 或无画布时返回 `null` / A host object carrying the 2D method table, or `null` when the node is not a `canvas`, the kind is not `2d`/`2d-context`, or there is no canvas
 *
 * @note 方法表 `ctx_methods` 中的每个条目都会以 `js_native_new` 装成函数挂到返回对象上 / Every entry of `ctx_methods` is wrapped with `js_native_new` and attached to the returned object
 */
JsValue hpe_js_canvas_get_context(HpeJs *js, HpeDomNode *node, JsValue *args, int argc)
{
    HpeCanvas *c = NULL;
    JsValue obj = {0};
    const CtxMethod *m = NULL;
    char *kind = NULL;
    if (!node || !node->tag || strcmp(node->tag, "canvas"))
        return js_null();
    kind = argc > 0 ? js_to_string(js, args[0]) : NULL;
    if (!kind || (strcmp(kind, "2d") && strcmp(kind, "2d-context")))
        return js_null();
    c = hpe_canvas_get(node);
    if (!c)
        return js_null();
    obj = js_make_host(js, c, HPE_HOST_CANVAS_CTX, &g_ctx_vt);
    for (m = ctx_methods; m->name; m++)
        js_obj_set(js, obj.obj, m->name,
                   js_objval(js_native_new(js, m->fn, (void *)m->ud)));
    return obj;
}

/**
 * @brief 画布模块的安装钩子（当前为空实现）/ Install hook for the canvas module (currently a no-op)
 *
 * @param[in,out] js JS 运行时上下文（未使用）/ JS runtime context (unused)
 *
 * @note `getContext` 由 DOM 元素方法表分派，无需全局安装；此钩子仅为对称与未来的 3D 上下文保留 / `getContext` is dispatched from the DOM element method table, so nothing needs a global install; the hook exists for symmetry and a future 3D context
 */
void hpe_js_canvas_install(HpeJs *js)
{
    HPE_UNUSED(js);
    /* getContext is dispatched from the DOM element method table; nothing to
     * install globally, this hook exists for symmetry / future 3d contexts. */
}
