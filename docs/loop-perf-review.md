# Hope 引擎 —— 循环性能自查报告

> 对 `docs/loop-review.md` 中 1430 个循环做静态开销扫描 + 关键点实测验证。
> 环境：Release 构建（`-O3 -DNDEBUG`，无 LTO），Win32 无头 `--dump`。
> 生成时间：2026-11-30

## 一、结论速览

| 级别 | 问题 | 数量/证据 | 影响 |
|---|---|---|---|
| **P0** | `Array.prototype.sort` 是纯插入排序 | 实测 **O(n²)**，n=1600 耗 **9955ms**（纯循环仅 1.8ms） | 页面 JS 排大数组直接卡死 |
| **P0** | `Array.push` / `array_set_index` 每次做线性属性查找 + `snprintf` | 实测 **O(n²)**，n=4000 耗 60ms（应为 ~0.1ms） | 所有数组构建放大 n 倍 |
| **P1** | `querySelectorAll` 每个候选元素重新解析一次选择器 | 实测 **O(n²)**，n=8000 元素 loop 耗 782ms | 遍历 DOM 后选择器查询慢 |
| **P1** | JS 属性访问 `js_obj_get` 是线性扫描（×原型链 100 层） | 124 个循环内调用这类 O(n) 操作 | 大对象/热循环放大 |
| **P2** | 逐像素内层调用跨 TU 非内联函数 | `stop_sample`/`rrect_sdf`/`blend_px_pm` 等 | 渐变/圆角/文字各慢 2~5× |
| **P2** | `getComputedStyle` 逐属性 `strcmp` 链 | `computed_box_value` 最长 20+ 次串比较 | 大量查询时线性累积 |
| — | 25 处无界循环、13 处循环内 `realloc`、163 处循环内 `strcmp` | 已逐项复核，**均有界/摊销/必要** | 无问题 |

核心判断：**引擎 C 侧热路径（布局/绘制/光栅）没有发现算法级错误**，逐像素循环内层基本是内联小函数；问题集中在 **JS 运行时的容器原语**，三处都是本可自查出来的 O(n²)。

---

## 二、P0-1：`Array.prototype.sort` 插入排序

**位置**：`src/js/hpe_js_interp.c:8279` `array_sort()`

```c
len = array_length(js, src);
for (i = 0; i < len; i++) { /* insertion sort: stable + tiny code */
    for (j = i; j > 0; j--) {
        JsValue x = array_get_index(js, src, j - 1);
        JsValue y = array_get_index(js, src, j);
        ...
        if (c > 0) { array_set_index(js, src, j - 1, y); array_set_index(js, src, j, x); }
        else break;
    }
}
```

**问题**：插入排序最坏 O(n²)，且内层每次 `array_get_index`/`array_set_index` 自身又是 O(n) 线性查找（见 P0-2），实际是 **O(n²)~O(n³) 量级的常数放大**。

**实测**（倒序数组，`a.sort(cmp)`）：

| n | load 耗时 | 与上一行比值 |
|---|---|---|
| 200 | 58.7 ms | — |
| 400 | 262.8 ms | 4.5× |
| 800 | 1525.4 ms | 5.8× |
| 1600 | 9955.1 ms | 6.5× |

**对照**：同样 n=1600 的普通 `for` 循环只耗 **1.8 ms** —— 排序慢约 **5500 倍**。

**建议**：改为归并排序（保持稳定性）或 `qsort` + 稳定序号装饰。归并排序稳定、O(n log n)，约 40 行；`qsort` 需附带原索引做 tie-break 才能保证稳定（ECMAScript 要求 sort 稳定）。

---

## 三、P0-2：数组下标写入的线性属性查找

**位置**：`src/js/hpe_js_interp.c:238` `array_set_index()` / `array_push_value()`

```c
static void array_set_index(HpeJs *js, JsObj *arr, int i, JsValue v)
{
    char key[24] = {0};
    snprintf(key, sizeof(key), "%d", i);   /* 每次格式化键名 */
    js_obj_set(js, arr, key, v);            /* js_obj_set -> 线性查已有属性 */
    len = js_to_number(js, js_obj_get(js, arr, "length"));  /* 又一次线性查找 */
    if ((double)(i + 1) > len) js_obj_set(js, arr, "length", js_num((double)(i + 1)));
}
```

**问题**：数组没有专门的密集存储快速路径，每个元素都是对象属性。`js_obj_set` 先线性扫 `prop_count` 找同名键，`js_obj_get("length")` 再线性扫一遍。因此**第 k 次 push 的成本与当前长度成正比**，n 次 push 累计 O(n²)。

**实测**：

