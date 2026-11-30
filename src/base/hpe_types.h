/* Hope UI Engine - basic types */
#ifndef HPE_TYPES_H
#define HPE_TYPES_H

#include <stddef.h>
#include <stdint.h>

/* ---------------- 通用数值常量 / Shared numeric constants ----------------
 * 集中定义跨模块复用的「语义魔法值」：数学常量、通道边界、精度容差、几何哨兵等。
 * 命名与存放约定见 AGENTS.md「语义魔法值必须命名常量（硬约束）」。
 */

/* 角度与圆周 */
#define HPE_PI 3.14159265f            /* 圆周率（单精度）/ Circular constant pi, single precision */
#define HPE_PI_D 3.141592653589793    /* 圆周率（双精度）/ Pi in double precision */
#define HPE_TWO_PI 6.28318531f        /* 2π，一整圈弧度 / 2*pi, one full turn in radians */
#define HPE_HALF_PI 1.5707963f        /* π/2，直角弧度 / pi/2, a right angle in radians */
#define HPE_THREE_HALF_PI 4.71238898f /* 3π/2 / 3*pi/2 */
#define HPE_RAD_TO_DEG 57.2957795f    /* 180/π，弧度→角度 / 180/pi, radians to degrees */
#define HPE_HALF_TURN_DEG 180.0f      /* 半圈角度值，也是 CSS 渐变默认方向 / Half a turn in degrees, the CSS default gradient direction */
#define HPE_FULL_TURN_DEG 360.0f      /* 一整圈角度值 / A full turn in degrees */

/* 颜色通道 */
#define HPE_CHANNEL_MAX 255           /* 8 位颜色通道上限 / Upper bound of an 8-bit colour channel */
#define HPE_CHANNEL_MAXF 255.0f       /* 同上，浮点形式 / The same bound as a float */
#define HPE_NIBBLE_TO_BYTE 17         /* 4 位分量展开到 8 位（0x11）/ Expand a 4-bit channel to 8 bits: 0xF -> 0xFF */

/* 精度与容差（浮点比较阈值，量级按各自场景选取） */
#define HPE_EPS_IDENTITY 1e-5f        /* 判断矩阵是否为单位阵 / Tolerance for "is this matrix the identity" */
#define HPE_EPS_DET 1e-6f             /* 判断行列式是否退化 / Tolerance for a degenerate determinant */
#define HPE_EPS_SVG 1e-6f             /* SVG 几何退化判定 / Tolerance for degenerate SVG geometry */
#define HPE_EPS_SPAN 1e-6f            /* 渐变跨度是否可除 / Tolerance for a divisible gradient span */
#define HPE_EPS_STEP 1e-4f            /* 步进缓动与停靠点百分比比较 / Tolerance for step easing and stop-percent comparison */
#define HPE_EPS_TIME 1e-4             /* 时间轴比较（双精度）：判断动画是否已跨过端点 / Double-precision timeline tolerance for crossing an endpoint */
#define HPE_EPS_CUBIC_LINEAR 1e-3f    /* 判断三次贝塞尔是否退化为线性 / Tolerance for a cubic bezier degenerating to linear */
/* 动画「无限次迭代」的哨兵：远大于任何真实迭代次数 / Sentinel for an unbounded
 * animation iteration count, far beyond any real count. */
#define HPE_ANIM_ITER_INFINITE 1e18

/* Unicode / UTF-8 边界 */
#define HPE_UNICODE_REPLACEMENT 0xFFFD /* U+FFFD 替换字符 / U+FFFD replacement character */
#define HPE_UTF8_2BYTE_MIN 0x800      /* 2 字节序列最小码点 / Lowest code point encoded in two UTF-8 bytes */
#define HPE_UTF8_4BYTE_MIN 0x10000    /* 4 字节序列最小码点 / Lowest code point encoded in four UTF-8 bytes */

/* UTF-16 代理对边界 / UTF-16 surrogate-pair boundaries */
#define HPE_UTF16_HIGH_SURROGATE_MIN 0xD800 /* 高代理区起点 / First high surrogate */
#define HPE_UTF16_HIGH_SURROGATE_MAX 0xDBFF /* 高代理区终点 / Last high surrogate */
#define HPE_UTF16_LOW_SURROGATE_MIN 0xDC00  /* 低代理区起点 / First low surrogate */
#define HPE_UTF16_LOW_SURROGATE_MAX 0xDFFF  /* 低代理区终点 / Last low surrogate */
/* 增补平面起点：UTF-16 代理对把码点减去此偏移再拆成两个 10 位分量。
 * 数值上等于 BMP 上界 +1，也等于 UTF-8 四字节序列的最小码点。 */
