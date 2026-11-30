/* Hope UI Engine - real Symbol primitive
 *
 * A symbol is a primitive type (`JS_SYMBOL`), not an object, so `typeof` and
 * `===` behave per spec: two `Symbol("k")` calls are distinct, and only
 * `Symbol.for("k")` hands back a shared one from the global registry.
 *
 * Property keys must reach the object model as `char *`, so a symbol-keyed
 * property is stored under a synthetic key of the form "\x01#<id>". The
 * leading `\x01` is what keeps those properties out of `Object.keys`, for-in,
 * `JSON.stringify` and object spread, matching the spec's rule that symbols
 * are never enumerated as string keys.
 *
 * Scope: no `Symbol.prototype[Symbol.toPrimitive]` hook plumbing beyond
 * `String()`/`description`/`toString`, and no `Object.getOwnPropertySymbols`.
 */
#include <stdio.h>
#include <string.h>

#include "js/hpe_js_internal.h"

struct HpeSymbol {
    long long id;
    char *desc; /* may be NULL for an anonymous symbol */
    int well_known; /* a built-in like Symbol.iterator: keyed by its own name */
};

static long long g_sym_next = 1;

/**
 * @brief 新建一个唯一符号 / Create a fresh unique symbol
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     desc 描述文本，可为 `NULL` / Description, may be `NULL`
 *
 * @return 类型为 `JS_SYMBOL` 的值 / A value of type `JS_SYMBOL`
 *
 * @note 每次调用都得到新的身份，这正是 `Symbol("k") !== Symbol("k")` 的来源 / Every call yields a new identity, which is exactly why `Symbol("k") !== Symbol("k")`
 */
JsValue js_symbol_new(HpeJs *js, const char *desc)
{
    HpeSymbol *s = (HpeSymbol *)hpe_js_alloc(js, sizeof(HpeSymbol));
    JsValue v = {0};
    s->id = g_sym_next++;
    s->desc = desc ? hpe_js_strdup(js, desc) : NULL;
    s->well_known = 0;
    v.t = JS_SYMBOL;
    v.num = 0;
    v.str = NULL;
    v.obj = NULL;
    v.big = NULL;
    v.sym = s;
    return v;
}

/**
 * @brief 建立一个知名符号 / Create a well-known symbol
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     desc 符号名，形如 `"Symbol.iterator"` / The symbol name, e.g. `"Symbol.iterator"`
 *
 * @return 类型为 `JS_SYMBOL` 的值 / A value of type `JS_SYMBOL`
 *
 * @note 知名符号的属性键就是它自己的名字，因此内建代码书写 `obj["Symbol.iterator"]` 与用户书写 `obj[Symbol.iterator]` 命中同一槽位；匿名符号没有这样一个稳定键，只能走合成键 / A well-known symbol keys properties under its own name, so the built-in literal `obj["Symbol.iterator"]` and user code `obj[Symbol.iterator]` reach one slot; an ordinary symbol has no such stable name and uses a synthetic key instead
 */
JsValue js_symbol_well_known(HpeJs *js, const char *desc)
{
    JsValue v = js_symbol_new(js, desc);
    v.sym->well_known = 1;
    return v;
}

/**
 * @brief 判断值是否为符号原语 / Test whether a value is a symbol primitive
 *
 * @param[in]     v 值 / Value
 *
 * @return 类型为 `JS_SYMBOL` 且带符号载荷返回 1，否则返回 0 / 1 when the value is a `JS_SYMBOL` with a payload, otherwise 0
 */
int js_is_symbol(JsValue v)
{
    return v.t == JS_SYMBOL && v.sym != NULL;
}

/**
 * @brief 取符号的唯一标识 / Read a symbol's unique identity
 *
 * @param[in]     v 值 / Value
 *
 * @return 符号的 `id`；不是符号时返回 0 / The symbol's `id`, or 0 when the value is not a symbol
 */
long long js_symbol_id(JsValue v)
{
    return js_is_symbol(v) ? v.sym->id : 0;
}

/**
 * @brief 取符号的描述文本 / Read a symbol's description text
 *
 * @param[in]     v 值 / Value
 *
 * @return 符号的描述；匿名符号或非符号时返回 `NULL` / The description, or `NULL` for an anonymous symbol or a non-symbol
 */
const char *js_symbol_desc(JsValue v)
{
    return js_is_symbol(v) ? v.sym->desc : NULL;
}

/**
 * @brief 把符号转成属性键 / Render a symbol as a property key
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     v 符号值 / The symbol value
 *
 * @return arena 中的合成键 `"\x01#<id>"` / A synthetic key in the arena, `"\x01#<id>"`
 */
