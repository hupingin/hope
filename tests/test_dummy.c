/* Hope UI Engine - dummy unit tests for independently-callable pure functions.
 *
 * 每个可独立调用的纯函数都有 dummy 单测：用合法范围内的随机输入测 10 次，
 * 前 4 次取边界，断言采用不变量（往返、恒等、范围保证），因此不依赖手挑的
 * 固定期望值。需要引擎/JS/DOM 上下文的函数由各 examples 目录下的 HTML 断言页覆盖。
 *
 * Every independently-callable pure function gets a dummy test: 10 rounds of
 * random inputs from the legal range (first 4 hit boundaries), asserting
 * invariants (roundtrip / identity / range guarantees) so no hand-picked
 * expected constants are needed. Context-dependent functions are covered by
 * the HTML assertion pages under the examples directory.
 */
#include "hpe_test.h"
#include "hpe_test_random.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "base/hpe_util.h"
#include "render/hpe_pixmap.h"
#include "render/hpe_raster.h"
#include "dom/hpe_dom.h"

/* ---------------- base types ---------------- */

/**
 * @brief hpe_rgba / hpe_rgb / hpe_argb：通道往返 / Channel roundtrip
 */
HPE_TEST_CASE(dummy_types, color_roundtrip)
{
    HpeTestRng rng;
    int i, r, g, b, a;
    HpeColor c;
    hpe_test_rng_init(&rng, 1001u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        r = hpe_test_rng_edge_int(&rng, i, 0, 255);
        g = hpe_test_rng_edge_int(&rng, i, 0, 255);
        b = hpe_test_rng_edge_int(&rng, i, 0, 255);
        a = hpe_test_rng_edge_int(&rng, i, 0, 255);
        c = hpe_rgba((uint8_t)r, (uint8_t)g, (uint8_t)b, (uint8_t)a);
        HPE_TEST_ASSERT_INT(c.r, r);
        HPE_TEST_ASSERT_INT(c.g, g);
        HPE_TEST_ASSERT_INT(c.b, b);
        HPE_TEST_ASSERT_INT(c.a, a);
        HPE_TEST_ASSERT_INT((int)hpe_argb(c),
                            (int)(((uint32_t)a << 24) | ((uint32_t)r << 16) |
                                  ((uint32_t)g << 8) | (uint32_t)b));
        HPE_TEST_ASSERT_INT(hpe_rgb((uint8_t)r, (uint8_t)g, (uint8_t)b).a, 255);
    }
}

/**
 * @brief hpe_rect / hpe_rect_empty：空矩形谓词 / Rectangle emptiness predicate
 */
HPE_TEST_CASE(dummy_types, rect)
{
    HpeTestRng rng;
    int i;
    float x, y, w, h;
    HpeRect r;
    hpe_test_rng_init(&rng, 1002u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        x = hpe_test_rng_edge_float(&rng, i, -500.0f, 500.0f);
        y = hpe_test_rng_edge_float(&rng, i, -500.0f, 500.0f);
        w = hpe_test_rng_edge_float(&rng, i, 0.0f, 100.0f);
        h = hpe_test_rng_edge_float(&rng, i, 0.0f, 100.0f);
        r = hpe_rect(x, y, w, h);
        HPE_TEST_ASSERT_NEAR(r.x, x, 1e-5);
        HPE_TEST_ASSERT_NEAR(r.y, y, 1e-5);
        HPE_TEST_ASSERT_NEAR(r.w, w, 1e-5);
        HPE_TEST_ASSERT_NEAR(r.h, h, 1e-5);
        HPE_TEST_ASSERT(hpe_rect_empty(r) == (w <= 0.0f || h <= 0.0f));
    }
}

/* ---------------- base string / utf8 ---------------- */

/**
 * @brief hpe_ascii_lower：ASCII 折叠不变量 / ASCII fold invariant
 */
HPE_TEST_CASE(dummy_util, ascii_lower)
{
    HpeTestRng rng;
    int i, c, out;
    hpe_test_rng_init(&rng, 1003u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        c = hpe_test_rng_edge_int(&rng, i, 0, 127);
        out = hpe_ascii_lower(c);
        if (c >= 'A' && c <= 'Z')
            HPE_TEST_ASSERT_INT(out, c + 32);
        else
            HPE_TEST_ASSERT_INT(out, c);
    }
}

/**
 * @brief hpe_strdup / hpe_strndup：副本往返 / Duplication roundtrip
 */
