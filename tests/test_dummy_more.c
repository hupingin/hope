/* Hope UI Engine - dummy unit tests part 2: allocator, DOM tree, pixmap ops, raster ops.
 *
 * 承接 test_dummy.c，覆盖 docs/test_coverage_audit.py 列出的其余可独立调用函数。
 * 全部用合法范围随机输入测 10 次（前 4 次取边界），断言为不变量或无崩溃保证。
 *
 * Continues test_dummy.c, covering the remaining independently-callable
 * functions listed by docs/test_coverage_audit.py. All use 10 rounds of random
 * inputs (first 4 hit boundaries) with invariant / no-crash assertions.
 */
#include "hpe_test.h"
#include "hpe_test_random.h"

#include <stdint.h>
#include <string.h>

#include "base/hpe_util.h"
#include "dom/hpe_dom.h"
#include "render/hpe_pixmap.h"
#include "render/hpe_raster.h"

/* ---------------- allocator ---------------- */

/**
 * @brief hpe_alloc / hpe_calloc / hpe_realloc：随机尺寸分配与零初始化
 *        Random-size allocation and zero-initialisation
 */
HPE_TEST_CASE(dummy_alloc, alloc_calloc_realloc)
{
    HpeTestRng rng;
    int i, n;
    unsigned char *p;
    hpe_test_rng_init(&rng, 2001u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        n = hpe_test_rng_edge_int(&rng, i, 1, 4096);
        p = (unsigned char *)hpe_alloc((size_t)n);
        HPE_TEST_ASSERT(p != NULL);
        p[n - 1] = 0xAB;
        hpe_free(p);

        p = (unsigned char *)hpe_calloc((size_t)n, 1u);
        HPE_TEST_ASSERT(p != NULL);
        HPE_TEST_ASSERT_INT(p[0], 0);
        HPE_TEST_ASSERT_INT(p[n - 1], 0);
        p = (unsigned char *)hpe_realloc(p, (size_t)(n * 2));
        HPE_TEST_ASSERT(p != NULL);
        HPE_TEST_ASSERT_INT(p[0], 0); /* realloc 保留旧内容 */
        hpe_free(p);
    }
    hpe_free(hpe_alloc(0)); /* 0 视为 1 */
}

/* ---------------- DOM tree ---------------- */

/**
 * @brief hpe_dom_text / hpe_dom_set_text / hpe_dom_children_root：文本往返与模板内容
 *        Text roundtrip and template content root
 */
HPE_TEST_CASE(dummy_dom2, text_nodes)
{
    HpeTestRng rng;
    int i;
    char text[24];
    HpeDomNode *tn, *root;
    hpe_test_rng_init(&rng, 2002u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        hpe_test_rng_str(&rng, text, (int)sizeof(text), NULL, 1, 16);
        tn = hpe_dom_text(text);
        HPE_TEST_ASSERT_STR(tn->text, text);
        hpe_dom_set_text(tn, "xyz");
        HPE_TEST_ASSERT_STR(tn->text, "xyz");
        hpe_dom_set_text(tn, NULL);
        HPE_TEST_ASSERT_STR(tn->text, "");
        hpe_dom_free(tn);

        root = hpe_dom_element("div");
        HPE_TEST_ASSERT(hpe_dom_children_root(root) == root); /* 非 template 返回自身 */
        hpe_dom_free(root);
    }
}

/**
 * @brief hpe_dom_fragment / hpe_dom_append / hpe_dom_insert_before / hpe_dom_detach
 *        片段搬移、插入、摘除 / Fragment move, insert and detach
 */
HPE_TEST_CASE(dummy_dom2, fragment_ops)
{
    HpeTestRng rng;
    int i, n, k;
    HpeDomNode *parent, *frag, *c;
    hpe_test_rng_init(&rng, 2003u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        parent = hpe_dom_element("div");
        frag = hpe_dom_fragment();
        n = hpe_test_rng_edge_int(&rng, i, 0, 12);
        for (k = 0; k < n; k++)
            hpe_dom_append(frag, hpe_dom_element("b"));
        hpe_dom_append(parent, frag); /* 搬移 frag 的子节点，frag 被释放 */
        HPE_TEST_ASSERT((hpe_dom_find_tag(parent, "b") != NULL) == (n > 0));

        c = hpe_dom_element("i");
        hpe_dom_insert_before(parent, c, NULL); /* ref=NULL 退化为追加 */
        HPE_TEST_ASSERT(hpe_dom_find_tag(parent, "i") != NULL);
        hpe_dom_detach(c);
        HPE_TEST_ASSERT(hpe_dom_find_tag(parent, "i") == NULL);
        hpe_dom_free(c);
        hpe_dom_free(parent);
    }
}

