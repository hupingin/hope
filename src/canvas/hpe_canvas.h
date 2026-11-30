/* Hope UI Engine - HTML canvas 2D surface (v0.27)
 *
 * Each <canvas> element owns an offscreen 32bpp pixmap plus a 2D drawing state
 * (styles, transform, current path). The surface is created lazily on first
 * access from the element's width/height attributes, and lives in a registry
 * keyed by DOM node so the paint stage and the JS bridge share one surface.
 */
#ifndef HPE_CANVAS_H
#define HPE_CANVAS_H

#include "base/hpe_types.h"
#include "dom/hpe_dom.h"
#include "render/hpe_pixmap.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HPE_CANVAS_PATH_MAX 256   /* maximum path points / 路径点上限 */
#define HPE_CANVAS_STACK_MAX 32   /* save/restore depth / 状态栈深度 */
#define HPE_CANVAS_DIM_MAX 4096   /* width/height attribute clamp / 画布尺寸属性上限 */
#define HPE_CANVAS_ARC_STEPS_MAX 128 /* arc() polyline segment cap / 圆弧折线段数上限 */
#define HPE_CANVAS_DEFAULT_W 300  /* default intrinsic width / 默认固有宽度 */
#define HPE_CANVAS_DEFAULT_H 150  /* default intrinsic height / 默认固有高度 */

/** a path point plus a flag marking the start of a subpath */
typedef struct HpeCanvasPoint {
    float x, y;
    int move; /* 1 when this point starts a new subpath */
} HpeCanvasPoint;

/** the mutable 2D drawing state of one canvas */
typedef struct HpeCanvas {
    HpePixmap pm;
    HpeColor fill_style;
    HpeColor stroke_style;
    float line_width;
    float global_alpha;
    /* affine transform [a c e; b d f] */
    float a, b, c, d, e, f;
    HpeCanvasPoint path[HPE_CANVAS_PATH_MAX];
    int path_count;
    int closed; /* current subpath closed */
    /* saved (fill,stroke,lineWidth,alpha,matrix) snapshots */
    struct {
        HpeColor fill, stroke;
        float line_width, alpha;
        float a, b, c, d, e, f;
    } stack[HPE_CANVAS_STACK_MAX];
    int stack_count;
} HpeCanvas;

/**
 * @brief 取得（或按需创建）某 `<canvas>` 节点的绘制表面 / Get (or lazily create) the drawing surface of a `<canvas>` node
 *
 * @param[in,out] node `<canvas>` DOM 节点 / A `<canvas>` DOM node
 *
 * @return 绘制表面指针；非 canvas 节点返回 `NULL` / The surface, or `NULL` for a non-canvas node
 *
 * @note 尺寸取自 width/height 属性（默认 300×150），上限 4096 防滥用 / Size comes from the width/height attributes (default 300x150), clamped to 4096
 */
HpeCanvas *hpe_canvas_get(HpeDomNode *node);

/**
 * @brief 查询节点是否已有绘制表面（不创建）/ Query whether a node already has a surface (without creating it)
 *
 * @param[in] node DOM 节点 / DOM node
 *
 * @return 绘制表面指针或 `NULL` / The surface or `NULL`
 */
HpeCanvas *hpe_canvas_find(const HpeDomNode *node);

/**
 * @brief 重置（清空）画布像素 / Reset (clear) the canvas pixels
 *
 * @param[in,out] canvas 绘制表面 / The drawing surface
 */
void hpe_canvas_clear(HpeCanvas *canvas);
/* ---- rectangle primitives ---- */


/**
 * @brief 以 fill_style 填充一个矩形 / Fill a rectangle using fill_style
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 矩形左边界（用户空间）/ Rectangle left edge in user space
 * @param[in]     y 矩形上边界（用户空间）/ Rectangle top edge in user space
 * @param[in]     w 矩形宽度 / Rectangle width
 * @param[in]     h 矩形高度 / Rectangle height
 *
 * @note 四角经当前变换后做凸四边形扫描填充 / The corners are transformed and scan-filled as a convex quad
 */
void hpe_canvas_fill_rect(HpeCanvas *c, float x, float y, float w, float h);

/**
 * @brief 清除（置透明）一个矩形区域 / Clear a rectangle to transparent
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 矩形左边界（用户空间）/ Rectangle left edge in user space
 * @param[in]     y 矩形上边界（用户空间）/ Rectangle top edge in user space
 * @param[in]     w 矩形宽度 / Rectangle width
 * @param[in]     h 矩形高度 / Rectangle height
 *
 * @note 直接写透明黑，绕过混合 / Writes transparent black directly, bypassing blending
 */