| n（n 次 push） | load 耗时 | 比值 |
|---|---|---|
| 500 | 2.3 ms | — |
| 1000 | 3.4 ms | 1.5× |
| 2000 | 15.8 ms | 4.6× |
| 4000 | 59.8 ms | 3.8× |

**建议**：给 `JsObj` 加数组快速路径——整型下标 `0..length-1` 走旁路 `elems[]` 密集数组（不建属性、不 `snprintf`），`length` 单独存字段；只在越界/稀疏/带 holes 时回退属性表。这是所有 JS 引擎的标准做法，收益在 P0-1 里会**叠加放大**。

---

## 四、P1：`querySelectorAll` 重复解析选择器

**位置**：`src/js/hpe_js_dom.c:824`（`query_selector` 的 `all` 分支）

```c
for (i = 0; i < count; i++) {
    if (hpe_css_selector_matches(elems[i], sel, strlen(sel))) {   /* 每元素解析一次! */
        snprintf(key, sizeof(key), "%d", n++);
        js_obj_set(js, arr, key, node_value(js, elems[i]));
    }
}
```

而 `hpe_css_selector_matches()`（`hpe_css.c:5646`）每次调用都：

```c
parse_selector_list(&rule, sel, len);   /* 内有 hpe_grow 堆分配 */
... rule_free(&rule);                    /* 释放 */
```

**问题**：`sel` 在整个循环里不变，却对**每个候选元素**重新分配 + 解析 + 释放一遍。成本 = O(候选数 × 选择器长度)。另外 `strlen(sel)` 也在每次迭代重算（应提到循环外）。

**实测**（固定 DOM 规模，循环 N 次 `querySelector`）：

| DOM | QSA 调用次数 | load 耗时 |
|---|---|---|
| 4000 | 500 | 66.4 ms |
| 4000 | 1000 | 68.2 ms |
| 4000 | 2000 | 110.5 ms |

以及 DOM 元素数增长时（N 次查询）：

| n（元素数） | N=n 次查询 | load |
|---|---|---|
| 1000 | 1000 | 19.6 ms |
| 4000 | 4000 | 206.6 ms |
| 8000 | 8000 | 782.2 ms |

n 从 4000→8000（2×）耗时 3.8×，呈超线性——正是「候选数 × 查询次数」双因子叠加。

**建议**：`parse_selector_list` 提到循环外，解析一次复用；`strlen(sel)` 同样外提。顺带把结果数组的直接 `js_obj_set`+`snprintf` 换成 P0-2 的数组快速路径。

---

## 五、P1：JS 属性访问的线性扫描

**位置**：`src/js/hpe_js_value.c:525` `js_obj_own_prop()` → `js_obj_find_prop()`

```c
JsProp *js_obj_own_prop(JsObj *obj, const char *key) {
    for (i = 0; i < obj->prop_count; i++)
        if (obj->props[i].key[0] == key[0] && strcmp(obj->props[i].key, key) == 0)
            return &obj->props[i];
    return NULL;
}
JsProp *js_obj_find_prop(JsObj *obj, const char *key) {
    while (o && depth++ < 100) {           /* 原型链最深 100 层 */
        JsProp *p = js_obj_own_prop(o, key);
        if (p) return p;
        o = o->proto;
    }
    return NULL;
}
```

**问题**：无哈希索引，属性数 m 的对象查找是 O(m)，沿原型链再乘层数。`js_obj_get` 是最热的内建之一。

**受影响面**：扫描发现 **124 个循环**体内直接调用这类 O(n) 操作（`js_obj_get/set`、`member_get/set`、`array_*_index`），其中 `hpe_js_interp.c` 97 处。典型：

- `js_obj_own_keys` + 逐个 `member_get` 展开 spread / rest（`hpe_js_interp.c:1691`、`2812`）
- `array_push_value` 自带的 `js_obj_get(arr,"length")`（每次 push 一次线性查找）

**建议**：给 `JsObj` 加小型属性哈希（开放寻址、键短），或至少加「最后访问属性」单条缓存（`last_key/last_idx`）——对 `length`、`then`、`constructor` 这类反复访问的键能立刻见效。

---

## 六、P2：逐像素内层调用的非内联函数

**位置**：`src/render/hpe_raster.c`、`src/paint/hpe_svg.c`、`src/canvas/hpe_canvas.c`

内层循环未内联（`static` 同文件，-O3 通常能内联，但大函数如 `stop_sample` 有 `for` 循环，不会被内联）：

