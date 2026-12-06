/* Hope UI Engine - client-side image map hit testing (v0.35)
 *
 * 支持 `rect` / `circle` / `poly` / `default` 四种 shape，`coords` 按图片固有
 * 像素解释；命中测试按 DOM 文档序，“default” 只作为兜底。
 * Supports rect/circle/poly/default shapes. `coords` use intrinsic pixels and
 * the first match in DOM order wins, with `default` acting as a fallback.
 */
#include "html/hpe_html_image_map.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 单个 area 的 coords 分量上限 / Maximum coordinate components per area */
#define HPE_IMAP_COORD_MAX 32
/* rect 需要四个分量 / A rectangle needs four coordinate components */
#define HPE_IMAP_RECT_COORDS 4
/* circle 需要 cx/cy/r 三个分量 / A circle needs cx, cy and r */
#define HPE_IMAP_CIRCLE_COORDS 3
/* 坐标按 x,y 成对给出 / Coordinates come in x,y pairs */
#define HPE_IMAP_PAIR 2

/**
 * @brief 解析逗号分隔的 coords / Parse a comma-separated coords attribute
 *
 * @param[in]  text coords 文本 / The coords text
 * @param[out] out 接收分量 / Receives the parsed components
 * @param[in]  cap out 容量 / Capacity of out
 *
 * @return 解析出的分量数 / Number of components parsed
 */
static int imap_coords(const char *text, float *out, int cap)
{
    char buf[512] = {0};
    char *save = NULL, *tok = NULL;
    int n = 0;
    if (!text || strlen(text) >= sizeof(buf))
        return 0;
    snprintf(buf, sizeof(buf), "%s", text);
    tok = strtok_r(buf, ",", &save);
    while (tok && n < cap) {
        out[n] = (float)atof(tok);
        n++;
        tok = strtok_r(NULL, ",", &save);
    }
    return n;
}

/**
 * @brief 在子树中按 name 查 `<map>` / Find a `<map>` by name in a subtree
 *
 * @param[in] node 子树根 / Subtree root
 * @param[in] name 目标 name（不含 `#`）/ Target name without the leading `#`
 *
 * @return 找到的 `<map>`，否则 NULL / The matching `<map>` or NULL
 */
static HpeDomNode *imap_find_map(HpeDomNode *node, const char *name)
{
    HpeDomNode *child = NULL;
    if (!node)
        return NULL;
    if (node->tag && !strcmp(node->tag, "map")) {
        const char *v = hpe_dom_attr(node, "name");
        if (v && !strcmp(v, name))
            return node;
    }
    for (child = node->first_child; child; child = child->next_sibling) {
        HpeDomNode *found = imap_find_map(child, name);
        if (found)
            return found;
    }
    return NULL;
}

/**
 * @brief 求 `<img usemap>` 指向的 `<map>` / Resolve the `<map>` referenced by an `<img>`
 *
 * @param[in] img `<img>` 节点 / The `<img>` node
 *
 * @return 对应的 `<map>`，否则 NULL / The referenced `<map>` or NULL
 */
static HpeDomNode *imap_map_for(const HpeDomNode *img)
{
    const char *use = NULL;
    HpeDomNode *root = (HpeDomNode *)img;
    if (!img)
        return NULL;
    use = hpe_dom_attr(img, "usemap");
    if (!use || use[0] != '#')
        return NULL;
    while (root->parent)
        root = root->parent;
    return imap_find_map(root, use + 1);
}

/**
 * @brief 判断点是否落在多边形内（射线法）/ Test a point against a polygon (ray casting)
 *
 * @param[in] xy 顶点数组 / Vertex array
 * @param[in] n 顶点数 / Vertex count
 * @param[in] x 横坐标 / X coordinate
 * @param[in] y 纵坐标 / Y coordinate
 *
 * @return 落在内部返回 1 / 1 when the point is inside
 */