/**
 * @brief hpe_dom_replace_child / hpe_dom_prev_sibling / hpe_dom_remove_attr
 *        替换、兄弟遍历、属性移除 / Replace, sibling walk and attribute removal
 */
HPE_TEST_CASE(dummy_dom2, replace_and_siblings)
{
    HpeTestRng rng;
    int i;
    char name[12];
    HpeDomNode *parent, *a, *b, *rep, *old;
    hpe_test_rng_init(&rng, 2004u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        parent = hpe_dom_element("ul");
        a = hpe_dom_element("li");
        b = hpe_dom_element("li");
        hpe_dom_append(parent, a);
        hpe_dom_append(parent, b);
        HPE_TEST_ASSERT(hpe_dom_prev_sibling(b) == a);
        HPE_TEST_ASSERT(hpe_dom_prev_sibling(a) == NULL);

        rep = hpe_dom_element("span");
        old = hpe_dom_replace_child(parent, rep, a);
        HPE_TEST_ASSERT(old == a);
        hpe_dom_free(old);

        hpe_test_rng_str(&rng, name, (int)sizeof(name), "abc", 1, 6);
        hpe_dom_set_attr(rep, name, "v");
        HPE_TEST_ASSERT_STR(hpe_dom_attr(rep, name), "v");
        hpe_dom_remove_attr(rep, name);
        HPE_TEST_ASSERT(hpe_dom_attr(rep, name) == NULL);
        hpe_dom_free(parent);
    }
}

/**
 * @brief hpe_dom mutation sink 安装/移除/清空：回调计数不变量
 *        Mutation sink install/remove/clear: callback count invariant
 */
static int g_sink_calls = 0;
static void dummy_sink(void *ud, int kind, HpeDomNode *target, const char *name,
                       const char *old_value, HpeDomNode *added, HpeDomNode *removed)
{
    (void)ud; (void)kind; (void)target; (void)name;
    (void)old_value; (void)added; (void)removed;
    g_sink_calls++;
}

HPE_TEST_CASE(dummy_dom2, mutation_sinks)
{
    HpeTestRng rng;
    int i, before;
    HpeDomNode *el;
    hpe_test_rng_init(&rng, 2005u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        hpe_dom_clear_mutation_sinks();
        g_sink_calls = 0;
        if (hpe_test_rng_int(&rng, 0, 1)) {
            hpe_dom_add_mutation_sink(dummy_sink, NULL);
            el = hpe_dom_element("div");
            hpe_dom_set_attr(el, "x", "y"); /* 触发一次属性变更 */
            HPE_TEST_ASSERT(g_sink_calls >= 1);
            hpe_dom_free(el);
        }
        before = g_sink_calls;
        hpe_dom_remove_mutation_sink(dummy_sink, NULL);
        el = hpe_dom_element("div");
        hpe_dom_set_attr(el, "x", "z");
        HPE_TEST_ASSERT_INT(g_sink_calls, before); /* 移除后不再回调 */
        hpe_dom_free(el);
    }
    hpe_dom_clear_mutation_sinks();
}

/* ---------------- pixmap ops ---------------- */

/**
 * @brief hpe_pixmap_resize / set_clip / intersect_clip / reset_clip / shift_v_rect
 *        随机尺寸与裁剪操作后仍可安全绘制 / Safe draw after random resize/clip
 */
