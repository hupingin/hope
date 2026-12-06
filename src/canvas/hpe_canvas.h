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

/* 图片源只按指针引用，解码与缓存由 render 模块负责 / Image sources are referenced by
 * pointer only; decoding and caching stay in the render module. */
struct HpeImage;
struct HpeCanvas;

#define HPE_CANVAS_PATH_MAX 256   /* maximum path points / 路径点上限 */
#define HPE_CANVAS_STACK_MAX 32   /* save/restore depth / 状态栈深度 */
#define HPE_CANVAS_DIM_MAX 4096   /* width/height attribute clamp / 画布尺寸属性上限 */
#define HPE_CANVAS_ARC_STEPS_MAX 128 /* arc() polyline segment cap / 圆弧折线段数上限 */
#define HPE_CANVAS_DEFAULT_W 300  /* default intrinsic width / 默认固有宽度 */
#define HPE_CANVAS_DEFAULT_H 150  /* default intrinsic height / 默认固有高度 */

/* 渐变色标上限：与 CSS 侧 HPE_MAX_GRADIENT_STOPS 取同量级，够用且固定开销 / Gradient
 * colour-stop cap, the same order as the CSS side; enough in practice, fixed cost. */
#define HPE_CANVAS_STOPS_MAX 16
/* setLineDash() 的段数上限（规范允许任意长度，这里按固定数组截断）/ Dash segment cap. */
#define HPE_CANVAS_DASH_MAX 16
/* 单次 fillText()/strokeText() 承接的 UTF-8 字节上限 / UTF-8 byte cap per text call. */
#define HPE_CANVAS_TEXT_MAX 1024
/* measureText() 等需要复用的字符串缓冲容量 / Scratch buffer used by measureText(). */
#define HPE_CANVAS_NAME_MAX 64
/* 贝塞尔曲线一阶细分段数：固定步数保证路径点数可预测 / Bisection steps per curve. */
#define HPE_CANVAS_CURVE_STEPS 24
/* 默认 miter 尖角限制（CSS/canvas 规范默认值）/ Default miter limit per spec. */
#define HPE_CANVAS_MITER_LIMIT 10.0f
/* 角度单位换算：π / 180 / Degrees-to-radians factor. */
#define HPE_CANVAS_DEG2RAD 0.017453292519943295f
/* 逆矩阵判退化的行列式阈值 / Determinant threshold below which the matrix is degenerate. */
#define HPE_CANVAS_DET_EPS 1e-9f
/* `bold` 关键字对应的字重（规范只区分 400/700 两档）/ Weight that the `bold` keyword selects. */
#define HPE_CANVAS_BOLD_WEIGHT 700
/* 常规字重 / The regular weight. */
#define HPE_CANVAS_NORMAL_WEIGHT 400
/* 方向/长度判为零的容差：短于此值的向量不再参与法线、dash 与描边计算 /
 * Tolerance below which a vector is treated as degenerate in normals, dashes and strokes. */
#define HPE_CANVAS_EPS 1e-6f
/* 尖角判定的方向容差：夹角余弦低于此值即视为平行或反向，退化到 bevel /
 * Cosine tolerance for the miter test; below it the direction is treated as degenerate. */
#define HPE_CANVAS_MITER_EPS 1e-4f
/* 回写 `font` 属性时的 CSS 简写缓冲容量 / Buffer size for the `font` shorthand read-back. */
#define HPE_CANVAS_FONT_STR_MAX 64
/* drawImage()/createPattern() 解析 `<img src>` 时的路径缓冲容量 / Path buffer for `<img src>`. */
#define HPE_CANVAS_PATH_BUF 1024

/** 2D 绘制状态的填充/描边来源（纯色、三种渐变或图案）/ A fill/stroke source. */
typedef enum HpeCanvasPaintKind {
    HPE_CANVAS_PAINT_COLOR = 0,
    HPE_CANVAS_PAINT_LINEAR,
    HPE_CANVAS_PAINT_RADIAL,
    HPE_CANVAS_PAINT_CONIC,
    HPE_CANVAS_PAINT_PATTERN
} HpeCanvasPaintKind;

