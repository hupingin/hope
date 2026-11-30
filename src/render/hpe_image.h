/* Hope UI Engine - image decoding (PNG / JPEG / GIF / BMP) and the decoded
 * image cache. The decoders are self-contained: no third-party code, no
 * platform dependency, so the same bytes decode identically everywhere. */
#ifndef HPE_IMAGE_H
#define HPE_IMAGE_H

#include "base/hpe_types.h"
#include "render/hpe_pixmap.h"

/* 位图尺寸上限（BMP/PNG 头中宽高字段的合法上界）/ Upper bound of an image dimension. */
#define HPE_IMAGE_DIM_MAX 65535
/* 解码期的内存保护上限：超过即拒绝，避免恶意头构造天量分配 / Decode-time guard against absurd allocations. */
#define HPE_IMAGE_DIM_CAP 16384

/* 调色板条目上限：GIF/PNG 索引色最多 2^8 项 / Palette entry cap, 2^8 colours for indexed formats. */
#define HPE_IMAGE_PALETTE_MAX 256
/* PNG 规范允许的 IDAT 解压后单块尺寸下限 / Smallest permitted PNG IDAT output per flush. */
/* DEFLATE 固定/动态 Huffman 的符号表规模：literal/length 288、distance 30 / DEFLATE code-table sizes. */
#define DEFLATE_LITLEN_SYMS 288
#define DEFLATE_DIST_SYMS 30
/* JPEG 8x8 变换块系数个数 / Coefficients in one 8x8 JPEG block. */
#define JPEG_BLOCK_COEFFS 64
/* 8 位色深的中间值与色度量化基准 / 8-bit midpoint used by colour-space conversion. */
#define IMAGE_CHROMA_MID 128
/* 定点色度转换的小数位数（2^10 分母）/ Fixed-point denominator for YCbCr conversion. */
#define IMAGE_CHROMA_FIXED 1024
/* GIF/PNG 位掩码展开时的四舍五入偏移 / Rounding bias when scaling a masked channel. */
#define IMAGE_CHANNEL_HALF 128

/* ---------------- 图像格式常量 / Image-format constants ----------------
 * 各格式由规范固定下来的字节值、结构尺寸与表规模。它们不表达程序结构，
 * 只在解析该格式时才有意义，故按 AGENTS.md 的宪法条款统一命名。
 * Byte values, structure sizes and table extents fixed by each file format's
 * specification; they carry no program structure and only mean something while
 * parsing that format, so the magic-value rule names them.
 */

/* ---- PNG：签名与块结构 / PNG signature and chunk layout ---- */
#define PNG_SIG_BYTE0 0x89  /* 签名第 1 字节（非 ASCII，避免文本文件误判）/ First signature byte, non-ASCII so text files never match */
#define PNG_SIG_BYTE6 0x1A  /* 签名第 7 字节（DOS 下会截断输出的 EOF 字节）/ Seventh signature byte, the DOS EOF byte */
/* 低位深展开到 8 位的乘数：0b11 × 85 = 255、0b1111 × 17 = 255（2^n-1 的全量程拉伸）/
 * Multipliers that stretch an n-bit sample to 0..255: 0b11*85 and 0b1111*17 both reach 255. */
#define PNG_SCALE_2BIT 85u
#define PNG_SCALE_4BIT 17u

