/* Hope UI Engine - <details>/<dialog> painting (v0.26), see hpe_paint_details.h */
#include "paint/hpe_paint_details.h"

#include <math.h>

#include "render/hpe_raster.h"

/* triangle geometry: 8px wide, sits in the left gutter before the summary text */
#define MARKER_W 8.0f
#define MARKER_PAD 6.0f
/* 缺省标记字号：未指定 `font-size` 时的三角形边长 / Default marker size used when no
 * `font-size` is available. */
#define HPE_DETAILS_MARKER_PX 16.0f

/* the one dialog currently acting as a modal top layer (frame-scoped) */
static HpeDomNode *g_modal_dialog = NULL;

/**
 * @brief 设置本帧作为模态顶层的对话节点 / Set the dialog acting as this frame's modal top layer
 *
 * @param[in]     node 模态对话 DOM 节点；可传 `NULL` 清除 / Modal dialog DOM node; pass `NULL` to clear it
 *
 * @note 保存到一个帧作用域的静态指针，由 hpe_paint_modal_dialog 读回 / Stored in a frame-scoped static pointer read back by hpe_paint_modal_dialog
 */
void hpe_paint_set_modal_dialog(HpeDomNode *node)
{
    g_modal_dialog = node;
}

/**
 * @brief 取当前模态对话节点 / Fetch the current modal dialog node
 *
 * @return 当前模态 `<dialog>` 节点；无模态弹层时为 `NULL` / The current modal `<dialog>` node, or `NULL` when no modal is open
 *
 * @see hpe_paint_set_modal_dialog
 */
HpeDomNode *hpe_paint_modal_dialog(void)
{
    return g_modal_dialog;
}

/**
 * @brief 逐行画一个朝右或朝下的实心三角 / Fill a right/down pointing solid triangle row by row
 *
 * @param[in,out] pm 目标像素缓冲 / Target pixel buffer
 * @param[in]     x 三角外接框左边界 / Triangle bounding-box left edge
 * @param[in]     y 三角外接框顶边界 / Triangle bounding-box top edge
 * @param[in]     open 展开为朝下、收起为朝右 / Down when open, right when closed
 * @param[in]     color 颜色 / Colour
 */
static void fill_triangle(HpePixmap *pm, float x, float y, int open, HpeColor color)
{
    int row, n = (int)MARKER_W;
    for (row = 0; row < n; row++) {
        float t = (float)row / (float)(n - 1); /* 0..1 down the bounding box */
        float span = 0, rx = 0, rw = 0, ry = 0;
        if (open) {
            /* downward triangle: width grows from 0 to full */
            span = MARKER_W * t;
            rx = x + (MARKER_W - span) * 0.5f;
            rw = span;
            ry = y + (float)row;
        } else {
            /* rightward triangle: height shrinks toward the tip */
            span = MARKER_W * (1.0f - t);
            rx = x;
            rw = 1.0f + span;
            ry = y + (float)row;
        }
        hpe_fill_rect(pm, hpe_rect(rx, ry, rw, 1.0f), color);
    }
}

/**
 * @brief 绘制 `<summary>` 的展开三角标记 / Paint the disclosure triangle of a `<summary>`
 *
 * @param[in,out] pm 目标像素缓冲 / Target pixel buffer
 * @param[in]     box `<summary>` 盒 / The `<summary>` box
 * @param[in]     bb 盒的设备矩形 / Device rect of the box
 * @param[in]     open 展开为 1（朝下三角）、收起为 0（朝右三角）/ 1 when open (downward triangle), 0 when closed (rightward triangle)
 *
 * @note `pm` 或 `box` 为空时直接返回；三角宽 8px、在左侧留白内水平居中，垂直以首行字号居中，颜色取盒的文字颜色 / Returns early when `pm` or `box` is `NULL`; the triangle is 8px wide, centred in the left gutter and vertically centred on the first line's font size, using the box's text colour
 */
void hpe_paint_summary_marker(HpePixmap *pm, const HpeBox *box, HpeRect bb, int open)
{
    float size = 0, y = 0, x = 0;

    if (!pm || !box)
        return;
    size = box->style.font_size;
    if (size <= 0.0f)
        size = HPE_DETAILS_MARKER_PX;
    /* centre the triangle vertically on the first line's baseline */
    y = bb.y + (size - MARKER_W) * 0.5f;
    /* summary has padding-left:18px; place the marker inside the left gutter,
     * respecting list-style-position when the author overrides it */
    x = bb.x + MARKER_PAD;
    fill_triangle(pm, x, y, open, box->style.color);
}

/**
 * @brief 绘制模态对话的半透明遮罩 / Paint the translucent backdrop of a modal dialog
 *
 * @param[in,out] pm 目标像素缓冲 / Target pixel buffer
 * @param[in]     y 遮罩顶边的设备 y，负值夹到 0 / Device y of the backdrop's top edge, clamped to 0 when negative
 *
 * @note 等价于 Chrome 的 `::backdrop`：在页面内容上覆盖一层半透明黑（alpha 90）；`pm` 或像素为空、或遮罩高度非正时直接返回 / Equivalent to Chrome's `::backdrop`: a translucent black layer (alpha 90) over the page content; returns early when `pm` or its pixels are empty, or the backdrop height is not positive
 */
void hpe_paint_dialog_backdrop(HpePixmap *pm, float y)
{
    HpeRect area = {0};
    if (!pm || !pm->pixels)
        return;
    if (y < 0.0f)
        y = 0.0f;
    area = hpe_rect(0.0f, y, (float)pm->width, (float)pm->height - y);
    if (area.h <= 0.0f)
        return;
    /* Chrome-like ::backdrop: translucent black over the page content */
    hpe_fill_rect(pm, area, hpe_rgba(0, 0, 0, 90));
}