/** lineCap 取值 / `lineCap` values. */
enum { HPE_CANVAS_CAP_BUTT = 0, HPE_CANVAS_CAP_ROUND, HPE_CANVAS_CAP_SQUARE };
/** lineJoin 取值 / `lineJoin` values. */
enum { HPE_CANVAS_JOIN_MITER = 0, HPE_CANVAS_JOIN_ROUND, HPE_CANVAS_JOIN_BEVEL };
/** textAlign 取值 / `textAlign` values. */
enum { HPE_CANVAS_ALIGN_START = 0, HPE_CANVAS_ALIGN_CENTER, HPE_CANVAS_ALIGN_RIGHT };
/** textBaseline 取值 / `textBaseline` values. */
enum { HPE_CANVAS_BASELINE_ALPHABETIC = 0, HPE_CANVAS_BASELINE_TOP,
       HPE_CANVAS_BASELINE_MIDDLE, HPE_CANVAS_BASELINE_BOTTOM,
       HPE_CANVAS_BASELINE_HANGING, HPE_CANVAS_BASELINE_IDEOGRAPHIC };

/** 一个渐变色标 / One gradient colour stop. */
typedef struct HpeCanvasStop {
    float offset; /* 0..1 / 0..1 */
    HpeColor color;
} HpeCanvasStop;

/** 渐变对象（linear / radial / conic），坐标存用户空间 / A gradient in user space. */
typedef struct HpeCanvasGradient {
    int kind;      /* HpeCanvasPaintKind 中的三种渐变之一 / One of the gradient kinds */
    float x0, y0;  /* 起点（linear）/ 内圆心（radial）/ 中心（conic）/ Start or centre */
    float r0;      /* 内圆半径（radial）/ Inner radius, radial only */
    float x1, y1;  /* 终点（linear）/ 外圆心（radial）/ End point or outer centre */
    float r1;      /* 外圆半径（radial）/ Outer radius, radial only */
    float angle;   /* conic 起始角（弧度）/ Start angle for conic, radians */
    HpeCanvasStop stops[HPE_CANVAS_STOPS_MAX];
    int stop_count;
} HpeCanvasGradient;

/** 图案对象：引用一张已解码图片或另一块 canvas 表面 / A pattern over an image or canvas. */
typedef struct HpeCanvasPattern {
    const struct HpeImage *img; /* 图片源（不拥有）/ Image source, not owned */
    struct HpeCanvas *canvas;   /* canvas 源（不拥有）/ Canvas source, not owned */
    int repeat_x, repeat_y;     /* 1 = 该轴平铺 / 1 when that axis tiles */
} HpeCanvasPattern;

/** 填充/描边来源：纯色内联，渐变与图案经指针引用注册表对象 / A resolved paint source. */
typedef struct HpeCanvasPaint {
    int kind;
    HpeColor color;             /* kind == COLOR 时有效 / Valid for HPE_CANVAS_PAINT_COLOR */
    HpeCanvasGradient *grad;    /* kind == 渐变时有效 / Valid for gradient kinds */
    HpeCanvasPattern *pat;      /* kind == PATTERN 时有效 / Valid for HPE_CANVAS_PAINT_PATTERN */
} HpeCanvasPaint;

/** a path point plus a flag marking the start of a subpath */
typedef struct HpeCanvasPoint {
    float x, y;
    int move; /* 1 when this point starts a new subpath */
} HpeCanvasPoint;

