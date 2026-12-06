/* Hope UI Engine - javascript DOM bridge */
#ifndef HPE_JS_DOM_H
#define HPE_JS_DOM_H

#include "dom/hpe_dom.h"
#include "js/hpe_js.h"

enum {
    HPE_HOST_DOCUMENT = 1,
    HPE_HOST_ELEMENT = 2,
    HPE_HOST_STYLE = 3,
    HPE_HOST_FRAGMENT = 4,
    /* a MutationObserver host object (its own methods live as own properties) */
    HPE_HOST_MUTATION_OBSERVER = 5,
    /* an element's `dataset` (accesses `data-*` attributes on the element) */
    HPE_HOST_DATASET = 6,
    /* a `getComputedStyle` result (reads the laid-out box style) */
    HPE_HOST_COMPUTED = 7,
    /* a Text node (nodeType 3, `data`/`textContent`, tree links) */
    HPE_HOST_TEXT = 8,
    /* a `localStorage` / `sessionStorage` area (keys are properties) */
    HPE_HOST_STORAGE = 9,
    /* `window.getSelection()` result (reads the engine's page selection) */
    HPE_HOST_SELECTION = 10,
    /* `canvas.getContext('2d')` result (wraps a canvas surface) */
    HPE_HOST_CANVAS_CTX = 11,
    /* a drag event's `dataTransfer` (shared across one drag operation) */
    HPE_HOST_DATA_TRANSFER = 12,
    /* a canvas gradient object (`createLinearGradient` &c) */
    HPE_HOST_CANVAS_GRADIENT = 13,
    /* a canvas pattern object (`createPattern`) */
    HPE_HOST_CANVAS_PATTERN = 14
};

/**
 * @brief 注册 `document` 宿主对象及其虚表 / Register the `document` host object and its vtables
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] document 文档根 DOM 节点 / The document root DOM node
 *
 * @note 同时注册元素与样式表的属性拦截虚表 / Also registers the element and stylesheet property-access vtables
 *
 * @see hpe_js_dom_node_value
 */
void hpe_js_dom_install(HpeJs *js, HpeDomNode *document);

/**
 * @brief 把 DOM 节点包装成脚本可见的宿主值 / Wrap a DOM node in the host value scripts see
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] node 待包装的 DOM 节点 / The DOM node to wrap
 *
 * @return 携带元素或片段虚表的宿主值 / The host value carrying the element or fragment vtable
 *
 * @note MutationObserver 桥用它把完全可用的节点作为记录 `target` 交回脚本 / The MutationObserver bridge uses it to hand a fully usable node back as a record's `target`
 */
JsValue hpe_js_dom_node_value(HpeJs *js, HpeDomNode *node);

/**
 * @brief 向目标节点及其祖先派发事件（冒泡）/ Dispatch an event to a target node and its ancestors with bubbling
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] target 事件目标节点 / The event target node
 * @param[in]     type 事件类型名（如 `click`）/ The event type name, such as `click`
 * @param[in]     clientX 客户端 X 坐标 / Client X coordinate
 * @param[in]     clientY 客户端 Y 坐标 / Client Y coordinate
 *
 * @return 有处理函数被调用返回 1 / 1 when any handler was invoked
 *
 * @note 传给处理函数的事件对象为 `{ type, clientX, clientY, target, currentTarget, preventDefault }` / Handlers receive an event object shaped like `{ type, clientX, clientY, target, currentTarget, preventDefault }`
 */
int hpe_js_dom_dispatch(HpeJs *js, HpeDomNode *target, const char *type, int clientX,
                        int clientY);

/**
 * @brief 事件初始化数据 / Extra data carried by an event
 *
 * @note 只有该事件类型相关的字段会被读入事件对象；其余保持默认 0 / Only the fields relevant to the event type are copied onto the event object; the rest stay at 0
 */