HPE_TEST_CASE(dummy_pixmap2, resize_and_clip)
{
    HpeTestRng rng;
    int i, w, h, dy, y0, y1;
    HpePixmap pm;
    HpeRect r;
    hpe_test_rng_init(&rng, 2006u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        w = hpe_test_rng_edge_int(&rng, i, 2, 64);
        h = hpe_test_rng_edge_int(&rng, i, 2, 64);
        hpe_pixmap_init(&pm, w, h);
        hpe_pixmap_resize(&pm, w * 2, h * 2);
        HPE_TEST_ASSERT_INT(pm.width, w * 2);
        HPE_TEST_ASSERT_INT(pm.height, h * 2);

        r = hpe_rect(hpe_test_rng_float(&rng, -10.0f, w),
                     hpe_test_rng_float(&rng, -10.0f, h),
                     hpe_test_rng_float(&rng, 1.0f, w),
                     hpe_test_rng_float(&rng, 1.0f, h));
        hpe_pixmap_set_clip(&pm, r);
        hpe_pixmap_intersect_clip(&pm, hpe_rect(0.0f, 0.0f, (float)w, (float)h));
        HPE_TEST_ASSERT(pm.clip_x0 >= 0 && pm.clip_y0 >= 0);
        hpe_pixmap_reset_clip(&pm);
        HPE_TEST_ASSERT_INT(pm.clip_x0, 0);
        HPE_TEST_ASSERT_INT(pm.clip_y0, 0);

        dy = hpe_test_rng_edge_int(&rng, i, -100, 100);
        y0 = hpe_test_rng_int(&rng, 0, h);
        y1 = hpe_test_rng_int(&rng, y0, h * 2);
        HPE_TEST_ASSERT(hpe_pixmap_shift_v_rect(&pm, dy, y0, y1) >= -(h * 2));
        hpe_pixmap_free(&pm);
    }
}

/* ---------------- raster ops ---------------- */

/**
 * @brief 构造 N 个随机色标（位置 0..1 递增）/ Build N random colour stops
 */
static void make_stops(HpeTestRng *rng, HpeRasterStop *stops, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        stops[i].pos = (float)i / (float)(n > 1 ? n - 1 : 1);
        stops[i].color = hpe_rgb((uint8_t)hpe_test_rng_int(rng, 0, 255),
                                 (uint8_t)hpe_test_rng_int(rng, 0, 255),
                                 (uint8_t)hpe_test_rng_int(rng, 0, 255));
    }
}

/**
 * @brief 光栅绘制函数族的随机冒烟测试：绘制后不崩溃、像素有效
 *        Random smoke tests for the raster drawing family
 */
HPE_TEST_CASE(dummy_raster2, drawing_family)
{
    HpeTestRng rng;
    int i, w, h, n;
    float radius, blur, angle;
    HpePixmap pm;
    HpeRect r;
    HpeColor c;
    HpeRasterStop stops[4];
    unsigned char cov[16];
    HpeTextMask mask;

    hpe_test_rng_init(&rng, 2007u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        w = hpe_test_rng_edge_int(&rng, i, 8, 48);
        h = hpe_test_rng_edge_int(&rng, i, 8, 48);
        hpe_pixmap_init(&pm, w, h);
        r = hpe_rect(0.0f, 0.0f, (float)w, (float)h);
        radius = hpe_test_rng_edge_float(&rng, i, 0.0f, (float)(w / 2));
        blur = hpe_test_rng_edge_float(&rng, i, 0.0f, 8.0f);
        angle = hpe_test_rng_edge_float(&rng, i, 0.0f, 360.0f);
        c = hpe_rgb((uint8_t)hpe_test_rng_int(&rng, 0, 255),
                    (uint8_t)hpe_test_rng_int(&rng, 0, 255),
                    (uint8_t)hpe_test_rng_int(&rng, 0, 255));
        n = hpe_test_rng_edge_int(&rng, i, 1, 4);
        make_stops(&rng, stops, n);

        hpe_fill_rect(&pm, r, c);
        hpe_fill_round_rect(&pm, r, radius, c);
        hpe_stroke_round_rect(&pm, r, radius, 1.0f, c);
        hpe_fill_linear_gradient(&pm, r, angle, stops, n);
        hpe_fill_round_rect_gradient(&pm, r, radius, angle, stops, n);
        hpe_fill_shadow(&pm, r, radius, blur, c);
        HPE_TEST_ASSERT(pm.pixels != NULL);

        memset(cov, 128, sizeof(cov));
        mask.coverage = cov;
        mask.width = 4;
        mask.height = 4;
        mask.baseline = 3;
        hpe_draw_text_mask(&pm, hpe_test_rng_int(&rng, 0, w),
                           hpe_test_rng_int(&rng, 0, h), &mask, c);
        HPE_TEST_ASSERT(pm.pixels != NULL);
        hpe_pixmap_free(&pm);
    }
}