#define HPE_UTF16_SUPPLEMENTAL_BASE 0x10000 /* 增补平面起点 / Base of the supplementary planes */
#define HPE_UNICODE_MAX 0x10FFFF            /* 最大合法码点 / Highest valid code point */

/* CSS 绝对长度单位换算（按 96dpi 基准） */
#define HPE_CSS_DPI 96.0f             /* CSS 参考像素每英寸 / CSS reference pixels per inch */
#define HPE_CM_PER_INCH 2.54f         /* 厘米每英寸 / Centimetres per inch */
#define HPE_MM_PER_INCH 25.4f         /* 毫米每英寸 / Millimetres per inch */
#define HPE_Q_PER_INCH 101.6f         /* CSS 1q = 1/40cm，故每英寸 101.6q / CSS quarter-millimetres per inch */
#define HPE_PT_PER_INCH 72.0f         /* 点每英寸 / Points per inch */
#define HPE_DEFAULT_FONT_PX 16.0f     /* 缺省字号（CSS medium）/ Default font size, the CSS `medium` value */
#define HPE_DEFAULT_CH_ADVANCE 8.0f   /* 无字形步进时 ch 退回半字号 / Half the default font size, the fallback `ch` advance */

/* 字重（CSS 数值档位）/ Font weights, the CSS numeric scale */
#define HPE_FONT_WEIGHT_NORMAL 400    /* CSS `normal` / CSS `normal` */
#define HPE_FONT_WEIGHT_SEMIBOLD 600  /* 半粗，`>=` 此值按粗体渲染 / Semi-bold, `>=` renders bold */
#define HPE_FONT_WEIGHT_BOLD 700      /* CSS `bold` / CSS `bold` */

/* 几何哨兵：初值取极值，使「扫描最小/最大」无需特判首元素。
 * 量级需远超任何真实坐标，又远小于 float 溢出阈值。 */
#define HPE_COORD_SENTINEL 1e9f       /* 坐标扫描哨兵 / Sentinel far outside any real coordinate */
#define HPE_LAYOUT_AVAIL_HUGE 1.0e6f  /* 量测用「近似无限」可用宽度 / Near-infinite available width used for shrink-to-fit measurement */

/* 默认视口尺寸（未显式设置时）/ Default viewport size when none is set */
#define HPE_VIEWPORT_W 800
#define HPE_VIEWPORT_H 600

/* 时间单位换算 / Time unit conversions */
#define HPE_SEC_TO_MS 1000.0          /* 秒→毫秒 / Seconds to milliseconds */
#define HPE_MS_PER_SEC 1000           /* 每秒毫秒数（整数形式，供整除用）/ Milliseconds in a second, integral form for integer division */
#define HPE_MS_PER_MIN 60000          /* 每分毫秒数 / Milliseconds in a minute */
#define HPE_MS_PER_HOUR 3600000       /* 每小时毫秒数 / Milliseconds in an hour */
#define HPE_SEC_PER_MIN 60            /* 每分秒数 / Seconds in a minute */

/* ---------------- 文本编码与字符分类 / Text encoding and character classes ----------------
 * 各文本格式规范固定的字节值与字符边界，跨 html / js / platform 模块共用。
 * Byte values and character boundaries fixed by the text encodings, shared across
 * the html, js and platform modules.
 */
#define HPE_ASCII_PRINTABLE_MIN 0x20        /* 首个可打印 ASCII（空格）/ First printable ASCII, the space character */

/* 字节序标记 / Byte-order marks */
#define HPE_BOM_UTF8_B0 0xEF                /* UTF-8 BOM 第 1 字节 / First byte of the UTF-8 BOM */
#define HPE_BOM_UTF8_B1 0xBB                /* UTF-8 BOM 第 2 字节 / Second byte of the UTF-8 BOM */
#define HPE_BOM_UTF8_B2 0xBF                /* UTF-8 BOM 第 3 字节 / Third byte of the UTF-8 BOM */
#define HPE_BOM_UTF8_LEN 3                  /* UTF-8 BOM 字节数 / Length of the UTF-8 BOM */

