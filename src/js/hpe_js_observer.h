/* Hope UI Engine - JavaScript ResizeObserver / IntersectionObserver bridge (v0.28) */
#ifndef HPE_JS_OBSERVER_H
#define HPE_JS_OBSERVER_H

#include "js/hpe_js.h"

/**
 * @brief 注册 `ResizeObserver` 与 `IntersectionObserver` 构造函数 / Register the `ResizeObserver` and `IntersectionObserver` constructors
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 *
 * @note 由 `hpe_js_dom_install` 调用；状态挂在解释器上，随 JS 上下文销毁 / Called by `hpe_js_dom_install`; the state is attached to the interpreter and dies with the JS context
 *
 * @see hpe_js_observers_reset
 */
void hpe_js_observer_install(HpeJs *js);

/**
 * @brief 检查所有观察者的目标几何并投递变化回调 / Check every observer's targets and deliver change callbacks
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 *
 * @note 由引擎在 tick 与渲染前调用；仅在尺寸/相交状态变化时回调，重入时直接返回 / Called by the engine on each tick and before rendering; callbacks fire only when size or intersection state changes, and re-entrant calls return immediately
 *
 * @see hpe_js_observer_install
 */
void hpe_js_observers_pump(HpeJs *js);

/**
 * @brief 摘除某 JS 上下文的全部观察者 / Drop every observer belonging to a JS context
 *
 * @param[in,out] js 即将销毁的 JS 上下文 / The JS context about to be destroyed
 *
 * @note 必须在 `hpe_js_destroy` 之前调用，避免帧泵碰到已释放的 arena / Must run before `hpe_js_destroy` so the frame pump never touches a freed arena
 */
void hpe_js_observers_reset(HpeJs *js);

#endif /* HPE_JS_OBSERVER_H */