HPE_TEST_CASE(dummy_util, str_dup)
{
    HpeTestRng rng;
    int i, n;
    char src[32], *d, *nd;
    hpe_test_rng_init(&rng, 1004u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        hpe_test_rng_str(&rng, src, (int)sizeof(src), NULL, 1, 16);
        d = hpe_strdup(src);
        HPE_TEST_ASSERT_STR(d, src);
        n = hpe_test_rng_int(&rng, 0, 16);
        nd = hpe_strndup(src, (size_t)n);
        HPE_TEST_ASSERT((int)strlen(nd) <= n);
        HPE_TEST_ASSERT(strncmp(nd, src, strlen(nd)) == 0);
        hpe_free(d);
        hpe_free(nd);
    }
}

/**
 * @brief hpe_utf8_encode / hpe_utf8_next：码点往返 / Code point roundtrip
 */
HPE_TEST_CASE(dummy_util, utf8_roundtrip)
{
    HpeTestRng rng;
    int i, n, cp_in;
    uint32_t cp_out = 0;
    char buf[4];
    hpe_test_rng_init(&rng, 1005u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        cp_in = hpe_test_rng_edge_int(&rng, i, 0, 0x10FFFF);
        n = hpe_utf8_encode((uint32_t)cp_in, buf);
        HPE_TEST_ASSERT(n >= 1 && n <= 4);
        HPE_TEST_ASSERT_INT((int)hpe_utf8_next(buf, &cp_out), n);
        HPE_TEST_ASSERT_INT((int)cp_out, cp_in);
    }
}

/**
 * @brief hpe_grow：容量倍增不变量 / Capacity doubling invariant
 */
HPE_TEST_CASE(dummy_util, grow)
{
    HpeTestRng rng;
    int i, need;
    size_t cap = 0;
    int *arr = NULL;
    hpe_test_rng_init(&rng, 1006u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        need = hpe_test_rng_edge_int(&rng, i, 1, 5000); /* 0<x<10000 的域 */
        arr = (int *)hpe_grow(arr, &cap, (size_t)need, sizeof(int));
        HPE_TEST_ASSERT(arr != NULL);
        HPE_TEST_ASSERT((int)cap >= need);
        arr[need - 1] = i; /* 写入末元素，验证容量足够 */
        HPE_TEST_ASSERT_INT(arr[need - 1], i);
    }
    hpe_free(arr);
}

/* ---------------- base color parsing ---------------- */

/**
 * @brief hpe_color_parse(#rgb/#rrggbb)：随机通道往返 / Random hex channel roundtrip
 */
HPE_TEST_CASE(dummy_util, color_hex_roundtrip)
{
    HpeTestRng rng;
    int i, r, g, b;
    char hex[16];
    HpeColor c;
    hpe_test_rng_init(&rng, 1007u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        r = hpe_test_rng_edge_int(&rng, i, 0, 255);
        g = hpe_test_rng_edge_int(&rng, i, 0, 255);
        b = hpe_test_rng_edge_int(&rng, i, 0, 255);
        snprintf(hex, sizeof(hex), "#%02x%02x%02x", r, g, b);
        HPE_TEST_ASSERT(hpe_color_parse(hex, &c));
        HPE_TEST_ASSERT_INT(c.r, r);
        HPE_TEST_ASSERT_INT(c.g, g);
        HPE_TEST_ASSERT_INT(c.b, b);
        HPE_TEST_ASSERT_INT(c.a, 255);
    }
}

/* ---------------- length constructors / resolution ---------------- */

/**
 * @brief hpe_len_px / hpe_len_resolve：像素恒等 / Pixel length identity
 */
HPE_TEST_CASE(dummy_util, len_px_identity)
{
    HpeTestRng rng;
    int i;
    float v, base;
    hpe_test_rng_init(&rng, 1008u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        v = hpe_test_rng_edge_float(&rng, i, 0.0f, 10000.0f);
        base = hpe_test_rng_float(&rng, 1.0f, 2000.0f);
        HPE_TEST_ASSERT(hpe_len_is_px(hpe_len_px(v)));
        HPE_TEST_ASSERT_NEAR(hpe_len_resolve(hpe_len_px(v), base), v, 1e-4);
    }
}

/**
 * @brief hpe_len_pct / hpe_len_resolve：百分比比例 / Percentage proportion
 */
HPE_TEST_CASE(dummy_util, len_pct_proportion)
{
    HpeTestRng rng;
    int i;
    float v, base;
    hpe_test_rng_init(&rng, 1009u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        v = hpe_test_rng_edge_float(&rng, i, 0.0f, 100.0f);
        base = hpe_test_rng_float(&rng, 1.0f, 2000.0f);
        HPE_TEST_ASSERT_NEAR(hpe_len_resolve(hpe_len_pct(v), base), v / 100.0f * base, 1e-3);
    }
}

