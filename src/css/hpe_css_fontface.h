/* Hope UI Engine - @font-face registry (face matching + local font files) */
#ifndef HPE_CSS_FONTFACE_H
#define HPE_CSS_FONTFACE_H

#include "base/hpe_types.h"

/* 单页 @font-face 上限与字符串容量 / Per-page face count and string capacities */
#define HPE_FACE_MAX 16
#define HPE_FACE_NAME_MAX 128
#define HPE_FACE_URL_MAX 512
#define HPE_FACE_RANGE_MAX 4
/* font-weight 的数值关键字 / Numeric values of font-weight keywords */
#define HPE_FACE_WEIGHT_NORMAL 400
#define HPE_FACE_WEIGHT_BOLD 700

/** 一条 @font-face 规则的描述符 / Descriptors of one @font-face rule */
typedef struct HpeFontFace {
    char family[HPE_FACE_NAME_MAX];  /* CSS font-family 名（小写）/ CSS family name, lowercased */
    char face_name[HPE_FACE_NAME_MAX]; /* 平台字体名（原始大小写）/ Platform face name, original case */
    char url[HPE_FACE_URL_MAX];      /* src 中的本地文件路径 / Local file path from src */
    int weight;                      /* 400 / 700 */
    int style;                       /* 0 normal, 1 italic/oblique */
    uint32_t ranges[HPE_FACE_RANGE_MAX][2]; /* unicode-range 闭区间 / Inclusive ranges */
    int range_count;
    int registered;                  /* 字体文件是否已注册 / Whether the file was registered */
} HpeFontFace;

/**
 * @brief 记录当前文档路径，供相对字体 URL 解析 / Remember the current document path for relative font URLs
 *
 * @param[in] path 文档路径，可为 NULL / Document path, may be NULL
 */
void hpe_font_face_set_doc_path(const char *path);

/**
 * @brief 清空 @font-face 注册表并注销全部本地字体 / Clear the registry and unregister local files
 */
void hpe_font_face_clear(void);

/**
 * @brief 加入一条 @font-face 描述符 / Add one @font-face descriptor set
 *
 * @param[in] face 描述符（按值拷入）/ Descriptors copied by value
 *
 * @return 成功返回 1，注册表满返回 0 / 1 on success, 0 when the registry is full
 */
int hpe_font_face_add(const HpeFontFace *face);

/**
 * @brief 按族名/字重/字形与码点匹配已注册的 face / Match a registered face by family, weight, style and code point
 *
 * @param[in] family CSS 字体族名 / CSS family name
 * @param[in] weight 请求字重 / Requested weight
 * @param[in] style 请求字形 / Requested style
 * @param[in] cp 待绘制码点 / Code point to render
 *
 * @return 匹配到的 face，未命中返回 NULL / The matching face or NULL
 */
const HpeFontFace *hpe_font_face_match(const char *family, int weight, int style, uint32_t cp);

/**
 * @brief 解析 @font-face 声明块并注册 / Parse an @font-face declaration block and register it
 *
 * @param[in] block 声明块起始 / Start of the declaration block
 * @param[in] end 声明块结束 / End of the declaration block
 */
void hpe_font_face_parse(const char *block, const char *end);

/**
 * @brief 把相对字体路径按文档目录解析 / Resolve a relative font path against the document directory
 *
 * @param[in] doc_path 文档路径，可为 NULL / Document path, may be NULL
 * @param[in] url 字体 URL / Font URL
 * @param[out] out 输出缓冲 / Output buffer
 * @param[in] cap 输出缓冲容量 / Output buffer capacity
 */
void hpe_font_face_resolve_path(const char *doc_path, const char *url, char *out, size_t cap);

#endif /* HPE_CSS_FONTFACE_H */
