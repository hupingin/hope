/* Hope UI Engine - font objects with advance caching (on top of the platform font service) */
#ifndef HPE_FONT_H
#define HPE_FONT_H

#include "base/hpe_types.h"
#include "platform/hpe_platform.h"

/* 字形缓存哈希：Knuth 乘法散列常数 2^32*0.618… / Knuth multiplicative hash constant. */
#define HPE_FONT_HASH_MUL 2654435761u
/* FNV-1a 64 位哈希的偏移基与质数 / FNV-1a 64-bit offset basis and prime. */
#define HPE_FNV_OFFSET_BASIS 1469598103934665603ULL
#define HPE_FNV_PRIME 1099511628211ULL
/* 字号夹取上限：超过后仍按此字号取字形 / Upper clamp on the requested pixel size. */
#define HPE_FONT_PX_MAX 200
/* 掩码包围盒向上去整的偏置：`(int)(extent + HPE_FONT_MASK_CEIL_BASE)` 等价 `ceil`，
 * 避免浮点误差把刚好整数的宽度算小一格 / Bias added before truncation to round an
 * extent up, so an exactly-integral width is not lost to floating-point error. */
#define HPE_FONT_MASK_CEIL_BASE 0.999f
/* 掩码四周留出的额外像素，保证抗锯齿边缘不被裁掉 / Extra pixels of padding kept
 * around a glyph mask so anti-aliased edges are never clipped. */

typedef struct HpeFont HpeFont;

/**
 * @brief 取（并缓存）指定字号的字体对象 / Get a cached font object for the given size
 *
 * @details 字号四舍五入后夹到 [6, 200]；字重非 700 一律按 400；字体族非 serif/mono 一律按 sans。相同三元组命中同一缓存对象。
 *          The pixel size is rounded and clamped to [6, 200]; any weight other than 700 becomes 400; any family other than serif or mono becomes sans. Identical triples share one cached object.
 *
 * @param[in]     pixel_size 字号（像素）/ Font size in pixels
 * @param[in]     weight 字重，仅 700 与 400 两种取值 / Font weight, either 700 or 400 after normalisation
 * @param[in]     family 字体族 / Font family
 *
 * @return 缓存的字体对象；平台创建失败时返回 `NULL` / The cached font object, or `NULL` when the platform font could not be created
 *
 * @note 不要直接释放返回的对象，它由引擎的字体缓存持有 / Do not free the returned object, it is owned by the engine's font cache
 *
 * @see hpe_font_shutdown
 */
HpeFont *hpe_font_get(float pixel_size, int weight, HpeFontFamily family);

/**
 * @brief 取（并缓存）指定字体名的字体对象 / Get a cached font object by explicit face name
 *
 * @param[in] pixel_size 字号（像素）/ Font size in pixels
 * @param[in] weight 字重 / Font weight
 * @param[in] face 字体名（UTF-8）/ Typeface name in UTF-8
 * @param[in] ranges unicode-range 闭区间数组，可为 NULL / Inclusive unicode-range pairs, may be NULL
 * @param[in] range_count 区间数 / Number of ranges
 *
 * @return 缓存的字体对象；平台创建失败时返回 `NULL` / The cached font object, or `NULL` on failure
 *
 * @note 用于 `@font-face` 注册到本地的字体；范围外的码点由回退链服务 / Used for `@font-face` fonts; code points outside the ranges are served by the fallback chain
 *
 * @see hpe_font_get hpe_font_resolve
 */
HpeFont *hpe_font_get_named(float pixel_size, int weight, const char *face,
                            const uint32_t ranges[][2], int range_count);

/**
 * @brief 取字体已归整的字号 / Get the font's normalised pixel size
 *
 * @param[in,out] font 字体对象，可为 NULL / Font object, may be NULL
 *
 * @return 字号（像素）；`font` 为 `NULL` 返回 0 / Pixel size, or 0 when `font` is `NULL`
 */
float hpe_font_size(HpeFont *font);

/**
 * @brief 取字体已归整的字重 / Get the font's normalised weight
 *
 * @param[in,out] font 字体对象，可为 NULL / Font object, may be NULL
 *
 * @return 字重；`font` 为 `NULL` 返回 400 / The weight, or 400 when `font` is `NULL`
 */
int hpe_font_weight(HpeFont *font);

/**
 * @brief 取字体的上伸部高度 / Get the font's ascent
 *
 * @param[in,out] font 字体对象，可为 NULL / Font object, may be NULL
 *
 * @return 上伸部（像素）；`font` 为 `NULL` 返回 0 / Ascent in pixels, or 0 when `font` is `NULL`
 */
float hpe_font_ascent(HpeFont *font);

/**
 * @brief 取字体的下伸部高度 / Get the font's descent
 *
 * @param[in,out] font 字体对象，可为 NULL / Font object, may be NULL
 *
 * @return 下伸部（像素）；`font` 为 `NULL` 返回 0 / Descent in pixels, or 0 when `font` is `NULL`
 */
float hpe_font_descent(HpeFont *font);

/**
 * @brief 取字体的默认行高 / Get the font's default line height
 *
 * @param[in,out] font 字体对象，可为 NULL / Font object, may be NULL
 *
 * @return 行高（像素）；`font` 为 `NULL` 返回 0 / Line height in pixels, or 0 when `font` is `NULL`
 */
float hpe_font_line_height(HpeFont *font);