char *js_symbol_key(HpeJs *js, JsValue v)
{
    char buf[32] = {0};
    if (js_is_symbol(v) && v.sym->well_known && v.sym->desc)
        return hpe_js_strdup(js, v.sym->desc);
    snprintf(buf, sizeof(buf), "\x01#%lld", js_symbol_id(v));
    return hpe_js_strdup(js, buf);
}

/**
 * @brief 判断属性键是否代表符号 / Test whether a property key represents a symbol
 *
 * @param[in] key 属性键 / Property key
 *
 * @return 是符号键返回 1 / 1 when the key stands for a symbol
 *
 * @note 该判定也是枚举时过滤符号属性的依据；知名符号用的是 `"Symbol.xxx"` 这样的自然名，普通符号用 `"\x01#<id>"` 合成名 / The same test filters symbol properties out of enumeration; well-known symbols use a natural name like `"Symbol.xxx"`, ordinary ones a synthetic `"\x01#<id>"`
 */
int js_key_is_symbol(const char *key)
{
    if (key == NULL)
        return 0;
    if (key[0] == '\x01' && key[1] == '#')
        return 1;
    return !strncmp(key, "Symbol.", 7);
}

/**
 * @brief 求符号的描述文本（形如 `Symbol(desc)`）/ Render a symbol's description text, of the form `Symbol(desc)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     v 符号值 / The symbol value
 *
 * @return arena 中的字符串 / A string in the arena
 */
char *js_symbol_text(HpeJs *js, JsValue v)
{
    const char *d = js_symbol_desc(v);
    /* well-known symbols already carry their full "Symbol.xxx" name */
    if (js_is_symbol(v) && v.sym->well_known && d)
        return hpe_js_strdup(js, d);
    /* "Symbol(" + desc + ")" + NUL */
    {
        size_t n = 10 + (d ? strlen(d) : 0);
        char *out = (char *)hpe_js_alloc(js, n);
        snprintf(out, n, "Symbol(%s)", d ? d : "");
        return out;
    }
}
/* ---------------- global registry ---------------- */


/**
 * @brief 实现全局符号注册表的 `Symbol.for` 语义 / Implement `Symbol.for` over the global symbol registry
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     key 注册键，空指针按空串处理 / Registry key; a NULL pointer is treated as the empty string
 *
 * @return 注册表中已有的符号，否则新建并登记后返回 / The symbol already in the registry, or a freshly created and registered one
 *
 * @note 首次调用时惰性创建 `js->symbol_registry`，其原型置 `NULL` / The registry object is created lazily on first use with a `NULL` prototype
 */

JsValue js_symbol_for(HpeJs *js, const char *key)
{
    JsValue existing = {0};
    if (!js->symbol_registry) {
        js->symbol_registry = js_object_raw(js);
        js->symbol_registry->proto = NULL;
    }
    existing = js_obj_get(js, js->symbol_registry, key ? key : "");
    if (js_is_symbol(existing))
        return existing;
    {
        JsValue s = js_symbol_new(js, key);
        js_obj_set(js, js->symbol_registry, key ? key : "", s);
        return s;
    }
}

/**
 * @brief 实现 `Symbol.keyFor`：反查注册键 / Implement `Symbol.keyFor` by reverse-looking up the registry key
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     v 值 / Value
 *
 * @return 命中注册表时返回描述字符串，否则返回 `undefined` / The description string when the registry matches, otherwise `undefined`
 *
 * @note 非符号、匿名符号或尚无注册表时直接返回 `undefined` / Returns `undefined` immediately for a non-symbol, an anonymous symbol, or when the registry is absent
 */
JsValue js_symbol_key_for(HpeJs *js, JsValue v)
{
    JsValue got = {0};
    if (!js_is_symbol(v) || !v.sym->desc || !js->symbol_registry)
        return js_undef();
    got = js_obj_get(js, js->symbol_registry, v.sym->desc);
    return js_values_equal(js, got, v, 1) ? js_string(js, v.sym->desc) : js_undef();
}
/* ---------------- native surface ---------------- */


/**
 * @brief 安全取第 i 个实参 / Safely read argument i
 *
 * @param[in,out] a 实参数组，可为 `NULL` / The argument array, may be `NULL`
 * @param[in]     argc 参数个数 / Argument count
 * @param[in]     i 要读取的实参下标 / Index of the argument to read
 *
 * @return 第 i 个实参；数组为空或下标越界时返回 `undefined` / Argument i, or `undefined` when the array is NULL or the index is out of range
 */