/* ---- BMP：DIB 头尺寸与文件头布局 / BMP DIB header sizes and file layout ---- */
#define BMP_FILE_HEADER_LEN 14 /* BITMAPFILEHEADER 字节数 / Bytes in BITMAPFILEHEADER */
#define BMP_DIB_CORE 12        /* BITMAPCOREHEADER / BITMAPCOREHEADER */
#define BMP_DIB_INFO 40        /* BITMAPINFOHEADER / BITMAPINFOHEADER */
#define BMP_DIB_V2 52          /* BITMAPV2INFOHEADER（含 RGB 掩码）/ BITMAPV2INFOHEADER with RGB masks */
#define BMP_DIB_V3 56          /* BITMAPV3INFOHEADER（含 alpha 掩码）/ BITMAPV3INFOHEADER with the alpha mask */
#define BMP_DIB_V4 108         /* BITMAPV4HEADER / BITMAPV4HEADER */
#define BMP_DIB_V5 124         /* BITMAPV5HEADER / BITMAPV5HEADER */
#define BMP_ENTRY_CORE 3       /* 核型色表项只用 BGR 3 字节 / A core-header palette entry stores BGR only */
#define BMP_ENTRY_INFO 4       /* 信息头色表项为 BGRX 4 字节 / An info-header palette entry stores BGRX */
#define BMP_BPP_1 1            /* 单色位图 / 1 bit per pixel */
#define BMP_BPP_4 4            /* 16 色 / 4 bits per pixel */
#define BMP_BPP_8 8            /* 256 色索引 / 8 bits per pixel, indexed */
#define BMP_BPP_16 16          /* 高彩，默认 5-5-5 / High colour, 5-5-5 by default */
#define BMP_BPP_24 24          /* 真彩 / True colour */
#define BMP_BPP_32 32          /* 带 alpha 的真彩 / True colour with alpha */
/* 16bpp 未给掩码时的默认 5-5-5 分量位置 / Default 5-5-5 channel positions when a 16bpp file carries no masks. */
#define BMP_MASK_555_R 0x7C00u
#define BMP_MASK_555_G 0x03E0u
#define BMP_MASK_555_B 0x001Fu
/* 位掩码展开所依据的字宽：掩码与通道值都是 32 位 / Word width the mask expansion works in; both mask and value are 32-bit. */
#define IMAGE_MASK_BITS 32
/* 掩码展开的取整偏移：加上半量程再整除 / Rounding bias of the mask expansion, half a scale added before the division. */
#define IMAGE_MASK_HALF 2u

/* ---- GIF：块引导字节 / GIF block introducers ---- */
#define GIF_BLOCK_EXT 0x21       /* 扩展块引导 / Extension block introducer */
#define GIF_BLOCK_IMAGE 0x2C     /* 图像描述符引导 / Image descriptor introducer */
#define GIF_BLOCK_TRAILER 0x3B   /* 文件结束引导 / Trailer, ends the file */
#define GIF_LABEL_GRAPHIC_CTL 0xF9 /* 图形控制扩展标签 / Graphic-control extension label */
#define GIF_PACKED_LCT 0x80      /* 打包字段：存在局部色表 / Packed bit: a local colour table follows */
#define GIF_PACKED_INTERLACE 0x40 /* 打包字段：图像按 4 遍隔行存放 / Packed bit: the image is stored in four interlace passes */
#define GIF_SUBBLOCK_INIT 4096   /* 子块拼装缓冲的初始容量（按需倍增）/ Initial capacity of the sub-block buffer, doubled as needed */