/* ---------------- Task #8 pure helpers ---------------- */

/**
 * @brief hpe_event_is_pointer_like：事件名判定的边界与随机输入
 *        Boundary and random inputs for the pointer-event name test
 */
HPE_TEST_CASE(dummy_task8, event_pointer_name)
{
    static const char *names[] = {
        "pointerdown", "pointermove", "pointerup", "pointerenter", "pointerleave",
        "mousedown", "mouseup", "mousemove", "click", "dblclick", "contextmenu",
        "keydown", "wheel", "input", "change", NULL
    };
    HpeTestRng rng;
    char buf[64];
    int i, idx;
    hpe_test_rng_init(&rng, 2201u);
    HPE_TEST_ASSERT_INT(hpe_event_is_pointer_like(NULL), 0);
    HPE_TEST_ASSERT_INT(hpe_event_is_pointer_like(""), 0);
    HPE_TEST_ASSERT_INT(hpe_event_is_pointer_like("pointer"), 1);
    HPE_TEST_ASSERT_INT(hpe_event_is_pointer_like("pointercancel"), 1);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        idx = hpe_test_rng_int(&rng, 0, 14);
        HPE_TEST_ASSERT_INT(hpe_event_is_pointer_like(names[idx]), idx < 11 ? 1 : 0);
        hpe_test_rng_str(&rng, buf, sizeof(buf), NULL, 20, 30);
        HPE_TEST_ASSERT_INT(hpe_event_is_pointer_like(buf), 0);
    }
}

/**
 * @brief hpe_drag_threshold_reached：阈值边界与随机位移
 *        Threshold boundaries and random displacements
 */
HPE_TEST_CASE(dummy_task8, drag_threshold)
{
    HpeTestRng rng;
    int i, dx, dy;
    hpe_test_rng_init(&rng, 2202u);
    HPE_TEST_ASSERT_INT(hpe_drag_threshold_reached(0, 0), 0);
    HPE_TEST_ASSERT_INT(hpe_drag_threshold_reached(5, 0), 0);
    HPE_TEST_ASSERT_INT(hpe_drag_threshold_reached(6, 0), 1);
    HPE_TEST_ASSERT_INT(hpe_drag_threshold_reached(2147483647, 2147483647), 1);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        dx = hpe_test_rng_edge_int(&rng, i, -1000, 1000);
        dy = hpe_test_rng_edge_int(&rng, i, -1000, 1000);
        HPE_TEST_ASSERT_INT(hpe_drag_threshold_reached(dx, dy),
                            (int64_t)dx * dx + (int64_t)dy * dy >= 36);
    }
}

/* ---------------- Task #9 Phase A pure helpers ---------------- */

/**
 * @brief hpe_is_legacy_octal：前导零数字的边界与随机输入
 *        Boundary and random inputs for the legacy-octal test
 */
HPE_TEST_CASE(dummy_task9, legacy_octal)
{
    HpeTestRng rng;
    char buf[32];
    int i, n;
    hpe_test_rng_init(&rng, 3301u);
    HPE_TEST_ASSERT_INT(hpe_is_legacy_octal(NULL, 0), 0);
    HPE_TEST_ASSERT_INT(hpe_is_legacy_octal("0", 1), 0);
    HPE_TEST_ASSERT_INT(hpe_is_legacy_octal("00", 2), 1);
    HPE_TEST_ASSERT_INT(hpe_is_legacy_octal("0755", 4), 1);
    HPE_TEST_ASSERT_INT(hpe_is_legacy_octal("08", 2), 1);
    HPE_TEST_ASSERT_INT(hpe_is_legacy_octal("0x1f", 4), 0);
    HPE_TEST_ASSERT_INT(hpe_is_legacy_octal("0o17", 4), 0);
    HPE_TEST_ASSERT_INT(hpe_is_legacy_octal("0.5", 3), 0);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        n = hpe_test_rng_int(&rng, 2, 16);
        buf[0] = '0';
        for (i = 1; i < n; i++)
            buf[i] = (char)('0' + hpe_test_rng_int(&rng, 0, 9));
        buf[1] = (char)('0' + hpe_test_rng_edge_int(&rng, i, 0, 9));
        HPE_TEST_ASSERT_INT(hpe_is_legacy_octal(buf, (size_t)n), 1);
        hpe_test_rng_str(&rng, buf, sizeof(buf), "0x", 20, 30);
        HPE_TEST_ASSERT_INT(hpe_is_legacy_octal(buf, strlen(buf)), 0);
    }
}

