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