/* ---- DEFLATE：块结构与动态表编码 / DEFLATE block structure and dynamic-table encoding ---- */
#define DEFLATE_CL_LEN 19          /* 码长码表固定 19 项 / The code-length alphabet is always 19 symbols */
#define DEFLATE_CL_REPEAT_PREV 16  /* 码长码 16：重复前一个长度 / Code-length symbol 16 repeats the previous length */
#define DEFLATE_CL_REPEAT_ZERO 17  /* 码长码 17：重复零 3..10 次 / Code-length symbol 17 repeats zero 3..10 times */
#define DEFLATE_END_OF_BLOCK 256   /* 块结束码：字面表 0..255 之后的第一个符号 / End-of-block symbol, right after the 0..255 literals */
#define DEFLATE_LEN_SYMS 29        /* 长度码个数 / Number of length codes */
#define DEFLATE_LEN_SYM_BASE 257   /* 第一个长度码（长度 3）的符号值 / Symbol value of the first length code, length 3 */
#define DEFLATE_LENS_MAX 320       /* 码长临时数组容量：288 + 30 余量 / Capacity of the code-length scratch array, 288 + 30 slack */
#define DEFLATE_FIXED_LIT_END 144  /* 固定 Huffman：0..143 用 8 位码 / Fixed Huffman: symbols 0..143 use 8-bit codes */
#define DEFLATE_FIXED_LIT_MID 280  /* 固定 Huffman：256..279 用 7 位码 / Fixed Huffman: symbols 256..279 use 7-bit codes */
#define DEFLATE_ZLIB_CMF 8         /* zlib CMF 低 4 位：压缩方法 8 即 deflate / Low nibble of CMF: method 8 means deflate */
#define DEFLATE_ZLIB_FCHECK_MOD 31 /* zlib 头两字节拼成 16 位后须被 31 整除 / The two zlib header bytes form a multiple of 31 */
#define DEFLATE_ZLIB_FDICT 0x20    /* zlib FLG 位：存在预置字典 / zlib FLG bit: a preset dictionary is present */
#define DEFLATE_BITBUF_HIGH 24     /* 位缓冲高位对齐位置：32 - 8 / High-alignment shift of the bit buffer, 32 - 8 */
#define DEFLATE_BITBUF_BITS 32     /* 位缓冲宽度 / Width of the inflate bit buffer */
#define DEFLATE_OUTBUF_INIT 8192   /* 解压输出缓冲的初始容量 / Initial capacity of the inflate output buffer */

/* ---- JPEG：标记码、熵解码与色彩转换 / JPEG markers, entropy coding and colour conversion ---- */
#define JPEG_MARKER_SOI 0xD8  /* Start Of Image：文件开头 / Start of image, opens the file */
#define JPEG_MARKER_EOI 0xD9  /* End Of Image：文件结尾 / End of image, closes the file */
#define JPEG_MARKER_SOF0 0xC0 /* 基线 DCT 帧头 / Baseline DCT frame header */
#define JPEG_MARKER_SOF1 0xC1 /* 扩展顺序 DCT 帧头 / Extended sequential DCT frame header */
#define JPEG_MARKER_SOF2 0xC2 /* 渐进 DCT 帧头 / Progressive DCT frame header */
#define JPEG_MARKER_DHT 0xC4  /* Huffman 表定义 / Define Huffman table */
#define JPEG_MARKER_DQT 0xDB  /* 量化表定义 / Define quantisation table */
#define JPEG_MARKER_DRI 0xDD  /* 重启间隔定义 / Define restart interval */
#define JPEG_MARKER_SOS 0xDA  /* 扫描开始 / Start of scan */
#define JPEG_MARKER_RST0 0xD0 /* 第一个重启标记 / First restart marker */
#define JPEG_MARKER_RST7 0xD7 /* 最后一个重启标记（共 8 个）/ Last restart marker, eight in total */
#define JPEG_MARKER_TEM 0x01  /* 临时私有标记，扫描中直接跳过 / Temporary private marker, skipped inside a scan */
#define JPEG_HUFF_COUNTS 17   /* 码长计数表：下标 1..16 有效，0 号位空置 / Code-length counts, index 1..16 are used and slot 0 is a pad */
#define JPEG_HUFF_MAX_SYMS 256 /* 单张 Huffman 表的符号上限（8 位符号）/ Most symbols one Huffman table may hold, 8-bit symbols */
#define JPEG_BLOCK_MAX_COEFF 63 /* 交流系数下标上界（自然序 0..63）/ Highest AC coefficient index in natural order */
#define JPEG_LEVEL_SHIFT 128.0f /* 反 DCT 后加回的电平整形（样本以 128 为零点）/ Level shift added after the inverse DCT, samples are centred on 128 */
#define JPEG_FRAC_ONE 256       /* 上采样权重 1.0 的定点表示（1 << 8）/ The weight 1.0 in fixed point, 1 << 8 */
#define JPEG_CR_TO_R 1436       /* YCbCr→RGB：Cr 对红的分量系数（1.402 × 1024）/ Cr contribution to red, 1.402 * 1024 */
#define JPEG_CB_TO_G 352        /* YCbCr→RGB：Cb 对绿的分量系数（0.344 × 1024）/ Cb contribution to green, 0.344 * 1024 */
#define JPEG_CR_TO_G 731        /* YCbCr→RGB：Cr 对绿的分量系数（0.714 × 1024）/ Cr contribution to green, 0.714 * 1024 */
#define JPEG_CB_TO_B 1815       /* YCbCr→RGB：Cb 对蓝的分量系数（1.772 × 1024）/ Cb contribution to blue, 1.772 * 1024 */