| 位置 | 内层调用 | 频率 |
|---|---|---|
| `hpe_raster.c:465`、`505` | `stop_sample()`（内含 `for i<n` 的色标搜索） | 每像素一次，每个渐变像素 |
| `hpe_raster.c:282`、`548` | `rrect_sdf()` + `blend_px_pm()` | 每个圆角像素 |
| `hpe_raster.c:118`、`157` | `blend()`（已 `static inline`，OK） | — |
| `hpe_svg.c:653` | `blend_px` + `fill_grad_color` | 每个 SVG 渐变像素 |
| `hpe_canvas.c:365`、`497`、`699` | `canvas_put_pixel()` | 每个画布像素，且是 span 填充 |
| `hpe_paint.c:699` | `floorf` + `sample_bilinear` + `blend_pixel` | 图片缩放每像素 |

**问题**：无 LTO，跨 TU 的 `canvas_put_pixel` 无法内联（同文件 `static` 的可以）。`stop_sample` 每像素做一次 O(色标数) 搜索（色标最多 8 个），在渐变填充里是主要常数项。

**建议**（按性价比排序）：
1. `stop_sample` 的色标搜索前置：渐变色标数固定且已排序，可先算出每像素 `t` 的 stop 区间，或对常见「2 色标线性」做特化分支。
2. `canvas_put_pixel` 改为「先算 span 两端、中间整段写」而非逐像素函数调用（`hpe_canvas.c:365` 已是 span 循环，把 `canvas_put_pixel` 内联展开即可）。
3. 编译加 `-flto`（`CMakeLists.txt` 当前无 IPO/LTO），一次性拿到跨 TU 内联。

---

## 七、P2：`getComputedStyle` 的属性名 `strcmp` 链

**位置**：`src/js/hpe_js_dom.c:5040+` `computed_box_value()`

```c
if (!strcmp(prop, "width")) ...
else if (!strcmp(prop, "height")) ...
else if (!strcmp(prop, "color")) ...
else if (!strcmp(prop, "background-color")) ...
/* ... 20+ 个 else-if 链 */
```

**问题**：每次读一个样式属性，最坏要走完整条 `strcmp` 链。单次可忽略，但 `getComputedStyle` 常被循环调用（读一批属性），累计成本线性于属性数 × 链长。

**建议**：首字符 `switch` 或建一张 `{name, handler}` 静态表做一次 `memcmp` 分派；或复用 P1 的「最后访问属性」缓存。

---

## 八、已复核、判定为「非问题」的项

| 项目 | 位置示例 | 判定理由 |
|---|---|---|
| 25 处 `for(;;)` 无界循环 | `hpe_image.c` GIF/PNG/JPEG 状态机、`hpe_js_parser.c` | 全部有可达 `break`/`return`，逐个人工核对通过 |
| 13 处循环内 `realloc`/`hpe_grow` | `hpe_svg.c:484`、`js_dom.c:778`、`image.c:1007` | 都是**倍增扩容**（`cap*2` 或 `16`→`*2`），摊销 O(1) |
| `hpe_font_resolve` 内 `hpe_calloc` | `hpe_font.c:300` | 懒初始化回退字体，最多 `HPE_FONT_FB_MAX` 次，摊销 |
| `hpe_font_advance` 循环内调用 | `hpe_paint.c:1834`、`font.c:554` | 有字宽缓存（`adv_slot`），摊销 O(1) |
| 163 处循环内 `strcmp` | `css.c`(36)、`js_dom.c`(26) | 多数串长度极小（标签名/属性名），且循环有界 |
| 逐像素 mask 混合 `hpe_draw_text_mask` | `hpe_raster.c:139` | 内层已 `static inline blend`、clip 提前跳过，无函数调用 |
| `js_iter_len` 对字符串按码点计数 | `hpe_js_value.c` | 语义要求，非缺陷 |

---

## 九、修复优先级建议

1. **`array_set_index` 数组快速路径**（P0-2）——收益最广，且是 P0-1/P1 的公共放大因子，先做。
2. **`sort` 换归并排序**（P0-1）——独立小改动，立刻消除最刺眼的卡死点。
3. **`querySelectorAll` 选择器解析外提**（P1）——改动局部、几行代码。
4. **`JsObj` 属性索引**（P1）——工程量较大，但决定 JS 热循环上限。
5. **`-flto` + 渐变内层特化**（P2）——编译选项 + 局部优化，线性收益。

> 复现测量的页面脚本在 `build/tmp/`（`bs_*.html` 排序、`pu_*.html` push、`qsa_*.html`/`cs_*.html` 选择器查询），
> 运行方式：`./build/bin/hope.exe build/tmp/<页>.html --dump build/tmp/out.bmp`，看输出行里的 `load ... ms`。