/**
 * @brief 取单个码点的步进宽度（带缓存）/ Get the advance width of a code point, cached
 *
 * @details 首次查询某码点时向平台取宽度并写入缓存，之后直接命中缓存。
 *          The width is fetched from the platform on the first query for a code point and stored; later queries hit the cache.
 *
 * @param[in,out] font 字体对象 / Font object
 * @param[in]     codepoint Unicode 码点 / Unicode code point
 *
 * @return 步进宽度（像素）；`font` 为 `NULL` 返回 0 / Advance width in pixels, or 0 when `font` is `NULL`
 *
 * @note 缓存无法分配时退化为每次向平台查询 / Falls back to querying the platform on every call when the cache cannot be allocated
 *
 * @see hpe_font_measure
 */
float hpe_font_advance(HpeFont *font, uint32_t codepoint);

/**
 * @brief 测量一段 UTF-8 文本的宽度 / Measure the advance width of a UTF-8 text run
 *
 * @details 逐码点累加步进宽度，换行 `\n` 与回车 `\r` 不占宽度；非法码点处停止累加。
 *          Advance widths are summed code point by code point; `\n` and `\r` contribute nothing and an ill-formed code point stops the scan.
 *
 * @param[in,out] font 字体对象 / Font object
 * @param[in]     text UTF-8 文本 / UTF-8 text
 * @param[in]     len 文本字节数 / Text length in bytes
 *
 * @return 文本总宽度（像素）；参数无效或长度为非正数返回 0 / Total width in pixels, or 0 for invalid arguments or a non-positive length
 *
 * @see hpe_font_advance
 */
float hpe_font_measure(HpeFont *font, const char *text, int len);

/**
 * @brief 取某段 UTF-8 文本的覆盖率掩码（带缓存）/ Get the coverage mask of a UTF-8 run, cached
 *
 * @details 掩码按「字体 + 文本内容」缓存，稳定帧不再触碰平台光栅化器；缓存负载超过 3/4 时整体清空重建。
 *          Masks are cached per font and text content, so steady-state frames never touch the platform rasterizer; the cache is flushed wholesale once its load factor exceeds 3/4.
 *
 * @param[in,out] font 字体对象 / Font object
 * @param[in]     text UTF-8 文本 / UTF-8 text
 * @param[in]     len 文本字节数 / Text length in bytes
 *
 * @return 缓存持有的掩码指针（借出，勿释放）；失败返回 `NULL` / A cache-owned mask pointer that must not be freed, or `NULL` on failure
 *
 * @note 掩码与整数位置无关，绘制时才四舍五入 x/y，因此仅文本内容即可标识 / Masks are independent of integer position since painting rounds x/y, so the text content alone identifies them
 *
 * @see hpe_font_shutdown
 */
const HpeTextMask *hpe_font_mask(HpeFont *font, const char *text, int len);

/**
 * @brief 取带水平亚像素相位的覆盖率掩码（带缓存）/ Get a coverage mask with a horizontal sub-pixel phase, cached
 *
 * @param[in,out] font 字体对象 / Font object
 * @param[in]     text UTF-8 文本 / UTF-8 text
 * @param[in]     len 文本字节数 / Text length in bytes
 * @param[in]     frac_x 笔位的小数部分（0..1），量化为 3 档并计入缓存键 / Fractional part of the pen x (0..1), quantised to 3 steps and folded into the cache key
 *
 * @return 缓存持有的掩码指针（借出，勿释放）；失败返回 `NULL` / A cache-owned mask pointer that must not be freed, or `NULL` on failure
 *
 * @see hpe_font_mask
 */
const HpeTextMask *hpe_font_mask_phase(HpeFont *font, const char *text, int len, float frac_x);

/**
 * @brief 解析某码点真正使用的字体（含回退链）/ Resolve the font that actually serves a code point (fallback chain included)
 *
 * @details 主字体覆盖该码点时返回主字体本身；否则按字体族的硬编码回退链
 *          （Segoe UI Symbol → Segoe UI Emoji → SimSun）逐个验证覆盖并返回第一个
 *          覆盖的后备字体。结果按码点缓存在主字体上。
 *          When the primary font covers the code point the primary itself is
 *          returned; otherwise the family's hardcoded fallback chain
 *          (Segoe UI Symbol → Segoe UI Emoji → SimSun) is probed and the first
 *          covering fallback is returned. Results are cached per code point.
 *
 * @param[in,out] font 主字体对象 / Primary font object
 * @param[in]     codepoint Unicode 码点 / Unicode code point
 *
 * @return 服务该码点的字体；`font` 为 `NULL` 返回 `NULL` / The font serving the code point, or `NULL` when `font` is `NULL`
 *
 * @note 彩色 emoji 序列的步进也经此解析到 emoji 字体 / The advance of color emoji sequences also resolves here to the emoji font
 *
 * @see hpe_font_advance
 */
HpeFont *hpe_font_resolve(HpeFont *font, uint32_t codepoint);

/**
 * @brief 销毁全部缓存字体并释放其资源 / Destroy every cached font and release its resources
 *
 * @details 逐个释放掩码缓存、字宽缓存、平台字体与字体对象，并把缓存计数归零。
 *          Each font's mask cache, advance cache, platform font and the object itself are freed, and the cache count is reset to zero.
 *
 * @note 应在引擎退出时调用一次，调用后字体缓存为空 / Call once at engine shutdown; the font cache is empty afterwards
 *
 * @see hpe_font_get
 */
void hpe_font_shutdown(void);

#endif /* HPE_FONT_H */
