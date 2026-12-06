#include "css/hpe_css_fontface.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/hpe_util.h"

#ifdef HPE_TESTS_NO_PLATFORM
/* 无平台后端的单测构建：字体文件注册降级为 no-op / Unit-test build without a platform: font-file registration is a no-op */
/** @brief 单测构建：注册字体文件 no-op / Test build: font-file register is a no-op
 * @param[in] path 文件路径 / File path
 * @return 恒为 1 / Always 1 */
static int plat_font_register(const char *path)
{
    (void)path;
    return 1;
}
/** @brief 单测构建：注销字体文件 no-op / Test build: font-file unregister is a no-op
 * @param[in] path 文件路径 / File path */
static void plat_font_unregister(const char *path)
{
    (void)path;
}
/** @brief 单测构建：取路径目录部分 / Test build: extract the directory part of a path
 * @param[in] path 路径 / Path
 * @param[out] out 输出缓冲 / Output buffer
 * @param[in] cap 缓冲容量 / Buffer capacity */
static void plat_path_dir(const char *path, char *out, size_t cap)
{
    const char *slash = NULL;
    size_t n = 0;
    if (!path || !*path) {
        snprintf(out, cap, ".");
        return;
    }
    slash = strrchr(path, '/');
    if (!slash)
        slash = strrchr(path, '\\');
    if (!slash) {
        snprintf(out, cap, ".");
        return;
    }
    n = (size_t)(slash - path);
    if (n >= cap)
        n = cap - 1;
    memcpy(out, path, n);
    out[n] = '\0';
}
#else
#include "platform/hpe_platform.h"
/** @brief 平台字体文件注册 / Register a font file through the platform layer
 * @param[in] path 文件路径 / File path
 * @return 成功返回 1 / 1 on success */
static int plat_font_register(const char *path)
{
    return hpe_plat_font_file_register(path);
}
/** @brief 平台字体文件注销 / Unregister a font file through the platform layer
 * @param[in] path 文件路径 / File path */
static void plat_font_unregister(const char *path)
{
    hpe_plat_font_file_unregister(path);
}
/** @brief 平台路径目录提取 / Extract the directory part through the platform layer
 * @param[in] path 路径 / Path
 * @param[out] out 输出缓冲 / Output buffer
 * @param[in] cap 缓冲容量 / Buffer capacity */
static void plat_path_dir(const char *path, char *out, size_t cap)
{
    hpe_path_dir(path, out, cap);
}
#endif

static HpeFontFace g_faces[HPE_FACE_MAX] = {{{0}}};
static int g_face_count = 0;
static char g_doc_path[HPE_FACE_URL_MAX] = {0};

/**
 * @brief 记录当前文档路径，供相对字体 URL 解析 / Remember the current document path for relative font URLs
 *
 * @param[in] path 文档路径，可为 NULL / Document path, may be NULL
 */
void hpe_font_face_set_doc_path(const char *path)
{
    snprintf(g_doc_path, sizeof(g_doc_path), "%s", path ? path : "");
}

/**
 * @brief 清空 @font-face 注册表并注销全部本地字体 / Clear the registry and unregister local files
 */
void hpe_font_face_clear(void)
{
    int i = 0;
    for (i = 0; i < g_face_count; i++)
        if (g_faces[i].registered)
            plat_font_unregister(g_faces[i].url);
    memset(g_faces, 0, sizeof(g_faces));
    g_face_count = 0;
}

/**
 * @brief 加入一条 @font-face 描述符 / Add one @font-face descriptor set
 *
 * @param[in] face 描述符（按值拷入）/ Descriptors copied by value
 *
 * @return 成功返回 1，注册表满返回 0 / 1 on success, 0 when the registry is full
 *
 * @note 同名族+字重+字形重复时整体替换 / Same family+weight+style replaces the earlier entry
 */
int hpe_font_face_add(const HpeFontFace *face)
{
    int i = 0;
    if (!face || !face->family[0])
        return 0;
    for (i = 0; i < g_face_count; i++) {
        if (!strcmp(g_faces[i].family, face->family) && g_faces[i].weight == face->weight &&
            g_faces[i].style == face->style) {
            if (g_faces[i].registered && strcmp(g_faces[i].url, face->url))
                plat_font_unregister(g_faces[i].url);
            g_faces[i] = *face;
            return 1;
        }
    }
    if (g_face_count >= HPE_FACE_MAX)
        return 0;
    g_faces[g_face_count++] = *face;
    return 1;
}