/**
 * @brief hpe_is_strict_reserved：严格保留字的边界与随机输入
 *        Boundary and random inputs for the strict-reserved-word test
 */
HPE_TEST_CASE(dummy_task9, strict_reserved)
{
    static const char *const words[] = {
        "implements", "interface", "let", "package", "private",
        "protected", "public", "static", "yield", NULL
    };
    HpeTestRng rng;
    char buf[32];
    int i;
    hpe_test_rng_init(&rng, 3302u);
    HPE_TEST_ASSERT_INT(hpe_is_strict_reserved(NULL), 0);
    HPE_TEST_ASSERT_INT(hpe_is_strict_reserved(""), 0);
    HPE_TEST_ASSERT_INT(hpe_is_strict_reserved("eval"), 0);
    for (i = 0; words[i]; i++)
        HPE_TEST_ASSERT_INT(hpe_is_strict_reserved(words[i]), 1);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        hpe_test_rng_str(&rng, buf, sizeof(buf), NULL, 20, 30);
        HPE_TEST_ASSERT_INT(hpe_is_strict_reserved(buf), 0);
    }
}

/* ---------------- Task #9 Phase D pure helper ---------------- */

/**
 * @brief hpe_intl_plural_one：en-US 复数规则的边界与随机输入
 *        Boundary and random inputs for the en-US plural test
 */
HPE_TEST_CASE(dummy_task9, plural_one)
{
    HpeTestRng rng;
    int i;
    double v;
    hpe_test_rng_init(&rng, 3303u);
    HPE_TEST_ASSERT_INT(hpe_intl_plural_one(0.0), 0);
    HPE_TEST_ASSERT_INT(hpe_intl_plural_one(1.0), 1);
    HPE_TEST_ASSERT_INT(hpe_intl_plural_one(-1.0), 1);
    HPE_TEST_ASSERT_INT(hpe_intl_plural_one(2.0), 0);
    HPE_TEST_ASSERT_INT(hpe_intl_plural_one(21.0), 0);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        v = (double)hpe_test_rng_edge_int(&rng, i, -1000, 1000);
        HPE_TEST_ASSERT_INT(hpe_intl_plural_one(v), v == 1.0 || v == -1.0);
        v = (double)hpe_test_rng_int(&rng, 2, 100000) + 0.5;
        HPE_TEST_ASSERT_INT(hpe_intl_plural_one(v), 0);
    }
}

/* ---------------- Task #10 Phase A pure helper ---------------- */

/**
 * @brief hpe_sticky_clamp_shift：黏性钳制几何的边界与随机输入
 *        Boundary and random inputs for the sticky clamp rule
 *
 * @note 不变量：端口高非正或盒不低于端口高时既不吸顶也不吸底；两边都给定时
 *       `top` 优先；吸顶后盒顶恰为 `port_top + inset_top`（包含块限制另行施加）。
 *       Invariants: a non-positive port height, or a box at least as tall as the
 *       port, yields no clamp; `top` wins when both edges are set; after clamping
 *       to the top the box top is exactly `port_top + inset_top`.
 */
