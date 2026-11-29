/* Hope UI Engine - reproducible random-value generator for unit tests
 *
 * 测试不再手挑 0/200/500 这类固定值，而是在合法范围内用伪随机数取值，
 * 并在每轮循环中显式覆盖边界。默认固定 seed 保证回归可复现；设置环境变量
 * HPE_TEST_SEED 可让每次运行换一组随机值（fuzz 模式）。
 *
 * Tests no longer hand-pick fixed values such as 0/200/500. Instead a
 * pseudo-random generator draws values from the legal range and explicitly
 * hits the boundaries each round. A fixed default seed keeps regressions
 * reproducible; setting HPE_TEST_SEED yields a fresh sequence (fuzz mode).
 */
#ifndef HPE_TEST_RANDOM_H
#define HPE_TEST_RANDOM_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/** 默认种子（黄金比例位串，扩散性好）/ Default seed (golden-ratio bit pattern) */
#define HPE_TEST_DEFAULT_SEED 0x9E3779B9u

/** 每个函数的默认测试轮数：边界 + 随机 / Rounds per function: edges + random */
#define HPE_TEST_ROUNDS 10

/** xorshift32 生成器状态 / xorshift32 generator state */
typedef struct HpeTestRng {
    uint32_t s; /**< 非零状态 / Non-zero state */
} HpeTestRng;

/**
 * @brief 用给定种子初始化生成器（可被环境变量覆盖）/ Seed the generator (env may override)
 *
 * @param[out] rng  生成器状态 / Generator state
 * @param[in]  seed 默认种子 / Default seed
 *
 * @note HPE_TEST_SEED 非空时改用其值，便于每次运行换一组随机值 /
 *       When HPE_TEST_SEED is set its value is used instead, giving a fresh
 *       sequence per run
 */
static inline void hpe_test_rng_init(HpeTestRng *rng, uint32_t seed)
{
    const char *env = (const char *)getenv("HPE_TEST_SEED");
    if (env && *env)
        seed = (uint32_t)strtoul(env, (char **)NULL, 0);
    rng->s = seed ? seed : HPE_TEST_DEFAULT_SEED;
}

/**
 * @brief 产出下一个 32 位伪随机数 / Produce the next 32-bit pseudo-random number
 *
 * @param[in,out] rng 生成器状态 / Generator state
 * @return 非零随机值 / Non-zero random value
 */
static inline uint32_t hpe_test_rng_next(HpeTestRng *rng)
{
    uint32_t x = rng->s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng->s = x ? x : HPE_TEST_DEFAULT_SEED;
    return rng->s;
}

/**
 * @brief 在闭区间 [lo, hi] 内取随机整数 / Draw a random integer in closed range [lo, hi]
 *
 * @param[in,out] rng 生成器状态 / Generator state
 * @param[in]     lo  区间下界 / Lower bound
 * @param[in]     hi  区间上界 / Upper bound
 * @return [lo, hi] 内的值 / A value within [lo, hi]
 *
 * @note 上下界写反时自动交换；相等时直接返回该值 / Swaps bounds when reversed;
 *       returns the bound directly when equal
 */
static inline int hpe_test_rng_int(HpeTestRng *rng, int lo, int hi)
{
    int t;
    if (hi < lo) {
        t = lo;
        lo = hi;
        hi = t;
    }
    if (hi == lo)
        return lo;
    return lo + (int)(hpe_test_rng_next(rng) % (uint32_t)(hi - lo + 1));
}

/**
 * @brief 在闭区间 [lo, hi] 内取随机浮点 / Draw a random float in closed range [lo, hi]
 *
 * @param[in,out] rng 生成器状态 / Generator state
 * @param[in]     lo  区间下界 / Lower bound
 * @param[in]     hi  区间上界 / Upper bound
 * @return [lo, hi] 内的值 / A value within [lo, hi]
 */
static inline float hpe_test_rng_float(HpeTestRng *rng, float lo, float hi)
{
    float t;
    if (hi < lo) {
        t = lo;
        lo = hi;
        hi = t;
    }
    if (hi == lo)
        return lo;
    return lo + (hpe_test_rng_next(rng) & 0xFFFFFFu) / (float)0xFFFFFFu * (hi - lo);
}

