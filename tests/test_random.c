/* Hope UI Engine - tests for the random test toolkit itself.
 *
 * 验证随机工具层的确定性、范围与边界覆盖，同时演示标准用法：
 * 每个函数测 10 次，前 4 次取边界，其余随机，值都落在合法范围内。
 */
#include "hpe_test.h"
#include "hpe_test_random.h"

/**
 * @brief 测试同种子可复现、不同值域 / Same seed reproduces; different seeds diverge
 */
HPE_TEST_CASE(random, reproducible)
{
    HpeTestRng a, b;
    int i, same = 1, differ = 0;
    hpe_test_rng_init(&a, 12345u);
    hpe_test_rng_init(&b, 12345u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++)
        if (hpe_test_rng_next(&a) != hpe_test_rng_next(&b))
            same = 0;
    HPE_TEST_ASSERT(same);

    /* 直接置状态，绕过 HPE_TEST_SEED 覆盖（覆盖只针对 init） */
    a.s = 1u;
    b.s = 2u;
    for (i = 0; i < HPE_TEST_ROUNDS; i++)
        if (hpe_test_rng_next(&a) != hpe_test_rng_next(&b))
            differ = 1;
    HPE_TEST_ASSERT(differ);
}

/**
 * @brief 测试随机整数始终落在合法范围内（含写反的边界）/ Random ints stay in range
 */
HPE_TEST_CASE(random, int_range)
{
    HpeTestRng rng;
    int i, v;
    hpe_test_rng_init(&rng, 777u);
    for (i = 0; i < 100; i++) {
        v = hpe_test_rng_int(&rng, 1, 9999); /* 例：0<x<10000 的合法域 */
        HPE_TEST_ASSERT(v >= 1 && v <= 9999);
        v = hpe_test_rng_int(&rng, 100, 5); /* 反序边界应自动交换 */
        HPE_TEST_ASSERT(v >= 5 && v <= 100);
    }
}

/**
 * @brief 测试边界序列：前四轮命中 lo/hi/lo+1/hi-1，其余在范围内
 *        Edge sequence hits lo/hi/lo+1/hi-1 then stays in range
 */
HPE_TEST_CASE(random, edge_sequence)
{
    HpeTestRng rng;
    int i, v;
    hpe_test_rng_init(&rng, 42u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        v = hpe_test_rng_edge_int(&rng, i, 1, 9999);
        HPE_TEST_ASSERT(v >= 1 && v <= 9999);
        if (i == 0)
            HPE_TEST_ASSERT_INT(v, 1);
        if (i == 1)
            HPE_TEST_ASSERT_INT(v, 9999);
        if (i == 2)
            HPE_TEST_ASSERT_INT(v, 2);
        if (i == 3)
            HPE_TEST_ASSERT_INT(v, 9998);
    }
}

/**
 * @brief 测试随机浮点范围与边界 / Random float range and edges
 */
HPE_TEST_CASE(random, float_range)
{
    HpeTestRng rng;
    int i;
    float v;
    hpe_test_rng_init(&rng, 99u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        v = hpe_test_rng_edge_float(&rng, i, -100.0f, 100.0f);
        HPE_TEST_ASSERT(v >= -100.0f && v <= 100.0f);
    }
    HPE_TEST_ASSERT_NEAR(hpe_test_rng_edge_float(&rng, 0, 0.0f, 1.0f), 0.0f, 1e-6);
    HPE_TEST_ASSERT_NEAR(hpe_test_rng_edge_float(&rng, 1, 0.0f, 1.0f), 1.0f, 1e-6);
}

/**
 * @brief 测试随机字符串 NUL 结尾、受 cap 约束、在字符集内
 *        Random strings are NUL-terminated, capped and within charset
 */
HPE_TEST_CASE(random, strings)
{
    HpeTestRng rng;
    int i;
    char buf[32];
    hpe_test_rng_init(&rng, 2024u);
    for (i = 0; i < HPE_TEST_ROUNDS; i++) {
        hpe_test_rng_str(&rng, buf, (int)sizeof(buf), "0123456789", 0, 16);
        HPE_TEST_ASSERT((int)strlen(buf) <= 16);
        HPE_TEST_ASSERT(buf[0] == '\0' || (buf[0] >= '0' && buf[0] <= '9'));
    }
}