typedef struct HpeJsEventInit {
    int client_x;        /* pointer events */
    int client_y;
    int delta_x;         /* wheel: all three axes, in `delta_mode` units */
    int delta_y;
    int delta_z;
    int delta_mode;      /* 0 = pixels, 1 = lines, 2 = pages */
    int button;          /* pointer/mouse: 0 left, 1 middle, 2 right */
    int buttons;         /* pointer: bitmask 1 left, 2 right, 4 middle */
    int pointer_id;      /* pointer: stable identity (1 = mouse) */
    int is_primary;      /* pointer: 1 for the primary pointer */
    int key_code;        /* keyboard: the legacy numeric code */
    int ctrl;            /* modifier flags, keyboard and pointer alike */
    int shift;
    int alt;
    int meta;
    int repeat;          /* keyboard: 1 while the key is held down */
    int no_bubble;       /* 1 to keep the event on its target only (a `bubbles: false` Event) */
    const char *key;     /* keyboard: the printable key name (`a`, `Enter`) */
    const char *code;    /* keyboard: the physical key code (`KeyA`) */
    const char *pointer_type; /* pointer: `"mouse"`, `"pen"` or `"touch"` */
    const char *data;    /* composition events: the current composition string */
    const char *new_state; /* toggle/beforetoggle: `"open"` or `"closed"` */
    HpeDomNode *related; /* mouseover/mouseout: where the pointer came from or went to */
    JsObj *data_transfer; /* drag events: the shared DataTransfer object */
} HpeJsEventInit;

/**
 * @brief 派发一个带附加数据的事件 / Dispatch an event carrying extra data
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] target 事件目标节点 / The event target node
 * @param[in]     type 事件类型名 / The event type name
 * @param[in]     init 附加数据；传 `NULL` 表示全默认 / Extra data, or `NULL` for all defaults
 *
 * @return 有处理函数被调用返回 1 / 1 when any handler was invoked
 *
 * @note 事件流与 `hpe_js_dom_dispatch` 一致；键盘事件用 `key`/`code`/`keyCode` 与修饰键，
 *       滚轮事件用 `deltaX`/`deltaY`/`deltaMode`，进出事件用 `relatedTarget`
 *       The flow matches `hpe_js_dom_dispatch`; keyboard events carry `key`/`code`/`keyCode` and the modifiers, wheel events carry `deltaX`/`deltaY`/`deltaMode`, and enter/leave events carry `relatedTarget`
 *
 * @see hpe_js_dom_dispatch
 */
int hpe_js_dom_dispatch_ex(HpeJs *js, HpeDomNode *target, const char *type,
                           const HpeJsEventInit *init);

/**
 * @brief 派发一个可取消事件并回报默认行为是否被阻止 / Dispatch a cancelable event and report whether the default was prevented
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] target 事件目标节点 / The event target node
 * @param[in]     type 事件类型名（如 `submit` / `reset`）/ The event type name (`submit` / `reset`)
 * @param[in]     init 附加数据；传 `NULL` 表示全默认 / Extra data, or `NULL` for all defaults
 * @param[out]    prevented 处理函数调用 `preventDefault` 时置 1，可为 `NULL` / Set to 1 when a handler called `preventDefault`, may be `NULL`
 *
 * @return 有处理函数被调用返回 1 / 1 when any handler was invoked
 *
 * @note 事件对象带真正生效的 `preventDefault()`；嵌套的取消派发共享同一回报槽 /
 *       The event object carries a working `preventDefault()`; nested cancelable dispatches share one reporting slot
 */
int hpe_js_dom_dispatch_cancelable(HpeJs *js, HpeDomNode *target, const char *type,
                                   const HpeJsEventInit *init, int *prevented);

/**
 * @brief 只在目标节点上触发、不传播的事件 / Dispatch an event on the target only, without propagation
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in,out] target 事件目标节点 / The event target node
 * @param[in]     type 事件类型名 / The event type name
 * @param[in]     init 附加数据；传 `NULL` 表示全默认 / Extra data, or `NULL` for all defaults
 *
 * @return 有处理函数被调用返回 1 / 1 when any handler was invoked
 *
 * @note `mouseenter` / `mouseleave` 不冒泡，用它派发；`relatedTarget` 照常写入 / `mouseenter` and `mouseleave` do not bubble, so they go through here; `relatedTarget` is still recorded
 */
int hpe_js_dom_dispatch_self(HpeJs *js, HpeDomNode *target, const char *type,
                             const HpeJsEventInit *init);

/**
 * @brief 注册焦点变化回调 / Register the focus-change callback
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     fn 回调；`el.focus()` / `el.blur()` 时以目标节点（或 NULL 表示失焦）调用 / The callback, invoked with the target node (or NULL to blur) when `el.focus()` / `el.blur()` runs
 * @param[in,out] ud 传给回调的用户数据 / User data handed to the callback
 *
 * @note 引擎用它把 `:focus` 状态同步到真实焦点并触发重排 / The engine uses it to mirror `:focus` onto the real focus and trigger a relayout
 */
void hpe_js_dom_set_focus_hook(HpeJs *js, void (*fn)(void *ud, HpeDomNode *node), void *ud);

