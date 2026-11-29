# Hope UI Engine 单元测试 / Hope UI Engine Unit Tests

纯 C11、零第三方依赖的极简单测框架与单元测试，覆盖 `src/base`、`src/css`、`src/html`
中可脱离引擎上下文独立调用的纯函数。

A minimal zero-dependency C11 test framework plus unit tests covering the pure
functions of `src/base`, `src/css` and `src/html` that are callable without an
engine context.

## 文件 / Files

| 文件 / File | 说明 / Description |
| --- | --- |
| `hpe_test.h` | 单头测试框架：用例自动注册宏、断言宏 / Single-header framework: auto-registration macro and assertion macros |
| `hpe_test_random.h` | 可复现随机值工具层：xorshift32 + 边界感知生成器 + 10 轮宏 / Reproducible random toolkit: xorshift32, boundary-aware generators, 10-round macro |
| `test_main.c` | `main` 入口与注册表实现，返回失败用例数作退出码 / `main` entry and registry implementation, exits with the failed-case count |
| `test_random.c` | 随机工具层自身的单测：可复现、范围、边界序列 / Tests of the toolkit itself: reproducibility, ranges, edge sequences |
| `test_dummy.c` / `test_dummy_more.c` | 每个可独立调用纯函数的 dummy 单测：10 轮随机+边界 / Dummy tests for every independent pure function: 10 rounds of random + boundary inputs |
| `test_base.c` | `hpe_util` 单测：字符串、UTF-8、长度、颜色（数值用例随机化）/ `hpe_util` tests (numeric cases randomised) |
| `test_css.c` | CSS 单测：声明解析、样式表、选择器匹配、内联样式 / CSS tests: declarations, stylesheet, selector matching, inline style |
| `test_html.c` | HTML 单测：实体解码、编码探测 / HTML tests: entity decoding, encoding detection |

## 编译 / Build

用 MinGW GCC 手动编译（建议的 CMake target 片段见下，本目录不改动根
`CMakeLists.txt`）：

Compile manually with MinGW GCC (a suggested CMake target snippet is given
below; this directory does not modify the root `CMakeLists.txt`):

```sh
gcc -std=c11 -Wall -Wextra -Isrc \
    tests/test_main.c tests/test_base.c tests/test_css.c tests/test_html.c \
    src/base/hpe_util.c src/dom/hpe_dom.c src/css/hpe_css.c \
    src/html/hpe_html.c src/html/hpe_encoding.c \
    -o build/test_runner.exe
```

要点 / Notes:

- 头文件按 `"base/hpe_util.h"` 等形式包含，必须加 `-Isrc`。
  Headers are included as `"base/hpe_util.h"`, so `-Isrc` is required.
- 依赖链：`hpe_css.c` 需要 `hpe_dom.c`，`hpe_html.c`/`hpe_encoding.c` 需要
  `hpe_util.c`；链接错误时把对应 `.c` 一并编入即可。
  Dependency chain: `hpe_css.c` needs `hpe_dom.c`, and `hpe_html.c` /
  `hpe_encoding.c` need `hpe_util.c`; add any missing `.c` files on link errors.

### 建议 CMake target 片段 / Suggested CMake target snippet

```cmake
enable_testing()
add_executable(hpe_test_runner
    tests/test_main.c
    tests/test_base.c
    tests/test_css.c
    tests/test_html.c
    src/base/hpe_util.c
    src/dom/hpe_dom.c
    src/css/hpe_css.c
    src/html/hpe_html.c
    src/html/hpe_encoding.c)
target_include_directories(hpe_test_runner PRIVATE src)
target_compile_features(hpe_test_runner PRIVATE c_std_11)
add_test(NAME hope_unit_tests COMMAND hpe_test_runner)
```

## 运行 / Run

```sh
./build/test_runner.exe
echo $?
```

输出每个用例的 `[PASS]/[FAIL] section::name (n asserts)` 与汇总行；进程退出码
等于失败用例数（0 表示全部通过）。

Each case prints `[PASS]/[FAIL] section::name (n asserts)` followed by a summary
line; the process exit code equals the number of failed cases (0 means all
passed).

## 框架用法 / Framework usage

```c
#include "hpe_test.h"

HPE_TEST_CASE(utf8, decode_multibyte)   /* 段名, 用例名 / section, case name */
{
    uint32_t cp = 0;
    HPE_TEST_ASSERT_INT(hpe_utf8_next("\xC3\xA9", &cp), 2);
    HPE_TEST_ASSERT_NEAR(hpe_len_parse("1pt").value, 1.3333, 1e-3);
    HPE_TEST_ASSERT_STR(hpe_encoding_name(HPE_ENC_UTF8), "utf-8");
}
```

- 用例经构造函数在 `main` 之前自动注册，无需手工登记 / Cases are registered by
  constructors before `main`, no manual bookkeeping needed.
- 断言失败只累计失败数并继续执行同段其余断言，不中断用例 / A failed assertion
  only bumps the failure count and continues with the following assertions.
- 可用断言宏 / Available assertion macros: `HPE_TEST_ASSERT`、
  `HPE_TEST_ASSERT_INT`、`HPE_TEST_ASSERT_STR`、`HPE_TEST_ASSERT_NEAR`。

## 随机测试规范 / Random testing convention

测试**不手挑固定值**（0/200/500 之类）。每个数值函数用合法范围内的伪随机值测
10 次，每轮前 4 次取边界（lo/hi/lo+1/hi-1），其余为范围内均匀随机；断言用
不变量（往返、恒等、比例、范围保证），不依赖手挑期望值。Tests never hand-pick
fixed values; each numeric function runs 10 rounds of pseudo-random inputs from
the legal range (first 4 hit boundaries), asserting invariants.

```c
#include "hpe_test_random.h"

HPE_TEST_CASE(demo, ff)
{
    HpeTestRng rng;              /* void ff(int x), 要求 0<x<10000 */
    int i, x;
    hpe_test_rng_init(&rng, 1u); /* 固定 seed，回归可复现 */
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        x = hpe_test_rng_edge_int(&rng, i, 1, 9999); /* 边界+随机，不用 0/200/500 */
        ff(x);
        HPE_TEST_ASSERT(/* 不变量 */);
    }
}
```

- 默认固定 seed 保证回归可复现；设置 `HPE_TEST_SEED=<n>` 每次运行换一组随机值
  （fuzz），回归脚本两种模式都跑 / Fixed seed by default; `HPE_TEST_SEED=<n>`
  gives a fresh sequence (fuzz); the regression script runs both modes.
- `python docs/test_coverage_audit.py` 审计所有可独立调用导出函数是否都有 dummy
  单测（当前 74/74，0 缺口）/ Audits that every independent exported function
  has a dummy test (currently 74/74, zero gaps).
- 依赖引擎/JS/DOM 上下文的函数由 `examples/*.html` 断言页覆盖，不在此 C 单测层 /
  Context-dependent functions are covered by the HTML assertion pages.