/**
 * @brief 边界感知随机整数：一轮 10 次中前 4 次取边界，其余取随机值
 *        Boundary-aware random integer: first 4 of 10 rounds hit edges, rest random
 *
 * @param[in,out] rng 生成器状态 / Generator state
 * @param[in]     i   当前轮次 0..HPE_TEST_ROUNDS-1 / Current round
 * @param[in]     lo  合法下界 / Legal lower bound
 * @param[in]     hi  合法上界 / Legal upper bound
 * @return 第 i 轮的输入值 / Input value for round i
 *
 * @details i=0 -> lo, i=1 -> hi, i=2 -> lo+1, i=3 -> hi-1,
 *          其余轮次为 [lo,hi] 内均匀随机值。这样既重点覆盖边界，
 *          又保证每轮输入落在合法范围内且不是手挑的固定值。
 *          Remaining rounds are uniform in [lo,hi], so boundaries are
 *          emphasised while no hand-picked fixed values are used.
 */
static inline int hpe_test_rng_edge_int(HpeTestRng *rng, int i, int lo, int hi)
{
    int t;
    if (hi < lo) {
        t = lo;
        lo = hi;
        hi = t;
    }
    if (hi == lo)
        return lo;
    if (i == 0)
        return lo;
    if (i == 1)
        return hi;
    if (i == 2)
        return lo + 1 <= hi ? lo + 1 : lo;
    if (i == 3)
        return hi - 1 >= lo ? hi - 1 : hi;
    return hpe_test_rng_int(rng, lo, hi);
}

/**
 * @brief 边界感知随机浮点：一轮 10 次中前 4 次取边界，其余取随机值
 *        Boundary-aware random float: first 4 of 10 rounds hit edges, rest random
 *
 * @param[in,out] rng 生成器状态 / Generator state
 * @param[in]     i   当前轮次 / Current round
 * @param[in]     lo  合法下界 / Legal lower bound
 * @param[in]     hi  合法上界 / Legal upper bound
 * @return 第 i 轮的输入值 / Input value for round i
 */
static inline float hpe_test_rng_edge_float(HpeTestRng *rng, int i, float lo, float hi)
{
    float t, eps;
    if (hi < lo) {
        t = lo;
        lo = hi;
        hi = t;
    }
    if (hi == lo)
        return lo;
    eps = (hi - lo) * 0.01f;
    if (i == 0)
        return lo;
    if (i == 1)
        return hi;
    if (i == 2)
        return lo + eps;
    if (i == 3)
        return hi - eps;
    return hpe_test_rng_float(rng, lo, hi);
}

/**
 * @brief 生成随机可读字符串，用于字符串解析函数的 dummy 测试
 *        Generate a random readable string for parser dummy tests
 *
 * @param[in,out] rng    生成器状态 / Generator state
 * @param[out]    buf    输出缓冲 / Output buffer
 * @param[in]     cap    缓冲容量（含结尾 NUL）/ Capacity including NUL
 * @param[in]     chars  可选字符集，NULL 用字母数字 / Optional charset, NULL defaults to alphanumerics
 * @param[in]     minlen 最短长度 / Minimum length
 * @param[in]     maxlen 最长长度 / Maximum length
 */
static inline void hpe_test_rng_str(HpeTestRng *rng, char *buf, int cap,
                             const char *chars, int minlen, int maxlen)
{
    int clen, n, i;
    if (!buf || cap <= 0)
        return;
    if (!chars || !*chars)
        chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    clen = (int)strlen(chars);
    minlen = minlen < 0 ? 0 : minlen;
    if (maxlen < minlen)
        maxlen = minlen;
    if (maxlen > cap - 1)
        maxlen = cap - 1;
    n = hpe_test_rng_int(rng, minlen, maxlen);
    for (i = 0; i < n; i++)
        buf[i] = chars[hpe_test_rng_next(rng) % (uint32_t)clen];
    buf[n] = '\0';
}

/**
 * @brief 从字符串数组中随机挑一个 / Pick one entry from a string table
 *
 * @param[in,out] rng   生成器状态 / Generator state
 * @param[in]     table 以 NULL 结尾的字符串数组 / NULL-terminated string table
 * @return 随机选中的字符串，空表返回 "" / A random entry, or "" for an empty table
 */
static inline const char *hpe_test_rng_pick(HpeTestRng *rng, const char *const *table)
{
    int count = 0;
    while (table && table[count])
        count++;
    if (count == 0)
        return "";
    return table[hpe_test_rng_int(rng, 0, count - 1)];
}

#endif /* HPE_TEST_RANDOM_H */
