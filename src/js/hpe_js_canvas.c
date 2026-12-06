/* Hope UI Engine - JavaScript canvas 2D bridge (v0.34), see hpe_js_canvas.h */
#include "js/hpe_js_canvas.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/hpe_util.h"
#include "canvas/hpe_canvas.h"
#include "js/hpe_js_dom.h"
#include "js/hpe_js_internal.h"
#include "render/hpe_font.h"
#include "render/hpe_image.h"

/* the context host wraps the DOM node (surface is looked up on each call) */
static const HpeJsHostVt g_ctx_vt;
/* gradients and patterns carry no gettable/settable properties of their own */
static const HpeJsHostVt g_empty_vt = { NULL, NULL };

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
 * @param[in,out] ud 方法选择码：0 beginPath，1 closePath，2 stroke，3 save，4 restore，5 resetTransform / Method selector: 0 beginPath, 1 closePath, 2 stroke, 3 save, 4 restore, 5 resetTransform
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note `fill` 另有独立入口（需解析 `evenodd`），未知选择码不做任何操作 / `fill` has its own entry point so the fill rule can be parsed; an unknown selector performs no action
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
    else if (kind == 2) hpe_canvas_stroke_path(c);
    else if (kind == 3) hpe_canvas_save(c);
    else if (kind == 4) hpe_canvas_restore(c);
    else if (kind == 5) hpe_canvas_reset_transform(c);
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

/**
 * @brief `transform(a, b, c, d, e, f)` 实现，右乘当前矩阵 / Implementation of `transform(...)`, multiplying on the right
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 缺省为单位矩阵，因此无参调用不改变状态 / The identity is used for missing components, so a call with no arguments changes nothing
 */
static JsValue ctx_transform(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    HPE_UNUSED(ud);
    if (c)
        hpe_canvas_transform(c, argf(js, args, argc, 0, 1), argf(js, args, argc, 1, 0),
                             argf(js, args, argc, 2, 0), argf(js, args, argc, 3, 1),
                             argf(js, args, argc, 4, 0), argf(js, args, argc, 5, 0));
    return js_undef();
}

/**
 * @brief `getTransform()` 实现，返回 `{a,b,c,d,e,f}` / Implementation of `getTransform()`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组（未使用）/ Actual arguments (unused)
 * @param[in]     argc 参数个数（未使用）/ Argument count (unused)
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 矩阵对象；无画布时返回 `null` / The matrix object, or `null` without a canvas
 */
static JsValue ctx_get_transform(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    JsObj *o = NULL;
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    HPE_UNUSED(ud);
    if (!c)
        return js_null();
    o = js_object_new(js);
    js_obj_set(js, o, "a", js_num(c->a));
    js_obj_set(js, o, "b", js_num(c->b));
    js_obj_set(js, o, "c", js_num(c->c));
    js_obj_set(js, o, "d", js_num(c->d));
    js_obj_set(js, o, "e", js_num(c->e));
    js_obj_set(js, o, "f", js_num(c->f));
    return js_objval(o);
}

/**
 * @brief `rect(x, y, w, h)` 实现 / Implementation of `rect(x, y, w, h)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 */
static JsValue ctx_rect(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    HPE_UNUSED(ud);
    if (c)
        hpe_canvas_rect(c, argf(js, args, argc, 0, 0), argf(js, args, argc, 1, 0),
                        argf(js, args, argc, 2, 0), argf(js, args, argc, 3, 0));
    return js_undef();
}

/**
 * @brief `bezierCurveTo(...)` 实现 / Implementation of `bezierCurveTo(...)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 */
static JsValue ctx_bezier(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    HPE_UNUSED(ud);
    if (c)
        hpe_canvas_bezier_to(c, argf(js, args, argc, 0, 0), argf(js, args, argc, 1, 0),
                             argf(js, args, argc, 2, 0), argf(js, args, argc, 3, 0),
                             argf(js, args, argc, 4, 0), argf(js, args, argc, 5, 0));
    return js_undef();
}

/**
 * @brief `quadraticCurveTo(cx, cy, x, y)` 实现 / Implementation of `quadraticCurveTo(cx, cy, x, y)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 */
static JsValue ctx_quadratic(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    HPE_UNUSED(ud);
    if (c)
        hpe_canvas_quadratic_to(c, argf(js, args, argc, 0, 0), argf(js, args, argc, 1, 0),
                                argf(js, args, argc, 2, 0), argf(js, args, argc, 3, 0));
    return js_undef();
}

/**
 * @brief `ellipse(...)` 实现 / Implementation of `ellipse(...)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 末角缺省为 `2π`；仅当实参超过 7 个且第 8 参为真值时按逆时针绘制 / The end angle defaults to `2π`; the counter-clockwise flag is honoured only when an 8th argument is present and truthy
 */