/* C1 控制区（windows-1252 在此区段用图形字符覆盖）/ The C1 control range, which
 * windows-1252 overrides with printable glyphs. */
#define HPE_C1_CONTROL_LO 0x80              /* C1 起点 / First C1 code point */
#define HPE_C1_CONTROL_HI 0x9F              /* C1 终点 / Last C1 code point */

typedef struct HpeRect {
    float x, y, w, h;
} HpeRect;

typedef struct HpeColor {
    uint8_t r, g, b, a;
} HpeColor;

/**
 * @brief 用四个通道分量构造颜色 / Build a colour from four channel components
 *
 * @param[in]     r 红色通道（0~255）/ Red channel, 0 to 255
 * @param[in]     g 绿色通道（0~255）/ Green channel, 0 to 255
 * @param[in]     b 蓝色通道（0~255）/ Blue channel, 0 to 255
 * @param[in]     a 不透明度通道（0 全透明，255 全不透明）/ Alpha channel, 0 fully transparent to 255 fully opaque
 *
 * @return 构造出的颜色 / The constructed colour
 *
 * @note 不做范围校验，超出 0~255 的值按 uint8_t 回绕 / Values outside 0 to 255 are not validated and wrap around as `uint8_t`
 *
 * @see hpe_rgb
 */
static inline HpeColor hpe_rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    HpeColor c = {0};
    c.r = r;
    c.g = g;
    c.b = b;
    c.a = a;
    return c;
}

/**
 * @brief 用红绿蓝三分量构造不透明颜色 / Build an opaque colour from red, green and blue
 *
 * @param[in]     r 红色通道（0~255）/ Red channel, 0 to 255
 * @param[in]     g 绿色通道（0~255）/ Green channel, 0 to 255
 * @param[in]     b 蓝色通道（0~255）/ Blue channel, 0 to 255
 *
 * @return alpha 固定为 255 的颜色 / The colour with alpha fixed at 255
 *
 * @note 等价于 `hpe_rgba(r, g, b, 255)` / Equivalent to `hpe_rgba(r, g, b, 255)`
 *
 * @see hpe_rgba
 */
static inline HpeColor hpe_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    return hpe_rgba(r, g, b, HPE_CHANNEL_MAX);
}

/* generic font categories resolved from CSS font-family; the platform layer
 * maps each to a concrete typeface on the current OS. */
typedef enum HpeFontFamily {
    HPE_FONT_DEFAULT = 0, /* engine default (same as sans) */
    HPE_FONT_SERIF,
    HPE_FONT_SANS,
    HPE_FONT_MONO
} HpeFontFamily;

/**
 * @brief 用左上角坐标与宽高构造矩形 / Build a rectangle from its top-left corner and size
 *
 * @param[in]     x 左边界 X 坐标 / Left edge X coordinate
 * @param[in]     y 上边界 Y 坐标 / Top edge Y coordinate
 * @param[in]     w 宽度，可正可负 / Width, may be negative
 * @param[in]     h 高度，可正可负 / Height, may be negative
 *
 * @return 构造出的矩形 / The constructed rectangle
 *
 * @note 输入不做规范化，负宽高会原样保留 / Inputs are not normalised, negative widths and heights are kept as given
 *
 * @see hpe_rect_empty
 */
static inline HpeRect hpe_rect(float x, float y, float w, float h)
{
    HpeRect r = {0};
    r.x = x;
    r.y = y;
    r.w = w;
    r.h = h;
    return r;
}

/**
 * @brief 判断矩形是否为空 / Test whether a rectangle is empty
 *
 * @param[in]     r 待检查的矩形，按值传入 / Rectangle to inspect, passed by value
 *
 * @return 宽或高小于等于 0 返回 1 / 1 when the width or the height is not positive
 *
 * @note 空矩形不覆盖任何像素，光栅化阶段会直接跳过 / An empty rectangle covers no pixel and is skipped by the rasteriser
 *
 * @see hpe_rect
 */
static inline int hpe_rect_empty(HpeRect r)
{
    return r.w <= 0.0f || r.h <= 0.0f;
}

#define HPE_UNUSED(x) ((void)(x))

#ifndef HPE_MAX
#define HPE_MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

#ifndef HPE_MIN
#define HPE_MIN(a, b) ((a) < (b) ? (a) : (b))
#endif

#endif /* HPE_TYPES_H */
