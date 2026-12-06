/* Hope UI Engine - multi-column layout (v0.35)
 *
 * 多栏把已经按整宽排好的行盒按文档序分配到等高的栏中：先求目标栏数与栏宽，
 * 再把行依次填入当前栏，累计高度超过栏高时换栏并整体平移 x/y。列规则线由
 * paint 从盒字段读取。布局不依赖外部状态，便于单测。
 * Multi-column distributes already-laid-out lines into balanced columns: the
 * column count and width are solved first, lines are filled top-down and shifted
 * into the next column when the target height is reached.
 */
#include "layout/hpe_layout_columns.h"

#include <math.h>
#include <string.h>

#include "base/hpe_util.h"

/* 默认栏数 / Default column count */
#define HPE_COL_DEFAULT 1
/* 每行固有的最小高度，防止零高度行导致死循环 / Minimum line height */
#define HPE_COL_LINE_MIN 1.0f

/**
 * @brief 求栏数与栏宽 / Resolve the effective column count and width
 *
 * @param[in] st 计算样式 / Computed style
 * @param[in] inner_w 内容区宽度 / Content width
 * @param[out] out_count 栏数 / Column count
 * @param[out] out_w 单栏宽度 / Column width
 *
 * @note `column-width` 给出理想宽度时按可用宽度取尽可能多的栏 /
 *       With `column-width`, as many columns as fit are used
 */
void hpe_layout_columns_resolve(const HpeStyle *st, float inner_w, int *out_count, float *out_w)
{
    int n = st->columns.count > 0 ? st->columns.count : HPE_COL_DEFAULT;
    if (st->columns.width > 0.0f && inner_w > 0.0f) {
        int fit = (int)floorf((inner_w + st->columns.gap) /
                              (st->columns.width + st->columns.gap));
        if (fit > n)
            n = fit;
    }
    if (n < 1)
        n = 1;
    if (n > 8)
        n = 8;
    *out_count = n;
    *out_w = (inner_w - st->columns.gap * (float)(n - 1)) / (float)n;
    if (*out_w <= 0.0f)
        *out_w = inner_w;
}

/**
 * @brief 计算所有行的总高度 / Total height of all laid-out lines
 *
 * @param[in] box 块盒 / Block box
 *
 * @return 行高总和 / Sum of line heights
 */
static float col_total_height(const HpeBox *box)
{
    float h = 0.0f;
    int i = 0;
    for (i = 0; i < box->line_count; i++)
        h += box->lines[i].height > 0.0f ? box->lines[i].height : HPE_COL_LINE_MIN;
    return h;
}

/**
 * @brief 把一条行的 run 与碎片整体平移 / Shift one line's runs and fragments by a delta
 *
 * @param[in,out] line 行盒 / Line box
 * @param[in] dx,dy 位移 / Delta
 */
static void col_shift_line(HpeLine *line, float dx, float dy)
{
    int i = 0;
    line->y += dy;
    for (i = 0; i < line->run_count; i++) {
        line->runs[i].x += dx;
    }
    for (i = 0; i < line->frag_count; i++) {
        line->frags[i].x0 += dx;
        line->frags[i].x1 += dx;
    }
}

/**
 * @brief 对一个已排版的块盒执行多栏重排 / Reflow an already-laid-out block box into columns
 *
 * @param[in,out] box 已排版的块盒 / The laid-out block box
 *
 * @return 重排后的内容高度 / Content height after reflow
 */
float hpe_layout_columns(HpeBox *box)
{
    int count = 0, col = 0, i = 0;
    float cw = 0, gap = 0, total = 0, target = 0, y = 0, max_h = 0;
    const HpeStyle *st = NULL;
    if (!box || box->line_count <= 0)
        return 0.0f;
    st = &box->style;
    if (st->columns.count <= 1 && st->columns.width <= 0.0f)
        return box->content_box.h;
    hpe_layout_columns_resolve(st, box->content_box.w, &count, &cw);
    gap = st->columns.gap;
    total = col_total_height(box);
    target = total / (float)count;
    if (target < HPE_COL_LINE_MIN)
        target = HPE_COL_LINE_MIN;

    y = box->content_box.y;
    for (i = 0; i < box->line_count; i++) {
        HpeLine *line = &box->lines[i];
        float h = line->height > 0.0f ? line->height : HPE_COL_LINE_MIN;
        /* 行放不下当前栏时换栏，换栏目标 y 回到栏顶 / Move to the next column */
        if (col < count - 1 && y - box->content_box.y + h > target) {
            col++;
            y = box->content_box.y;
        }
        col_shift_line(line, (float)col * (cw + gap), y - line->y);
        y += h;
        if (y - box->content_box.y > max_h)
            max_h = y - box->content_box.y;
    }
    box->columns_count = count;
    box->column_width = cw;
    box->column_gap = gap;
    return max_h;
}