typedef enum HpeImageFormat {
    HPE_IMG_UNKNOWN = 0,
    HPE_IMG_PNG,
    HPE_IMG_JPEG,
    HPE_IMG_GIF,
    HPE_IMG_BMP
} HpeImageFormat;

/* A decoded image: always 32bpp 0xAARRGGBB with straight (non-premultiplied)
 * alpha and a top-down pixel array, so it can be blitted straight into an
 * HpePixmap. `owned` says whether `pixels` came from hpe_alloc and therefore
 * has to be released; an image that views another buffer keeps it borrowed. */
typedef struct HpeImage {
    int width;
    int height;
    uint32_t *pixels; /* row-major, width * height entries */
    int owned;
    HpeImageFormat format;
    int frame_count; /* GIF: number of frames found; 1 for the still formats */
} HpeImage;

/**
 * @brief 从文件扩展名推断图像格式 / Infer the image format from a file name
 *
 * @param[in]     path 文件路径或 URL / File path or URL
 *
 * @return 推断出的格式；无法判断时返回 `HPE_IMG_UNKNOWN` / The inferred format, or `HPE_IMG_UNKNOWN`
 *
 * @note 只看扩展名，不读文件内容 / Only the extension is consulted, never the file contents
 *
 * @see hpe_image_sniff_format
 */
HpeImageFormat hpe_image_format_from_path(const char *path);

/**
 * @brief 从文件头字节嗅探图像格式 / Sniff the image format from the leading bytes
 *
 * @param[in]     data 文件起始字节 / The first bytes of the file
 * @param[in]     len 可用字节数 / Number of bytes available
 *
 * @return 嗅探出的格式；无法判断时返回 `HPE_IMG_UNKNOWN` / The sniffed format, or `HPE_IMG_UNKNOWN`
 *
 * @note 识别 PNG / JPEG / GIF / BMP 四类魔数 / Recognises the PNG, JPEG, GIF and BMP magic numbers
 *
 * @see hpe_image_format_from_path
 */
HpeImageFormat hpe_image_sniff_format(const uint8_t *data, size_t len);

/**
 * @brief 解码一段内存中的图像数据 / Decode image data held in memory
 *
 * @details 先按魔数判格式再分派到对应解码器；`HPE_IMG_UNKNOWN` 时按扩展名再试一次。
 *          The format is sniffed from the magic bytes and dispatched to the matching
 *          decoder; an unknown magic falls back to the hint supplied by the caller.
 *
 * @param[in]     data 图像数据 / The encoded image bytes
 * @param[in]     len 数据长度 / Length of the encoded data
 * @param[in]     hint 扩展名提示（可为 `HPE_IMG_UNKNOWN`）/ Format hint, may be `HPE_IMG_UNKNOWN`
 * @param[out]    out 接收解码结果的图像 / Receives the decoded image
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 *
 * @note 失败时不修改 `*out`，调用方无需清理 / `*out` is untouched on failure, so there is nothing for the caller to release
 *
 * @see hpe_image_free hpe_image_load_file
 */
int hpe_image_decode(const uint8_t *data, size_t len, HpeImageFormat hint, HpeImage *out);