HPE_TEST_CASE(dummy_task10, sticky_clamp)
{
    HpeTestRng rng;
    int i;
    float box_top, box_h, inset_top, inset_bot, port_top, port_h, shift;

    hpe_test_rng_init(&rng, 4001u);

    /* no inset at all: both longhands are `auto` */
    HPE_TEST_ASSERT_NEAR(hpe_sticky_clamp_shift(100.0f, 20.0f, -1.0f, -1.0f, 0.0f, 300.0f),
                         0.0f, 1e-6);
    /* the classic case: the box has scrolled above its top inset, so it snaps down */
    HPE_TEST_ASSERT_NEAR(hpe_sticky_clamp_shift(0.0f, 20.0f, 4.0f, -1.0f, 50.0f, 350.0f),
                         54.0f, 1e-6);
    /* already below the inset: no movement at all */
    HPE_TEST_ASSERT_NEAR(hpe_sticky_clamp_shift(200.0f, 20.0f, 4.0f, -1.0f, 50.0f, 350.0f),
                         0.0f, 1e-6);
    /* bottom-only: the box is pushed up so its bottom lands on the bottom inset */
    HPE_TEST_ASSERT_NEAR(hpe_sticky_clamp_shift(330.0f, 20.0f, -1.0f, 6.0f, 50.0f, 350.0f),
                         -6.0f, 1e-6);
    /* both edges set and `top` wins: the box must not be dragged back by `bottom` */
    HPE_TEST_ASSERT_NEAR(hpe_sticky_clamp_shift(0.0f, 20.0f, 4.0f, 6.0f, 50.0f, 350.0f),
                         54.0f, 1e-6);
    /* a box taller than the port sticks to neither edge */
    HPE_TEST_ASSERT_NEAR(hpe_sticky_clamp_shift(-100.0f, 400.0f, 4.0f, 6.0f, 50.0f, 350.0f),
                         0.0f, 1e-6);
    /* a degenerate (zero-height) port must not produce a garbage shift */
    HPE_TEST_ASSERT_NEAR(hpe_sticky_clamp_shift(10.0f, 4.0f, 4.0f, 6.0f, 80.0f, 80.0f),
                         0.0f, 1e-6);

    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        port_top = hpe_test_rng_edge_float(&rng, i, 0.0f, 1000.0f);
        port_h = hpe_test_rng_edge_float(&rng, i, 1.0f, 900.0f);
        box_h = hpe_test_rng_edge_float(&rng, i, 1.0f, 400.0f);
        inset_top = hpe_test_rng_edge_float(&rng, i, 0.0f, 40.0f);
        inset_bot = hpe_test_rng_edge_float(&rng, i, 0.0f, 40.0f);
        box_top = hpe_test_rng_float(&rng, -500.0f, 1500.0f);
        shift = hpe_sticky_clamp_shift(box_top, box_h, inset_top, inset_bot,
                                       port_top, port_top + port_h);
        if (box_h >= port_h) {
            HPE_TEST_ASSERT_NEAR(shift, 0.0f, 1e-6); /* too tall to stick */
            continue;
        }
        if (shift > 0.0f) {
            /* pushed down: it lands exactly on the top inset (or is `top`-limited) */
            HPE_TEST_ASSERT_NEAR(box_top + shift, port_top + inset_top, 1e-3);
        } else if (shift < 0.0f) {
            /* pulled up: its bottom lands exactly on the bottom inset */
            HPE_TEST_ASSERT_NEAR(box_top + box_h + shift, port_top + port_h - inset_bot, 1e-3);
        } else {
            /* no movement is only legal when already inside the inset window */
            HPE_TEST_ASSERT(box_top >= port_top + inset_top - 1e-3f);
            HPE_TEST_ASSERT(box_top + box_h <= port_top + port_h - inset_bot + 1e-3f);
        }
    }
}

/* ---------------- Task #10 Phase B: radial / conic gradients ---------------- */

/**
 * @brief hpe_radial_radii：四种尺寸关键字 + 圆/椭圆 + 中心夹取
 *        The four size keywords, circle vs ellipse and centre clamping
 *
 * @details Invariants: radii are never negative; `circle` always yields equal
 *          axes; `closest-side` never exceeds `farthest-side` on both axes;
 *          a centre outside the area is clamped so the result stays finite.
 *          不变量：半径非负；`circle` 两轴相等；`closest-side` 两轴均不超过
 *          `farthest-side`；越界中心被夹取，结果保持有限。
 */