static int imap_poly(const float *xy, int n, float x, float y)
{
    int i = 0;
    int inside = 0;
    for (i = 0; i < n; i += HPE_IMAP_PAIR) {
        int next = (i + HPE_IMAP_PAIR) % n;
        float xi = xy[i], yi = xy[i + 1];
        float xj = xy[next], yj = xy[next + 1];
        if ((yi > y) != (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi)
            inside = !inside;
    }
    return inside;
}

/**
 * @brief 判断点是否命中一个 `<area>` / Test whether a point hits one `<area>`
 *
 * @param[in] area `<area>` 节点 / The `<area>` node
 * @param[in] x 固有坐标 x / X in intrinsic pixels
 * @param[in] y 固有坐标 y / Y in intrinsic pixels
 *
 * @return 命中返回 1，未命中或形状无效返回 0 / 1 on a hit, 0 on a miss or invalid shape
 */
static int imap_hit(const HpeDomNode *area, float x, float y)
{
    float xy[HPE_IMAP_COORD_MAX] = {0};
    const char *shape = hpe_dom_attr(area, "shape");
    int n = imap_coords(hpe_dom_attr(area, "coords"), xy, HPE_IMAP_COORD_MAX);
    if (shape && !strcmp(shape, "default"))
        return 1;
    if (shape && !strcmp(shape, "rect") && n >= HPE_IMAP_RECT_COORDS) {
        float x0 = xy[0] < xy[2] ? xy[0] : xy[2];
        float x1 = xy[0] < xy[2] ? xy[2] : xy[0];
        float y0 = xy[1] < xy[3] ? xy[1] : xy[3];
        float y1 = xy[1] < xy[3] ? xy[3] : xy[1];
        return x >= x0 && x <= x1 && y >= y0 && y <= y1;
    }
    if (shape && !strcmp(shape, "circle") && n >= HPE_IMAP_CIRCLE_COORDS) {
        float dx = x - xy[0], dy = y - xy[1];
        return dx * dx + dy * dy <= xy[2] * xy[2];
    }
    if (shape && !strcmp(shape, "poly") && n >= HPE_IMAP_PAIR * HPE_IMAP_PAIR)
        return imap_poly(xy, n, x, y);
    return 0;
}

/**
 * @brief 在 `<img usemap>` 中查找指定点命中的 `<area>` / Find the `<area>` under a point
 *
 * @param[in] img `<img>` 节点 / The `<img>` node
 * @param[in] x 显示坐标 x / X in laid-out pixels
 * @param[in] y 显示坐标 y / Y in laid-out pixels
 * @param[in] disp_w 图片显示宽 / Laid-out image width
 * @param[in] disp_h 图片显示高 / Laid-out image height
 * @param[in] nat_w 图片固有宽 / Intrinsic image width
 * @param[in] nat_h 图片固有高 / Intrinsic image height
 *
 * @return 首个命中的 `<area>`，否则 NULL / The first matching `<area>` or NULL
 */
HpeDomNode *hpe_html_image_map_area(const HpeDomNode *img, float x, float y,
                                    float disp_w, float disp_h,
                                    float nat_w, float nat_h)
{
    HpeDomNode *map = NULL;
    HpeDomNode *a = NULL;
    HpeDomNode *fallback = NULL;
    float ix = 0, iy = 0;
    if (!img || disp_w <= 0.0f || disp_h <= 0.0f)
        return NULL;
    map = imap_map_for(img);
    if (!map)
        return NULL;
    /* coords are intrinsic pixels: map the laid-out point back first */
    ix = nat_w > 0.0f ? x * nat_w / disp_w : x;
    iy = nat_h > 0.0f ? y * nat_h / disp_h : y;
    for (a = map->first_child; a; a = a->next_sibling) {
        if (!a->tag || strcmp(a->tag, "area"))
            continue;
        if (imap_hit(a, ix, iy)) {
            const char *shape = hpe_dom_attr(a, "shape");
            if (shape && !strcmp(shape, "default"))
                fallback = a;
            else
                return a;
        }
    }
    return fallback;
}