/**
 * @brief 注册表单语义回调（`form.submit()` / `form.reset()` 的引擎侧行为）/ Register the form-semantics callback (the engine side of `form.submit()` / `form.reset()`)
 *
 * @param[in]     fn 回调；`kind` 为 0（`submit` 绕过事件直接跳转 `action`）或 1（`reset` 恢复默认值）/ The callback; `kind` is 0 (`submit`: navigate to `action` bypassing events) or 1 (`reset`: restore the defaults)
 * @param[in,out] ud 用户数据 / User data
 */
void hpe_js_dom_set_form_hook(void (*fn)(void *ud, HpeDomNode *form, int kind), void *ud);

/**
 * @brief 注册 `<dialog>` 语义回调（show/showModal/close 的引擎侧行为）/ Register the `<dialog>` semantics callback
 *
 * @param[in]     fn 回调；`kind` 为 0（show）、1（showModal）或 2（close）/ The callback; `kind` is 0 (show), 1 (showModal) or 2 (close)
 * @param[in,out] ud 用户数据 / User data
 */
void hpe_js_dom_set_dialog_hook(void (*fn)(void *ud, HpeDomNode *dialog, int kind), void *ud);

/**
 * @brief 注册“立即排版”回调 / Register the layout-now callback
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     fn 回调；几何读取器（`offsetWidth` 等）在读值前调用它 / The callback invoked by the geometry getters (`offsetWidth` and friends) before they read a value
 * @param[in,out] ud 传给回调的用户数据 / User data handed to the callback
 *
 * @note 浏览器在这一类读取上会强制布局；引擎借此把脚本刚建、尚未参与排版的元素也量到尺寸 / Browsers force layout on these reads; this lets the engine measure elements a script just built and that have not taken part in a layout yet
 */
void hpe_js_dom_set_layout_hook(HpeJs *js, void (*fn)(void *ud), void *ud);

/**
 * @brief 注册视口查询回调 / Register the viewport-query callback
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     fn 回调；填入视口尺寸与滚动偏移 / The callback, which fills in the viewport size and scroll offsets
 * @param[in,out] ud 传给回调的用户数据 / User data handed to the callback
 *
 * @note `getBoundingClientRect` 要用它把文档坐标换算成视口坐标 / `getBoundingClientRect` uses it to map document coordinates onto the viewport
 */
void hpe_js_dom_set_viewport_hook(HpeJs *js,
                                  void (*fn)(void *ud, float *w, float *h, float *sx, float *sy),
                                  void *ud);

/**
 * @brief 注册滚动操作回调 / Register the scroll-operation callback
 *
 * @param[in]     fn 回调；node 为 NULL 表示文档，否则为目标元素 / Callback; NULL node means the document, otherwise the target element
 * @param[in,out] ud 用户数据 / User data
 *
 * @note kind: 0 = scrollTo(x,y), 1 = scrollBy(x,y), 2 = scrollIntoView(element),
 *       3 = element.scrollTop=y, 4 = element.scrollLeft=x / See the kinds listed
 */
void hpe_js_dom_set_scroll_hook(void (*fn)(void *ud, HpeDomNode *node, int kind, float x, float y),
                                void *ud);

/**
 * @brief 注册校验报告回调 / Register the validity-report callback
 *
 * @param[in]     fn 回调；node 为未通过约束的控件，msg 为 validationMessage 文本 /
 *                    Callback; node is the failed control, msg its validationMessage
 * @param[in,out] ud 用户数据 / User data
 *
 * @note `reportValidity()` 约束未通过时调用一次；引擎据此绘制校验气泡 /
 *       Called once when `reportValidity()` fails its constraints; the engine
 *       paints the validation bubble from it
 */
void hpe_js_dom_set_validity_hook(void (*fn)(void *ud, HpeDomNode *node, const char *msg),
                                  void *ud);

/**
 * @brief 注册滚动偏移读取回调 / Register the scroll-offset getter
 *
 * @param[in]     fn 回调；axis 0 = 横向、1 = 纵向；node NULL 表示文档 / Callback; axis 0 = x, 1 = y; NULL node = document
 * @param[in,out] ud 用户数据 / User data
 */
void hpe_js_dom_set_scroll_getter(float (*fn)(void *ud, HpeDomNode *node, int axis), void *ud);

/**
 * @brief 注册 document.write 回调 / Register the document.write callback
 *
 * @param[in]     fn 回调，接收待写入的 HTML 文本 / Callback receiving the HTML text to write
 * @param[in,out] ud 用户数据 / User data
 */