/**
 * @brief 解码磁盘上的图像文件 / Decode an image file on disk
 *
 * @param[in]     path 文件路径 / File path
 * @param[in]     hint 扩展名提示（可为 `HPE_IMG_UNKNOWN`）/ Format hint, may be `HPE_IMG_UNKNOWN`
 * @param[out]    out 接收解码结果的图像 / Receives the decoded image
 *
 * @return 成功返回 1，失败（含文件不存在）返回 0 / 1 on success, 0 on failure including a missing file
 *
 * @see hpe_image_decode hpe_image_free
 */
int hpe_image_load_file(const char *path, HpeImageFormat hint, HpeImage *out);

/**
 * @brief 释放解码图像占用的内存 / Release the memory held by a decoded image
 *
 * @param[in,out] img 目标图像；为 `NULL` 时安全无操作 / Target image; a NULL input is a safe no-op
 *
 * @note 只释放本模块自己分配的像素数组（`owned` 为 1 时）/ Only releases a pixel array this module allocated, i.e. when `owned` is 1
 *
 * @see hpe_image_decode
 */
void hpe_image_free(HpeImage *img);

/**
 * @brief 把解码图像缩放为新的像素尺寸 / Resample a decoded image to a new pixel size
 *
 * @details 双线性重采样，按 `alpha` 加权以避免透明边缘发黑。
 *          Bilinear resampling weighted by alpha, so transparent edges do not darken.
 *
 * @param[in]     src 源图像 / Source image
 * @param[in]     w 目标宽度（至少 1）/ Target width, at least 1
 * @param[in]     h 目标高度（至少 1）/ Target height, at least 1
 * @param[out]    out 接收缩放结果 / Receives the resampled image
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 *
 * @note 尺寸相同也走一次拷贝，保证 `out` 始终独立可释放 / Even an identical size copies, so `out` is always independently releasable
 *
 * @see hpe_image_free
 */
int hpe_image_scale(const HpeImage *src, int w, int h, HpeImage *out);

/* ------------- decoded-image cache ------------- */

typedef struct HpeImageCache HpeImageCache;

/**
 * @brief 新建一个解码图像缓存 / Create a decoded-image cache
 *
 * @return 新缓存；分配失败返回 `NULL` / The new cache, or `NULL` when allocation fails
 *
 * @see hpe_image_cache_free hpe_image_cache_get
 */
HpeImageCache *hpe_image_cache_new(void);

/**
 * @brief 释放解码图像缓存 / Release a decoded-image cache
 *
 * @param[in,out] cache 目标缓存；为 `NULL` 时安全无操作 / Target cache; a NULL input is a safe no-op
 *
 * @note 逐条释放其持有的解码图像 / Releases every decoded image the cache holds
 *
 * @see hpe_image_cache_new
 */
void hpe_image_cache_free(HpeImageCache *cache);

/**
 * @brief 按路径取解码图像，缺失时解码并缓存 / Fetch a decoded image by path, decoding and caching on a miss
 *
 * @details 命中缓存直接返回同一指针；未命中时读文件、解码、按需缩放并插入链表头部。
 *          A cache hit returns the very same pointer; a miss reads the file, decodes it,
 *          resamples when a target size was given, and inserts the entry at the head.
 *
 * @param[in,out] cache 目标缓存 / Target cache
 * @param[in]     path 资源路径 / Resource path
 * @param[in]     hint 格式提示（可为 `HPE_IMG_UNKNOWN`）/ Format hint, may be `HPE_IMG_UNKNOWN`
 * @param[in]     want_w 目标像素宽；小于 0 表示保持固有尺寸 / Target pixel width, negative to keep the intrinsic size
 * @param[in]     want_h 目标像素高；小于 0 表示保持固有尺寸 / Target pixel height, negative to keep the intrinsic size
 *
 * @return 解码图像（缓存持有，调用方不得释放）；失败返回 `NULL` / The decoded image owned by the cache and not to be freed by the caller, or `NULL` on failure
 *
 * @note 目标尺寸参与缓存键，同一路径的不同尺寸各存一份 / The target size takes part in the cache key, so different sizes of one path are cached separately
 *
 * @see hpe_image_cache_new hpe_image_decode
 */