static JsValue sym_arg(JsValue *a, int argc, int i)
{
    return (a && i < argc) ? a[i] : js_undef();
}

/**
 * @brief `Symbol(desc)` 构造函数实现 / Implementation of the `Symbol(desc)` constructor
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] a 操作数 / Operand
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据 / Opaque user data passed through to the host
 *
 * @return 新建的唯一符号 / A fresh unique symbol
 *
 * @note 无参或首参为 `undefined` 时描述为 `NULL`，否则把实参转成字符串作描述 / A missing or `undefined` first argument yields a `NULL` description, otherwise the argument is converted to a string
 */
static JsValue native_symbol(HpeJs *js, JsValue thisv, JsValue *a, int argc, void *ud)
{
    JsValue d = sym_arg(a, argc, 0);
    HPE_UNUSED(thisv);
    HPE_UNUSED(ud);
    return js_symbol_new(js, d.t == JS_UNDEF ? NULL : js_to_string(js, d));
}

/**
 * @brief `Symbol.for(key)` 的本地实现 / Native implementation of `Symbol.for(key)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] a 操作数 / Operand
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据 / Opaque user data passed through to the host
 *
 * @return 注册表中的共享符号 / The shared symbol from the registry
 *
 * @warning 首参为符号时抛出 `TypeError`（`Cannot convert a Symbol to a string`），随后仍继续查询 / A symbol first argument throws `TypeError` (`Cannot convert a Symbol to a string`) and execution still continues
 */
static JsValue sym_for(HpeJs *js, JsValue thisv, JsValue *a, int argc, void *ud)
{
    JsValue k = sym_arg(a, argc, 0);
    HPE_UNUSED(thisv);
    HPE_UNUSED(ud);
    if (k.t == JS_SYMBOL)
        js_throw_value(js, js_make_error(js, "TypeError", "Cannot convert a Symbol to a string"));
    return js_symbol_for(js, js_to_string(js, k));
}

/**
 * @brief `Symbol.keyFor(sym)` 的本地实现 / Native implementation of `Symbol.keyFor(sym)`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] a 操作数 / Operand
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据 / Opaque user data passed through to the host
 *
 * @return 命中注册表的键字符串，否则 `undefined` / The registry key string, otherwise `undefined`
 */
static JsValue sym_key_for(HpeJs *js, JsValue thisv, JsValue *a, int argc, void *ud)
{
    HPE_UNUSED(thisv);
    HPE_UNUSED(ud);
    return js_symbol_key_for(js, sym_arg(a, argc, 0));
}

/**
 * @brief 取接收符号（拒绝其他类型）/ Require a symbol receiver
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 接收者 / The receiver
 *
 * @return 该符号；不是符号时抛 `TypeError` 并返回 `undefined` / The symbol, or `undefined` after throwing `TypeError`
 *
 * @note 通过 `Object(sym)` 得到的包装对象会经 `js_primitive_of` 解回符号 / A wrapper from `Object(sym)` unwraps back through `js_primitive_of`
 */
static JsValue sym_this(HpeJs *js, JsValue thisv)
{
    if (js_is_symbol(thisv))
        return thisv;
    if (thisv.t == JS_OBJ && thisv.obj) {
        JsValue p = js_primitive_of(js, thisv);
        if (js_is_symbol(p))
            return p;
    }
    js_throw_value(js, js_make_error(js, "TypeError", "Not a symbol"));
    return js_undef();
}

/**
 * @brief `Symbol.prototype.toString` 实现 / Implementation of `Symbol.prototype.toString`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] a 操作数 / Operand
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据 / Opaque user data passed through to the host
 *
 * @return 形如 `Symbol(desc)` 的字符串；接收者非符号时抛 `TypeError` / A string of the form `Symbol(desc)`; throws `TypeError` when the receiver is not a symbol
 */
static JsValue sym_to_string(HpeJs *js, JsValue thisv, JsValue *a, int argc, void *ud)
{
    HPE_UNUSED(a);
    HPE_UNUSED(argc);
    HPE_UNUSED(ud);
    return js_string(js, js_symbol_text(js, sym_this(js, thisv)));
}

/**
 * @brief `Symbol.prototype.valueOf` 实现 / Implementation of `Symbol.prototype.valueOf`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 调用时的 this 值 / The `this` value of the call
 * @param[in,out] a 操作数 / Operand
 * @param[in]     argc 参数个数 / Argument count
 * @param[in,out] ud 宿主回调透传的用户数据 / Opaque user data passed through to the host
 *
 * @return 接收符号原语；接收者非符号时抛 `TypeError` / The symbol primitive; throws `TypeError` when the receiver is not a symbol
 */