/** the mutable 2D drawing state of one canvas */
typedef struct HpeCanvas {
    HpePixmap pm;
    HpeColor fill_style;      /* fill_paint 为纯色时的镜像 / Mirror of a solid fill paint */
    HpeColor stroke_style;    /* stroke_paint 为纯色时的镜像 / Mirror of a solid stroke paint */
    HpeCanvasPaint fill_paint;
    HpeCanvasPaint stroke_paint;
    float line_width;
    float global_alpha;
    float miter_limit;
    int line_cap;
    int line_join;
    float dash[HPE_CANVAS_DASH_MAX];
    int dash_count;
    float dash_offset;
    /* text state */
    float font_size;
    int font_weight;   /* 400 或 700 / 400 or 700 */
    int font_family;   /* HpeFontFamily / HpeFontFamily */
    int text_align;
    int text_baseline;
    /* affine transform [a c e; b d f] */
    float a, b, c, d, e, f;
    HpeCanvasPoint path[HPE_CANVAS_PATH_MAX];
    int path_count;
    int closed; /* current subpath closed */
    /* saved drawing-state snapshots */
    struct {
        HpeColor fill, stroke;
        HpeCanvasPaint fill_paint, stroke_paint;
        float line_width, alpha, miter_limit, dash_offset;
        float dash[HPE_CANVAS_DASH_MAX];
        int dash_count, line_cap, line_join;
        float font_size;
        int font_weight, font_family, text_align, text_baseline;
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

/**
 * @brief 在当前变换上叠加一个仿射矩阵（`transform()`）/ Concatenate an affine matrix (`transform()`)
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     a 矩阵分量 a / Matrix component a
 * @param[in]     b 矩阵分量 b / Matrix component b
 * @param[in]     cc 矩阵分量 c / Matrix component c
 * @param[in]     d 矩阵分量 d / Matrix component d
 * @param[in]     e 矩阵分量 e / Matrix component e
 * @param[in]     f 矩阵分量 f / Matrix component f
 *
 * @note 右乘当前矩阵，与 `setTransform` 的覆盖语义相反 / Right-multiplies, unlike the overwriting `setTransform`
 */
void hpe_canvas_transform(HpeCanvas *c, float a, float b, float cc, float d, float e, float f);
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

/* ---- path construction beyond lines and arcs (v0.34) ---- */

/**
 * @brief 追加一个矩形子路径（等价 `rect()`）/ Append a rectangle subpath (as `rect()` does)
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 左上角 X / Left edge
 * @param[in]     y 左上角 Y / Top edge
 * @param[in]     w 宽度 / Width
 * @param[in]     h 高度 / Height
 *
 * @note 先前已建的子路径保持不变，新矩形自成一调子路径 / Earlier subpaths are kept; the rectangle becomes its own subpath
 */
void hpe_canvas_rect(HpeCanvas *c, float x, float y, float w, float h);

/**
 * @brief 追加一段三次贝塞尔曲线 / Append a cubic Bézier segment
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x1 控制点 1 X / First control point X
 * @param[in]     y1 控制点 1 Y / First control point Y
 * @param[in]     x2 控制点 2 X / Second control point X
 * @param[in]     y2 控制点 2 Y / Second control point Y
 * @param[in]     x 终点 X / End point X
 * @param[in]     y 终点 Y / End point Y
 *
 * @note 以固定步数（HPE_CANVAS_CURVE_STEPS）细分为折线；路径为空时先落到首控制点 / Tessellated into
 *       polylines with a fixed step count; an empty path first moves to the curve start
 */
void hpe_canvas_bezier_to(HpeCanvas *c, float x1, float y1, float x2, float y2, float x, float y);

/**
 * @brief 追加一段二次贝塞尔曲线 / Append a quadratic Bézier segment
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     cx 控制点 X / Control point X
 * @param[in]     cy 控制点 Y / Control point Y
 * @param[in]     x 终点 X / End point X
 * @param[in]     y 终点 Y / End point Y
 *
 * @note 升阶为三次曲线后调用 hpe_canvas_bezier_to / Promoted to a cubic and forwarded
 */
void hpe_canvas_quadratic_to(HpeCanvas *c, float cx, float cy, float x, float y);

/**
 * @brief 追加一段椭圆弧 / Append an elliptical arc
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x 椭圆中心 X / Ellipse centre X
 * @param[in]     y 椭圆中心 Y / Ellipse centre Y
 * @param[in]     rx X 半径 / Radius along X
 * @param[in]     ry Y 半径 / Radius along Y
 * @param[in]     rot 椭圆轴旋转角（弧度）/ Axis rotation in radians
 * @param[in]     a0 起始角（弧度）/ Start angle
 * @param[in]     a1 终止角（弧度）/ End angle
 * @param[in]     ccw 逆时针为 1 / 1 for counter-clockwise
 *
 * @note 半径非正或 `c` 为空时直接返回 / Returns when `c` is NULL or a radius is non-positive
 */
void hpe_canvas_ellipse(HpeCanvas *c, float x, float y, float rx, float ry, float rot,
                        float a0, float a1, int ccw);

/**
 * @brief 用圆弧连接两条直线（`arcTo`）/ Connect two tangents with an arc (`arcTo`)
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     x1 拐角 X / Corner X
 * @param[in]     y1 拐角 Y / Corner Y
 * @param[in]     x2 第二控制点 X / Second tangent X
 * @param[in]     y2 第二控制点 Y / Second tangent Y
 * @param[in]     r 圆角半径 / Corner radius
 *
 * @note 圆角按两切线夹角求切点后以折线近似；路径为空时先 move 到拐角 / Tangency points are solved from
 *       the corner angle, then tessellated; an empty path first moves to the corner
 */
void hpe_canvas_arc_to(HpeCanvas *c, float x1, float y1, float x2, float y2, float r);

/* ---- filling / stroking rules (v0.34) ---- */

/**
 * @brief 按指定填充规则填充当前路径的全部子路径 / Fill every subpath of the current path with a fill rule
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     evenodd 非 0 用 even-odd，否则按非零环绕 / Non-zero selects even-odd, zero selects non-zero winding
 *
 * @note 所有子路径合并后统一判定环绕数（规范语义），每段子路径在填充时隐式闭合 / All subpaths
 *       participate in one winding computation, and each is implicitly closed
 */
void hpe_canvas_fill_path_rule(HpeCanvas *c, int evenodd);

/* ---- paint sources (v0.34) ---- */

/**
 * @brief 新建线性渐变对象 / Create a linear gradient
 *
 * @param[in] x0 起点 X / Start X
 * @param[in] y0 起点 Y / Start Y
 * @param[in] x1 终点 X / End X
 * @param[in] y1 终点 Y / End Y
 *
 * @return 渐变对象，由 canvas 模块持有至 shutdown / The gradient, owned by this module until shutdown
 *
 * @note 返回 `NULL` 表示内存不足 / `NULL` means allocation failed
 */
HpeCanvasGradient *hpe_canvas_gradient_linear(float x0, float y0, float x1, float y1);

/**
 * @brief 新建径向渐变对象 / Create a radial gradient
 *
 * @param[in] x0 内圆心 X / Inner centre X
 * @param[in] y0 内圆心 Y / Inner centre Y
 * @param[in] r0 内圆半径 / Inner radius
 * @param[in] x1 外圆心 X / Outer centre X
 * @param[in] y1 外圆心 Y / Outer centre Y
 * @param[in] r1 外圆半径 / Outer radius
 *
 * @return 渐变对象或 `NULL` / The gradient, or `NULL`
 */
HpeCanvasGradient *hpe_canvas_gradient_radial(float x0, float y0, float r0,
                                              float x1, float y1, float r1);

/**
 * @brief 新建锥形渐变对象 / Create a conic gradient
 *
 * @param[in] angle 起始角（弧度）/ Start angle in radians
 * @param[in] x 中心 X / Centre X
 * @param[in] y 中心 Y / Centre Y
 *
 * @return 渐变对象或 `NULL` / The gradient, or `NULL`
 */
HpeCanvasGradient *hpe_canvas_gradient_conic(float angle, float x, float y);

/**
 * @brief 给渐变追加一个色标 / Append a colour stop to a gradient
 *
 * @param[in,out] g 渐变对象 / The gradient
 * @param[in]     offset 位置 0..1（超界被夹取）/ Offset, clamped to 0..1
 * @param[in]     color 颜色 / Colour
 *
 * @return 成功返回 0，色标已满或参数非法返回 -1 / 0 on success, -1 when the stop list is full or arguments are invalid
 */
int hpe_canvas_gradient_add_stop(HpeCanvasGradient *g, float offset, HpeColor color);

/**
 * @brief 新建图案对象 / Create a pattern object
 *
 * @param[in] img 图片源，可为 `NULL` / Image source, may be NULL
 * @param[in] canvas canvas 源，可为 `NULL` / Canvas source, may be NULL
 * @param[in] repeat 重复方式：0 不平铺，1 双向平铺，2 仅 X，3 仅 Y / Repeat mode: 0 none, 1 both, 2 X only, 3 Y only
 *
 * @return 图案对象或 `NULL` / The pattern, or `NULL`
 */
HpeCanvasPattern *hpe_canvas_pattern_new(const struct HpeImage *img, HpeCanvas *canvas, int repeat);

/**
 * @brief 把渐变或图案设为填充/描边来源 / Use a gradient or pattern as the fill or stroke source
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     g 渐变对象，可为 `NULL` / The gradient, may be NULL
 * @param[in]     stroke 非 0 表示设置描边来源 / Non-zero selects the stroke source
 *
 * @note `g` 为 `NULL` 时无操作；图案见 hpe_canvas_set_pattern / No-op for a NULL gradient; see hpe_canvas_set_pattern for patterns
 */
void hpe_canvas_set_gradient(HpeCanvas *c, HpeCanvasGradient *g, int stroke);

/**
 * @brief 把图案设为填充/描边来源 / Use a pattern as the fill or stroke source
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     p 图案对象，可为 `NULL` / The pattern, may be NULL
 * @param[in]     stroke 非 0 表示设置描边来源 / Non-zero selects the stroke source
 *
 * @note `p` 为 `NULL` 时无操作 / No-op for a NULL pattern
 */
void hpe_canvas_set_pattern(HpeCanvas *c, HpeCanvasPattern *p, int stroke);

/**
 * @brief 设置纯色填充/描边来源 / Set a solid fill or stroke colour
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     col 颜色 / Colour
 * @param[in]     stroke 非 0 表示设置描边来源 / Non-zero selects the stroke source
 */
void hpe_canvas_set_color(HpeCanvas *c, HpeColor col, int stroke);

/* ---- text (v0.34) ---- */

/**
 * @brief 用当前字体与填充来源绘制一行文字 / Draw one text run with the current font and fill source
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     text UTF-8 文本 / UTF-8 text
 * @param[in]     x 锚点 X（用户空间）/ Anchor X in user space
 * @param[in]     y 锚点 Y（用户空间）/ Anchor Y in user space
 * @param[in]     max_width 允许的最大宽度（用户空间），`<= 0` 表示不限制 / Maximum width in user space; `<= 0` means unlimited
 *
 * @note 锚点语义由 text_align / text_baseline 决定 / The anchor meaning follows text_align and text_baseline
 * @note 文字宽于 `max_width` 时按比例**横向压缩**（只压扁不改字号），否则原样绘制 /
 *       A run wider than `max_width` is condensed horizontally (squashed, not re-sized); otherwise it is drawn as is
 */
void hpe_canvas_fill_text(HpeCanvas *c, const char *text, float x, float y, float max_width);

/**
 * @brief 用当前字体与描边来源描边一行文字 / Stroke one text run with the current font and stroke source
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     text UTF-8 文本 / UTF-8 text
 * @param[in]     x 锚点 X（用户空间）/ Anchor X in user space
 * @param[in]     y 锚点 Y（用户空间）/ Anchor Y in user space
 * @param[in]     max_width 允许的最大宽度（用户空间），`<= 0` 表示不限制 / Maximum width in user space; `<= 0` means unlimited
 *
 * @note 轮廓由文本覆盖掩码按线宽膨胀后减去原掩码得到 / The outline is the coverage mask dilated by the
 *       line width and minus the original mask
 * @note 压缩规则与 `hpe_canvas_fill_text` 相同 / Condensation follows the same rule as `hpe_canvas_fill_text`
 */
void hpe_canvas_stroke_text(HpeCanvas *c, const char *text, float x, float y, float max_width);

/**
 * @brief 量取一行文字的前进宽度 / Measure the advance width of one text run
 *
 * @param[in] c 绘制表面（可为 `NULL`，此时用默认字体）/ The surface, may be NULL to use the default font
 * @param[in] text UTF-8 文本 / UTF-8 text
 *
 * @return 前进宽度（像素）/ Advance width in pixels
 */
float hpe_canvas_measure_text(HpeCanvas *c, const char *text);

/**
 * @brief 设置 `font` 简写并解析出字号/字重/字体族 / Set the `font` shorthand and derive size/weight/family
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     css `font` 简写文本，如 `bold 16px monospace` / The shorthand, e.g. `bold 16px monospace`
 *
 * @return 解析成功返回 0，语法不合法返回 -1（原状态不变）/ 0 on success, -1 when the shorthand is invalid (state unchanged)
 */
int hpe_canvas_set_font(HpeCanvas *c, const char *css);

/**
 * @brief 设置文本对齐与基线 / Set the text alignment and baseline
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     align 0 start/left、1 center、2 right/end / 0 start/left, 1 center, 2 right/end
 * @param[in]     baseline 0 alphabetic 起依次为 top/middle/bottom/hanging/ideographic / Baseline index
 */
void hpe_canvas_set_text_align(HpeCanvas *c, int align, int baseline);

/* ---- images (v0.34) ---- */

/**
 * @brief 把一块 32bpp 像素区域缩放绘制进画布 / Draw a 32bpp pixel region scaled into the canvas
 *
 * @param[in,out] c 绘制表面 / The drawing surface
 * @param[in]     src 源像素（0xAARRGGBB，自上而下）/ Source pixels, 0xAARRGGBB, top-down
 * @param[in]     sw 源宽 / Source width
 * @param[in]     sh 源高 / Source height
 * @param[in]     sx 源区域左边界 / Source left
 * @param[in]     sy 源区域上边界 / Source top
 * @param[in]     sww 源区域宽 / Source width taken
 * @param[in]     shh 源区域高 / Source height taken
 * @param[in]     dx 目标左边界（用户空间）/ Destination left, user space
 * @param[in]     dy 目标上边界（用户空间）/ Destination top, user space
 * @param[in]     dw 目标宽（用户空间）/ Destination width, user space
 * @param[in]     dh 目标高（用户空间）/ Destination height, user space
 *
 * @note 采样为逐像素最近邻，目标四边形按当前变换扫描 / Nearest-neighbour sampling; the destination quad is
 *       scan-converted through the current transform
 */
void hpe_canvas_draw_pixels(HpeCanvas *c, const uint32_t *src, int sw, int sh,
                            float sx, float sy, float sww, float shh,
                            float dx, float dy, float dw, float dh);

/* ---- serialisation (v0.34) ---- */

/**
 * @brief 把画布编码成 `data:image/png;base64,...` 字符串 / Encode the canvas as a `data:image/png;base64,...` string
 *
 * @param[in] c 绘制表面 / The drawing surface
 *
 * @return 以 `hpe_alloc` 分配的 NUL 结尾字符串；失败返回 `NULL`，调用方用 `hpe_free` 释放 / A NUL-terminated
 *         string allocated with `hpe_alloc`, released by the caller with `hpe_free`; `NULL` on failure
 *
 * @note PNG 使用 uncompressed（stored）deflate 块，像素无损且无需压缩器 / The PNG uses stored deflate blocks,
 *       so the pixels are lossless without pulling in a compressor
 */
char *hpe_canvas_to_data_url(HpeCanvas *c);

#ifdef __cplusplus
}
#endif

#endif /* HPE_CANVAS_H */