const HpeImage *hpe_image_cache_get(HpeImageCache *cache, const char *path, HpeImageFormat hint,
                                    int want_w, int want_h);

/**
 * @brief 报告缓存中已解码图像的条目数 / Report how many decoded images the cache holds
 *
 * @param[in]     cache 目标缓存 / Target cache
 *
 * @return 条目数；`cache` 为 `NULL` 时返回 0 / The entry count, or 0 for a NULL cache
 *
 * @see hpe_image_cache_get
 */
int hpe_image_cache_count(const HpeImageCache *cache);

/* ------------- document resource resolution ------------- */

/* Layout and paint need to turn a relative `src` / `url()` into a loadable path
 * without reaching into the engine, exactly like the font subsystem keeps its
 * own process-global cache. The engine installs the document directory once per
 * layout pass; every later lookup resolves against it. */

/**
 * @brief 设置解析相对图像的基准目录 / Set the base directory used to resolve relative image references
 *
 * @param[in]     dir 文档（或 `<base href>`）所在目录；`NULL` 视为当前目录 / The document (or `<base href>`) directory; `NULL` means the current directory
 *
 * @note 只记录路径字符串，不做任何解析 / Only the path string is recorded; nothing is resolved here
 *
 * @see hpe_image_resolve_url
 */
void hpe_image_set_base_dir(const char *dir);

/**
 * @brief 取当前的相对引用基准目录 / Fetch the current base directory
 *
 * @return 基准目录，从未设置时返回 `""` / The base directory, or `""` when never set
 */
const char *hpe_image_base_dir(void);

/**
 * @brief 把 `src` / `url()` 引用解析为可打开的绝对路径 / Resolve a `src` / `url()` reference to an openable path
 *
 * @details 绝对路径原样返回；`data:` 与非文件方案（`http:`、`https:`、`about:`）返回空串，
 *          因为本引擎只加载本地资源。其余相对引用按 `hpe_image_set_base_dir` 装的基准目录拼接。
 *          An absolute path is passed through, `data:` and non-file schemes (`http:`, `https:`,
 *          `about:`) yield an empty string because the engine only loads local resources, and
 *          anything else is joined onto the base directory installed by `hpe_image_set_base_dir`.
 *
 * @param[in]     src 原始引用文本，可含首尾空白与引号 / Raw reference text, surrounding whitespace and quotes tolerated
 * @param[out]    out 接收绝对路径的缓冲区 / Buffer that receives the absolute path
 * @param[in]     out_size 输出缓冲区容量（字节）/ Capacity of the output buffer in bytes
 *
 * @return 得到可加载路径返回 1，否则 0 / 1 when a loadable path was produced, otherwise 0
 *
 * @see hpe_image_set_base_dir
 */
int hpe_image_resolve_url(const char *src, char *out, size_t out_size);

/**
 * @brief 取进程级共享的解码图像缓存 / Fetch the process-global decoded-image cache
 *
 * @details 布局与绘制共用同一份缓存，因此一张图在一帧内只解码一次；缓存随引擎存续，
 *          由 `hpe_image_shutdown` 统一释放。
 *          Layout and paint share the cache, so an image is decoded at most once per frame;
 *          it lives as long as the engine and is released by `hpe_image_shutdown`.
 *
 * @return 共享缓存（惰性创建）；分配失败返回 `NULL` / The shared cache, created lazily, or `NULL` when allocation fails
 *
 * @see hpe_image_shutdown hpe_image_cache_get
 */
HpeImageCache *hpe_image_shared_cache(void);

/**
 * @brief 释放共享缓存与基准目录 / Release the shared cache and the base directory
 *
 * @note 引擎销毁时调用；之后再取共享缓存会重新惰性创建 / Called when the engine is destroyed; a later fetch recreates the cache lazily
 *
 * @see hpe_image_shared_cache
 */
void hpe_image_shutdown(void);

#endif /* HPE_IMAGE_H */
