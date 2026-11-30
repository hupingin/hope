/* Hope UI Engine - form control painting (v0.23)
 *
 * Replaced form controls (input non-button types, select, progress, meter)
 * paint their control chrome here; the background and border come from the
 * ordinary box painting (UA or author CSS), this module draws the content:
 * value text / placeholder / password dots, checkbox tick, radio dot, range
 * track + thumb, colour swatch, file inner button, select arrow, progress /
 * meter fills and the editing caret of the focused text control.
 */
#ifndef HPE_PAINT_FORM_H
#define HPE_PAINT_FORM_H

#include "layout/hpe_layout.h"
#include "render/hpe_pixmap.h"

/* 表单控件内部元素的绘制度量（像素）：内边距、密码圆点、勾选标记比例等。
 * 这些数字只描述 UA 默认外观，不参与布局，故就近留在绘制模块。
 * Painting metrics of form-control internals in pixels: insets, password dots and
 * tick-mark proportions. They describe the UA default look only and take no part in
 * layout, so they live with the painter. */
#define HPE_FORM_INSET 3.0f          /* 控件内元素相对边框的内缩 / Inset of inner elements from the border */
#define HPE_FORM_LINE_INSET 6.0f     /* 单行文本的上下内缩合计 / Combined vertical inset of one text line */
#define HPE_FORM_PWD_DOT 4.0f        /* 密码圆点直径 / Diameter of one password dot */
#define HPE_FORM_PWD_STEP 7.0f       /* 相邻密码圆点的步进 / Advance between password dots */
#define HPE_FORM_CARET_W 1.0f        /* 插入符宽度 / Caret stroke width */
/* 勾选标记的折线顶点，按控件边长取比例 / Tick-mark vertices, expressed as a
 * fraction of the control's box. */
#define HPE_FORM_TICK_X0 0.2f
#define HPE_FORM_TICK_Y0 0.55f
#define HPE_FORM_TICK_MIDX 0.42f
#define HPE_FORM_TICK_MIDY 0.75f
#define HPE_FORM_TICK_X1 0.8f
#define HPE_FORM_TICK_Y1 0.28f
#define HPE_FORM_TICK_STEP 0.02f     /* 折线按此步长逐点描粗 / Walk step when thickening the tick */
#define HPE_FORM_RADIO_DOT_SCALE 0.22f /* 单选钮内圆点半径占边长比例 / Radio-dot radius as a fraction of the box */
#define HPE_FORM_RANGE_TRACK_H 2.0f  /* 滑块轨道高 / Range track height */
#define HPE_FORM_RANGE_TRACK_INSET 4.0f /* 轨道两侧留白 / Horizontal inset of the range track */
#define HPE_FORM_RANGE_THUMB_W 12.0f /* 滑块把手宽 / Range thumb width */
#define HPE_FORM_RANGE_THUMB_SPAN 14.0f /* 把手可移动区间 = 宽 - 此值 / Thumb travel span: width minus this value */
#define HPE_FORM_FILE_BTN_W 60.0f    /* 文件控件的内部按钮宽 / Width of the file input's inner button */
#define HPE_FORM_FILE_TEXT_INSET 8.0f /* 按钮文字相对按钮左沿的内缩 / Text inset from the button's left edge */
#define HPE_FORM_SELECT_ARROW_INSET 12.0f /* 下拉箭头中心距右沿 / Distance from the right edge to the arrow centre */
#define HPE_FORM_SELECT_ARROW_HALF 5.0f   /* 箭头半宽 / Half width of the dropdown arrow */

/**
 * @brief 记录当前聚焦的可编辑控件与插入符位置（绘制插入符用）/ Record the focused editable control and its caret (for caret painting)
 *
 * @param[in] node 焦点控件，`NULL` 表示无 / The focused control, `NULL` when none
 * @param[in] caret 插入符在值内的字节偏移 / Caret byte offset within the value
 *
 * @note 引擎在每帧绘制前调用；指针只在本帧读取 / The engine calls this before every
 *       paint; the pointer is read during the frame only
 */
void hpe_paint_form_set_focus(const HpeDomNode *node, int caret);

/**
 * @brief 绘制一个替换型表单控件的控件内容 / Paint one replaced form control's content
 *
 * @param[in,out] pm 目标像素缓冲 / Target pixel buffer
 * @param[in]     box 控件盒 / The control box
 * @param[in]     bb 设备坐标边框盒 / The border box in device coordinates
 */
void hpe_paint_form_control(HpePixmap *pm, const HpeBox *box, HpeRect bb);

#endif /* HPE_PAINT_FORM_H */