/**
 * @brief 检查码点是否落在 face 的 unicode-range 内 / Test whether a code point lies in a face's unicode-range
 *
 * @param[in] face 目标 face / Target face
 * @param[in] cp 码点 / Code point
 *
 * @return 允许返回 1，未声明范围或命中返回 1，否则 0 / 1 when allowed or no ranges declared, 0 otherwise
 */
static int face_covers_cp(const HpeFontFace *face, uint32_t cp)
{
    int i = 0;
    if (face->range_count == 0)
        return 1;
    for (i = 0; i < face->range_count; i++)
        if (cp >= face->ranges[i][0] && cp <= face->ranges[i][1])
            return 1;
    return 0;
}

/**
 * @brief 按族名/字重/字形与码点匹配已注册的 face / Match a registered face by family, weight, style and code point
 *
 * @param[in] family CSS 字体族名 / CSS family name
 * @param[in] weight 请求字重 / Requested weight
 * @param[in] style 请求字形 / Requested style
 * @param[in] cp 待绘制码点 / Code point to render
 *
 * @return 匹配到的 face，未命中返回 NULL / The matching face or NULL
 *
 * @note 先精确匹配字重，再退到最近字重（400 与 700 之间）/ Exact weight wins, otherwise the numerically closest one
 */
const HpeFontFace *hpe_font_face_match(const char *family, int weight, int style, uint32_t cp)
{
    const HpeFontFace *best = NULL;
    int best_diff = 0x7FFFFFFF;
    int i = 0;
    if (!family || !*family)
        return NULL;
    for (i = 0; i < g_face_count; i++) {
        const HpeFontFace *f = &g_faces[i];
        int diff = 0;
        if (!f->registered || strcmp(f->family, family))
            continue;
        if (f->style != style || !face_covers_cp(f, cp))
            continue;
        diff = f->weight > weight ? f->weight - weight : weight - f->weight;
        if (diff < best_diff) {
            best_diff = diff;
            best = f;
        }
    }
    return best;
}

/**
 * @brief 解析 unicode-range 描述符 / Parse the unicode-range descriptor
 *
 * @param[in,out] face 目标 face / Target face
 * @param[in] value 描述符值 / Descriptor value
 */
static void face_parse_range(HpeFontFace *face, const char *value)
{
    const char *p = value;
    while (p && *p && face->range_count < HPE_FACE_RANGE_MAX) {
        uint32_t lo = 0, hi = 0;
        int n = 0;
        while (*p == ' ' || *p == '\t' || *p == ',')
            p++;
        if (!*p)
            break;
        if (*p != 'U' && *p != 'u')
            break;
        p++;
        if (*p == '+')
            p++;
        if (sscanf(p, "%x-%x%n", &lo, &hi, &n) == 2 && n > 0) {
            face->ranges[face->range_count][0] = lo;
            face->ranges[face->range_count][1] = hi;
        } else if (sscanf(p, "%x%n", &lo, &n) == 1 && n > 0) {
            face->ranges[face->range_count][0] = lo;
            face->ranges[face->range_count][1] = lo;
        } else {
            break;
        }
        face->range_count++;
        p += n;
    }
}

/**
 * @brief 解析 font-family 描述符 / Parse the font-family descriptor
 *
 * @param[in,out] face 目标 face / Target face
 * @param[in] v 已去引号的字体名 / De-quoted family name
 */
static void face_set_family(HpeFontFace *face, const char *v)
{
    size_t k = 0;
    snprintf(face->face_name, sizeof(face->face_name), "%s", v);
    snprintf(face->family, sizeof(face->family), "%s", v);
    for (k = 0; face->family[k]; k++)
        face->family[k] = (char)hpe_ascii_lower((unsigned char)face->family[k]);
}

/**
 * @brief 解析 src 描述符中的 url() / Parse the url() inside the src descriptor
 *
 * @param[in,out] face 目标 face / Target face
 * @param[in] v 描述符值 / Descriptor value
 * @param[in] doc_dir 文档目录 / Document directory
 */
static void face_set_src(HpeFontFace *face, const char *v, const char *doc_dir)
{
    const char *u = strstr(v, "url(");
    if (!u)
        return;
    {
        char raw[HPE_FACE_URL_MAX] = {0};
        const char *s = u + 4;
        const char *e = NULL;
        while (*s == ' ' || *s == '\'' || *s == '"')
            s++;
        e = s;
        while (*e && *e != ')' && *e != '\'' && *e != '"')
            e++;
        snprintf(raw, sizeof(raw), "%.*s", (int)(e - s), s);
        hpe_font_face_resolve_path(doc_dir, raw, face->url, sizeof(face->url));
    }
}