static JsValue ctx_ellipse(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    HPE_UNUSED(ud);
    if (c)
        hpe_canvas_ellipse(c, argf(js, args, argc, 0, 0), argf(js, args, argc, 1, 0),
                           argf(js, args, argc, 2, 0), argf(js, args, argc, 3, 0),
                           argf(js, args, argc, 4, 0), argf(js, args, argc, 5, 0),
                           argf(js, args, argc, 6, (float)(2.0 * M_PI)),
                           argc > 7 && js_truthy(args[7]));
    return js_undef();
}

/**
 * @brief `arcTo(x1, y1, x2, y2, r)` 实现 / Implementation of `arcTo(x1, y1, x2, y2, r)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 */
static JsValue ctx_arc_to(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    HPE_UNUSED(ud);
    if (c)
        hpe_canvas_arc_to(c, argf(js, args, argc, 0, 0), argf(js, args, argc, 1, 0),
                          argf(js, args, argc, 2, 0), argf(js, args, argc, 3, 0),
                          argf(js, args, argc, 4, 0));
    return js_undef();
}

/**
 * @brief `fill(rule?)` 实现，支持 `"evenodd"` / Implementation of `fill(rule?)`, honouring `"evenodd"`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 首参为 `"evenodd"` 时按奇偶规则填充，否则非零环绕 / A first argument of `"evenodd"` selects the even-odd rule, anything else uses non-zero winding
 */