HPE_TEST_CASE(dummy_task10b, radial_radii)
{
    HpeTestRng rng;
    int i, mode;
    float cx, cy, w, h, rx, ry, rx2, ry2;

    hpe_test_rng_init(&rng, 4101u);

    /* a 100x50 box centred at 50%/50%: side distances are 50 and 25 */
    hpe_radial_radii(HPE_RADIAL_CLOSEST_SIDE, 0, 50.0f, 25.0f, 100.0f, 50.0f, &rx, &ry);
    HPE_TEST_ASSERT_NEAR(rx, 50.0f, 1e-4);
    HPE_TEST_ASSERT_NEAR(ry, 25.0f, 1e-4);
    hpe_radial_radii(HPE_RADIAL_FARTHEST_SIDE, 0, 50.0f, 25.0f, 100.0f, 50.0f, &rx, &ry);
    HPE_TEST_ASSERT_NEAR(rx, 50.0f, 1e-4);
    HPE_TEST_ASSERT_NEAR(ry, 25.0f, 1e-4);
    /* the corner is sqrt(50^2 + 25^2) away, for both corner keywords */
    hpe_radial_radii(HPE_RADIAL_FARTHEST_CORNER, 0, 50.0f, 25.0f, 100.0f, 50.0f, &rx, &ry);
    HPE_TEST_ASSERT_NEAR(rx, 55.9017f, 1e-3);
    HPE_TEST_ASSERT_NEAR(ry, 55.9017f, 1e-3);
    hpe_radial_radii(HPE_RADIAL_CLOSEST_CORNER, 0, 50.0f, 25.0f, 100.0f, 50.0f, &rx, &ry);
    HPE_TEST_ASSERT_NEAR(rx, 55.9017f, 1e-3);
    /* `circle` in the same non-square box must stay round */
    hpe_radial_radii(HPE_RADIAL_CLOSEST_SIDE, 1, 50.0f, 25.0f, 100.0f, 50.0f, &rx, &ry);
    HPE_TEST_ASSERT_NEAR(rx, ry, 1e-5);
    HPE_TEST_ASSERT_NEAR(rx, 25.0f, 1e-4); /* circle takes the smaller axis here */
    hpe_radial_radii(HPE_RADIAL_FARTHEST_SIDE, 1, 50.0f, 25.0f, 100.0f, 50.0f, &rx, &ry);
    HPE_TEST_ASSERT_NEAR(rx, ry, 1e-5);
    HPE_TEST_ASSERT_NEAR(rx, 50.0f, 1e-4); /* and the larger for farthest-* */
    /* a centre outside the area is clamped into it */
    hpe_radial_radii(HPE_RADIAL_FARTHEST_CORNER, 0, -40.0f, 900.0f, 100.0f, 50.0f, &rx, &ry);
    HPE_TEST_ASSERT_NEAR(rx, 111.8034f, 1e-2); /* from the (0, 50) corner */
    /* a degenerate area yields zero radii rather than NaN */
    hpe_radial_radii(HPE_RADIAL_FARTHEST_CORNER, 0, 0.0f, 0.0f, 0.0f, 0.0f, &rx, &ry);
    HPE_TEST_ASSERT_NEAR(rx, 0.0f, 1e-6);
    HPE_TEST_ASSERT_NEAR(ry, 0.0f, 1e-6);

    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        w = hpe_test_rng_edge_float(&rng, i, 0.0f, 400.0f);
        h = hpe_test_rng_edge_float(&rng, i, 0.0f, 400.0f);
        cx = hpe_test_rng_float(&rng, -100.0f, 500.0f);
        cy = hpe_test_rng_float(&rng, -100.0f, 500.0f);
        mode = hpe_test_rng_int(&rng, 0, 3);
        hpe_radial_radii(mode, 0, cx, cy, w, h, &rx, &ry);
        HPE_TEST_ASSERT(rx >= 0.0f && ry >= 0.0f);
        hpe_radial_radii(mode, 1, cx, cy, w, h, &rx2, &ry2);
        HPE_TEST_ASSERT_NEAR(rx2, ry2, 1e-4); /* a circle has one radius */
        hpe_radial_radii(HPE_RADIAL_CLOSEST_SIDE, 0, cx, cy, w, h, &rx, &ry);
        hpe_radial_radii(HPE_RADIAL_FARTHEST_SIDE, 0, cx, cy, w, h, &rx2, &ry2);
        HPE_TEST_ASSERT(rx <= rx2 + 1e-4f && ry <= ry2 + 1e-4f);
    }
}