void hpe_js_dom_set_write_hook(void (*fn)(void *ud, const char *text), void *ud);

/**
 * @brief 注册 Fullscreen 状态回调 / Register the Fullscreen state callback
 *
 * @param[in]     fn 回调；kind 0 = 请求全屏（node 为目标）、1 = 退出全屏（node 为原目标）/ Callback; kind 0 = request (node is the target), 1 = exit (node is the previous target)
 * @param[in,out] ud 用户数据 / User data
 *
 * @note 引擎据此注入/恢复全屏元素的固定定位样式并派发 `fullscreenchange` / The engine injects/restores the fullscreen element's fixed-position style and dispatches `fullscreenchange`
 */
void hpe_js_dom_set_fullscreen_hook(void (*fn)(void *ud, HpeDomNode *node, int kind), void *ud);

/**
 * @brief 读取元素的视口矩形 / Read an element's viewport-space rectangle
 *
 * @param[in,out] js   JS 运行时上下文 / JS runtime context
 * @param[in]     node 目标元素 / Target element
 * @param[out]    x    左边界 / Left edge
 * @param[out]    y    上边界 / Top edge
 * @param[out]    w    宽度 / Width
 * @param[out]    h    高度 / Height
 *
 * @return 元素已有盒时返回 1 / 1 when the element has a layout box
 *
 * @note 读取前强制布局，与 `getBoundingClientRect` 一致 / Forces layout before reading, like `getBoundingClientRect`
 *
 * @see hpe_js_dom_viewport
 */
int hpe_js_dom_node_rect(HpeJs *js, HpeDomNode *node, float *x, float *y, float *w, float *h);

/**
 * @brief 读取视口尺寸 / Read the viewport size
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[out]    w  视口宽度 / Viewport width
 * @param[out]    h  视口高度 / Viewport height
 *
 * @see hpe_js_dom_node_rect
 */
void hpe_js_dom_viewport(HpeJs *js, float *w, float *h);

/**
 * @brief 查询当前拥有 `:focus` 的元素 / Query the element that currently owns `:focus`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 *
 * @return 焦点元素，无焦点时返回 `NULL` / The focused element, or `NULL` when nothing is focused
 */
HpeDomNode *hpe_js_dom_active_element(HpeJs *js);

/**
 * @brief 取本次拖放操作共享的 `DataTransfer` 对象 / Get the `DataTransfer` shared by the current drag
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 *
 * @return 挂在全局对象上的 DataTransfer 宿主对象 / The DataTransfer host object anchored on the global object
 *
 * @note 对象首次访问时创建并挂到全局隐藏属性上，因此 GC 能追到它；`setData` 写入的
 *       字符串保存在对象自身的 `_data_<format>` 属性里，可跨 dragstart/drop 存活
 *       Created on first access and anchored to a hidden global property so the GC can
 *       reach it; `setData` strings live in the object's own `_data_<format>` properties
 *       and survive across dragstart through drop
 */
JsObj *hpe_js_dom_drag_data(HpeJs *js);

/**
 * @brief 清空当前 `DataTransfer` 的文件与格式数据 / Clear the current `DataTransfer`'s files and format data
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 */
void hpe_js_dom_drag_data_clear(HpeJs *js);

/**
 * @brief 向当前 `DataTransfer.files` 追加一个路径 / Append a path to the current `DataTransfer.files`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     path 本地文件（UTF-8）/ A local file path in UTF-8
 *
 * @note 同时写入 `text/uri-list` 格式，使 `getData('text/uri-list')` 可用 /
 *       Also fills the `text/uri-list` format so `getData('text/uri-list')` works
 */
void hpe_js_dom_drag_data_add_file(HpeJs *js, const char *path);

/**
 * @brief 查询指定指针当前被哪个元素捕获 / Query which element currently captures a pointer
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     pointer_id 指针标识 / Pointer identity
 *
 * @return 捕获元素；未捕获返回 `NULL` / The capturing element, or `NULL` when none
 *
 * @note 引擎派发 pointermove/up 时先查此表，把事件重定向到捕获元素 /
 *       The engine consults this table when dispatching pointermove/up and redirects to the capture target
 */
HpeDomNode *hpe_js_dom_capture_target(HpeJs *js, int pointer_id);

/**
 * @brief 取元素宿主的属性虚表（供自定义元素实例绑定）/ Get the element host vtable
 *
 * @return 元素宿主虚表 / The element host vtable
 */
const HpeJsHostVt *hpe_js_dom_element_vt(void);

#endif /* HPE_JS_DOM_H */