void hpe_canvas_clear_rect(HpeCanvas *c, float x, float y, float w, float h);

/**
 * @brief 以 stroke_style 描边一个矩形 / Stroke a rectangle using stroke_style
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 矩形左边界（用户空间）/ Rectangle left edge in user space
 * @param[in]     y 矩形上边界（用户空间）/ Rectangle top edge in user space
 * @param[in]     w 矩形宽度 / Rectangle width
 * @param[in]     h 矩形高度 / Rectangle height
 *
 * @note 用 `line_width` 宽的圆盘笔刷画四条边 / Draws the four edges with a disc brush `line_width` wide
 */
void hpe_canvas_stroke_rect(HpeCanvas *c, float x, float y, float w, float h);
/* ---- path primitives ---- */


/**
 * @brief 开始一条新路径 / Begin a new path
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 *
 * @note 清空路径点并把 `closed` 置 0 / Clears the path points and resets `closed` to 0
 */
void hpe_canvas_begin_path(HpeCanvas *c);

/**
 * @brief 把当前子路径标记为闭合 / Mark the current subpath as closed
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 *
 * @note 路径为空时无操作 / No-op when the path is empty
 */
void hpe_canvas_close_path(HpeCanvas *c);

/**
 * @brief 追加一个带 `move` 标记的路径起点 / Append a path point flagged as a new subpath start
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 起点 X（用户空间）/ Start X in user space
 * @param[in]     y 起点 Y（用户空间）/ Start Y in user space
 *
 * @note 路径点达到 HPE_CANVAS_PATH_MAX 时丢弃 / Dropped once the point count reaches HPE_CANVAS_PATH_MAX
 */
void hpe_canvas_move_to(HpeCanvas *c, float x, float y);

/**
 * @brief 追加一个路径点作为连线终点 / Append a path point as a line end
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 终点 X（用户空间）/ End X in user space
 * @param[in]     y 终点 Y（用户空间）/ End Y in user space
 *
 * @note 路径为空时退化为 move_to / Falls back to move_to when the path is empty
 */
void hpe_canvas_line_to(HpeCanvas *c, float x, float y);

/**
 * @brief 把一段圆弧细分为路径点追加到当前路径 / Tessellate an arc into path points on the current path
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 圆心 X（用户空间）/ Arc centre X in user space
 * @param[in]     y 圆心 Y（用户空间）/ Arc centre Y in user space
 * @param[in]     r 圆弧半径 / Arc radius
 * @param[in]     a0 起始角（弧度）/ Start angle in radians
 * @param[in]     a1 终止角（弧度）/ End angle in radians
 * @param[in]     ccw 逆时针为 1、顺时针为 0 / 1 for counter-clockwise, 0 for clockwise
 *
 * @note 步数按弧长夹取到 3..128 / The step count is derived from arc length and clamped to 3..128
 */
void hpe_canvas_arc(HpeCanvas *c, float x, float y, float r, float a0, float a1, int ccw);

/**
 * @brief 用 fill_style 填充当前路径的全部子路径 / Fill all subpaths of the current path using fill_style
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 *
 * @note 按 `move` 标记切分子路径，even-odd 填充 / Subpaths are split at `move` flags and filled even-odd
 */
void hpe_canvas_fill_path(HpeCanvas *c);

/**
 * @brief 用 stroke_style 描边当前路径 / Stroke the current path using stroke_style
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 *
 * @note 闭合路径额外补一条末点到首点的线 / A closed path also gets a segment from the last point back to the first
 */
void hpe_canvas_stroke_path(HpeCanvas *c);
/* ---- transform / state ---- */


/**
 * @brief 把当前绘制状态压入状态栈 / Push the current drawing state onto the state stack
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 *
 * @note 保存样式、线宽、global_alpha 与仿射矩阵 / Saves the styles, line width, global_alpha and the affine matrix
 */
void hpe_canvas_save(HpeCanvas *c);

/**
 * @brief 从状态栈弹出并恢复绘制状态 / Pop and restore the drawing state from the state stack
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 *
 * @note 栈空时无操作 / No-op when the stack is empty
 */
void hpe_canvas_restore(HpeCanvas *c);

/**
 * @brief 在当前变换上叠加平移 / Concatenate a translation onto the current transform
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x X 方向平移量 / Translation along X
 * @param[in]     y Y 方向平移量 / Translation along Y
 *
 * @note 以平移矩阵右乘当前变换 / Right-multiplies the current transform by a translation matrix
 */
void hpe_canvas_translate(HpeCanvas *c, float x, float y);