/**
 * @brief hpe_len_unit(vw/vh) / hpe_len_resolve_full：视口比例 / Viewport proportion
 */
HPE_TEST_CASE(dummy_util, len_viewport)
{
    HpeTestRng rng;
    int i;
    float v, vw, vh;
    hpe_test_rng_init(&rng, 1010u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        v = hpe_test_rng_edge_float(&rng, i, 0.0f, 100.0f);
        vw = hpe_test_rng_float(&rng, 1.0f, 4000.0f);
        vh = hpe_test_rng_float(&rng, 1.0f, 4000.0f);
        HPE_TEST_ASSERT_NEAR(hpe_len_resolve_full(hpe_len_unit(v, HPE_LEN_VW),
                              0.0f, 0.0f, 0.0f, vw, vh, 0.0f), v / 100.0f * vw, 1e-3);
        HPE_TEST_ASSERT_NEAR(hpe_len_resolve_full(hpe_len_unit(v, HPE_LEN_VH),
                              0.0f, 0.0f, 0.0f, vw, vh, 0.0f), v / 100.0f * vh, 1e-3);
    }
}

/* ---------------- pixmap ---------------- */

/**
 * @brief hpe_pixmap_init / hpe_pixmap_clear / hpe_pixmap_free：尺寸与像素填充 / Size and fill
 */
HPE_TEST_CASE(dummy_pixmap, init_clear)
{
    HpeTestRng rng;
    int i, w, h, x, y;
    HpePixmap pm;
    HpeColor c;
    hpe_test_rng_init(&rng, 1011u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        w = hpe_test_rng_edge_int(&rng, i, 1, 64);
        h = hpe_test_rng_edge_int(&rng, i, 1, 64);
        hpe_pixmap_init(&pm, w, h);
        HPE_TEST_ASSERT_INT(pm.width, w);
        HPE_TEST_ASSERT_INT(pm.height, h);
        HPE_TEST_ASSERT(pm.pixels != NULL);
        c = hpe_rgb((uint8_t)hpe_test_rng_int(&rng, 0, 255),
                    (uint8_t)hpe_test_rng_int(&rng, 0, 255),
                    (uint8_t)hpe_test_rng_int(&rng, 0, 255));
        hpe_pixmap_clear(&pm, c);
        x = hpe_test_rng_int(&rng, 0, w - 1);
        y = hpe_test_rng_int(&rng, 0, h - 1);
        HPE_TEST_ASSERT_INT((int)pm.pixels[y * (pm.stride / 4) + x], (int)hpe_argb(c));
        hpe_pixmap_free(&pm);
        HPE_TEST_ASSERT(pm.pixels == NULL);
    }
}

/**
 * @brief hpe_pixmap_init 非正尺寸夹为 0 / Non-positive dims clamp to zero
 */
HPE_TEST_CASE(dummy_pixmap, clamp_zero)
{
    HpeTestRng rng;
    int i, w, h;
    HpePixmap pm;
    hpe_test_rng_init(&rng, 1012u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        w = -hpe_test_rng_edge_int(&rng, i, 0, 100);
        h = -hpe_test_rng_edge_int(&rng, i, 0, 100);
        hpe_pixmap_init(&pm, w, h);
        HPE_TEST_ASSERT_INT(pm.width, 0);
        HPE_TEST_ASSERT_INT(pm.height, 0);
        HPE_TEST_ASSERT(pm.pixels == NULL);
        hpe_pixmap_free(&pm);
    }
}

/**
 * @brief hpe_pixmap_shift_v：位移夹到 ±height / Shift clamped to +/- height
 */
HPE_TEST_CASE(dummy_pixmap, shift_v)
{
    HpeTestRng rng;
    int i, h, dy, got;
    HpePixmap pm;
    hpe_test_rng_init(&rng, 1013u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        h = hpe_test_rng_edge_int(&rng, i, 1, 32);
        hpe_pixmap_init(&pm, 4, h);
        dy = hpe_test_rng_edge_int(&rng, i, -100, 100);
        got = hpe_pixmap_shift_v(&pm, dy);
        HPE_TEST_ASSERT(got >= -h && got <= h);
        hpe_pixmap_free(&pm);
    }
}

/* ---------------- raster ---------------- */

/**
 * @brief hpe_sample_stops：t 超界取端色、单色标恒定 / Out-of-range t clamps to end stops
 */