static JsValue sym_value_of(HpeJs *js, JsValue thisv, JsValue *a, int argc, void *ud)
{
    HPE_UNUSED(a);
    HPE_UNUSED(argc);
    HPE_UNUSED(ud);
    return sym_this(js, thisv);
}

/**
 * @brief `Symbol.prototype.description` 的取值器 / Getter for `Symbol.prototype.description`
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[in]     thisv 接收者 / The receiver
 * @param[in,out] a 实参数组（未使用）/ Argument array (unused)
 * @param[in]     argc 实参个数（未使用）/ Argument count (unused)
 * @param[in,out] ud 用户数据（未使用）/ User data (unused)
 *
 * @return 描述文本；匿名符号返回 `undefined` / The description, or `undefined` for an anonymous symbol
 */
static JsValue sym_get_desc(HpeJs *js, JsValue thisv, JsValue *a, int argc, void *ud)
{
    const char *d = NULL;
    HPE_UNUSED(a);
    HPE_UNUSED(argc);
    HPE_UNUSED(ud);
    d = js_symbol_desc(sym_this(js, thisv));
    return d ? js_string(js, d) : js_undef();
}

/**
 * @brief 在目标对象上定义一个具名原生函数 / Define a named native function on a target object
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 * @param[out]    target 接收该函数的对象 / The object that receives the function
 * @param[in]     name 函数名 / Function name
 * @param[in]     fn 原生实现 / The native implementation
 * @param[in]     len 函数的 `length` 值 / The function's `length` value
 *
 * @note 同时设置 C 侧 `name`/`length_hint` 与 JS 侧 `name`/`length` 属性 / Sets the C-side `name`/`length_hint` as well as the JS `name`/`length` properties
 */
static void def_fn(HpeJs *js, JsObj *target, const char *name, JsNativeFn fn, int len)
{
    JsObj *f = js_native_new(js, fn, NULL);
    f->name = hpe_js_strdup(js, name);
    f->length_hint = len;
    js_obj_set(js, f, "name", js_string(js, name));
    js_obj_set(js, f, "length", js_num((double)len));
    js_obj_set(js, target, name, js_objval(f));
}

/**
 * @brief 向全局对象安装 `Symbol` 及 13 个知名符号 / Install `Symbol` and its 13 well-known symbols onto the global object
 *
 * @param[out]    js 被安装的 JS 运行时上下文 / The JS runtime context being set up
 *
 * @note 构建 `Symbol` 原型与构造函数，挂上 `for`/`keyFor`/`toString`/`valueOf` 与 `description` 取值器，再把 `iterator`、`asyncIterator`、`toStringTag` 等知名符号装到构造函数上 / Builds the prototype and constructor, attaches `for`/`keyFor`/`toString`/`valueOf` and the `description` getter, then hangs well-known symbols such as `iterator`, `asyncIterator` and `toStringTag` off the constructor
 */
void hpe_js_symbol_install(HpeJs *js)
{
    JsObj *proto = js_object_raw(js);
    JsObj *ctor = NULL;
    JsValue desc_getter = {0};
    static const char *const names[] = {
        "iterator", "asyncIterator", "toStringTag", "hasInstance", "isConcatSpreadable",
        "species",  "match",         "matchAll",    "replace",     "search",
        "split",    "toPrimitive",   "unscopables",
    };
    size_t i = 0;
    proto->proto = js->object_proto;
    proto->class_name = "Symbol";
    js->symbol_proto = proto;
    ctor = js_native_new(js, native_symbol, NULL);
    ctor->name = "Symbol";
    js_obj_set(js, ctor, "name", js_string(js, "Symbol"));
    js_obj_set(js, ctor, "length", js_num(0));
    js_obj_set(js, ctor, "prototype", js_objval(proto));
    js_obj_set(js, proto, "constructor", js_objval(ctor));
    def_fn(js, ctor, "for", sym_for, 1);
    def_fn(js, ctor, "keyFor", sym_key_for, 1);
    def_fn(js, proto, "toString", sym_to_string, 0);
    def_fn(js, proto, "valueOf", sym_value_of, 0);
    desc_getter = js_objval(js_native_new(js, sym_get_desc, NULL));
    js_obj_set_accessor(js, proto, "description", desc_getter, js_undef());
    js_obj_set(js, js->global_obj, "Symbol", js_objval(ctor));
    for (i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        char buf[40] = {0};
        snprintf(buf, sizeof(buf), "Symbol.%s", names[i]);
        js_obj_set(js, ctor, names[i], js_symbol_well_known(js, buf));
    }
}