static JsValue ctx_fill(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    char *rule = argc > 0 ? js_to_string(js, args[0]) : NULL;
    HPE_UNUSED(ud);
    if (c)
        hpe_canvas_fill_path_rule(c, rule && !strcmp(rule, "evenodd"));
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
    JsValue data = {0};
    int x = 0, y = 0, w = 0, h = 0, i = 0, n = 0;
    uint8_t *buf = NULL;
    char key[32] = {0};
    HPE_UNUSED(ud);
    if (!c || argc < 1 || args[0].t != JS_OBJ || !args[0].obj)
        return js_undef();
    x = (int)argd(js, args, argc, 1, 0);
    y = (int)argd(js, args, argc, 2, 0);
    w = (int)js_to_number(js, js_obj_get(js, args[0].obj, "width"));
    h = (int)js_to_number(js, js_obj_get(js, args[0].obj, "height"));
    data = js_obj_get(js, args[0].obj, "data");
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
/* ---- text methods ---- */

/**
 * @brief `fillText(text, x, y)` 实现 / Implementation of `fillText(text, x, y)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 第 4 参 `maxWidth` 存在且文字更宽时横向压缩 / A 4th `maxWidth` argument condenses the run horizontally
 */
static JsValue ctx_fill_text(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    char *s = argc > 0 ? js_to_string(js, args[0]) : NULL;
    HPE_UNUSED(ud);
    if (c && s)
        hpe_canvas_fill_text(c, s, argf(js, args, argc, 1, 0), argf(js, args, argc, 2, 0),
                             argf(js, args, argc, 3, 0));
    return js_undef();
}

/**
 * @brief `strokeText(text, x, y)` 实现 / Implementation of `strokeText(text, x, y)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 第 4 参 `maxWidth` 存在且文字更宽时横向压缩 / A 4th `maxWidth` argument condenses the run horizontally
 */
static JsValue ctx_stroke_text(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    char *s = argc > 0 ? js_to_string(js, args[0]) : NULL;
    HPE_UNUSED(ud);
    if (c && s)
        hpe_canvas_stroke_text(c, s, argf(js, args, argc, 1, 0), argf(js, args, argc, 2, 0),
                               argf(js, args, argc, 3, 0));
    return js_undef();
}

/**
 * @brief `measureText(text)` 实现 / Implementation of `measureText(text)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return `{ width, actualBoundingBoxAscent, actualBoundingBoxDescent }` / the metrics object
 *
 * @note 无画布时宽度为 0；字体不可用时上下缘为 0 / The width is 0 without a canvas, and so are the ascent/descent when the font is unavailable
 */
static JsValue ctx_measure_text(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    char *s = argc > 0 ? js_to_string(js, args[0]) : NULL;
    JsObj *o = js_object_new(js);
    HpeFont *font = NULL;
    float w = hpe_canvas_measure_text(c, s ? s : "");
    float asc = 0, desc = 0;
    HPE_UNUSED(ud);
    if (c) {
        font = hpe_font_get(c->font_size, c->font_weight, (HpeFontFamily)c->font_family);
        if (font) {
            asc = hpe_font_ascent(font);
            desc = hpe_font_descent(font);
        }
    }
    js_obj_set(js, o, "width", js_num(w));
    js_obj_set(js, o, "actualBoundingBoxAscent", js_num(asc));
    js_obj_set(js, o, "actualBoundingBoxDescent", js_num(desc));
    return js_objval(o);
}
/* ---- image methods ---- */

/**
 * @brief 解析 `drawImage` / `createPattern` 的源对象 / Resolve the source of `drawImage` / `createPattern`
 *
 * @param[in]     v 源值，可为 canvas 上下文宿主或 `<canvas>` / `<img>` 元素宿主 / The source value: a context host or a `<canvas>` / `<img>` element host
 * @param[out]    img 解码后的图片（可为 `NULL`）/ The decoded image, may be NULL
 * @param[out]    cv 另一块画布表面（可为 `NULL`）/ The other canvas surface, may be NULL
 *
 * @return 解析成功返回 0，否则返回 -1 / 0 when resolved, -1 otherwise
 *
 * @note `<img>` 经共享图片缓存解码；非 canvas/img 元素一概不认 / `<img>` goes through the shared image cache; other element kinds are rejected
 */
static int resolve_source(JsValue v, const HpeImage **img, HpeCanvas **cv)
{
    HpeDomNode *node = NULL;
    const char *src = NULL;
    char path[HPE_CANVAS_PATH_BUF] = {0};
    if (v.t != JS_OBJ || !v.obj || v.obj->kind != JS_OBJ_HOST)
        return -1;
    if (v.obj->host_type == HPE_HOST_CANVAS_CTX) {
        *cv = (HpeCanvas *)v.obj->host_ptr;
        return *cv ? 0 : -1;
    }
    if (v.obj->host_type != HPE_HOST_ELEMENT)
        return -1;
    node = (HpeDomNode *)v.obj->host_ptr;
    if (!node || !node->tag)
        return -1;
    if (!strcmp(node->tag, "canvas")) {
        *cv = hpe_canvas_find(node);
        return *cv ? 0 : -1;
    }
    if (strcmp(node->tag, "img"))
        return -1;
    src = hpe_dom_attr(node, "src");
    if (!src || !hpe_image_resolve_url(src, path, sizeof(path)))
        return -1;
    *img = hpe_image_cache_get(hpe_image_shared_cache(), path, HPE_IMG_UNKNOWN, -1, -1);
    return *img ? 0 : -1;
}

/**
 * @brief 从源对象取出像素指针与尺寸 / Extract the pixel pointer and size from a resolved source
 *
 * @param[in]     img 图片源，可为 `NULL` / Image source, may be NULL
 * @param[in]     cv 画布源，可为 `NULL` / Canvas source, may be NULL
 * @param[out]    px 接收像素首地址 / Receives the first pixel
 * @param[out]    sw 接收源宽 / Receives the source width
 * @param[out]    sh 接收源高 / Receives the source height
 *
 * @return 可用时返回 1，否则返回 0 / 1 when usable, otherwise 0
 */
static int source_pixels(const HpeImage *img, HpeCanvas *cv, const uint32_t **px, int *sw, int *sh)
{
    if (img) {
        *px = img->pixels;
        *sw = img->width;
        *sh = img->height;
    } else if (cv) {
        *px = cv->pm.pixels;
        *sw = cv->pm.width;
        *sh = cv->pm.height;
    }
    return *px && *sw > 0 && *sh > 0;
}

/**
 * @brief `drawImage(...)` 实现（3 / 5 / 9 参）/ Implementation of `drawImage(...)` (3 / 5 / 9 arguments)
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 3 参按原始尺寸放置；5 参把整幅源缩放；9 参形式先取源子矩形 / Three arguments place the source at its natural size; five scale the whole source; nine take a sub-rect first
 */
static JsValue ctx_draw_image(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    const HpeImage *img = NULL;
    HpeCanvas *src_cv = NULL;
    const uint32_t *px = NULL;
    int sw = 0, sh = 0;
    HPE_UNUSED(ud);
    if (!c || argc < 3 || resolve_source(args[0], &img, &src_cv) != 0)
        return js_undef();
    if (!source_pixels(img, src_cv, &px, &sw, &sh))
        return js_undef();
    if (argc >= 9) {
        hpe_canvas_draw_pixels(c, px, sw, sh, argf(js, args, argc, 1, 0), argf(js, args, argc, 2, 0),
                               argf(js, args, argc, 3, 0), argf(js, args, argc, 4, 0),
                               argf(js, args, argc, 5, 0), argf(js, args, argc, 6, 0),
                               argf(js, args, argc, 7, 0), argf(js, args, argc, 8, 0));
    } else if (argc >= 5) {
        hpe_canvas_draw_pixels(c, px, sw, sh, 0, 0, (float)sw, (float)sh,
                               argf(js, args, argc, 1, 0), argf(js, args, argc, 2, 0),
                               argf(js, args, argc, 3, 0), argf(js, args, argc, 4, 0));
    } else {
        hpe_canvas_draw_pixels(c, px, sw, sh, 0, 0, (float)sw, (float)sh,
                               argf(js, args, argc, 1, 0), argf(js, args, argc, 2, 0),
                               (float)sw, (float)sh);
    }
    return js_undef();
}

/**
 * @brief `toDataURL()` 实现 / Implementation of `toDataURL()`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组（未使用）/ Actual arguments (unused)
 * @param[in]     argc 参数个数（未使用）/ Argument count (unused)
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return `data:image/png;base64,...` 字符串；失败返回 `"data:,"` / The data URL, or `"data:,"` on failure
 *
 * @note MIME 与质量参数被忽略，恒输出 PNG / The MIME type and quality arguments are ignored; PNG is always used
 */
static JsValue ctx_to_data_url(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    char *url = NULL;
    JsValue out = {0};
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    HPE_UNUSED(ud);
    url = c ? hpe_canvas_to_data_url(c) : NULL;
    if (!url)
        return js_string(js, "data:,");
    out = js_string(js, url);
    hpe_free(url);
    return out;
}
/* ---- gradients and patterns ---- */

/**
 * @brief `addColorStop(offset, color)` 实现 / Implementation of `addColorStop(offset, color)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 渐变宿主对象 / The gradient host object
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 颜色解析失败时静默忽略 / A colour that fails to parse is silently ignored
 */
static JsValue grad_add_stop(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvasGradient *g = NULL;
    HpeColor col = {0};
    char *s = NULL;
    HPE_UNUSED(ud);
    g = (HpeCanvasGradient *)js_host_ptr(thisv, HPE_HOST_CANVAS_GRADIENT);
    if (!g || argc < 2)
        return js_undef();
    s = js_to_string(js, args[1]);
    if (s && hpe_color_parse(s, &col))
        hpe_canvas_gradient_add_stop(g, argf(js, args, argc, 0, 0), col);
    return js_undef();
}

/**
 * @brief 把渐变包装成带 `addColorStop` 的宿主对象 / Wrap a gradient into a host object carrying `addColorStop`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] g 渐变对象 / The gradient
 *
 * @return 宿主对象值；`g` 为空时返回 `null` / The host value, or `null` for a NULL gradient
 */
static JsValue gradient_wrap(HpeJs *js, HpeCanvasGradient *g)
{
    JsValue v = {0};
    if (!g)
        return js_null();
    v = js_make_host(js, g, HPE_HOST_CANVAS_GRADIENT, &g_empty_vt);
    if (v.t == JS_OBJ && v.obj)
        js_obj_set(js, v.obj, "addColorStop", js_objval(js_native_new(js, grad_add_stop, NULL)));
    return v;
}

/**
 * @brief `createLinearGradient` / `createRadialGradient` / `createConicGradient` 实现
 *        Implementation of the three gradient constructors
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 选择码：0 线性、1 径向、2 锥形 / Selector: 0 linear, 1 radial, 2 conic
 *
 * @return 渐变宿主对象 / The gradient host object
 *
 * @note 参数缺省为 0 / Missing arguments default to 0
 */
static JsValue ctx_create_gradient(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvasGradient *g = NULL;
    int kind = (int)(intptr_t)ud;
    HPE_UNUSED(thisv);
    if (kind == 0)
        g = hpe_canvas_gradient_linear(argf(js, args, argc, 0, 0), argf(js, args, argc, 1, 0),
                                       argf(js, args, argc, 2, 0), argf(js, args, argc, 3, 0));
    else if (kind == 1)
        g = hpe_canvas_gradient_radial(argf(js, args, argc, 0, 0), argf(js, args, argc, 1, 0),
                                       argf(js, args, argc, 2, 0), argf(js, args, argc, 3, 0),
                                       argf(js, args, argc, 4, 0), argf(js, args, argc, 5, 0));
    else
        g = hpe_canvas_gradient_conic(argf(js, args, argc, 0, 0), argf(js, args, argc, 1, 0),
                                      argf(js, args, argc, 2, 0));
    return gradient_wrap(js, g);
}

/**
 * @brief 把 `repeat` 关键字映射为重复模式码 / Map a `repeat` keyword to the internal repeat code
 *
 * @param[in] s 字符串，可为 `NULL` / The string, may be NULL
 *
 * @return 0 不平铺、1 双向、2 仅 X、3 仅 Y / 0 none, 1 both, 2 X only, 3 Y only
 */
static int repeat_of(const char *s)
{
    if (s && !strcmp(s, "repeat-x"))
        return 2;
    if (s && !strcmp(s, "repeat-y"))
        return 3;
    if (s && !strcmp(s, "no-repeat"))
        return 0;
    return 1;
}

/**
 * @brief `createPattern(source, repeat)` 实现 / Implementation of `createPattern(source, repeat)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 图案宿主对象；源不可用时返回 `null` / The pattern host, or `null` when the source is unusable
 */
static JsValue ctx_create_pattern(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    const HpeImage *img = NULL;
    HpeCanvas *cv = NULL;
    HpeCanvasPattern *pat = NULL;
    char *rep = NULL;
    HPE_UNUSED(thisv);
    HPE_UNUSED(ud);
    if (argc < 1 || resolve_source(args[0], &img, &cv) != 0)
        return js_null();
    rep = argc > 1 ? js_to_string(js, args[1]) : NULL;
    pat = hpe_canvas_pattern_new(img, cv, repeat_of(rep));
    return pat ? js_make_host(js, pat, HPE_HOST_CANVAS_PATTERN, &g_empty_vt) : js_null();
}
/* ---- line style methods ---- */

/**
 * @brief `setLineDash(array)` 实现 / Implementation of `setLineDash(array)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组 / Actual argument array
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 始终返回 `undefined` / Always `undefined`
 *
 * @note 段数超过 HPE_CANVAS_DASH_MAX 时截断；负数按 0 处理 / Truncated at HPE_CANVAS_DASH_MAX; negatives clamp to 0
 */
static JsValue ctx_set_line_dash(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    int n = 0, i = 0;
    HPE_UNUSED(ud);
    if (!c)
        return js_undef();
    c->dash_count = 0;
    if (argc < 1 || args[0].t != JS_OBJ || !args[0].obj)
        return js_undef();
    n = (int)js_to_number(js, js_obj_get(js, args[0].obj, "length"));
    if (n > HPE_CANVAS_DASH_MAX)
        n = HPE_CANVAS_DASH_MAX;
    for (i = 0; i < n; i++) {
        char key[16] = {0};
        float v = 0;
        snprintf(key, sizeof(key), "%d", i);
        v = (float)js_to_number(js, js_obj_get(js, args[0].obj, key));
        c->dash[i] = v < 0.0f ? 0.0f : v;
    }
    c->dash_count = n;
    return js_undef();
}

/**
 * @brief `getLineDash()` 实现 / Implementation of `getLineDash()`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] args 实参数组（未使用）/ Actual arguments (unused)
 * @param[in]     argc 参数个数（未使用）/ Argument count (unused)
 * @param[in,out] ud 宿主回调透传的用户数据（未使用）/ User data passed through to the host (unused)
 *
 * @return 由当前 dash 段组成的数组（始终为空数组之外的真数组）/ An array holding the current dash segments
 */
static JsValue ctx_get_line_dash(HpeJs *js, JsValue thisv, JsValue *args, int argc, void *ud)
{
    HpeCanvas *c = ctx_node(js, thisv);
    JsObj *arr = js_array_new(js);
    int i = 0;
    char key[16] = {0};
    HPE_UNUSED(args);
    HPE_UNUSED(argc);
    HPE_UNUSED(ud);
    if (c) {
        for (i = 0; i < c->dash_count; i++) {
            snprintf(key, sizeof(key), "%d", i);
            js_obj_set(js, arr, key, js_num(c->dash[i]));
        }
    }
    js_obj_set(js, arr, "length", js_num(c ? c->dash_count : 0));
    return js_objval(arr);
}
/* ---- style state helpers ---- */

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

/**
 * @brief 把 `lineCap` 字符串映射为枚举值 / Map a `lineCap` string to its enum value
 *
 * @param[in] s 字符串，可为 `NULL` / The string, may be NULL
 *
 * @return HPE_CANVAS_CAP_* 之一；未知值回退 butt / One of HPE_CANVAS_CAP_*, butt when unknown
 */
static int cap_of(const char *s)
{
    if (s && !strcmp(s, "round"))
        return HPE_CANVAS_CAP_ROUND;
    if (s && !strcmp(s, "square"))
        return HPE_CANVAS_CAP_SQUARE;
    return HPE_CANVAS_CAP_BUTT;
}

/**
 * @brief 把 lineCap 枚举值映射回字符串 / Map a `lineCap` enum back to its string
 *
 * @param[in] v 枚举值 / Enum value
 *
 * @return 字符串常量 / The string constant
 */
static const char *cap_name(int v)
{
    if (v == HPE_CANVAS_CAP_ROUND)
        return "round";
    if (v == HPE_CANVAS_CAP_SQUARE)
        return "square";
    return "butt";
}

/**
 * @brief 把 `lineJoin` 字符串映射为枚举值 / Map a `lineJoin` string to its enum value
 *
 * @param[in] s 字符串，可为 `NULL` / The string, may be NULL
 *
 * @return HPE_CANVAS_JOIN_* 之一 / One of HPE_CANVAS_JOIN_*
 */
static int join_of(const char *s)
{
    if (s && !strcmp(s, "round"))
        return HPE_CANVAS_JOIN_ROUND;
    if (s && !strcmp(s, "bevel"))
        return HPE_CANVAS_JOIN_BEVEL;
    return HPE_CANVAS_JOIN_MITER;
}

/**
 * @brief 把 lineJoin 枚举值映射回字符串 / Map a `lineJoin` enum back to its string
 *
 * @param[in] v 枚举值 / Enum value
 *
 * @return 字符串常量 / The string constant
 */
static const char *join_name(int v)
{
    if (v == HPE_CANVAS_JOIN_ROUND)
        return "round";
    if (v == HPE_CANVAS_JOIN_BEVEL)
        return "bevel";
    return "miter";
}

/**
 * @brief 把 `textAlign` 字符串映射为枚举值 / Map a `textAlign` string to its enum value
 *
 * @param[in] s 字符串，可为 `NULL` / The string, may be NULL
 *
 * @return HPE_CANVAS_ALIGN_* 之一；`"left"` 与 `"start"` 等价 / One of HPE_CANVAS_ALIGN_*; `"left"` equals `"start"`
 */
static int align_of(const char *s)
{
    if (s && !strcmp(s, "center"))
        return HPE_CANVAS_ALIGN_CENTER;
    if (s && (!strcmp(s, "right") || !strcmp(s, "end")))
        return HPE_CANVAS_ALIGN_RIGHT;
    return HPE_CANVAS_ALIGN_START;
}

/**
 * @brief 把 textAlign 枚举值映射回字符串 / Map a `textAlign` enum back to its string
 *
 * @param[in] v 枚举值 / Enum value
 *
 * @return 字符串常量 / The string constant
 */
static const char *align_name(int v)
{
    if (v == HPE_CANVAS_ALIGN_CENTER)
        return "center";
    if (v == HPE_CANVAS_ALIGN_RIGHT)
        return "right";
    return "start";
}

/**
 * @brief 把 `textBaseline` 字符串映射为枚举值 / Map a `textBaseline` string to its enum value
 *
 * @param[in] s 字符串，可为 `NULL` / The string, may be NULL
 *
 * @return HPE_CANVAS_BASELINE_* 之一 / One of HPE_CANVAS_BASELINE_*
 */
static int baseline_of(const char *s)
{
    if (s && !strcmp(s, "top"))
        return HPE_CANVAS_BASELINE_TOP;
    if (s && !strcmp(s, "middle"))
        return HPE_CANVAS_BASELINE_MIDDLE;
    if (s && !strcmp(s, "bottom"))
        return HPE_CANVAS_BASELINE_BOTTOM;
    if (s && !strcmp(s, "hanging"))
        return HPE_CANVAS_BASELINE_HANGING;
    if (s && !strcmp(s, "ideographic"))
        return HPE_CANVAS_BASELINE_IDEOGRAPHIC;
    return HPE_CANVAS_BASELINE_ALPHABETIC;
}

/**
 * @brief 把 textBaseline 枚举值映射回字符串 / Map a `textBaseline` enum back to its string
 *
 * @param[in] v 枚举值 / Enum value
 *
 * @return 字符串常量 / The string constant
 */
static const char *baseline_name(int v)
{
    switch (v) {
    case HPE_CANVAS_BASELINE_TOP: return "top";
    case HPE_CANVAS_BASELINE_MIDDLE: return "middle";
    case HPE_CANVAS_BASELINE_BOTTOM: return "bottom";
    case HPE_CANVAS_BASELINE_HANGING: return "hanging";
    case HPE_CANVAS_BASELINE_IDEOGRAPHIC: return "ideographic";
    default: return "alphabetic";
    }
}

/**
 * @brief 把字体族枚举映射成 CSS 家族名 / Map a font-family enum to a CSS family name
 *
 * @param[in] f 字体族 / Font family
 *
 * @return `serif` / `monospace` / `sans-serif` / The CSS family name
 */
static const char *family_name(int f)
{
    if (f == HPE_FONT_SERIF)
        return "serif";
    if (f == HPE_FONT_MONO)
        return "monospace";
    return "sans-serif";
}

/**
 * @brief 把字体状态回写成 CSS `font` 简写 / Write the font state back as a CSS `font` shorthand
 *
 * @param[in]     c 画布 / The canvas
 * @param[out]    out 接收文本的缓冲区 / Buffer that receives the text
 * @param[in]     n 缓冲容量（字节）/ Buffer capacity in bytes
 *
 * @return 无
 */
static void font_to_string(const HpeCanvas *c, char *out, size_t n)
{
    const char *weight = c->font_weight >= HPE_CANVAS_BOLD_WEIGHT ? "bold " : "";
    snprintf(out, n, "%s%gpx %s", weight, (double)c->font_size, family_name(c->font_family));
}

/**
 * @brief 读取线条状态属性（`lineCap` 等）/ Read a line-state property
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     c 画布 / The canvas
 * @param[in]     prop 属性名 / Property name
 * @param[out]    out 命中时接收属性值 / Receives the value on a hit
 *
 * @return 属性受支持返回 1，否则返回 0 / 1 when supported, otherwise 0
 */
static int prop_get_line(HpeJs *js, const HpeCanvas *c, const char *prop, JsValue *out)
{
    if (!strcmp(prop, "lineCap")) {
        *out = js_string(js, cap_name(c->line_cap));
        return 1;
    }
    if (!strcmp(prop, "lineJoin")) {
        *out = js_string(js, join_name(c->line_join));
        return 1;
    }
    if (!strcmp(prop, "miterLimit")) {
        *out = js_num(c->miter_limit);
        return 1;
    }
    if (!strcmp(prop, "lineDashOffset")) {
        *out = js_num(c->dash_offset);
        return 1;
    }
    return 0;
}

/**
 * @brief 读取文本状态属性（`font` 等）/ Read a text-state property
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     c 画布 / The canvas
 * @param[in]     prop 属性名 / Property name
 * @param[out]    out 命中时接收属性值 / Receives the value on a hit
 *
 * @return 属性受支持返回 1，否则返回 0 / 1 when supported, otherwise 0
 */
static int prop_get_text(HpeJs *js, const HpeCanvas *c, const char *prop, JsValue *out)
{
    char buf[HPE_CANVAS_FONT_STR_MAX] = {0};
    if (!strcmp(prop, "font")) {
        font_to_string(c, buf, sizeof(buf));
        *out = js_string(js, buf);
        return 1;
    }
    if (!strcmp(prop, "textAlign")) {
        *out = js_string(js, align_name(c->text_align));
        return 1;
    }
    if (!strcmp(prop, "textBaseline")) {
        *out = js_string(js, baseline_name(c->text_baseline));
        return 1;
    }
    return 0;
}

/**
 * @brief 读取上下文宿主属性 / Read a property of the context host
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] target 画布上下文指针 / The canvas context pointer
 * @param[in]     prop 属性名 / Property name
 * @param[out]    out 命中时接收属性值 / Receives the property value on a hit
 *
 * @return 属性受支持返回 1，否则返回 0 / 1 when the property is supported, otherwise 0
 *
 * @note 渐变与图案无反向映射，`fillStyle`/`strokeStyle` 恒回读最近一次的纯色 / Gradients and patterns have no reverse mapping, so the style getters always report the last solid colour
 */
static int ctx_get_prop(HpeJs *js, void *target, const char *prop, JsValue *out)
{
    HpeCanvas *c = (HpeCanvas *)target;
    char buf[16] = {0};
    if (!c)
        return 0;
    if (!strcmp(prop, "fillStyle") || !strcmp(prop, "strokeStyle")) {
        color_to_string(!strcmp(prop, "fillStyle") ? c->fill_style : c->stroke_style, buf, sizeof(buf));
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
    if (prop_get_line(js, c, prop, out) || prop_get_text(js, c, prop, out))
        return 1;
    return 0;
}

/**
 * @brief 写入线条状态属性（`lineCap` 等）/ Write a line-state property
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] c 画布 / The canvas
 * @param[in]     prop 属性名 / Property name
 * @param[in]     value 待写入的值 / Value to store
 *
 * @return 属性受支持返回 1，否则返回 0 / 1 when supported, otherwise 0
 *
 * @note `miterLimit` 小于 1 时按 1 处理 / A `miterLimit` below 1 is raised to 1
 */
static int prop_set_line(HpeJs *js, HpeCanvas *c, const char *prop, JsValue value)
{
    if (!strcmp(prop, "lineCap")) {
        c->line_cap = cap_of(js_to_string(js, value));
        return 1;
    }
    if (!strcmp(prop, "lineJoin")) {
        c->line_join = join_of(js_to_string(js, value));
        return 1;
    }
    if (!strcmp(prop, "miterLimit")) {
        c->miter_limit = (float)js_to_number(js, value);
        if (c->miter_limit < 1.0f)
            c->miter_limit = 1.0f;
        return 1;
    }
    if (!strcmp(prop, "lineDashOffset")) {
        c->dash_offset = (float)js_to_number(js, value);
        return 1;
    }
    return 0;
}

/**
 * @brief 写入文本状态属性（`font` 等）/ Write a text-state property
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] c 画布 / The canvas
 * @param[in]     prop 属性名 / Property name
 * @param[in]     value 待写入的值 / Value to store
 *
 * @return 属性受支持返回 1，否则返回 0 / 1 when supported, otherwise 0
 *
 * @note `textAlign` 与 `textBaseline` 经同一次 `hpe_canvas_set_text_align` 写回 / Both alignment properties go through the same `hpe_canvas_set_text_align` call
 */
static int prop_set_text(HpeJs *js, HpeCanvas *c, const char *prop, JsValue value)
{
    char *s = NULL;
    if (!strcmp(prop, "font")) {
        s = js_to_string(js, value);
        if (s)
            hpe_canvas_set_font(c, s);
        return 1;
    }
    if (!strcmp(prop, "textAlign")) {
        hpe_canvas_set_text_align(c, align_of(js_to_string(js, value)), c->text_baseline);
        return 1;
    }
    if (!strcmp(prop, "textBaseline")) {
        hpe_canvas_set_text_align(c, c->text_align, baseline_of(js_to_string(js, value)));
        return 1;
    }
    return 0;
}

/**
 * @brief 写入上下文宿主属性 / Write a property of the context host
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] target 画布上下文指针 / The canvas context pointer
 * @param[in]     prop 属性名 / Property name
 * @param[in]     value 待写入的值 / Value to store
 *
 * @return 属性受支持返回 1，否则返回 0 / 1 when the property is supported, otherwise 0
 *
 * @note 颜色字符串解析失败时保持原值；`globalAlpha` 被夹在 0..1；`fillStyle`/`strokeStyle` 赋渐变或图案宿主时切换绘制来源 / A colour string that fails to parse leaves the old value; `globalAlpha` is clamped to 0..1; assigning a gradient or pattern host to a style switches the paint source
 */
static int ctx_set_prop(HpeJs *js, void *target, const char *prop, JsValue value)
{
    HpeCanvas *c = (HpeCanvas *)target;
    HpeColor col = {0};
    char *s = NULL;
    int stroke = 0;
    if (!c)
        return 0;
    if (strcmp(prop, "fillStyle") && strcmp(prop, "strokeStyle") && strcmp(prop, "lineWidth") &&
        strcmp(prop, "globalAlpha"))
        return prop_set_line(js, c, prop, value) || prop_set_text(js, c, prop, value);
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
    stroke = strcmp(prop, "fillStyle") != 0;
    if (value.t == JS_OBJ && value.obj && value.obj->kind == JS_OBJ_HOST) {
        if (value.obj->host_type == HPE_HOST_CANVAS_GRADIENT) {
            hpe_canvas_set_gradient(c, (HpeCanvasGradient *)value.obj->host_ptr, stroke);
            return 1;
        }
        if (value.obj->host_type == HPE_HOST_CANVAS_PATTERN) {
            hpe_canvas_set_pattern(c, (HpeCanvasPattern *)value.obj->host_ptr, stroke);
            return 1;
        }
    }
    s = js_to_string(js, value);
    if (s && hpe_color_parse(s, &col))
        hpe_canvas_set_color(c, col, stroke);
    return 1;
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
    { "fill",           ctx_fill,         0 },
    { "stroke",         ctx_noarg,        2 },
    { "save",           ctx_noarg,        3 },
    { "restore",        ctx_noarg,        4 },
    { "resetTransform", ctx_noarg,        5 },
    { "moveTo",         ctx_move_line,    0 },
    { "lineTo",         ctx_move_line,    1 },
    { "arc",            ctx_arc,          0 },
    { "rect",           ctx_rect,         0 },
    { "bezierCurveTo",  ctx_bezier,       0 },
    { "quadraticCurveTo", ctx_quadratic,  0 },
    { "ellipse",        ctx_ellipse,      0 },
    { "arcTo",          ctx_arc_to,       0 },
    { "translate",      ctx_translate,    0 },
    { "scale",          ctx_scale,        0 },
    { "rotate",         ctx_rotate,       0 },
    { "transform",      ctx_transform,    0 },
    { "setTransform",   ctx_set_transform, 0 },
    { "getTransform",   ctx_get_transform, 0 },
    { "setLineDash",    ctx_set_line_dash, 0 },
    { "getLineDash",    ctx_get_line_dash, 0 },
    { "fillText",       ctx_fill_text,    0 },
    { "strokeText",     ctx_stroke_text,  0 },
    { "measureText",    ctx_measure_text, 0 },
    { "drawImage",      ctx_draw_image,   0 },
    { "toDataURL",      ctx_to_data_url,  0 },
    { "createLinearGradient", ctx_create_gradient, 0 },
    { "createRadialGradient", ctx_create_gradient, 1 },
    { "createConicGradient",  ctx_create_gradient, 2 },
    { "createPattern",  ctx_create_pattern, 0 },
    { "getImageData",   ctx_get_image_data, 0 },
    { "putImageData",   ctx_put_image_data, 0 },
    { NULL, NULL, 0 }
};

/**
 * @brief 把 2D 方法表挂到宿主对象上 / Attach the 2D method table to a host object
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[out]    obj 接收方法的宿主对象 / Host object that receives the methods
 *
 * @return 无
 */
static void attach_methods(HpeJs *js, JsValue obj)
{
    const CtxMethod *m = NULL;
    for (m = ctx_methods; m->name; m++)
        js_obj_set(js, obj.obj, m->name,
                   js_objval(js_native_new(js, m->fn, (void *)m->ud)));
}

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
    if (obj.t == JS_OBJ && obj.obj)
        attach_methods(js, obj);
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