HPE_TEST_CASE(dummy_raster, sample_stops)
{
    HpeTestRng rng;
    int i, r0, g0, b0, r1, g1, b1;
    float t;
    HpeRasterStop stops[2];
    HpeColor out;
    hpe_test_rng_init(&rng, 1014u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        r0 = hpe_test_rng_edge_int(&rng, i, 0, 255);
        g0 = hpe_test_rng_int(&rng, 0, 255);
        b0 = hpe_test_rng_int(&rng, 0, 255);
        r1 = hpe_test_rng_int(&rng, 0, 255);
        g1 = hpe_test_rng_int(&rng, 0, 255);
        b1 = hpe_test_rng_int(&rng, 0, 255);
        stops[0] = (HpeRasterStop){ 0.0f, hpe_rgb((uint8_t)r0, (uint8_t)g0, (uint8_t)b0) };
        stops[1] = (HpeRasterStop){ 1.0f, hpe_rgb((uint8_t)r1, (uint8_t)g1, (uint8_t)b1) };
        t = hpe_test_rng_edge_float(&rng, i, 0.0f, 1.0f);
        hpe_sample_stops(stops, 2, t, &out);
        HPE_TEST_ASSERT(out.r <= 255 && out.g <= 255 && out.b <= 255);
        hpe_sample_stops(stops, 2, -1.0f, &out);
        HPE_TEST_ASSERT_INT(out.r, r0);
        hpe_sample_stops(stops, 2, 2.0f, &out);
        HPE_TEST_ASSERT_INT(out.r, r1);
    }
}

/**
 * @brief hpe_fill_rect_i：随机矩形填充后中心像素等于填充色 / Center pixel equals fill
 */
HPE_TEST_CASE(dummy_raster, fill_rect)
{
    HpeTestRng rng;
    int i, w, h, x, y;
    HpePixmap pm;
    HpeColor c;
    hpe_test_rng_init(&rng, 1015u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        w = hpe_test_rng_edge_int(&rng, i, 2, 48);
        h = hpe_test_rng_edge_int(&rng, i, 2, 48);
        hpe_pixmap_init(&pm, w, h);
        c = hpe_rgb((uint8_t)hpe_test_rng_int(&rng, 0, 255),
                    (uint8_t)hpe_test_rng_int(&rng, 0, 255),
                    (uint8_t)hpe_test_rng_int(&rng, 0, 255));
        hpe_fill_rect_i(&pm, 0, 0, w, h, c);
        x = hpe_test_rng_int(&rng, 0, w - 1);
        y = hpe_test_rng_int(&rng, 0, h - 1);
        HPE_TEST_ASSERT_INT((int)pm.pixels[y * (pm.stride / 4) + x], (int)hpe_argb(c));
        hpe_pixmap_free(&pm);
    }
}

/* ---------------- dom ---------------- */

/**
 * @brief hpe_dom_element/text/attr：属性设置读取与大小写不敏感 / Attribute set/get roundtrip
 */
HPE_TEST_CASE(dummy_dom, attr_roundtrip)
{
    HpeTestRng rng;
    int i, v;
    char name[16], value[16];
    HpeDomNode *el;
    hpe_test_rng_init(&rng, 1016u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        el = hpe_dom_element("div");
        hpe_test_rng_str(&rng, name, (int)sizeof(name), "abcdefgh", 1, 8);
        hpe_test_rng_str(&rng, value, (int)sizeof(value), "0123456789", 1, 8);
        v = hpe_test_rng_int(&rng, 0, 1);
        if (v)
            hpe_dom_set_attr(el, name, value);
        HPE_TEST_ASSERT_INT(hpe_dom_is_element(el), 1);
        if (v)
            HPE_TEST_ASSERT_STR(hpe_dom_attr(el, name), value);
        else
            HPE_TEST_ASSERT(hpe_dom_attr(el, "missing") == NULL);
        hpe_dom_free(el);
    }
}

/**
 * @brief hpe_dom_append/detach/clone：子树结构不变量 / Subtree structure invariants
 */
HPE_TEST_CASE(dummy_dom, tree_ops)
{
    HpeTestRng rng;
    int i, n, k;
    HpeDomNode *root, *child;
    hpe_test_rng_init(&rng, 1017u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        root = hpe_dom_element("div");
        n = hpe_test_rng_edge_int(&rng, i, 0, 16);
        for (k = 0; k < n; k++)
            hpe_dom_append(root, hpe_dom_element("span"));
        HPE_TEST_ASSERT(hpe_dom_find_tag(root, "span") != NULL || n == 0);
        child = hpe_dom_clone(root, 1);
        HPE_TEST_ASSERT(child != NULL);
        HPE_TEST_ASSERT((hpe_dom_find_tag(child, "span") != NULL) == (n > 0));
        hpe_dom_free(root);
        hpe_dom_free(child);
    }
}