/**
 * @brief hpe_fill_radial_gradient / hpe_fill_conic_gradient：随机冒烟 + 端点不变量
 *        Random smoke tests plus endpoint invariants
 *
 * @details The stop list runs red -> blue, so the pixel at the centre must be
 *          close to the first stop and the far corner close to the last; the
 *          gradient must also cover the interior opaquely (the bug fixed in
 *          `rrect_sdf` used to leave it at 50% coverage).
 *          色标为红 -> 蓝，故中心像素须接近首色标、远角接近末色标；渐变还必须
 *          不透明地覆盖内部（`rrect_sdf` 修好前这里只有 50% 覆盖率）。
 */
HPE_TEST_CASE(dummy_task10b, radial_conic_fill)
{
    HpeTestRng rng;
    int i, w, h, n;
    float radius, cx, cy, rx, ry, from;
    HpePixmap pm;
    HpeRect r;
    HpeRasterStop stops[4];
    uint32_t centre, edge;

    hpe_test_rng_init(&rng, 4102u);

    /* one deterministic case: a 64x64 box, centre red -> edge blue */
    hpe_pixmap_init(&pm, 64, 64);
    r = hpe_rect(0.0f, 0.0f, 64.0f, 64.0f);
    stops[0].pos = 0.0f;
    stops[0].color = hpe_rgb(255, 0, 0);
    stops[1].pos = 1.0f;
    stops[1].color = hpe_rgb(0, 0, 255);
    hpe_fill_radial_gradient(&pm, r, 0.0f, 32.0f, 32.0f, 32.0f, 32.0f, stops, 2);
    centre = pm.pixels[32u * 64u + 32u];
    HPE_TEST_ASSERT(((centre >> 16) & 0xFFu) > 200u); /* near the first stop */
    HPE_TEST_ASSERT((centre & 0xFFu) < 60u);
    HPE_TEST_ASSERT(((centre >> 24) & 0xFFu) == 0xFFu); /* fully opaque */
    edge = pm.pixels[1u * 64u + 32u]; /* above the circle: the last stop shows */
    HPE_TEST_ASSERT((edge & 0xFFu) > 200u);
    hpe_pixmap_free(&pm);

    /* conic: the centre column above the box centre is t = 0 -> first stop */
    hpe_pixmap_init(&pm, 64, 64);
    hpe_fill_conic_gradient(&pm, r, 0.0f, 32.0f, 32.0f, 0.0f, stops, 2);
    edge = pm.pixels[2u * 64u + 32u];
    HPE_TEST_ASSERT(((edge >> 16) & 0xFFu) > 200u);
    hpe_pixmap_free(&pm);

    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        w = hpe_test_rng_edge_int(&rng, i, 8, 64);
        h = hpe_test_rng_edge_int(&rng, i, 8, 64);
        n = hpe_test_rng_edge_int(&rng, i, 1, 4);
        radius = hpe_test_rng_edge_float(&rng, i, 0.0f, (float)(w / 2));
        make_stops(&rng, stops, n);
        hpe_pixmap_init(&pm, w, h);
        r = hpe_rect(0.0f, 0.0f, (float)w, (float)h);
        cx = hpe_test_rng_float(&rng, 0.0f, (float)w);
        cy = hpe_test_rng_float(&rng, 0.0f, (float)h);
        rx = hpe_test_rng_edge_float(&rng, i, 0.0f, (float)w);
        ry = hpe_test_rng_edge_float(&rng, i, 0.0f, (float)h);
        from = hpe_test_rng_edge_float(&rng, i, -720.0f, 720.0f);
        hpe_fill_radial_gradient(&pm, r, radius, cx, cy, rx, ry, stops, n);
        hpe_fill_conic_gradient(&pm, r, radius, cx, cy, from, stops, n);
        HPE_TEST_ASSERT(pm.pixels != NULL);
        /* degraded arguments must be no-ops rather than crashes */
        hpe_fill_radial_gradient(&pm, r, radius, cx, cy, 0.0f, 0.0f, stops, n);
        hpe_fill_conic_gradient(NULL, r, radius, cx, cy, from, stops, n);
        hpe_fill_conic_gradient(&pm, r, radius, cx, cy, from, stops, 0);
        hpe_pixmap_free(&pm);
    }
}