/**
 * @brief 在当前变换上叠加旋转 / Concatenate a rotation onto the current transform
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     rad 旋转角（弧度）/ Rotation angle in radians
 *
 * @note 以旋转矩阵右乘当前变换 / Right-multiplies the current transform by a rotation matrix
 */
void hpe_canvas_rotate(HpeCanvas *c, float rad);

/**
 * @brief 在当前变换上叠加缩放 / Concatenate a scale onto the current transform
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x X 方向缩放系数 / Scale factor on X
 * @param[in]     y Y 方向缩放系数 / Scale factor on Y
 *
 * @note 以对角矩阵右乘当前变换 / Right-multiplies the current transform by a diagonal matrix
 */
void hpe_canvas_scale(HpeCanvas *c, float x, float y);

/**
 * @brief 直接设置仿射变换矩阵 / Replace the affine transform matrix
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     a 矩阵分量 a（X 轴缩放/旋转）/ Matrix component a (X scale/rotation)
 * @param[in]     b 矩阵分量 b / Matrix component b
 * @param[in]     cc 矩阵分量 c / Matrix component c
 * @param[in]     d 矩阵分量 d（Y 轴缩放/旋转）/ Matrix component d (Y scale/rotation)
 * @param[in]     e 矩阵分量 e（X 平移）/ Matrix component e (X translation)
 * @param[in]     f 矩阵分量 f（Y 平移）/ Matrix component f (Y translation)
 *
 * @note 不叠加，直接覆盖六个分量 / Overwrites the six components rather than concatenating
 */
void hpe_canvas_set_transform(HpeCanvas *c, float a, float b, float cc, float d, float e, float f);

/**
 * @brief 把仿射矩阵重置为单位矩阵 / Reset the affine matrix to identity
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 *
 * @note 置 `a=1`、`d=1`，其余分量归零 / Sets `a=1` and `d=1`, with the other components zeroed
 */
void hpe_canvas_reset_transform(HpeCanvas *c);
/* ---- pixel read / write (RGBA byte order) ---- */


/**
 * @brief 读取一块矩形像素为 RGBA 字节序列 / Read a rectangle of pixels into an RGBA byte sequence
 *
 * @param[in]     c 绘制表面 / The drawing surface
 * @param[in]     x 起始 X 像素坐标 / Starting X in pixels
 * @param[in]     y 起始 Y 像素坐标 / Starting Y in pixels
 * @param[in]     w 矩形宽度（像素）/ Width in pixels
 * @param[in]     h 矩形高度（像素）/ Height in pixels
 * @param[out]    out 接收 RGBA 字节的缓冲区，至少 `w*h*4` 字节 / Buffer receiving RGBA bytes, at least `w*h*4` bytes
 *
 * @note 越界像素记为透明黑 / Out-of-bounds pixels are written as transparent black
 */
void hpe_canvas_get_image_data(HpeCanvas *c, int x, int y, int w, int h, uint8_t *out);

/**
 * @brief 把 RGBA 字节序列写入一块矩形像素 / Write an RGBA byte sequence into a rectangle of pixels
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 起始 X 像素坐标 / Starting X in pixels
 * @param[in]     y 起始 Y 像素坐标 / Starting Y in pixels
 * @param[in]     w 矩形宽度（像素）/ Width in pixels
 * @param[in]     h 矩形高度（像素）/ Height in pixels
 * @param[in]     in 输入 RGBA 字节缓冲区，至少 `w*h*4` 字节 / Input RGBA byte buffer, at least `w*h*4` bytes
 *
 * @note 越界目标像素被跳过 / Out-of-bounds destination pixels are skipped
 */
void hpe_canvas_put_image_data(HpeCanvas *c, int x, int y, int w, int h, const uint8_t *in);

/**
 * @brief 注册 canvas 内容变更回调 / Register the canvas-content-changed callback
 *
 * @param[in] fn 回调，无参数 / The callback, takes no arguments
 *
 * @note 任一 2D 绘制方法后调用，引擎据此标记重绘 / Called after every 2D drawing method so the engine marks a repaint
 */
void hpe_canvas_set_invalidate(void (*fn)(void));

/**
 * @brief 通知 canvas 内容已变更（触发重绘回调）/ Notify that canvas content changed (fires the repaint callback)
 */
void hpe_canvas_notify(void);

/**
 * @brief 释放全部 canvas 表面 / Release all canvas surfaces
 *
 * @note 引擎销毁或加载新文档时调用 / Called when the engine is destroyed or a new document loads
 */
void hpe_canvas_shutdown(void);

#ifdef __cplusplus
}
#endif

#endif /* HPE_CANVAS_H */