/**
 * @brief 解析一条 @font-face 描述符并写入 face / Parse one descriptor into the face
 *
 * @param[in,out] face 目标 face / Target face
 * @param[in] key 描述符名 / Descriptor name
 * @param[in] value 描述符值 / Descriptor value
 * @param[in] doc_dir 文档目录，用于相对路径 / Document directory for relative paths
 */
static void face_parse_desc(HpeFontFace *face, const char *key, const char *value,
                            const char *doc_dir)
{
    char buf[HPE_FACE_URL_MAX] = {0};
    char *v = NULL;
    size_t n = 0;

    if (!strcmp(key, "unicode-range")) {
        face_parse_range(face, value);
        return;
    }
    if (!strcmp(key, "font-weight")) {
        if (!strcmp(value, "bold"))
            face->weight = HPE_FACE_WEIGHT_BOLD;
        else if (!strcmp(value, "normal"))
            face->weight = HPE_FACE_WEIGHT_NORMAL;
        else
            face->weight = atoi(value);
        return;
    }
    if (!strcmp(key, "font-style")) {
        face->style = (!strcmp(value, "italic") || !strcmp(value, "oblique")) ? 1 : 0;
        return;
    }
    if (strcmp(key, "font-family") && strcmp(key, "src"))
        return;

    snprintf(buf, sizeof(buf), "%s", value);
    v = hpe_trim(buf);
    n = strlen(v);
    if (n >= 2 && ((v[0] == '"' && v[n - 1] == '"') || (v[0] == '\'' && v[n - 1] == '\''))) {
        memmove(v, v + 1, n - 2);
        v[n - 2] = '\0';
    }
    if (!strcmp(key, "font-family"))
        face_set_family(face, v);
    else
        face_set_src(face, v, doc_dir);
}

/**
 * @brief 解析 @font-face 声明块并注册 / Parse an @font-face declaration block and register it
 *
 * @param[in] block 声明块起始 / Start of the declaration block
 * @param[in] end 声明块结束 / End of the declaration block
 *
 * @note 先解析全部描述符，再用最终 URL 注册本地字体文件 / All descriptors are parsed first, then the final URL registers the file
 */
void hpe_font_face_parse(const char *block, const char *end)
{
    HpeFontFace face = {0};
    const char *p = block;
    char dir[HPE_FACE_URL_MAX] = {0};
    face.weight = HPE_FACE_WEIGHT_NORMAL;

    if (g_doc_path[0]) {
        {
            char full[HPE_FACE_URL_MAX] = {0};
            snprintf(full, sizeof(full), "%s", g_doc_path);
            plat_path_dir(full, dir, sizeof(dir));
        }
    }
    while (p && p < end) {
        const char *semi = p;
        const char *colon = NULL;
        char key[64] = {0}, val[HPE_FACE_URL_MAX] = {0};
        while (semi < end && *semi != ';')
            semi++;
        for (colon = p; colon < semi && *colon != ':'; colon++)
            ;
        if (colon < semi) {
            snprintf(key, sizeof(key), "%.*s", (int)(colon - p), p);
            snprintf(val, sizeof(val), "%.*s", (int)(semi - colon - 1), colon + 1);
            face_parse_desc(&face, hpe_trim(key), hpe_trim(val), dir);
        }
        p = semi < end ? semi + 1 : end;
    }
    if (!face.family[0])
        return;
    if (face.url[0])
        face.registered = plat_font_register(face.url);
    hpe_font_face_add(&face);
}

/**
 * @brief 把相对字体路径按文档目录解析 / Resolve a relative font path against the document directory
 *
 * @param[in] doc_path 文档路径，可为 NULL / Document path, may be NULL
 * @param[in] url 字体 URL / Font URL
 * @param[out] out 输出缓冲 / Output buffer
 * @param[in] cap 输出缓冲容量 / Output buffer capacity
 */
void hpe_font_face_resolve_path(const char *doc_path, const char *url, char *out, size_t cap)
{
    if (!url)
        url = "";
    if (url[0] == '/' || (strlen(url) > 1 && url[1] == ':')) {
        snprintf(out, cap, "%s", url);
        return;
    }
    if (doc_path && *doc_path)
        snprintf(out, cap, "%s/%s", doc_path, url);
    else
        snprintf(out, cap, "%s", url);
}
