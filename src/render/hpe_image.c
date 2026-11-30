/* Hope UI Engine - image decoding (PNG / JPEG / GIF / BMP) + decoded-image cache.
 *
 * Every decoder is written from scratch against the published file formats, so
 * the engine keeps its zero-dependency promise and produces byte-identical
 * output on any platform. All four decoders normalise to 32bpp 0xAARRGGBB with
 * straight (non-premultiplied) alpha and a top-down pixel array, which is
 * exactly HpePixmap's layout, so compositing is a plain per-pixel alpha blend.
 *
 * Robustness policy: a decoder must never read past `len`. Every read goes
 * through the bounds-checked ByteReader below, and a truncated or malformed
 * stream fails the decode (return 0) instead of crashing. */

#include "render/hpe_image.h"
#include "base/hpe_util.h"
#include "platform/hpe_platform.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

/* bounds-checked byte reader                                          */

typedef struct ByteReader {
    const uint8_t *data;
    size_t len;
    size_t pos;
    int error; /* sticky: once set, every further read fails */
} ByteReader;

/**
 * @brief 初始化字节读取器 / Initialise a byte reader
 *
 * @param[in,out] br 目标读取器 / Reader to initialise
 * @param[in]     data 待读取的字节缓冲 / Byte buffer to read from
 * @param[in]     len 缓冲字节数 / Buffer length in bytes
 *
 * @note 把位置归零并清除粘滞错误标志 / Resets the position to 0 and clears the sticky error flag
 */
static void br_init(ByteReader *br, const uint8_t *data, size_t len)
{
    br->data = data;
    br->len = len;
    br->pos = 0;
    br->error = 0;
}

/**
 * @brief 确保后续 n 个字节可读 / Ensure the next n bytes are available
 *
 * @param[in,out] br 字节读取器 / Byte reader
 * @param[in]     n 需要的字节数 / Number of bytes required
 *
 * @return 可读返回 1，否则置粘滞错误并返回 0 / 1 when readable, otherwise latches the sticky error and returns 0
 *
 * @note 一旦越界，读取器的 error 标志永久置位 / Once out of range the reader's error flag latches on permanently
 */
static int br_need(ByteReader *br, size_t n)
{
    if (br->error || br->pos + n > br->len || br->pos + n < br->pos) {
        br->error = 1;
        return 0;
    }
    return 1;
}

/**
 * @brief 读取一个无符号字节 / Read one unsigned byte
 *
 * @param[in,out] br 字节读取器 / Byte reader
 *
 * @return 读到的字节值 0~255，越界返回 0 / The byte value 0..255, or 0 when out of range
 */
static int br_u8(ByteReader *br)
{
    if (!br_need(br, 1))
        return 0;
    return br->data[br->pos++];
}

/**
 * @brief 按小端读取 16 位无符号整数 / Read a little-endian 16-bit unsigned integer
 *
 * @param[in,out] br 字节读取器 / Byte reader
 *
 * @return 读到的值，越界返回 0 / The value read, or 0 when out of range
 */
static uint32_t br_u16le(ByteReader *br)
{
    uint32_t v = 0;
    if (!br_need(br, 2))
        return 0;
    v = (uint32_t)br->data[br->pos] | ((uint32_t)br->data[br->pos + 1] << 8);
    br->pos += 2;
    return v;
}

/**
 * @brief 按小端读取 32 位无符号整数 / Read a little-endian 32-bit unsigned integer
 *
 * @param[in,out] br 字节读取器 / Byte reader
 *
 * @return 读到的值，越界返回 0 / The value read, or 0 when out of range
 */
static uint32_t br_u32le(ByteReader *br)
{
    uint32_t v = 0;
    if (!br_need(br, 4))
        return 0;
    v = (uint32_t)br->data[br->pos] | ((uint32_t)br->data[br->pos + 1] << 8) |
        ((uint32_t)br->data[br->pos + 2] << 16) | ((uint32_t)br->data[br->pos + 3] << 24);
    br->pos += 4;
    return v;
}

/**
 * @brief 按大端读取 16 位无符号整数 / Read a big-endian 16-bit unsigned integer
 *
 * @param[in,out] br 字节读取器 / Byte reader
 *
 * @return 读到的值，越界返回 0 / The value read, or 0 when out of range
 */
static uint32_t br_u16be(ByteReader *br)
{
    uint32_t v = 0;
    if (!br_need(br, 2))
        return 0;
    v = ((uint32_t)br->data[br->pos] << 8) | (uint32_t)br->data[br->pos + 1];
    br->pos += 2;
    return v;
}

/**
 * @brief 按大端读取 32 位无符号整数 / Read a big-endian 32-bit unsigned integer
 *
 * @param[in,out] br 字节读取器 / Byte reader
 *
 * @return 读到的值，越界返回 0 / The value read, or 0 when out of range
 */
static uint32_t br_u32be(ByteReader *br)
{
    uint32_t v = 0;
    if (!br_need(br, 4))
        return 0;
    v = ((uint32_t)br->data[br->pos] << 24) | ((uint32_t)br->data[br->pos + 1] << 16) |
        ((uint32_t)br->data[br->pos + 2] << 8) | (uint32_t)br->data[br->pos + 3];
    br->pos += 4;
    return v;
}

/**
 * @brief 跳过 n 个字节 / Skip n bytes
 *
 * @param[in,out] br 字节读取器 / Byte reader
 * @param[in]     n 跳过的字节数 / Number of bytes to skip
 *
 * @return 成功返回 1，越界返回 0 / 1 on success, 0 when out of range
 */
static int br_skip(ByteReader *br, size_t n)
{
    if (!br_need(br, n))
        return 0;
    br->pos += n;
    return 1;
}

/**
 * @brief 读取 n 个字节到目标缓冲 / Copy the next n bytes into a destination buffer
 *
 * @param[in,out] br 字节读取器 / Byte reader
 * @param[out]    dst 接收字节的目标缓冲 / Destination buffer
 * @param[in]     n 复制的字节数 / Number of bytes to copy
 *
 * @return 成功返回 1，越界返回 0 / 1 on success, 0 when out of range
 */
static int br_bytes(ByteReader *br, void *dst, size_t n)
{
    if (!br_need(br, n))
        return 0;
    memcpy(dst, br->data + br->pos, n);
    br->pos += n;
    return 1;
}

/**
 * @brief 按位掩码从打包像素中抽出一个通道 / Extract one channel from a packed pixel with a bit mask
 *
 * @details 掩码的最低置位给出通道起点，随后数出位数并线性缩放到 0~255，
 *          因此 5-6-5、10-10-10 之类的打包布局都能正确展开。
 *          The mask's lowest set bit locates the channel, then the bit count is measured
 *          and the value scaled linearly to 0..255, so 5-6-5 and 10-10-10 packed layouts
 *          all expand correctly.
 *
 * @param[in]     v 打包像素值 / Packed pixel value
 * @param[in]     mask 通道掩码；为 0 时返回 0 / Channel mask; 0 yields 0
 *
 * @return 展开到 0~255 的通道值 / The channel value, scaled to 0..255
 */
static uint32_t mask_extract(uint32_t v, uint32_t mask)
{
    uint32_t shift = 0, bits = 0, raw = 0, maxv = 0;
    if (!mask)
        return 0;
    while (shift < 32 && !((mask >> shift) & 1u))
        shift++;
    while (bits < 32 && ((mask >> (shift + bits)) & 1u))
        bits++;
    if (bits == 0 || shift + bits > IMAGE_MASK_BITS)
        return 0;
    raw = (v & mask) >> shift;
    maxv = (bits >= IMAGE_MASK_BITS) ? 0xFFFFFFFFu : ((1u << bits) - 1u);
    return (raw * HPE_CHANNEL_MAX + maxv / IMAGE_MASK_HALF) / maxv;
}

/**
 * @brief 把 RGBA 分量打包成 0xAARRGGBB / Pack RGBA components into 0xAARRGGBB
 *
 * @param[in]     r 红色分量 0~255 / Red channel 0..255
 * @param[in]     g 绿色分量 0~255 / Green channel 0..255
 * @param[in]     b 蓝色分量 0~255 / Blue channel 0..255
 * @param[in]     a alpha 分量 0~255 / Alpha channel 0..255
 *
 * @return 0xAARRGGBB 形式的打包像素 / The packed pixel as 0xAARRGGBB
 */
static uint32_t pack_rgba(uint32_t r, uint32_t g, uint32_t b, uint32_t a)
{
    return ((a & 0xFFu) << 24) | ((r & 0xFFu) << 16) | ((g & 0xFFu) << 8) | (b & 0xFFu);
}
/* ------------------------------------------------------------------ */


/* format sniffing                                                     */

/**
 * @brief 根据文件扩展名推断图像格式 / Infer the image format from a file extension
 *
 * @param[in]     path 文件路径 / File path
 *
 * @return 识别出的格式，无法识别返回 HPE_IMG_UNKNOWN / The detected format, or HPE_IMG_UNKNOWN when unrecognised
 *
 * @note 扩展名比较不区分大小写；支持 png/jpg/jpeg/jpe/gif/bmp/dib / The extension comparison is case-insensitive and covers png, jpg, jpeg, jpe, gif, bmp and dib
 */
HpeImageFormat hpe_image_format_from_path(const char *path)
{
    const char *dot = NULL;
    if (!path)
        return HPE_IMG_UNKNOWN;
    dot = strrchr(path, '.');
    if (!dot)
        return HPE_IMG_UNKNOWN;
    dot++;
    if (hpe_str_ieq(dot, "png"))
        return HPE_IMG_PNG;
    if (hpe_str_ieq(dot, "jpg") || hpe_str_ieq(dot, "jpeg") || hpe_str_ieq(dot, "jpe"))
        return HPE_IMG_JPEG;
    if (hpe_str_ieq(dot, "gif"))
        return HPE_IMG_GIF;
    if (hpe_str_ieq(dot, "bmp") || hpe_str_ieq(dot, "dib"))
        return HPE_IMG_BMP;
    return HPE_IMG_UNKNOWN;
}

/**
 * @brief 根据文件头魔数嗅探图像格式 / Sniff the image format from the leading magic bytes
 *
 * @param[in]     data 文件头字节 / Leading file bytes
 * @param[in]     len 可用字节数 / Number of bytes available
 *
 * @return 识别出的格式，无法识别返回 HPE_IMG_UNKNOWN / The detected format, or HPE_IMG_UNKNOWN when unrecognised
 */
HpeImageFormat hpe_image_sniff_format(const uint8_t *data, size_t len)
{
    if (!data)
        return HPE_IMG_UNKNOWN;
    if (len >= 8 && data[0] == PNG_SIG_BYTE0 && data[1] == 'P' && data[2] == 'N' && data[3] == 'G' &&
        data[4] == 0x0D && data[5] == 0x0A && data[6] == PNG_SIG_BYTE6 && data[7] == 0x0A)
        return HPE_IMG_PNG;
    if (len >= 2 && data[0] == 0xFF && data[1] == JPEG_MARKER_SOI)
        return HPE_IMG_JPEG;
    if (len >= 6 && (memcmp(data, "GIF87a", 6) == 0 || memcmp(data, "GIF89a", 6) == 0))
        return HPE_IMG_GIF;
    if (len >= 2 && data[0] == 'B' && data[1] == 'M')
        return HPE_IMG_BMP;
    if (len >= 4) {
        uint32_t hdr = (uint32_t)data[0] | ((uint32_t)data[1] << 8) | ((uint32_t)data[2] << 16) |
                       ((uint32_t)data[3] << 24);
        if (hdr == BMP_DIB_CORE || hdr == BMP_DIB_INFO || hdr == BMP_DIB_V2 || hdr == BMP_DIB_V3 || hdr == BMP_DIB_V4 || hdr == BMP_DIB_V5)
            return HPE_IMG_BMP;
    }
    return HPE_IMG_UNKNOWN;
}

/* BMP                                                                 */

/**
 * @brief BMP DIB 头解析结果 / Parsed BMP DIB header
 *
 * @see bmp_parse_header
 */
typedef struct {
    uint32_t width;      /**< 图像宽 / Image width */
    int height;          /**< 图像高（恒为正）/ Image height, always positive */
    int top_down;        /**< 自上而下存储（高度为负）/ Stored top-down (negative height) */
    int bpp;             /**< 每像素位数 / Bits per pixel */
    uint32_t colors_used;/**< 调色板条目数（0 表示未指定）/ Palette entry count, 0 when unspecified */
    uint32_t rmask, gmask, bmask, amask; /**< 16/32bpp 通道掩码 / Channel masks for 16/32 bpp */
    int have_masks;      /**< 掩码是否来自文件 / Whether the masks came from the file */
    uint32_t off_bits;   /**< 像素数据偏移 / Pixel-data offset */
    uint32_t dib_size;   /**< DIB 头大小 / DIB header size */
} BmpHeader;

/**
 * @brief 读取 BITMAPCOREHEADER（12 字节）字段 / Read the 12-byte BITMAPCOREHEADER fields
 *
 * @param[in,out] br 已定位到 DIB 头的读取器 / Reader positioned at the DIB header
 * @param[out]    h 接收解析结果的 BMP 头 / BMP header receiving the parsed fields
 *
 * @note 16 位宽高，且不包含压缩字段 / 16-bit width/height and no compression field
 */
static void bmp_read_core_dib(ByteReader *br, BmpHeader *h)
{
    h->width = br_u16le(br);
    h->height = (int)br_u16le(br);
    (void)br_u16le(br);
    h->bpp = (int)br_u16le(br);
}

/**
 * @brief 读取 40 字节及以上的 DIB 头公共字段 / Read the fields common to 40+-byte DIB headers
 *
 * @param[in,out] br 字节读取器 / Byte reader
 * @param[out]    h 接收解析结果的 BMP 头 / BMP header receiving the parsed fields
 * @param[out]    compression 接收压缩方式 / Receives the compression method
 *
 * @note 高度最高位为 1 表示自上而下存储 / A set top bit of the height marks top-down storage
 */
static void bmp_read_info_dib(ByteReader *br, BmpHeader *h, int *compression)
{
    uint32_t height_raw = 0;
    h->width = br_u32le(br);
    height_raw = br_u32le(br);
    (void)br_u16le(br);
    h->bpp = (int)br_u16le(br);
    *compression = (int)br_u32le(br);
    (void)br_u32le(br);
    (void)br_u32le(br);
    (void)br_u32le(br);
    h->colors_used = br_u32le(br);
    (void)br_u32le(br);
    if (height_raw & 0x80000000u) {
        h->top_down = 1;
        h->height = (int)(0u - height_raw);
    } else {
        h->height = (int)height_raw;
    }
}

/**
 * @brief 读取 BI_BITFIELDS 通道掩码 / Read the BI_BITFIELDS channel masks
 *
 * @param[in,out] br 字节读取器 / Byte reader
 * @param[in,out] h 就地写入 rmask/gmask/bmask / Header, writes rmask/gmask/bmask in place
 *
 * @note 掩码或内联在 v4+ 头中，或紧随 40 字节头之后 / Masks live either inline in a v4+ header or right after the 40-byte header
 */
static void bmp_read_masks(ByteReader *br, BmpHeader *h)
{
    if (h->dib_size >= BMP_DIB_V3) {
        h->rmask = br_u32le(br);
        h->gmask = br_u32le(br);
        h->bmask = br_u32le(br);
        h->amask = br_u32le(br);
        h->have_masks = 1;
    } else if (h->dib_size == BMP_DIB_INFO) {
        br->pos = BMP_FILE_HEADER_LEN + BMP_DIB_INFO;
        h->rmask = br_u32le(br);
        h->gmask = br_u32le(br);
        h->bmask = br_u32le(br);
        h->have_masks = 1;
    }
}

/**
 * @brief 解析 BMP 文件头与 DIB 头 / Parse a BMP file header and DIB header
 *
 * @param[in,out] br 字节读取器（从文件头开始）/ Byte reader, positioned at the file start
 * @param[out]    h 接收解析结果 / Receives the parsed header
 *
 * @return 解析成功返回 1，否则 0 / 1 on success, otherwise 0
 *
 * @note 接受 12 字节到 124 字节的 DIB 头；仅处理未压缩与 `BI_BITFIELDS` / Accepts DIB headers from 12 to 124 bytes; handles only uncompressed and `BI_BITFIELDS`
 *
 * @see decode_bmp
 */
static int bmp_parse_header(ByteReader *br, BmpHeader *h)
{
    int compression = 0;

    memset(h, 0, sizeof(*h));
    br->pos = 0;
    if (br_u8(br) != 'B' || br_u8(br) != 'M')
        return 0;
    (void)br_u32le(br); /* file size, not trusted */
    (void)br_u16le(br);
    (void)br_u16le(br);
    h->off_bits = br_u32le(br);
    h->dib_size = br_u32le(br);
    if (br->error)
        return 0;

    if (h->dib_size == BMP_DIB_CORE) {
        bmp_read_core_dib(br, h);
    } else if (h->dib_size >= BMP_DIB_INFO) {
        bmp_read_info_dib(br, h, &compression);
        if (br->error)
            return 0;
        if (compression == 3)
            bmp_read_masks(br, h);
    } else {
        return 0;
    }
    return !br->error && h->width != 0 && h->height > 0 && h->width <= HPE_IMAGE_DIM_MAX && h->height <= HPE_IMAGE_DIM_MAX &&
           (h->bpp == BMP_BPP_1 || h->bpp == BMP_BPP_4 || h->bpp == BMP_BPP_8 || h->bpp == BMP_BPP_16 || h->bpp == BMP_BPP_24 ||
            h->bpp == BMP_BPP_32);
}

/**
 * @brief 读取 BMP 调色板 / Read a BMP colour palette
 *
 * @param[in,out] br 字节读取器 / Byte reader
 * @param[in]     bpp 每像素位数（<= 8）/ Bits per pixel (<= 8)
 * @param[in]     dib_size DIB 头大小，决定条目大小（12 → 3 字节，否则 4）/ DIB header size, choosing the entry size (3 bytes when 12, else 4)
 * @param[in]     colors_used 头里声明的条目数（0 表示按 bpp 推断）/ Declared entry count, 0 to infer from bpp
 * @param[out]    palette 接收 256 条 RGBA / Receives up to 256 RGBA entries
 *
 * @return 读取的条目数（同时写入 `*out_entries`），出错返回 -1 / The number of entries read (also stored in `*out_entries`), or -1 on error
 *
 * @see decode_bmp
 */
static int bmp_read_palette(ByteReader *br, int bpp, uint32_t dib_size, uint32_t colors_used,
                            uint8_t palette[256][4])
{
    int entries = colors_used ? (int)colors_used : (1 << bpp);
    int entry_size = (dib_size == BMP_DIB_CORE) ? BMP_ENTRY_CORE : BMP_ENTRY_INFO;
    int i = 0;
    if (entries > HPE_IMAGE_PALETTE_MAX)
        entries = HPE_IMAGE_PALETTE_MAX;
    for (i = 0; i < entries; i++) {
        uint32_t b = br_u8(br), g = br_u8(br), r = br_u8(br);
        if (br->error)
            return -1;
        palette[i][0] = (uint8_t)r;
        palette[i][1] = (uint8_t)g;
        palette[i][2] = (uint8_t)b;
        palette[i][3] = HPE_CHANNEL_MAX;
        if (entry_size == BMP_ENTRY_INFO && !br_skip(br, 1))
            return -1;
    }
    return entries;
}

/**
 * @brief 解码 BMP 的一行像素 / Decode one BMP row into packed RGBA
 *
 * @param[in]     row 源行字节 / Source row bytes
 * @param[in]     width 行内像素数 / Number of pixels in the row
 * @param[in]     bpp 每像素位数 / Bits per pixel
 * @param[in]     palette 调色板（低 bpp 使用）/ Palette, used for low bit depths
 * @param[in]     palette_entries 调色板条目数 / Palette entry count
 * @param[in]     rmask 红通道掩码 / Red channel mask
 * @param[in]     gmask 绿通道掩码 / Green channel mask
 * @param[in]     bmask 蓝通道掩码 / Blue channel mask
 * @param[in]     amask alpha 通道掩码（0 表示无）/ Alpha channel mask, 0 when absent
 * @param[out]    dst 接收 `width` 个打包像素 / Receives `width` packed pixels
 *
 * @note 掩码缺失的 32bpp 中 alpha 为 0 视为填充而非真透明 / In a mask-less 32bpp image an alpha of 0 is treated as padding rather than real transparency
 *
 * @see decode_bmp
 */
static void bmp_decode_row(const uint8_t *row, int width, int bpp,
                           const uint8_t palette[256][4], int palette_entries, uint32_t rmask,
                           uint32_t gmask, uint32_t bmask, uint32_t amask, uint32_t *dst)
{
    int i = 0;
    for (i = 0; i < width; i++) {
        int idx = 0, pi = 0;
        uint32_t v = 0, a = 0;
        switch (bpp) {
        case 1:
            idx = (row[i >> 3] >> (7 - (i & 7))) & 1;
            pi = idx < palette_entries ? idx : 0;
            dst[i] = pack_rgba(palette[pi][0], palette[pi][1], palette[pi][2], HPE_CHANNEL_MAX);
            break;
        case 4:
            idx = (i & 1) ? (row[i >> 1] & 0x0F) : (row[i >> 1] >> 4);
            pi = idx < palette_entries ? idx : 0;
            dst[i] = pack_rgba(palette[pi][0], palette[pi][1], palette[pi][2], HPE_CHANNEL_MAX);
            break;
        case 8:
            idx = row[i];
            pi = idx < palette_entries ? idx : 0;
            dst[i] = pack_rgba(palette[pi][0], palette[pi][1], palette[pi][2], HPE_CHANNEL_MAX);
            break;
        case 16:
            v = (uint32_t)row[i * 2] | ((uint32_t)row[i * 2 + 1] << 8);
            dst[i] = pack_rgba(mask_extract(v, rmask), mask_extract(v, gmask),
                               mask_extract(v, bmask), HPE_CHANNEL_MAX);
            break;
        case 24:
            dst[i] = pack_rgba(row[i * 3 + 2], row[i * 3 + 1], row[i * 3], HPE_CHANNEL_MAX);
            break;
        default: /* 32 */
            v = (uint32_t)row[i * 4] | ((uint32_t)row[i * 4 + 1] << 8) |
                ((uint32_t)row[i * 4 + 2] << 16) | ((uint32_t)row[i * 4 + 3] << 24);
            a = amask ? mask_extract(v, amask) : HPE_CHANNEL_MAX;
            if (!amask && a == 0)
                a = HPE_CHANNEL_MAX;
            dst[i] = pack_rgba(mask_extract(v, rmask), mask_extract(v, gmask),
                               mask_extract(v, bmask), a);
            break;
        }
    }
}

/**
 * @brief 为未携带掩码的 16/32bpp 头补默认通道掩码 / Fill default channel masks for a
 *        mask-less 16/32bpp header
 *
 * @param[in,out] hdr 头信息，直接写入 rmask/gmask/bmask / Header, writes rmask/gmask/bmask in place
 *
 * @note 其它 bpp 或已带掩码的头原样不动 / Other bit depths or headers that already carry masks are left untouched
 *
 * @see decode_bmp
 */
static void bmp_default_masks(BmpHeader *hdr)
{
    if (hdr->have_masks)
        return;
    if (hdr->bpp == 16) {
        hdr->rmask = BMP_MASK_555_R;
        hdr->gmask = BMP_MASK_555_G;
        hdr->bmask = BMP_MASK_555_B;
    } else if (hdr->bpp == BMP_BPP_32) {
        hdr->rmask = 0x00FF0000u;
        hdr->gmask = 0x0000FF00u;
        hdr->bmask = 0x000000FFu;
    }
}

/**
 * @brief 校验行跨度与数据区并解码全部行 / Validate the row stride and data region, then decode every row
 *
 * @param[in]     br 已定位到调色板之后的读取器 / Reader positioned at the pixel data
 * @param[in]     hdr 头信息 / Header
 * @param[in]     palette 调色板 / Palette
 * @param[in]     palette_entries 调色板条目数 / Palette entry count
 * @param[out]    pixels 接收 width*height 个打包像素 / Receives width*height packed pixels
 *
 * @return 1 成功，0 尺寸溢出或越界 / 1 on success, 0 when the size overflows or runs past the buffer
 *
 * @see decode_bmp
 */
static int bmp_decode_pixels(const ByteReader *br, const BmpHeader *hdr,
                             const uint8_t palette[256][4], int palette_entries, uint32_t *pixels)
{
    size_t row_pad = ((((size_t)hdr->width * (size_t)hdr->bpp + 7u) / 8u) + 3u) & ~(size_t)3u;
    int y = 0;
    if (row_pad == 0)
        return 0;
    if ((size_t)hdr->height > ((size_t)-1) / row_pad)
        return 0;
    if (hdr->off_bits > br->len || row_pad * (size_t)hdr->height > br->len - hdr->off_bits)
        return 0;
    for (y = 0; y < hdr->height; y++) {
        size_t src_row =
            hdr->off_bits + (size_t)(hdr->top_down ? y : (hdr->height - 1 - y)) * row_pad;
        const uint8_t *row = br->data + src_row;
        uint32_t *dst = pixels + (size_t)y * (size_t)hdr->width;
        bmp_decode_row(row, (int)hdr->width, hdr->bpp, palette, palette_entries, hdr->rmask,
                       hdr->gmask, hdr->bmask, hdr->amask, dst);
    }
    return 1;
}

/**
 * @brief 解码 BMP 图像 / Decode a BMP image
 *
 * @param[in,out] br 已定位到文件头的读取器 / Reader positioned at the file start
 * @param[out]    out 接收解码结果 / Receives the decoded image
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 */
static int decode_bmp(ByteReader *br, HpeImage *out)
{
    BmpHeader hdr = {0};
    uint8_t palette[256][4] = {0};
    int palette_entries = 0;
    uint32_t *pixels = NULL;

    if (!bmp_parse_header(br, &hdr))
        return 0;
    if (hdr.bpp <= 8) {
        palette_entries = bmp_read_palette(br, hdr.bpp, hdr.dib_size, hdr.colors_used, palette);
        if (palette_entries < 0)
            return 0;
    }
    bmp_default_masks(&hdr);
    pixels = (uint32_t *)hpe_alloc((size_t)hdr.width * (size_t)hdr.height * sizeof(uint32_t));
    if (!pixels)
        return 0;
    if (!bmp_decode_pixels(br, &hdr, palette, palette_entries, pixels)) {
        hpe_free(pixels);
        return 0;
    }
    out->width = (int)hdr.width;
    out->height = hdr.height;
    out->pixels = pixels;
    out->owned = 1;
    out->format = HPE_IMG_BMP;
    out->frame_count = 1;
    return 1;
}

/* GIF (LZW)                                                           */

#define GIF_MAX_CODES 4096

/* The standard GIF LZW variant. Codes begin one bit wider than the minimum code
 * size; the two reserved codes reset the dictionary and end the stream. The
 * decoder emits the raw index stream — de-interlacing and palette lookup happen
 * afterwards. `suffix[i] + prefix[i]` reads entry `i` as "the string of
 * `prefix[i]` followed by byte `suffix[i]`"; `length[i]` caches the string
 * length so emission needs only one chain walk. */
typedef struct GifLzw {
    uint16_t prefix[GIF_MAX_CODES];
    uint8_t suffix[GIF_MAX_CODES];
    uint8_t first[GIF_MAX_CODES];
    uint16_t length[GIF_MAX_CODES];
    int next;
    int code_size;
    int min_code_size;
    int clear_code;
    int end_code;
} GifLzw;

/**
 * @brief 重置 GIF LZW 解码字典 / Reset the GIF LZW decode dictionary
 *
 * @param[in,out] lzw LZW 解码状态 / LZW decoder state
 * @param[in]     min_code_size 最小码字位数 / Minimum code size in bits
 *
 * @note 码字宽度从最小码长加一比特起步 / Codes begin one bit wider than the minimum code size
 */
static void gif_lzw_reset(GifLzw *lzw, int min_code_size)
{
    int i = 0, n = 1 << min_code_size;
    lzw->min_code_size = min_code_size;
    lzw->clear_code = n;
    lzw->end_code = n + 1;
    lzw->code_size = min_code_size + 1;
    lzw->next = n + 2;
    for (i = 0; i < n; i++) {
        lzw->prefix[i] = 0xFFFF;
        lzw->suffix[i] = (uint8_t)i;
        lzw->first[i] = (uint8_t)i;
        lzw->length[i] = 1;
    }
}

/* LSB-first code reader over the sub-block payload. */
typedef struct GifBits {
    const uint8_t *data;
    size_t len, pos;
    uint32_t bitbuf;
    int bitcnt;
} GifBits;

/**
 * @brief 按 LSB 优先读取一个码字 / Read one code, least-significant-bit first
 *
 * @param[in,out] gb 位读取状态 / Bit reader state
 * @param[in]     code_size 码字位数 / Code width in bits
 * @param[out]    out 接收读到的码字 / Receives the code read
 *
 * @return 读到返回 1，流结束返回 0 / 1 when a code was read, 0 at end of stream
 */
static int gif_bits(GifBits *gb, int code_size, uint32_t *out)
{
    while (gb->bitcnt < code_size && gb->pos < gb->len) {
        gb->bitbuf |= (uint32_t)gb->data[gb->pos++] << gb->bitcnt;
        gb->bitcnt += 8;
    }
    if (gb->bitcnt < code_size)
        return 0;
    *out = gb->bitbuf & ((1u << code_size) - 1u);
    gb->bitbuf >>= code_size;
    gb->bitcnt -= code_size;
    return 1;
}

/**
 * @brief 把字典条目展开到栈缓冲 / Expand a dictionary entry into the stack buffer
 *
 * @param[in]     lzw LZW 解码状态 / LZW decoder state
 * @param[in]     code 要展开的码字 / Code to expand
 * @param[out]    stack 接收展开后的字符串 / Receives the expanded bytes
 * @param[in]     cap 栈缓冲容量 / Stack buffer capacity
 *
 * @return 展开后的字符串长度 / The expanded string length
 */
static int gif_lzw_walk(const GifLzw *lzw, int code, uint8_t *stack, int cap)
{
    int i = 0, walk = code, n = lzw->length[code];
    for (i = n - 1; i >= 0 && i < cap; i--) {
        stack[i] = lzw->suffix[walk];
        walk = lzw->prefix[walk];
    }
    return n;
}

/**
 * @brief 把栈上的字节追加到输出 / Append the bytes on the stack to the output
 *
 * @param[out]    out 输出缓冲 / Output buffer
 * @param[in]     out_cap 输出缓冲容量 / Output capacity
 * @param[in]     written 已写入的字节数 / Bytes already written
 * @param[in]     stack 待输出的字节 / Bytes to emit
 * @param[in]     sp 待输出的字节数 / Number of bytes to emit
 *
 * @return 写入后的总字节数 / Total bytes written
 *
 * @note 超过 `out_cap` 的部分被丢弃而不越界写入 / Bytes past `out_cap` are dropped rather than written out of bounds
 */
static size_t gif_lzw_emit(uint8_t *out, size_t out_cap, size_t written, const uint8_t *stack,
                           int sp)
{
    int i = 0;
    for (i = 0; i < sp; i++) {
        if (written < out_cap)
            out[written++] = stack[i];
    }
    return written;
}

/**
 * @brief 向字典添加一条新条目 / Add a new dictionary entry
 *
 * @param[in,out] lzw LZW 解码状态 / LZW decoder state
 * @param[in]     prev 前一条目码字，<0 表示无 / Previous entry code, <0 when none
 * @param[in]     first_byte 新条目的首字节 / First byte of the new entry
 * @param[in]     sp 前一条目长度 / Length of the previous entry
 *
 * @note 表满或无法扩展时静默返回 / Returns silently when the table is full or cannot grow
 */
static void gif_lzw_add(GifLzw *lzw, int prev, int first_byte, int sp)
{
    if (prev < 0 || lzw->next >= GIF_MAX_CODES || sp <= 0)
        return;
    lzw->prefix[lzw->next] = (uint16_t)prev;
    lzw->suffix[lzw->next] = (uint8_t)first_byte;
    lzw->first[lzw->next] = lzw->first[prev];
    lzw->length[lzw->next] = (uint16_t)(lzw->length[prev] + 1);
    lzw->next++;
    if (lzw->next == (1 << lzw->code_size) && lzw->code_size < 12)
        lzw->code_size++;
}

/**
 * @brief 解码 GIF 的 LZW 压缩子块 / Decode a GIF LZW-compressed sub-block stream
 *
 * @param[in]     data 压缩字节 / Compressed bytes
 * @param[in]     len 压缩数据长度 / Compressed length
 * @param[in]     min_code_size 最小码字位数 / Minimum code size in bits
 * @param[out]    out 接收索引流 / Receives the index stream
 * @param[in]     out_cap 输出缓冲容量 / Output capacity
 *
 * @return 写入的字节数 / Number of bytes written
 *
 * @note 截断的流保留已解出的完整码字，与浏览器的容错行为一致 / A truncated stream keeps whatever complete codes were decoded, mirroring browser tolerance
 */
static size_t gif_lzw_decode(const uint8_t *data, size_t len, int min_code_size, uint8_t *out,
                             size_t out_cap)
{
    GifLzw lzw = {0};
    GifBits gb = {0};
    size_t written = 0;
    uint8_t stack[GIF_MAX_CODES + 2] = {0};
    int prev = -1, cap = (int)sizeof(stack);

    if (min_code_size < 2 || min_code_size > 8)
        return 0;
    gb.data = data;
    gb.len = len;
    gb.pos = 0;
    gb.bitbuf = 0;
    gb.bitcnt = 0;
    gif_lzw_reset(&lzw, min_code_size);

    for (;;) {
        uint32_t code = 0;
        int sp = 0, first_byte = 0;
        if (!gif_bits(&gb, lzw.code_size, &code))
            break;
        if ((int)code == lzw.clear_code) {
            gif_lzw_reset(&lzw, min_code_size);
            prev = -1;
            continue;
        }
        if ((int)code == lzw.end_code)
            break;
        if ((int)code < lzw.next) {
            /* the code names an existing entry: expand it into the stack */
            sp = gif_lzw_walk(&lzw, (int)code, stack, cap);
        } else {
            /* the KwKwK case: the code names the entry being defined right now,
             * i.e. the previous string followed by its own first byte */
            if (prev < 0)
                break;
            sp = gif_lzw_walk(&lzw, prev, stack, cap);
            if (sp >= cap)
                break;
            stack[sp++] = lzw.first[prev];
        }
        first_byte = stack[0];
        written = gif_lzw_emit(out, out_cap, written, stack, sp);
        gif_lzw_add(&lzw, prev, first_byte, sp);
        prev = (int)code;
    }
    return written;
}

/* GIF interlacing stores row r of the image in four passes: rows 0,8,16.. then
 * 4,12,20.. then 2,6,10.. then 1,3,5... The stored stream is contiguous, so
 * display row `row` lives at storage offset "rows in earlier passes + position
 * within its own pass". This is the inverse of walking the passes in order; the
 * obvious-looking forward walk gets the first row of each pass right and every
 * row after it wrong. */
static const int k_gif_il_start[4] = {0, 4, 2, 1};
static const int k_gif_il_step[4] = {8, 8, 4, 2};

/**
 * @brief 统计交错某一趟的行数 / Count the rows in one interlaced pass
 *
 * @param[in]     height 图像高度 / Image height
 * @param[in]     pass 趟序号 0~3 / Pass index 0..3
 *
 * @return 该趟的行数 / Number of rows in that pass
 */
static int gif_il_count(int height, int pass)
{
    int start = k_gif_il_start[pass], step = k_gif_il_step[pass];
    int count = (height - start + step - 1) / step;
    return count > 0 ? count : 0;
}

/**
 * @brief 把显示行映射到交错存储行 / Map a display row to its interlaced storage row
 *
 * @param[in]     row 显示行号 / Display row index
 * @param[in]     height 图像高度 / Image height
 *
 * @return 对应的存储行号；越界时原样返回 / The storage row index, or the input unchanged when out of range
 */
static int gif_interlaced_row(int row, int height)
{
    int p = 0, offset = 0;
    if (row < 0 || row >= height)
        return row;
    for (p = 0; p < 4; p++) {
        int start = k_gif_il_start[p], step = k_gif_il_step[p];
        int count = gif_il_count(height, p);
        if (row >= start && ((row - start) % step) == 0) {
            int within = (row - start) / step;
            if (within < count)
                return offset + within;
        }
        offset += count;
    }
    return row;
}

/* Logical-screen header plus the global colour table, shared by every frame. */
typedef struct GifState {
    uint32_t width, height;
    int has_gct, gct_entries, bg_index;
    uint8_t gct[256][4];
} GifState;

/**
 * @brief 读取 GIF 逻辑屏幕头与全局色表 / Read the GIF logical-screen header and global colour table
 *
 * @param[in,out] br 已定位到文件头的读取器 / Reader positioned at the file start
 * @param[out]    st 接收解析结果 / Receives the parsed state
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 *
 * @note 只接受 GIF87a / GIF89a 签名 / Only the GIF87a and GIF89a signatures are accepted
 */
static int gif_read_header(ByteReader *br, GifState *st)
{
    char sig[6] = {0};
    int packed = 0, gct_size = 0, i = 0;
    br->pos = 0;
    if (!br_bytes(br, sig, 6))
        return 0;
    if (memcmp(sig, "GIF87a", 6) != 0 && memcmp(sig, "GIF89a", 6) != 0)
        return 0;
    st->width = br_u16le(br);
    st->height = br_u16le(br);
    packed = br_u8(br);
    st->bg_index = br_u8(br);
    (void)br_u8(br); /* pixel aspect ratio */
    if (br->error || st->width == 0 || st->height == 0 || st->width > HPE_IMAGE_DIM_CAP || st->height > HPE_IMAGE_DIM_CAP)
        return 0;
    st->has_gct = (packed & 0x80) != 0;
    gct_size = packed & 0x07;
    st->gct_entries = 0;
    if (st->has_gct) {
        st->gct_entries = 1 << (gct_size + 1);
        for (i = 0; i < st->gct_entries; i++) {
            st->gct[i][0] = (uint8_t)br_u8(br);
            st->gct[i][1] = (uint8_t)br_u8(br);
            st->gct[i][2] = (uint8_t)br_u8(br);
            st->gct[i][3] = HPE_CHANNEL_MAX;
        }
        if (br->error)
            return 0;
    }
    return 1;
}

/**
 * @brief 用背景色填充画布 / Fill the canvas with the background colour
 *
 * @param[out]    canvas RGBA 画布 / RGBA canvas
 * @param[in]     width 画布宽度 / Canvas width
 * @param[in]     height 画布高度 / Canvas height
 * @param[in]     st 已解析的 GIF 状态 / Parsed GIF state
 *
 * @note 背景色像素的 alpha 置 0（视为全透明）/ Background pixels are written with alpha 0, i.e. fully transparent
 */
static void gif_fill_background(uint8_t *canvas, uint32_t width, uint32_t height,
                                const GifState *st)
{
    uint8_t cr = 0, cg = 0, cb = 0;
    uint32_t i = 0, n = width * height;
    if (st->has_gct && st->bg_index >= 0 && st->bg_index < st->gct_entries) {
        cr = st->gct[st->bg_index][0];
        cg = st->gct[st->bg_index][1];
        cb = st->gct[st->bg_index][2];
    }
    for (i = 0; i < n; i++) {
        canvas[i * 4 + 0] = cr;
        canvas[i * 4 + 1] = cg;
        canvas[i * 4 + 2] = cb;
        canvas[i * 4 + 3] = 0;
    }
}

/**
 * @brief 消费一个 GIF 扩展块 / Consume one GIF extension block
 *
 * @param[in,out] br 字节读取器 / Byte reader
 *
 * @note 图形控制扩展为定长且自带终止符，须单独解析而非按通用子块遍历 / The graphic-control extension is fixed-length with its own terminator and is parsed specially rather than by the generic sub-block walk
 */
static void gif_handle_extension(ByteReader *br)
{
    int label = br_u8(br);
    if (label == GIF_LABEL_GRAPHIC_CTL) {
        int bs = br_u8(br);
        if (bs >= 4) {
            (void)br_u8(br);    /* flags */
            (void)br_u16le(br); /* delay */
            (void)br_u8(br);    /* transparent index */
            if (bs > 4)
                br_skip(br, (size_t)(bs - 4));
        } else if (bs > 0) {
            br_skip(br, (size_t)bs);
        }
        (void)br_u8(br); /* block terminator */
        return;
    }
    for (;;) {
        int sz = br_u8(br);
        if (br->error || sz == 0)
            break;
        if (!br_skip(br, (size_t)sz))
            break;
    }
}

/**
 * @brief 把所有子块读入连续缓冲 / Read all sub-blocks into one contiguous buffer
 *
 * @param[in,out] br 字节读取器 / Byte reader
 * @param[out]    out_len 接收总长度 / Receives the total length
 *
 * @return 堆分配的缓冲，无数据或失败返回 NULL / A heap buffer, or NULL when empty or on failure
 *
 * @note 调用方负责释放返回的缓冲 / The caller owns the returned buffer
 */
static uint8_t *gif_read_subblocks(ByteReader *br, size_t *out_len)
{
    uint8_t *data = NULL;
    size_t data_cap = 0, data_len = 0;
    for (;;) {
        int sz = br_u8(br);
        if (br->error || sz == 0)
            break;
        if (!br_need(br, (size_t)sz))
            break;
        if (data_len + (size_t)sz > data_cap) {
            size_t ncap = data_cap ? data_cap : GIF_SUBBLOCK_INIT;
            uint8_t *nb = NULL;
            while (ncap < data_len + (size_t)sz)
                ncap *= 2;
            nb = (uint8_t *)hpe_realloc(data, ncap);
            if (!nb)
                break;
            data = nb;
            data_cap = ncap;
        }
        memcpy(data + data_len, br->data + br->pos, (size_t)sz);
        br->pos += (size_t)sz;
        data_len += (size_t)sz;
    }
    *out_len = data_len;
    return data;
}

/**
 * @brief 把索引流经调色板上色到画布 / Paint an index stream onto the canvas through the palette
 *
 * @param[in,out] canvas RGBA 画布 / RGBA canvas
 * @param[in]     width 画布行宽 / Canvas row width
 * @param[in]     ix 子图左列 / Sub-image left column
 * @param[in]     iy 子图上行 / Sub-image top row
 * @param[in]     iw 子图宽度 / Sub-image width
 * @param[in]     ih 子图高度 / Sub-image height
 * @param[in]     indices 索引流 / Index stream
 * @param[in]     interlaced 非零表示交错存储 / Nonzero when interlaced
 * @param[in]     palette_entries 调色板条目数 / Palette entry count
 *
 * @note 越界的索引按 0 处理；交错在写入时被还原 / Out-of-range indices fall back to 0 and interlacing is undone while writing
 */
static void gif_paint_indices(uint8_t *canvas, uint32_t width, uint32_t ix, uint32_t iy,
                              uint32_t iw, uint32_t ih, const uint8_t *indices, int interlaced,
                              const uint8_t palette[256][4], int palette_entries)
{
    uint32_t r = 0, col = 0;
    for (r = 0; r < ih; r++) {
        int src_row = interlaced ? gif_interlaced_row((int)r, (int)ih) : (int)r;
        for (col = 0; col < iw; col++) {
            uint32_t dx = ix + col, dy = iy + r;
            int idx = indices[(size_t)src_row * iw + col];
            if (idx < 0 || idx >= palette_entries)
                idx = 0;
            canvas[((size_t)dy * width + dx) * 4 + 0] = palette[idx][0];
            canvas[((size_t)dy * width + dx) * 4 + 1] = palette[idx][1];
            canvas[((size_t)dy * width + dx) * 4 + 2] = palette[idx][2];
            canvas[((size_t)dy * width + dx) * 4 + 3] = HPE_CHANNEL_MAX;
        }
    }
}

/**
 * @brief 解码一个图像描述符并绘制到画布 / Decode one image descriptor and paint it onto the canvas
 *
 * @param[in,out] br 已定位到 0x2C 的读取器 / Reader positioned at the 0x2C byte
 * @param[in]     st 已解析的 GIF 状态 / Parsed GIF state
 * @param[out]    canvas RGBA 画布 / RGBA canvas
 *
 * @return 绘制成功返回 1，块非法返回 0 / 1 when a frame was painted, 0 when the block is malformed
 */
static int gif_render_frame(ByteReader *br, const GifState *st, uint8_t *canvas)
{
    uint32_t ix = br_u16le(br), iy = br_u16le(br), iw = br_u16le(br), ih = br_u16le(br);
    int ipacked = br_u8(br);
    int has_lct = (ipacked & GIF_PACKED_LCT) != 0;
    int interlaced = (ipacked & GIF_PACKED_INTERLACE) != 0;
    int palette_entries = 0, min_code_size = 0, i = 0;
    uint8_t palette[256][4] = {0};
    uint8_t *data = NULL, *indices = NULL;
    size_t data_len = 0;

    if (br->error)
        return 0;
    if (iw == 0 || ih == 0 || ix + iw > st->width || iy + ih > st->height)
        return 0;
    if (has_lct) {
        palette_entries = 1 << ((ipacked & 0x07) + 1);
        for (i = 0; i < palette_entries; i++) {
            palette[i][0] = (uint8_t)br_u8(br);
            palette[i][1] = (uint8_t)br_u8(br);
            palette[i][2] = (uint8_t)br_u8(br);
            palette[i][3] = HPE_CHANNEL_MAX;
        }
    } else {
        memcpy(palette, st->gct, sizeof(palette));
        palette_entries = st->gct_entries;
    }
    if (br->error)
        return 0;
    min_code_size = br_u8(br);
    data = gif_read_subblocks(br, &data_len);
    if (!data)
        return 0;
    indices = (uint8_t *)hpe_alloc((size_t)iw * ih);
    if (!indices) {
        hpe_free(data);
        return 0;
    }
    memset(indices, 0, (size_t)iw * ih);
    gif_lzw_decode(data, data_len, min_code_size, indices, (size_t)iw * ih);
    hpe_free(data);
    gif_paint_indices(canvas, st->width, ix, iy, iw, ih, indices, interlaced, palette,
                      palette_entries);
    hpe_free(indices);
    return 1;
}

/**
 * @brief 扫描块直到绘制第 0 帧或流结束 / Scan blocks until frame 0 is painted or the stream ends
 *
 * @param[in,out] br 字节读取器 / Byte reader
 * @param[in]     st 已解析的 GIF 状态 / Parsed GIF state
 * @param[out]    canvas RGBA 画布 / RGBA canvas
 *
 * @return 产生了一帧返回 1，否则 0 / 1 when a frame was produced, otherwise 0
 *
 * @note 扩展块被跳过，只渲染第一个图像描述符 / Extensions are skipped and only the first image descriptor is rendered
 */
static int gif_scan_blocks(ByteReader *br, const GifState *st, uint8_t *canvas)
{
    for (;;) {
        int block = br_u8(br);
        if (br->error)
            break;
        if (block == GIF_BLOCK_TRAILER) /* trailer */
            break;
        if (block == GIF_BLOCK_EXT) { /* extension */
            gif_handle_extension(br);
            if (br->error)
                break;
            continue;
        }
        if (block != GIF_BLOCK_IMAGE)
            break; /* not an image descriptor */
        return gif_render_frame(br, st, canvas);
    }
    return 0;
}

/**
 * @brief 解码 GIF 图像 / Decode a GIF image
 *
 * @param[in,out] br 已定位到文件头的读取器 / Reader positioned at the file start
 * @param[out]    out 接收解码结果 / Receives the decoded image
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 *
 * @note 只解码第一帧；帧数上报以便区分动图与静态图 / Only frame 0 is decoded and the frame count is reported so callers can tell an animation from a still
 */
static int decode_gif(ByteReader *br, HpeImage *out)
{
    GifState st = {0};
    uint8_t *canvas = NULL;
    uint32_t *pixels = NULL;
    uint32_t i = 0, n = 0;

    if (!gif_read_header(br, &st))
        return 0;
    canvas = (uint8_t *)hpe_alloc((size_t)st.width * (size_t)st.height * 4);
    if (!canvas)
        return 0;
    gif_fill_background(canvas, st.width, st.height, &st);

    if (!gif_scan_blocks(br, &st, canvas)) {
        hpe_free(canvas);
        return 0;
    }
    n = st.width * st.height;
    pixels = (uint32_t *)hpe_alloc((size_t)n * sizeof(uint32_t));
    if (!pixels) {
        hpe_free(canvas);
        return 0;
    }
    for (i = 0; i < n; i++)
        pixels[i] =
            pack_rgba(canvas[i * 4], canvas[i * 4 + 1], canvas[i * 4 + 2], canvas[i * 4 + 3]);
    hpe_free(canvas);

    out->width = (int)st.width;
    out->height = (int)st.height;
    out->pixels = pixels;
    out->owned = 1;
    out->format = HPE_IMG_GIF;
    out->frame_count = 1;
    return 1;
}

/* PNG (inflate + unfilter + optional Adam7)                           */


typedef struct HuffTable {
    uint16_t count[16];   /* how many codes of each length exist */
    uint16_t symbol[288]; /* symbols ordered by (length, symbol value) */
} HuffTable;

/**
 * @brief 由码长表构建规范 Huffman 表 / Build a canonical Huffman table from code lengths
 *
 * @param[out]    t 接收构建出的表 / Receives the built table
 * @param[in]     lengths 每个符号的码长 / Code length of each symbol
 * @param[in]     n 符号个数 / Number of symbols
 *
 * @return 成功返回 1；全零或过订阅返回 0 / 1 on success, 0 when all-zero or over-subscribed
 */
static int huff_build(HuffTable *t, const uint8_t *lengths, int n)
{
    int i = 0, left = 0;
    uint16_t offs[16] = {0};
    memset(t->count, 0, sizeof(t->count));
    for (i = 0; i < n; i++)
        t->count[lengths[i]]++;
    if (t->count[0] == n)
        return 0; /* no codes at all */
    /* reject over-subscribed sets */
    left = 1;
    for (i = 1; i < 16; i++) {
        left <<= 1;
        left -= t->count[i];
        if (left < 0)
            return 0;
    }
    offs[1] = 0;
    for (i = 1; i < 15; i++)
        offs[i + 1] = (uint16_t)(offs[i] + t->count[i]);
    for (i = 0; i < n; i++) {
        if (lengths[i])
            t->symbol[offs[lengths[i]]++] = (uint16_t)i;
    }
    return 1;
}

typedef struct InflateState {
    ByteReader *br;
    uint32_t bitbuf;
    int bitcnt;
    int error;
} InflateState;

/**
 * @brief 从 deflate 流读取若干比特 / Read some bits from the deflate stream
 *
 * @param[in,out] s inflate 状态 / Inflate state
 * @param[in]     need 需要的比特数 / Number of bits required
 *
 * @return 读到的比特值 / The bits read
 */
static int inf_bits(InflateState *s, int need)
{
    int v = 0;
    while (s->bitcnt < need) {
        int b = br_u8(s->br);
        if (s->br->error) {
            s->error = 1;
            return 0;
        }
        s->bitbuf |= (uint32_t)b << s->bitcnt;
        s->bitcnt += 8;
    }
    v = (int)(s->bitbuf & ((1u << need) - 1u));
    s->bitbuf >>= need;
    s->bitcnt -= need;
    return v;
}

/**
 * @brief 按规范 Huffman 表解码一个符号 / Decode one symbol with a canonical Huffman table
 *
 * @param[in,out] s inflate 状态 / Inflate state
 * @param[in]     t 码表 / The code table
 *
 * @return 解出的符号，失败返回 -1 / The decoded symbol, or -1 on failure
 */
static int inf_decode(InflateState *s, const HuffTable *t)
{
    int code = 0, first = 0, index = 0, len = 0;
    for (len = 1; len < 16; len++) {
        int b = inf_bits(s, 1);
        int count = 0;
        if (s->error)
            return -1;
        code |= b;
        count = t->count[len];
        if (code - first < count)
            return t->symbol[index + (code - first)];
        index += count;
        first = (first + count) << 1;
        code <<= 1;
    }
    return -1;
}

/* Output buffer that grows on demand; the length is always tracked exactly so
 * truncated input yields a short (not corrupt) result. */
typedef struct OutBuf {
    uint8_t *data;
    size_t len;
    size_t cap;
    int oom;
} OutBuf;

/**
 * @brief 向输出缓冲追加一个字节 / Append one byte to the output buffer
 *
 * @param[in,out] o 输出缓冲 / Output buffer
 * @param[in]     b 要追加的字节 / Byte to append
 *
 * @return 成功返回 1，分配失败返回 0 / 1 on success, 0 on allocation failure
 */
static int outbuf_put(OutBuf *o, uint8_t b)
{
    if (o->len >= o->cap) {
        size_t ncap = o->cap ? o->cap * 2 : DEFLATE_OUTBUF_INIT;
        uint8_t *nb = (uint8_t *)hpe_realloc(o->data, ncap);
        if (!nb) {
            o->oom = 1;
            return 0;
        }
        o->data = nb;
        o->cap = ncap;
    }
    o->data[o->len++] = b;
    return 1;
}

/**
 * @brief 向输出缓冲追加 n 个字节 / Append n bytes to the output buffer
 *
 * @param[in,out] o 输出缓冲 / Output buffer
 * @param[in]     src 源字节 / Source bytes
 * @param[in]     n 追加的字节数 / Number of bytes to append
 *
 * @return 全部成功返回 1，否则 0 / 1 when every byte was appended, otherwise 0
 */
static int outbuf_putn(OutBuf *o, const uint8_t *src, size_t n)
{
    size_t i = 0;
    for (i = 0; i < n; i++) {
        if (!outbuf_put(o, src[i]))
            return 0;
    }
    return 1;
}

static const uint16_t k_len_base[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,
                                        23, 27, 31, 35, 43, 51, 59, 67,  83,  99,  115, 131, 163,
                                        195, 227, 258};
static const uint8_t k_len_extra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                        2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
static const uint16_t k_dist_base[30] = {1,    2,    3,    4,    5,     7,     9,     13,
                                         17,   25,   33,   49,   65,    97,    129,   193,
                                         257,  385,  513,  769,  1025,  1537,  2049,  3073,
                                         4097, 6145, 8193, 12289, 16385, 24577};
static const uint8_t k_dist_extra[30] = {0, 0, 0,  0,  1,  1,  2,  2,  3,  3,  4,  4,  5,  5,  6,
                                         6, 7, 7,  8,  8,  9,  9,  10, 10, 11, 11, 12, 12, 13, 13};

/**
 * @brief 复制一次 LZ77 匹配 / Copy one LZ77 match from the emitted history
 *
 * @param[in,out] s inflate 状态 / Inflate state
 * @param[in,out] o 输出缓冲 / Output buffer
 * @param[in]     lsym 长度符号下标（0 基）/ Length symbol index, zero based
 * @param[in]     dist 距离码表 / The distance code table
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 *
 * @note 输出缓冲增长时 `o->data` 可能移动，因此逐字节重新读取源 / `o->data` may move as the buffer grows, so the source byte is re-read each iteration
 */
static int inf_copy_match(InflateState *s, OutBuf *o, int lsym, const HuffTable *dist)
{
    int length = 0, dsym = 0, distval = 0, i = 0;
    size_t from = 0;
    if (lsym >= DEFLATE_LEN_SYMS) {
        s->error = 1;
        return 0;
    }
    length = k_len_base[lsym];
    if (k_len_extra[lsym]) {
        int e = inf_bits(s, k_len_extra[lsym]);
        if (s->error)
            return 0;
        length += e;
    }
    dsym = inf_decode(s, dist);
    if (dsym < 0 || dsym >= DEFLATE_DIST_SYMS) {
        s->error = 1;
        return 0;
    }
    distval = k_dist_base[dsym];
    if (k_dist_extra[dsym]) {
        int e = inf_bits(s, k_dist_extra[dsym]);
        if (s->error)
            return 0;
        distval += e;
    }
    if ((size_t)distval > o->len) {
        s->error = 1;
        return 0;
    }
    from = o->len - (size_t)distval;
    for (i = 0; i < length; i++) {
        uint8_t b = o->data[from + (size_t)i];
        if (!outbuf_put(o, b))
            return 0;
    }
    return 1;
}

/**
 * @brief 解码字面量/长度与距离编码的数据 / Decode literal/length and distance coded data
 *
 * @param[in,out] s inflate 状态 / Inflate state
 * @param[in,out] o 输出缓冲 / Output buffer
 * @param[in]     lit 字面量/长度码表 / The literal/length code table
 * @param[in]     dist 距离码表 / The distance code table
 *
 * @return 遇到块结束返回 1，失败返回 0 / 1 at end-of-block, 0 on failure
 */
static int inf_codes(InflateState *s, OutBuf *o, const HuffTable *lit, const HuffTable *dist)
{
    for (;;) {
        int sym = inf_decode(s, lit);
        if (sym < 0) {
            s->error = 1;
            return 0;
        }
        if (sym < DEFLATE_END_OF_BLOCK) {
            if (!outbuf_put(o, (uint8_t)sym))
                return 0;
        } else if (sym == DEFLATE_END_OF_BLOCK) {
            return 1;
        } else if (!inf_copy_match(s, o, sym - DEFLATE_LEN_SYM_BASE, dist)) {
            return 0;
        }
    }
}

/**
 * @brief 解码固定 Huffman 块 / Decode a fixed-Huffman block
 *
 * @param[in,out] s inflate 状态 / Inflate state
 * @param[in,out] o 输出缓冲 / Output buffer
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 */
static int inf_fixed(InflateState *s, OutBuf *o)
{
    HuffTable lit = {0}, dist = {0};
    uint8_t ll[288] = {0}, dl[30] = {0};
    int i = 0;
    for (i = 0; i < DEFLATE_FIXED_LIT_END; i++)
        ll[i] = 8;
    for (; i < DEFLATE_END_OF_BLOCK; i++)
        ll[i] = 9;
    for (; i < DEFLATE_FIXED_LIT_MID; i++)
        ll[i] = 7;
    for (; i < DEFLATE_LITLEN_SYMS; i++)
        ll[i] = 8;
    for (i = 0; i < DEFLATE_DIST_SYMS; i++)
        dl[i] = 5;
    if (!huff_build(&lit, ll, DEFLATE_LITLEN_SYMS) || !huff_build(&dist, dl, DEFLATE_DIST_SYMS)) {
        s->error = 1;
        return 0;
    }
    return inf_codes(s, o, &lit, &dist);
}

/**
 * @brief 构建码长 Huffman 表 / Build the code-length Huffman table
 *
 * @param[in,out] s inflate 状态 / Inflate state
 * @param[out]    cl 接收码长码表 / Receives the code-length table
 * @param[in]     hclen 实际编码的码长数 / Number of code lengths coded
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 *
 * @note 码长按固定的乱序表到达 / The code lengths arrive in a fixed permuted order
 */
static int inf_read_clen(InflateState *s, HuffTable *cl, int hclen)
{
    static const uint16_t order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14,
                                       1, 15};
    uint8_t clen[19] = {0};
    int i = 0;
    memset(clen, 0, sizeof(clen));
    for (i = 0; i < hclen; i++) {
        int v = inf_bits(s, 3);
        if (s->error)
            return 0;
        clen[order[i]] = (uint8_t)v;
    }
    if (!huff_build(cl, clen, DEFLATE_CL_LEN)) {
        s->error = 1;
        return 0;
    }
    return 1;
}

/**
 * @brief 展开一个重复符号 16/17/18 / Expand one repeat symbol, 16, 17 or 18
 *
 * @param[in,out] s inflate 状态 / Inflate state
 * @param[in]     sym 重复符号 / The repeat symbol
 * @param[in,out] lens 码长数组 / The code-length array
 * @param[in,out] np 当前写入位置 / Current write position
 * @param[in]     limit 上限位置 / Upper bound
 *
 * @return 未越界返回 1，越界返回 0 / 1 when within the bound, 0 when past it
 */
static int inf_apply_repeat(InflateState *s, int sym, uint8_t *lens, int *np, int limit)
{
    int repeat = 0, value = 0;
    if (sym == DEFLATE_CL_REPEAT_PREV) {
        if (*np == 0) {
            s->error = 1;
            return 0;
        }
        value = lens[*np - 1];
        repeat = 3 + inf_bits(s, 2);
    } else if (sym == DEFLATE_CL_REPEAT_ZERO) {
        repeat = 3 + inf_bits(s, 3);
    } else {
        repeat = 11 + inf_bits(s, 7);
    }
    if (s->error)
        return 0;
    while (repeat-- > 0 && *np < limit)
        lens[(*np)++] = (uint8_t)value;
    return 1;
}

/**
 * @brief 读取并构建字面量/长度与距离码表 / Read and build the literal/length and distance tables
 *
 * @param[in,out] s inflate 状态 / Inflate state
 * @param[in]     cl 码长码表 / The code-length table
 * @param[out]    lens 接收码长 / Receives the code lengths
 * @param[in]     hlit 字面量/长度码数 / Literal/length code count
 * @param[in]     hdist 距离码数 / Distance code count
 * @param[out]    lit 接收字面量/长度码表 / Receives the literal/length table
 * @param[out]    dist 接收距离码表 / Receives the distance table
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 */
static int inf_read_lens(InflateState *s, const HuffTable *cl, uint8_t *lens, int hlit, int hdist,
                         HuffTable *lit, HuffTable *dist)
{
    int n = 0;
    memset(lens, 0, DEFLATE_LENS_MAX);
    while (n < hlit + hdist) {
        int sym = inf_decode(s, cl);
        if (sym < 0) {
            s->error = 1;
            return 0;
        }
        if (sym < 16)
            lens[n++] = (uint8_t)sym;
        else if (!inf_apply_repeat(s, sym, lens, &n, hlit + hdist))
            return 0;
    }
    if (!huff_build(lit, lens, hlit) || !huff_build(dist, lens + hlit, hdist)) {
        s->error = 1;
        return 0;
    }
    return 1;
}

/**
 * @brief 解码动态 Huffman 块 / Decode a dynamic-Huffman block
 *
 * @param[in,out] s inflate 状态 / Inflate state
 * @param[in,out] o 输出缓冲 / Output buffer
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 */
static int inf_dynamic(InflateState *s, OutBuf *o)
{
    uint8_t lens[320] = {0};
    HuffTable cl = {0}, lit = {0}, dist = {0};
    int hlit = 0, hdist = 0, hclen = 0;

    hlit = inf_bits(s, 5);
    hdist = inf_bits(s, 5);
    hclen = inf_bits(s, 4);
    if (s->error)
        return 0;
    hlit += DEFLATE_LEN_SYM_BASE;
    hdist += 1;
    hclen += 4;
    if (hlit > DEFLATE_LITLEN_SYMS || hdist > DEFLATE_DIST_SYMS) {
        s->error = 1;
        return 0;
    }
    if (!inf_read_clen(s, &cl, hclen))
        return 0;
    if (!inf_read_lens(s, &cl, lens, hlit, hdist, &lit, &dist))
        return 0;
    return inf_codes(s, o, &lit, &dist);
}

/**
 * @brief 解码未压缩存储块 / Decode a stored (uncompressed) block
 *
 * @param[in,out] s inflate 状态 / Inflate state
 * @param[in,out] o 输出缓冲 / Output buffer
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 *
 * @note 先丢弃残余比特使存储块按字节对齐；校验 LEN 与 NLEN 互补 / Discards partial bits so the block starts byte-aligned and verifies that LEN and NLEN complement
 */
static int inf_stored(InflateState *s, OutBuf *o)
{
    uint32_t len = 0, nlen = 0;
    /* discard the partial byte so the stored block starts byte-aligned */
    s->bitbuf = 0;
    s->bitcnt = 0;
    if (!br_need(s->br, 4))
        return 0;
    len = br_u16le(s->br);
    nlen = br_u16le(s->br);
    if (s->br->error || (len ^ 0xFFFFu) != nlen)
        return 0;
    if (!br_need(s->br, len))
        return 0;
    if (!outbuf_putn(o, s->br->data + s->br->pos, len))
        return 0;
    s->br->pos += len;
    return 1;
}

/**
 * @brief 按类型解码一个 deflate 块 / Decode one deflate block of the given type
 *
 * @param[in,out] s inflate 状态 / Inflate state
 * @param[in,out] o 输出缓冲 / Output buffer
 * @param[in]     type 块类型 0/1/2 / Block type 0, 1 or 2
 *
 * @return 成功返回 1；保留类型或失败返回 0 / 1 on success, 0 for a reserved type or a failure
 */
static int inf_one_block(InflateState *s, OutBuf *o, int type)
{
    if (type == 0)
        return inf_stored(s, o);
    if (type == 1)
        return inf_fixed(s, o);
    if (type == 2)
        return inf_dynamic(s, o);
    return 0;
}

/**
 * @brief 解压完整的 zlib 流 / Inflate a complete zlib stream
 *
 * @param[in]     data zlib 流字节 / zlib stream bytes
 * @param[in]     len 流长度 / Stream length
 * @param[in]     expected 预期输出大小提示，0 表示未知 / Expected output size hint, 0 when unknown
 * @param[out]    o 接收解压结果 / Receives the inflated output
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 *
 * @note `expected` 仅用于预分配输出缓冲；只支持 deflate 方法且拒绝预置字典 / `expected` is used only to pre-size the buffer; only the deflate method is accepted and a preset dictionary is rejected
 */
static int zlib_inflate(const uint8_t *data, size_t len, size_t expected, OutBuf *o)
{
    ByteReader br = {0};
    InflateState s = {0};
    int cmf = 0, flg = 0, final = 0;

    br_init(&br, data, len);
    cmf = br_u8(&br);
    flg = br_u8(&br);
    if (br.error)
        return 0;
    if ((cmf & 0x0F) != DEFLATE_ZLIB_CMF) /* only the deflate method is defined */
        return 0;
    if (((cmf << 8) | flg) % DEFLATE_ZLIB_FCHECK_MOD != 0)
        return 0;
    if (flg & DEFLATE_ZLIB_FDICT)
        return 0; /* preset dictionary: never used by PNG */
    /* the 4-byte Adler-32 checksum sits at the *end* of the stream, after the
     * deflate data, so the compressed payload starts right here */

    if (expected > 0) {
        o->data = (uint8_t *)hpe_alloc(expected);
        if (!o->data)
            return 0;
        o->cap = expected;
        o->len = 0;
    }

    memset(&s, 0, sizeof(s));
    s.br = &br;
    do {
        int type;
        final = inf_bits(&s, 1);
        if (s.error)
            return 0;
        type = inf_bits(&s, 2);
        if (s.error)
            return 0;
        if (!inf_one_block(&s, o, type))
            return 0;
    } while (!final);
    return s.error ? 0 : 1;
}
/* ---- PNG ---- */


/**
 * @brief Paeth 预测器 / The Paeth predictor
 *
 * @param[in]     a 左邻样本 / Sample to the left
 * @param[in]     b 上邻样本 / Sample above
 * @param[in]     c 左上邻样本 / Sample to the upper left
 *
 * @return 选中的预测样本 / The selected predictor sample
 */

static uint32_t paeth(int a, int b, int c)
{
    int p = a + b - c;
    int pa = p > a ? p - a : a - p;
    int pb = p > b ? p - b : b - p;
    int pc = p > c ? p - c : c - p;
    if (pa <= pb && pa <= pc)
        return (uint32_t)a;
    if (pb <= pc)
        return (uint32_t)b;
    return (uint32_t)c;
}

/**
 * @brief 还原一行扫描线的滤波 / Reverse one scanline's filter
 *
 * @param[in,out] cur 当前行，就地还原 / Current row, unfiltered in place
 * @param[in]     prev 已还原的上一行，首行为 NULL / The already-unfiltered previous row, NULL on the first row
 * @param[in]     rowbytes 行字节数 / Bytes per row
 * @param[in]     bpp 滤波步长（每像素字节数）/ Filter step, bytes per pixel
 * @param[in]     filter 滤波类型 0~4 / Filter type 0..4
 */
static void png_unfilter_row(uint8_t *cur, const uint8_t *prev, int rowbytes, int bpp, int filter)
{
    int i = 0;
    switch (filter) {
    case 0:
        break;
    case 1:
        for (i = bpp; i < rowbytes; i++)
            cur[i] = (uint8_t)(cur[i] + cur[i - bpp]);
        break;
    case 2:
        if (prev) {
            for (i = 0; i < rowbytes; i++)
                cur[i] = (uint8_t)(cur[i] + prev[i]);
        }
        break;
    case 3:
        for (i = 0; i < rowbytes; i++) {
            int a = (i >= bpp) ? cur[i - bpp] : 0;
            int b = prev ? prev[i] : 0;
            cur[i] = (uint8_t)(cur[i] + ((a + b) >> 1));
        }
        break;
    case 4:
        for (i = 0; i < rowbytes; i++) {
            int a = (i >= bpp) ? cur[i - bpp] : 0;
            int b = prev ? prev[i] : 0;
            int c = (prev && i >= bpp) ? prev[i - bpp] : 0;
            cur[i] = (uint8_t)(cur[i] + paeth(a, b, c));
        }
        break;
    default:
        break;
    }
}

/**
 * @brief 取出并缩放到 8 位的灰度样本 / Fetch a grayscale sample scaled to 8 bits
 *
 * @param[in]     src 扫描线字节 / Scanline bytes
 * @param[in]     x 像素下标 / Pixel index
 * @param[in]     bit_depth 位深 1/2/4/8/16 / Bit depth, 1, 2, 4, 8 or 16
 *
 * @return 0~255 的灰度值 / The grayscale value in 0..255
 */
static uint32_t png_gray_value(const uint8_t *src, int x, int bit_depth)
{
    if (bit_depth == 16)
        return src[x * 2];
    if (bit_depth == 8)
        return src[x];
    if (bit_depth == 4)
        return (uint32_t)(((src[x >> 1] >> ((x & 1) ? 0 : 4)) & 0x0F) * PNG_SCALE_4BIT);
    if (bit_depth == 2)
        return (uint32_t)(((src[x >> 2] >> (6 - 2 * (x & 3))) & 0x03) * PNG_SCALE_2BIT);
    return ((src[x >> 3] >> (7 - (x & 7))) & 0x01) ? HPE_CHANNEL_MAX : 0u;
}

/**
 * @brief 取出调色板索引 / Fetch a palette index
 *
 * @param[in]     src 扫描线字节 / Scanline bytes
 * @param[in]     x 像素下标 / Pixel index
 * @param[in]     bit_depth 位深 1/2/4/8 / Bit depth, 1, 2, 4 or 8
 *
 * @return 未缩放的调色板索引 / The unpacked palette index
 */
static int png_pal_index(const uint8_t *src, int x, int bit_depth)
{
    if (bit_depth == 8)
        return src[x];
    if (bit_depth == 4)
        return (src[x >> 1] >> ((x & 1) ? 0 : 4)) & 0x0F;
    if (bit_depth == 2)
        return (src[x >> 2] >> (6 - 2 * (x & 3))) & 0x03;
    return (src[x >> 3] >> (7 - (x & 7))) & 0x01;
}

/**
 * @brief 展开灰度扫描线为 RGBA / Expand a grayscale scanline to RGBA
 *
 * @param[in]     src 扫描线字节 / Scanline bytes
 * @param[in]     width 像素个数 / Number of pixels
 * @param[in]     bit_depth 位深 1/2/4/8/16 / Bit depth, 1, 2, 4, 8 or 16
 * @param[in]     trns_gray 透明灰度样本 / The transparent gray sample
 * @param[in]     have_trns_gray 非零表示存在 tRNS 灰度 / Nonzero when a tRNS gray value is present
 * @param[out]    dst 接收 RGBA 像素 / Receives RGBA pixels
 *
 * @note 命中透明样本的像素 alpha 置 0 / A pixel matching the transparent sample gets alpha 0
 */
static void png_expand_gray(const uint8_t *src, int width, int bit_depth, uint32_t trns_gray,
                            int have_trns_gray, uint32_t *dst)
{
    int x = 0;
    for (x = 0; x < width; x++) {
        uint32_t v = png_gray_value(src, x, bit_depth);
        uint32_t a = (have_trns_gray && v == trns_gray) ? 0u : HPE_CHANNEL_MAX;
        dst[x] = pack_rgba(v, v, v, a);
    }
}

/**
 * @brief 展开真彩扫描线为 RGBA / Expand a truecolour scanline to RGBA
 *
 * @param[in]     src 扫描线字节 / Scanline bytes
 * @param[in]     width 像素个数 / Number of pixels
 * @param[in]     bit_depth 位深 8/16 / Bit depth, 8 or 16
 * @param[in]     trns_rgb 透明 RGB 三元组（3 字节）/ The transparent RGB triple, 3 bytes
 * @param[in]     have_trns_rgb 非零表示存在 tRNS 真彩 / Nonzero when a tRNS truecolour value is present
 * @param[out]    dst 接收 RGBA 像素 / Receives RGBA pixels
 */
static void png_expand_truecolor(const uint8_t *src, int width, int bit_depth,
                                 const uint8_t *trns_rgb, int have_trns_rgb, uint32_t *dst)
{
    int x = 0;
    for (x = 0; x < width; x++) {
        uint32_t r = 0, g = 0, b = 0, a = HPE_CHANNEL_MAX;
        if (bit_depth == 16) {
            r = src[x * 6];
            g = src[x * 6 + 2];
            b = src[x * 6 + 4];
        } else {
            r = src[x * 3];
            g = src[x * 3 + 1];
            b = src[x * 3 + 2];
        }
        if (have_trns_rgb && r == trns_rgb[0] && g == trns_rgb[1] && b == trns_rgb[2])
            a = 0;
        dst[x] = pack_rgba(r, g, b, a);
    }
}

/**
 * @brief 展开调色板扫描线为 RGBA / Expand a palette scanline to RGBA
 *
 * @param[in]     src 扫描线字节 / Scanline bytes
 * @param[in]     width 像素个数 / Number of pixels
 * @param[in]     bit_depth 位深 1/2/4/8 / Bit depth, 1, 2, 4 or 8
 * @param[in]     palette 调色板 RGB 三元组 / Palette RGB triples
 * @param[in]     palette_entries 调色板条目数 / Palette entry count
 * @param[in]     alpha tRNS alpha 表，可为 NULL / The tRNS alpha table, may be NULL
 * @param[out]    dst 接收 RGBA 像素 / Receives RGBA pixels
 *
 * @note 越界索引按 0 处理；`alpha` 为 NULL 时全部不透明 / Out-of-range indices fall back to 0 and every pixel is opaque when `alpha` is NULL
 */
static void png_expand_palette(const uint8_t *src, int width, int bit_depth, const uint8_t *palette,
                               int palette_entries, const uint8_t *alpha, uint32_t *dst)
{
    int x = 0;
    for (x = 0; x < width; x++) {
        int idx = png_pal_index(src, x, bit_depth);
        if (idx >= palette_entries)
            idx = 0;
        dst[x] = pack_rgba(palette[idx * 3], palette[idx * 3 + 1], palette[idx * 3 + 2],
                           alpha ? alpha[idx] : HPE_CHANNEL_MAX);
    }
}

/**
 * @brief 展开灰度加 alpha 扫描线为 RGBA / Expand a grayscale plus alpha scanline to RGBA
 *
 * @param[in]     src 扫描线字节 / Scanline bytes
 * @param[in]     width 像素个数 / Number of pixels
 * @param[in]     bit_depth 位深 8/16 / Bit depth, 8 or 16
 * @param[out]    dst 接收 RGBA 像素 / Receives RGBA pixels
 */
static void png_expand_gray_alpha(const uint8_t *src, int width, int bit_depth, uint32_t *dst)
{
    int x = 0;
    for (x = 0; x < width; x++) {
        uint32_t v = 0, a = 0;
        if (bit_depth == 16) {
            v = src[x * 4];
            a = src[x * 4 + 2];
        } else {
            v = src[x * 2];
            a = src[x * 2 + 1];
        }
        dst[x] = pack_rgba(v, v, v, a);
    }
}

/**
 * @brief 展开真彩加 alpha 扫描线为 RGBA / Expand a truecolour plus alpha scanline to RGBA
 *
 * @param[in]     src 扫描线字节 / Scanline bytes
 * @param[in]     width 像素个数 / Number of pixels
 * @param[in]     bit_depth 位深 8/16 / Bit depth, 8 or 16
 * @param[out]    dst 接收 RGBA 像素 / Receives RGBA pixels
 */
static void png_expand_rgba(const uint8_t *src, int width, int bit_depth, uint32_t *dst)
{
    int x = 0;
    for (x = 0; x < width; x++) {
        uint32_t r = 0, g = 0, b = 0, a = 0;
        if (bit_depth == 16) {
            r = src[x * 8];
            g = src[x * 8 + 2];
            b = src[x * 8 + 4];
            a = src[x * 8 + 6];
        } else {
            r = src[x * 4];
            g = src[x * 4 + 1];
            b = src[x * 4 + 2];
            a = src[x * 4 + 3];
        }
        dst[x] = pack_rgba(r, g, b, a);
    }
}

/**
 * @brief 按颜色类型展开一行 RGBA / Expand one scanline to RGBA according to its colour type
 *
 * @param[in]     src 已还原滤波的扫描线字节 / Unfiltered scanline bytes
 * @param[in]     width 像素个数 / Number of pixels
 * @param[in]     color_type PNG 颜色类型 0/2/3/4/6 / PNG colour type, 0, 2, 3, 4 or 6
 * @param[in]     bit_depth 位深 1/2/4/8/16 / Bit depth, 1, 2, 4, 8 or 16
 * @param[in]     palette 调色板 RGB 三元组 / Palette RGB triples
 * @param[in]     palette_entries 调色板条目数 / Palette entry count
 * @param[in]     trns_gray 透明灰度样本 / The transparent gray sample
 * @param[in]     have_trns_gray 非零表示存在 tRNS 灰度 / Nonzero when a tRNS gray value is present
 * @param[in]     trns_rgb 透明 RGB 三元组 / The transparent RGB triple
 * @param[in]     have_trns_rgb 非零表示存在 tRNS 真彩 / Nonzero when a tRNS truecolour value is present
 * @param[in]     alpha tRNS alpha 表，可为 NULL / The tRNS alpha table, may be NULL
 * @param[out]    dst 接收 RGBA 像素 / Receives RGBA pixels
 *
 * @note 按颜色类型分派，覆盖所有合法的颜色类型与位深组合 / Dispatches on colour type and covers every legal colour-type and bit-depth combination
 */
static void png_expand_row(const uint8_t *src, int width, int color_type, int bit_depth,
                           const uint8_t *palette, int palette_entries, uint32_t trns_gray,
                           int have_trns_gray, const uint8_t *trns_rgb, int have_trns_rgb,
                           const uint8_t *alpha, uint32_t *dst)
{
    switch (color_type) {
    case 0: /* grayscale */
        png_expand_gray(src, width, bit_depth, trns_gray, have_trns_gray, dst);
        break;
    case 2: /* truecolour */
        png_expand_truecolor(src, width, bit_depth, trns_rgb, have_trns_rgb, dst);
        break;
    case 3: /* palette */
        png_expand_palette(src, width, bit_depth, palette, palette_entries, alpha, dst);
        break;
    case 4: /* grayscale + alpha */
        png_expand_gray_alpha(src, width, bit_depth, dst);
        break;
    default: /* 6: truecolour + alpha */
        png_expand_rgba(src, width, bit_depth, dst);
        break;
    }
}

/**
 * @brief 返回颜色类型的通道数 / Return the channel count of a colour type
 *
 * @param[in]     color_type PNG 颜色类型 0/2/3/4/6 / PNG colour type, 0, 2, 3, 4 or 6
 *
 * @return 通道数 1/2/3/4 / The channel count, 1, 2, 3 or 4
 */
static int png_channels(int color_type)
{
    switch (color_type) {
    case 0: return 1;
    case 2: return 3;
    case 3: return 1;
    case 4: return 2;
    default: return 4;
    }
}

/**
 * @brief 计算行滤波的步长 bpp / Compute the row-filter step `bpp`
 *
 * @param[in]     color_type PNG 颜色类型 / PNG colour type
 * @param[in]     bit_depth 位深 / Bit depth
 *
 * @return ceil(通道数 × 位深 / 8)，至少为 1 / ceil(channels * bit_depth / 8), at least 1
 *
 * @note 与 PNG 规范对 `bpp` 的定义一致 / Matches the specification's definition of `bpp`
 */
static int png_filter_bpp(int color_type, int bit_depth)
{
    int bits = png_channels(color_type) * bit_depth;
    return bits < 8 ? 1 : bits / 8;
}

/* Adam7 pass geometry: start offsets and step per pass, in x and y. */
static const int k_png_adam7_xs[7] = {0, 4, 0, 2, 0, 1, 0};
static const int k_png_adam7_ys[7] = {0, 0, 4, 0, 2, 0, 1};
static const int k_png_adam7_xd[7] = {8, 8, 4, 4, 2, 2, 1};
static const int k_png_adam7_yd[7] = {8, 8, 8, 4, 4, 2, 2};

/* Everything the chunk stream contributes: the IHDR fields, the palette, the
 * tRNS-derived transparency, and the concatenated IDAT payload. */
typedef struct PngInfo {
    uint32_t width, height;
    int bit_depth, color_type, interlace;
    uint8_t palette[256 * 3];
    int palette_entries;
    uint32_t trns_gray;
    int have_trns_gray;
    uint8_t trns_rgb[3];
    int have_trns_rgb;
    uint8_t *alpha;
    OutBuf idat;
    int seen_ihdr;
} PngInfo;

/**
 * @brief 解析 IHDR 块 / Parse an IHDR chunk
 *
 * @param[in,out] br 已定位到 IHDR 数据的读取器 / Reader positioned at the IHDR data
 * @param[out]    pi 接收图像头信息 / Receives the image header info
 *
 * @return 字段合法返回 1，否则 0 / 1 when the fields are valid, otherwise 0
 */
static int png_handle_ihdr(ByteReader *br, PngInfo *pi)
{
    pi->width = br_u32be(br);
    pi->height = br_u32be(br);
    pi->bit_depth = br_u8(br);
    pi->color_type = br_u8(br);
    (void)br_u8(br); /* compression method, always 0 */
    (void)br_u8(br); /* filter method, always 0 */
    pi->interlace = br_u8(br);
    pi->seen_ihdr = 1;
    if (br->error || pi->width == 0 || pi->height == 0 || pi->width > HPE_IMAGE_DIM_MAX ||
        pi->height > HPE_IMAGE_DIM_MAX)
        return 0;
    if (pi->interlace != 0 && pi->interlace != 1)
        return 0;
    if (!(pi->color_type == 0 || pi->color_type == 2 || pi->color_type == 3 ||
          pi->color_type == 4 || pi->color_type == 6))
        return 0;
    if (!(pi->bit_depth == 1 || pi->bit_depth == 2 || pi->bit_depth == 4 || pi->bit_depth == 8 ||
          pi->bit_depth == 16))
        return 0;
    if ((pi->color_type == 2 || pi->color_type == 4 || pi->color_type == 6) && pi->bit_depth < 8)
        return 0;
    return 1;
}

/**
 * @brief 解析 PLTE 块 / Parse a PLTE chunk
 *
 * @param[in,out] br 字节读取器 / Byte reader
 * @param[out]    pi 接收调色板 / Receives the palette
 * @param[in]     clen 块数据长度 / Chunk data length
 * @param[in]     chunk_start 块数据起始偏移 / Offset of the chunk data
 *
 * @return 固定返回 1 / Always returns 1
 *
 * @note 最多读取 256 个条目 / Reads at most 256 entries
 */
static int png_handle_plte(ByteReader *br, PngInfo *pi, uint32_t clen, size_t chunk_start)
{
    uint32_t n = clen / 3;
    if (n > HPE_IMAGE_PALETTE_MAX)
        n = HPE_IMAGE_PALETTE_MAX;
    pi->palette_entries = (int)n;
    memcpy(pi->palette, br->data + chunk_start, (size_t)n * 3);
    return 1;
}

/**
 * @brief 解析 tRNS 块 / Parse a tRNS chunk
 *
 * @param[in,out] br 字节读取器 / Byte reader
 * @param[out]    pi 接收透明度信息 / Receives the transparency info
 * @param[in]     clen 块数据长度 / Chunk data length
 * @param[in]     chunk_start 块数据起始偏移 / Offset of the chunk data
 *
 * @return 成功返回 1，分配失败返回 0 / 1 on success, 0 on allocation failure
 *
 * @note 调色板、灰度与真彩各用不同的样本宽度，只回读 8 位样本 / Palette, grayscale and truecolour use different sample widths; only the 8-bit sample is read back
 */
static int png_handle_trns(ByteReader *br, PngInfo *pi, uint32_t clen, size_t chunk_start)
{
    if (pi->color_type == 3) {
        uint32_t n = clen, i = 0;
        if (n > HPE_IMAGE_PALETTE_MAX)
            n = HPE_IMAGE_PALETTE_MAX;
        pi->alpha = (uint8_t *)hpe_alloc(HPE_IMAGE_PALETTE_MAX);
        if (!pi->alpha)
            return 0;
        memset(pi->alpha, HPE_CHANNEL_MAX, HPE_IMAGE_PALETTE_MAX);
        for (i = 0; i < n; i++)
            pi->alpha[i] = br->data[chunk_start + i];
    } else if (pi->color_type == 0 && clen >= 2) {
        pi->trns_gray = br->data[chunk_start + 1]; /* the 8-bit sample */
        pi->have_trns_gray = 1;
    } else if (pi->color_type == 2 && clen >= 6) {
        pi->trns_rgb[0] = br->data[chunk_start + 1];
        pi->trns_rgb[1] = br->data[chunk_start + 3];
        pi->trns_rgb[2] = br->data[chunk_start + 5];
        pi->have_trns_rgb = 1;
    }
    return 1;
}

/**
 * @brief 遍历块流收集头部、调色板与 IDAT / Walk the chunk stream, gathering the header, palette and IDAT data
 *
 * @param[in,out] br 已定位到签名之后的读取器 / Reader positioned just past the signature
 * @param[out]    pi 接收累积的块信息 / Receives the accumulated chunk info
 *
 * @return 到达 IEND 返回 1，流非法返回 0 / 1 once IEND is reached, 0 on a bad stream
 *
 * @note 不校验块的 CRC / Chunk CRCs are not verified
 */
static int png_read_chunks(ByteReader *br, PngInfo *pi)
{
    br->pos = 8; /* skip the signature, already validated by the sniffer */
    for (;;) {
        uint32_t clen = br_u32be(br);
        char type[5] = {0};
        size_t chunk_start = 0;
        int ok = 1;
        if (br->error)
            return 0;
        if (!br_bytes(br, type, 4) || !br_need(br, (size_t)clen + 4))
            return 0;
        type[4] = '\0';
        chunk_start = br->pos;
        if (memcmp(type, "IHDR", 4) == 0)
            ok = png_handle_ihdr(br, pi);
        else if (memcmp(type, "PLTE", 4) == 0)
            ok = png_handle_plte(br, pi, clen, chunk_start);
        else if (memcmp(type, "tRNS", 4) == 0)
            ok = png_handle_trns(br, pi, clen, chunk_start);
        else if (memcmp(type, "IDAT", 4) == 0)
            ok = outbuf_putn(&pi->idat, br->data + chunk_start, clen);
        else if (memcmp(type, "IEND", 4) == 0)
            return 1;
        if (!ok)
            return 0;
        /* every chunk ends with a 4-byte CRC, which we do not verify */
        br->pos = chunk_start + clen;
        if (br->error || !br_skip(br, 4))
            return 0;
    }
}

/**
 * @brief 估算解压后扫描线总字节数 / Estimate the total inflated scanline byte count
 *
 * @param[in]     pi 图像头信息 / The image header info
 * @param[in]     channels 通道数 / Channel count
 * @param[in]     raw_row1 一行滤波前的字节数 / Pre-filter bytes per row
 *
 * @return 解压流（含滤波字节）的预期大小 / The expected inflated size including filter bytes
 *
 * @note 交错图像对七个 Adam7 趟分别累加 / For an interlaced image the seven Adam7 passes are summed
 */
static size_t png_expected_size(const PngInfo *pi, int channels, size_t raw_row1)
{
    size_t expected = 0;
    int p = 0;
    if (pi->interlace) {
        for (p = 0; p < 7; p++) {
            int pw = ((int)pi->width - k_png_adam7_xs[p] + k_png_adam7_xd[p] - 1) /
                     k_png_adam7_xd[p];
            int ph = ((int)pi->height - k_png_adam7_ys[p] + k_png_adam7_yd[p] - 1) /
                     k_png_adam7_yd[p];
            if (pw > 0 && ph > 0)
                expected +=
                    (size_t)ph * (((size_t)pw * channels * pi->bit_depth + 7u) / 8u + 1u);
        }
    } else {
        expected = (size_t)pi->height * (raw_row1 + 1);
    }
    return expected;
}

/**
 * @brief 还原并展开非交错图像的所有扫描线 / Unfilter and expand every scanline of a non-interlaced image
 *
 * @param[in]     pi 图像头信息 / The image header info
 * @param[in]     inflated 解压后的扫描线数据 / Inflated scanline data
 * @param[in]     raw_row1 一行滤波前的字节数 / Pre-filter bytes per row
 * @param[out]    pixels 接收 RGBA 像素 / Receives RGBA pixels
 *
 * @return 成功返回 1，数据越界返回 0 / 1 on success, 0 when the data runs past the buffer
 */
static int png_place_none(const PngInfo *pi, const OutBuf *inflated, size_t raw_row1,
                          uint32_t *pixels)
{
    int bpp = png_filter_bpp(pi->color_type, pi->bit_depth);
    uint8_t *raw = inflated->data;
    uint8_t *prev = NULL;
    size_t off = 0;
    int y = 0;
    for (y = 0; y < (int)pi->height; y++) {
        uint8_t *cur = NULL;
        if (off + raw_row1 + 1 > inflated->len)
            return 0;
        cur = raw + off + 1;
        png_unfilter_row(cur, prev, (int)raw_row1, bpp, raw[off]);
        png_expand_row(cur, (int)pi->width, pi->color_type, pi->bit_depth, pi->palette,
                       pi->palette_entries, pi->trns_gray, pi->have_trns_gray, pi->trns_rgb,
                       pi->have_trns_rgb, pi->alpha, pixels + (size_t)y * pi->width);
        prev = cur;
        off += raw_row1 + 1;
    }
    return 1;
}

/**
 * @brief 还原并展开 Adam7 交错的七个趟 / Unfilter and expand the seven Adam7 passes
 *
 * @param[in]     pi 图像头信息 / The image header info
 * @param[in]     inflated 解压后的扫描线数据 / Inflated scanline data
 * @param[in]     channels 通道数 / Channel count
 * @param[out]    pixels 接收 RGBA 像素 / Receives RGBA pixels
 *
 * @return 成功返回 1，分配失败或越界返回 0 / 1 on success, 0 on allocation failure or overflow
 *
 * @note 每趟的行按趟几何表散落到最终图像 / Each pass row is scattered into the final image through the pass geometry tables
 */
static int png_place_adam7(const PngInfo *pi, const OutBuf *inflated, int channels,
                           uint32_t *pixels)
{
    uint32_t *tmp = (uint32_t *)hpe_alloc((size_t)pi->width * sizeof(uint32_t));
    uint8_t *raw = inflated->data;
    size_t off = 0;
    int p = 0;
    if (!tmp)
        return 0;
    for (p = 0; p < 7; p++) {
        int pw = ((int)pi->width - k_png_adam7_xs[p] + k_png_adam7_xd[p] - 1) / k_png_adam7_xd[p];
        int ph =
            ((int)pi->height - k_png_adam7_ys[p] + k_png_adam7_yd[p] - 1) / k_png_adam7_yd[p];
        int bpp = png_filter_bpp(pi->color_type, pi->bit_depth);
        size_t pass_row = ((size_t)pw * channels * pi->bit_depth + 7u) / 8u;
        uint8_t *prev = NULL;
        int py = 0;
        if (pw <= 0 || ph <= 0)
            continue;
        for (py = 0; py < ph; py++) {
            uint8_t *cur = NULL;
            int px = 0;
            if (off + pass_row + 1 > inflated->len)
                goto fail;
            cur = raw + off + 1;
            png_unfilter_row(cur, prev, (int)pass_row, bpp, raw[off]);
            png_expand_row(cur, pw, pi->color_type, pi->bit_depth, pi->palette,
                           pi->palette_entries, pi->trns_gray, pi->have_trns_gray, pi->trns_rgb,
                           pi->have_trns_rgb, pi->alpha, tmp);
            for (px = 0; px < pw; px++) {
                int dx = k_png_adam7_xs[p] + px * k_png_adam7_xd[p];
                int dy = k_png_adam7_ys[p] + py * k_png_adam7_yd[p];
                if (dx < (int)pi->width && dy < (int)pi->height)
                    pixels[(size_t)dy * pi->width + dx] = tmp[px];
            }
            prev = cur;
            off += pass_row + 1;
        }
    }
    hpe_free(tmp);
    return 1;
fail:
    hpe_free(tmp);
    return 0;
}

/**
 * @brief 解码 PNG 图像 / Decode a PNG image
 *
 * @param[in,out] br 已定位到文件头的读取器 / Reader positioned at the file start
 * @param[out]    out 接收解码结果 / Receives the decoded image
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 */
static int decode_png(ByteReader *br, HpeImage *out)
{
    PngInfo pi = {0};
    uint8_t *raw = NULL;
    uint32_t *pixels = NULL;
    int channels = 0;
    size_t raw_row1 = 0, expected = 0;
    OutBuf inflated = {0};

    memset(&pi, 0, sizeof(pi));
    if (!png_read_chunks(br, &pi) || !pi.seen_ihdr || pi.idat.len == 0)
        goto fail;

    channels = png_channels(pi.color_type);
    raw_row1 = ((size_t)pi.width * (size_t)channels * (size_t)pi.bit_depth + 7u) / 8u;
    expected = png_expected_size(&pi, channels, raw_row1);

    memset(&inflated, 0, sizeof(inflated));
    if (!zlib_inflate(pi.idat.data, pi.idat.len, expected, &inflated))
        goto fail;
    raw = inflated.data;

    pixels = (uint32_t *)hpe_alloc((size_t)pi.width * (size_t)pi.height * sizeof(uint32_t));
    if (!pixels)
        goto fail;
    if (pi.interlace) {
        if (!png_place_adam7(&pi, &inflated, channels, pixels))
            goto fail;
    } else if (!png_place_none(&pi, &inflated, raw_row1, pixels)) {
        goto fail;
    }

    hpe_free(inflated.data); /* raw scanlines are no longer needed / 解压行数据已摆放完毕，释放 */
    hpe_free(pi.idat.data);
    hpe_free(pi.alpha);
    out->width = (int)pi.width;
    out->height = (int)pi.height;
    out->pixels = pixels;
    out->owned = 1;
    out->format = HPE_IMG_PNG;
    out->frame_count = 1;
    return 1;

fail:
    hpe_free(pi.idat.data);
    hpe_free(raw);
    hpe_free(pixels);
    hpe_free(pi.alpha);
    return 0;
}

/* JPEG (baseline sequential + progressive)                            */

/* Zig-zag order in which DQT and the DCT coefficients are stored. */
static const uint8_t k_jpeg_zigzag[64] = {
    0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6,  7,  14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63
};

#define JPEG_MAX_COMPONENTS 4

/* Huffman table expressed as per-length code counts plus a value list in code
 * order, which is all the canonical decoder below needs. */
typedef struct JpegHuff {
    int count[17];      /* number of codes of each length, index 1..16 */
    uint8_t value[256]; /* symbols in code order */
} JpegHuff;

/**
 * @brief 由码计数与值表构建 JPEG Huffman 表 / Build a JPEG Huffman table from code counts and values
 *
 * @param[out]    h 接收构建出的表 / Receives the built table
 * @param[in]     counts 各码长的码数（下标 1~16）/ Code counts per length, indices 1..16
 * @param[in]     values 按码序排列的符号 / Symbols in code order
 * @param[in]     total 符号总数 / Total symbol count
 *
 * @return 成功返回 1，计数不符或超限返回 0 / 1 on success, 0 when the counts disagree or exceed the limit
 */
static int jpeg_huff_build(JpegHuff *h, const uint8_t counts[JPEG_HUFF_COUNTS], const uint8_t *values,
                           int total)
{
    int i = 0, sum = 0;
    if (total > JPEG_HUFF_MAX_SYMS)
        return 0;
    memset(h->count, 0, sizeof(h->count));
    for (i = 1; i <= 16; i++) {
        h->count[i] = counts[i];
        sum += counts[i];
    }
    if (sum != total)
        return 0;
    memcpy(h->value, values, (size_t)total);
    return 1;
}

/* Entropy-coded bit reader. JPEG stuffs a zero byte after every 0xFF inside the
 * entropy stream, and any other 0xFFxx sequence is a marker that terminates the
 * scan — both are handled here, so callers never see a marker as data. */
typedef struct JpegBits {
    ByteReader br;
    uint32_t bitbuf;
    int bitcnt;
    int eof;
    int marker; /* the marker byte that ended the scan, 0 while still reading */
} JpegBits;

/**
 * @brief 初始化 JPEG 熵编码位读取器 / Initialise the JPEG entropy bit reader
 *
 * @param[out]    b 接收初始化后的读取器 / Receives the initialised reader
 * @param[in]     data 包含熵数据的字节 / Bytes holding the entropy data
 * @param[in]     len 数据长度 / Data length
 * @param[in]     start 熵数据起始偏移 / Start offset of the entropy data
 */
static void jpeg_bits_init(JpegBits *b, const uint8_t *data, size_t len, size_t start)
{
    br_init(&b->br, data, len);
    b->br.pos = start;
    b->bitbuf = 0;
    b->bitcnt = 0;
    b->eof = 0;
    b->marker = 0;
}

/**
 * @brief 按 MSB 优先读取若干比特 / Read some bits, most-significant-bit first
 *
 * @param[in,out] b 位读取器 / Bit reader
 * @param[in]     need 需要的比特数 / Number of bits required
 *
 * @return 读到的比特值，扫描数据耗尽返回 -1 / The bits read, or -1 when the scan data ran out
 *
 * @note 自动处理 0xFF00 填充字节；遇到标记时置 `marker` 并结束 / Stuffed 0xFF00 bytes are handled automatically and a marker sets `marker` before ending the read
 */
static int jpeg_bits(JpegBits *b, int need)
{
    int v = 0;
    if (need == 0)
        return 0;
    while (b->bitcnt < need) {
        int c = 0;
        if (b->eof)
            return -1;
        c = br_u8(&b->br);
        if (b->br.error) {
            b->eof = 1;
            return -1;
        }
        if (c == 0xFF) {
            int nxt = br_u8(&b->br);
            if (b->br.error) {
                b->eof = 1;
                return -1;
            }
            if (nxt == 0x00) {
                c = 0xFF; /* stuffed: a literal 0xFF in the entropy data */
            } else if (nxt == 0xFF) {
                b->br.pos -= 1; /* fill byte before the real marker */
                continue;
            } else {
                b->br.pos -= 2; /* leave the marker for the caller */
                b->marker = nxt;
                b->eof = 1;
                return -1;
            }
        }
        b->bitbuf |= (uint32_t)c << (DEFLATE_BITBUF_HIGH - b->bitcnt);
        b->bitcnt += 8;
    }
    v = (int)((b->bitbuf >> (DEFLATE_BITBUF_BITS - need)) & ((1u << need) - 1u));
    b->bitbuf <<= need;
    b->bitcnt -= need;
    return v;
}

/**
 * @brief 按规范 Huffman 表解码一个符号 / Decode one symbol with a canonical Huffman table
 *
 * @param[in,out] b 位读取器 / Bit reader
 * @param[in]     h JPEG 码表 / The JPEG Huffman table
 *
 * @return 解出的符号，失败返回 -1 / The decoded symbol, or -1 on failure
 */
static int jpeg_huff_decode(JpegBits *b, const JpegHuff *h)
{
    int code = 0, first = 0, index = 0, len = 0;
    for (len = 1; len <= 16; len++) {
        int bit = jpeg_bits(b, 1);
        if (bit < 0)
            return -1;
        code = (code << 1) | bit;
        if (code - first < h->count[len])
            return h->value[index + (code - first)];
        index += h->count[len];
        first = (first + h->count[len]) << 1;
    }
    return -1;
}

/**
 * @brief 把 n 比特幅值扩展为有符号差 / Extend an n-bit magnitude to a signed difference
 *
 * @param[in,out] b 位读取器 / Bit reader
 * @param[in]     nbits 幅值比特数 / Magnitude bit count
 *
 * @return 有符号差值；比特不足返回 0 / The signed difference, or 0 when the bits ran out
 */
static int jpeg_extend(JpegBits *b, int nbits)
{
    int v = 0;
    if (nbits == 0)
        return 0;
    v = jpeg_bits(b, nbits);
    if (v < 0)
        return 0;
    if (v < (1 << (nbits - 1)))
        v -= (1 << nbits) - 1;
    return v;
}

/* Inverse-DCT basis matrix. Entry [x][u] is 0.5 * C(u) * cos((2x+1) u pi / 16)
 * with C(0) = 1/sqrt(2) and C(u) = 1 otherwise, so a row transform followed by
 * a column transform reproduces the 2-D IDCT
 *     f(x,y) = sum_uv 0.25 C(u) C(v) F(u,v) cos(..) cos(..)
 * exactly (the 0.25 is 0.5 from each pass), with no extra scale factor left to
 * apply. Values are generated from the closed form and written out so the
 * transform is a pair of plain 8x8 matrix multiplies — slower than a
 * factorised IDCT but trivially auditable and accurate to well under one LSB.
 * (A hand-factorised 1-D kernel is easy to get subtly wrong: each frequency
 * ends up with a different scale error, which shows up as a washed-out or
 * over-contrasty image rather than as an obvious corruption.) */
static const float k_jpeg_idct_m[8][8] = {
    {3.5355339059e-01f, 4.9039264020e-01f, 4.6193976626e-01f, 4.1573480615e-01f, 3.5355339059e-01f, 2.7778511651e-01f, 1.9134171618e-01f, 9.7545161008e-02f},
    {3.5355339059e-01f, 4.1573480615e-01f, 1.9134171618e-01f, -9.7545161008e-02f, -3.5355339059e-01f, -4.9039264020e-01f, -4.6193976626e-01f, -2.7778511651e-01f},
    {3.5355339059e-01f, 2.7778511651e-01f, -1.9134171618e-01f, -4.9039264020e-01f, -3.5355339059e-01f, 9.7545161008e-02f, 4.6193976626e-01f, 4.1573480615e-01f},
    {3.5355339059e-01f, 9.7545161008e-02f, -4.6193976626e-01f, -2.7778511651e-01f, 3.5355339059e-01f, 4.1573480615e-01f, -1.9134171618e-01f, -4.9039264020e-01f},
    {3.5355339059e-01f, -9.7545161008e-02f, -4.6193976626e-01f, 2.7778511651e-01f, 3.5355339059e-01f, -4.1573480615e-01f, -1.9134171618e-01f, 4.9039264020e-01f},
    {3.5355339059e-01f, -2.7778511651e-01f, -1.9134171618e-01f, 4.9039264020e-01f, -3.5355339059e-01f, -9.7545161008e-02f, 4.6193976626e-01f, -4.1573480615e-01f},
    {3.5355339059e-01f, -4.1573480615e-01f, 1.9134171618e-01f, 9.7545161008e-02f, -3.5355339059e-01f, 4.9039264020e-01f, -4.6193976626e-01f, 2.7778511651e-01f},
    {3.5355339059e-01f, -4.9039264020e-01f, 4.6193976626e-01f, -4.1573480615e-01f, 3.5355339059e-01f, -2.7778511651e-01f, 1.9134171618e-01f, -9.7545161008e-02f}
};

/**
 * @brief 对一个 8x8 块做反量化与 IDCT / Dequantise and inverse-transform one 8x8 block
 *
 * @param[in]     in 量化后的 64 个系数 / The 64 quantised coefficients
 * @param[out]    out 接收 8x8 采样 / Receives the 8x8 samples
 * @param[in]     stride 输出行跨度 / Output row stride
 * @param[in]     quant 量化表，为 NULL 时视为全 1 / The quantisation table, treated as all ones when NULL
 *
 * @note 输出为偏移 +128 的 8 位采样，并夹取到 0~255 / Output samples are 8-bit values shifted by +128 and clamped to 0..255
 */
static void jpeg_idct(const int *in, uint8_t *out, int stride, const int *quant)
{
    float blk[64] = {0}, tmp[64] = {0};
    int i = 0, k = 0, x = 0, y = 0;

    for (i = 0; i < JPEG_BLOCK_COEFFS; i++)
        blk[i] = (float)(in[i] * (quant ? quant[i] : 1));

    /* rows: transform across u for every row y */
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 8; x++) {
            float s = 0.0f;
            for (k = 0; k < 8; k++)
                s += k_jpeg_idct_m[x][k] * blk[y * 8 + k];
            tmp[y * 8 + x] = s;
        }
    }
    /* columns: transform across v for every column x */
    for (x = 0; x < 8; x++) {
        for (y = 0; y < 8; y++) {
            float s = 0.0f;
            for (k = 0; k < 8; k++)
                s += k_jpeg_idct_m[y][k] * tmp[k * 8 + x];
            s += JPEG_LEVEL_SHIFT;
            {
                int v = (int)floorf(s + 0.5f);
                if (v < 0)
                    v = 0;
                if (v > HPE_CHANNEL_MAX)
                    v = HPE_CHANNEL_MAX;
                out[(size_t)y * stride + x] = (uint8_t)v;
            }
        }
    }
}

typedef struct JpegComponent {
    int id, h, v, tq, dc_tbl, ac_tbl;
    int dc_pred;
    int bx, by;  /* MCU-aligned coefficient grid: the array stride */
    int tw, th;  /* true block counts (ceil(component samples / 8)) */
    int *coeff;  /* bx*by*64 *quantised* coefficients (dequantised by the IDCT) */
    int pred_used; /* progressive: whether the DC predictor took part */
} JpegComponent;

/**
 * @brief 读取下一个标记并跳过填充字节 / Read the next marker, skipping fill bytes
 *
 * @param[in,out] br 字节读取器 / Byte reader
 *
 * @return 标记字节；出错返回 -1 / The marker byte, or -1 on error
 */
static int jpeg_next_marker(ByteReader *br)
{
    int c = 0;
    do {
        c = br_u8(br);
    } while (!br->error && c != 0xFF);
    if (br->error)
        return -1;
    do {
        c = br_u8(br);
    } while (!br->error && c == 0xFF);
    if (br->error)
        return -1;
    return c;
}

/**
 * @brief 回退到 from 之后的下一个真实标记 / Rewind to the next real marker at or after `from`
 *
 * @param[out]    br 就地定位到标记处 / Positioned at the marker in place
 * @param[in]     from 起始扫描偏移 / Start offset to scan from
 *
 * @return 找到返回 1，否则 0 / 1 when a marker was found, otherwise 0
 *
 * @note `0xFF00` 是填充数据而非标记 / `0xFF00` is stuffed data, not a marker
 */
static int jpeg_resync(ByteReader *br, size_t from)
{
    size_t i = from;
    while (i + 1 < br->len) {
        if (br->data[i] == 0xFF) {
            size_t j = i + 1;
            while (j < br->len && br->data[j] == 0xFF)
                j++;
            if (j >= br->len)
                break;
            if (br->data[j] != 0x00) { /* 0xFF00 is stuffed data, not a marker */
                br->pos = i;
                return 1;
            }
            i = j + 1;
            continue;
        }
        i++;
    }
    return 0;
}

/* Per-decode state shared by the marker parser, the scan decoders and the
 * post-processing passes. */
typedef struct JpegState {
    int width, height, ncomp, max_h, max_v;
    JpegComponent comps[JPEG_MAX_COMPONENTS];
    /* Quantisation tables scale the *unit* coefficient, so they are stored as
     * plain integers and the IDCT multiplies after the scan. Progressive scans
     * refine stored coefficients bit by bit and must not round through float. */
    int quant[4][64];
    int quant_valid[4];
    JpegHuff huff_dc[4], huff_ac[4];
    int huff_dc_valid[4], huff_ac_valid[4];
    int restart_interval;
    int progressive;
    int have_scan;
} JpegState;

/* Scan (SOS) parameters plus the MCU walk bounds and the end-of-band run that
 * spans blocks within a scan. */
typedef struct JpegScan {
    int nscan;
    int comp[JPEG_MAX_COMPONENTS];
    int dc[JPEG_MAX_COMPONENTS];
    int ac[JPEG_MAX_COMPONENTS];
    int ss, se, ah, al;
    int non_interleaved;
    int mcus_x, mcus_y;
    int eobrun;
} JpegScan;

/**
 * @brief 解析 SOF0/1/2 帧头 / Parse an SOF0/1/2 frame header
 *
 * @param[out]    st 接收帧头与分量参数 / Receives the frame header and component parameters
 * @param[in,out] br 字节读取器 / Byte reader
 * @param[in]     marker SOF 标记字节 / The SOF marker byte
 *
 * @return 成功返回 1，帧头非法返回 0 / 1 on success, 0 on a malformed frame
 */
static int jpeg_parse_sof(JpegState *st, ByteReader *br, int marker)
{
    int i = 0, ncomp = 0;
    st->progressive = (marker == JPEG_MARKER_SOF2);
    (void)br_u8(br); /* sample precision, 8 or 12 */
    st->height = (int)br_u16be(br);
    st->width = (int)br_u16be(br);
    ncomp = br_u8(br);
    if (br->error || ncomp < 1 || ncomp > JPEG_MAX_COMPONENTS)
        return 0;
    if (st->width <= 0 || st->height <= 0 || st->width > HPE_IMAGE_DIM_MAX || st->height > HPE_IMAGE_DIM_MAX)
        return 0;
    st->ncomp = ncomp;
    st->max_h = st->max_v = 1;
    for (i = 0; i < ncomp; i++) {
        int id = br_u8(br);
        int hv = br_u8(br);
        int tq = br_u8(br);
        st->comps[i].id = id;
        st->comps[i].h = (hv >> 4) & 0x0F;
        st->comps[i].v = hv & 0x0F;
        st->comps[i].tq = tq;
        if (st->comps[i].h == 0 || st->comps[i].v == 0)
            return 0;
        if (st->comps[i].h > st->max_h)
            st->max_h = st->comps[i].h;
        if (st->comps[i].v > st->max_v)
            st->max_v = st->comps[i].v;
    }
    return !br->error;
}

/**
 * @brief 解析 DQT 量化表 / Parse DQT quantisation tables
 *
 * @param[out]    st 接收量化表 / Receives the quantisation tables
 * @param[in,out] br 字节读取器 / Byte reader
 * @param[in]     seg_end 段结束偏移 / Segment end offset
 *
 * @note 系数按 zig-zag 顺序读入并按自然序存放 / Coefficients arrive in zig-zag order and are stored in natural order
 */
static void jpeg_parse_dqt(JpegState *st, ByteReader *br, size_t seg_end)
{
    while (br->pos < seg_end && !br->error) {
        int pq = br_u8(br);
        int tq = pq & 0x0F;
        int prec = (pq >> 4) & 0x0F;
        int k = 0;
        if (tq > 3)
            break;
        for (k = 0; k < JPEG_BLOCK_COEFFS; k++) {
            int v = prec ? (int)br_u16be(br) : br_u8(br);
            st->quant[tq][k_jpeg_zigzag[k]] = v;
        }
        st->quant_valid[tq] = 1;
    }
}

/**
 * @brief 解析 DHT Huffman 表 / Parse DHT Huffman tables
 *
 * @param[out]    st 接收 Huffman 表 / Receives the Huffman tables
 * @param[in,out] br 字节读取器 / Byte reader
 * @param[in]     seg_end 段结束偏移 / Segment end offset
 *
 * @note 支持多张 DC 与 AC 表 / Handles multiple DC and AC tables
 */
static void jpeg_parse_dht(JpegState *st, ByteReader *br, size_t seg_end)
{
    while (br->pos < seg_end && !br->error) {
        int tc_th = br_u8(br);
        int tc = (tc_th >> 4) & 0x0F;
        int th = tc_th & 0x0F;
        uint8_t counts[JPEG_HUFF_COUNTS] = {0};
        uint8_t values[256] = {0};
        int total = 0, k = 0;
        if (th > 3 || tc > 1)
            break;
        memset(counts, 0, sizeof(counts));
        for (k = 1; k <= 16; k++)
            counts[k] = (uint8_t)br_u8(br);
        for (k = 1; k <= 16; k++)
            total += counts[k];
        if (total > JPEG_HUFF_MAX_SYMS || br->pos + (size_t)total > seg_end)
            break;
        for (k = 0; k < total; k++)
            values[k] = (uint8_t)br_u8(br);
        if (tc == 0) {
            jpeg_huff_build(&st->huff_dc[th], counts, values, total);
            st->huff_dc_valid[th] = 1;
        } else {
            jpeg_huff_build(&st->huff_ac[th], counts, values, total);
            st->huff_ac_valid[th] = 1;
        }
    }
}

/**
 * @brief 按 MCU 对齐分配各分量系数网格 / Allocate each component's MCU-aligned coefficient grid
 *
 * @param[in,out] st JPEG 状态 / JPEG state
 *
 * @return 成功返回 1，分配失败或尺寸超限返回 0 / 1 on success, 0 on allocation failure or an oversized grid
 *
 * @note 网格一次分配，供渐进式文件的每次扫描复用 / The grid is allocated once and reused by every scan of a progressive file
 */
static int jpeg_init_grids(JpegState *st)
{
    int mcx = (st->width + st->max_h * 8 - 1) / (st->max_h * 8);
    int mcy = (st->height + st->max_v * 8 - 1) / (st->max_v * 8);
    int i = 0;
    for (i = 0; i < st->ncomp; i++) {
        /* Samples this component actually covers, then blocks. The true count
         * is *not* MCU-aligned: for a 4:2:0 24-pixel-wide image the luma has 3
         * block columns even though an MCU is two blocks wide. Non-interleaved
         * scans walk this true grid, so using the MCU-aligned width there makes
         * the decoder read blocks the encoder never wrote and every later block
         * in the scan lands on the wrong coefficients. */
        int sw = (st->width * st->comps[i].h + st->max_h - 1) / st->max_h;
        int sh = (st->height * st->comps[i].v + st->max_v - 1) / st->max_v;
        st->comps[i].tw = (sw + 7) / 8;
        st->comps[i].th = (sh + 7) / 8;
        if (st->comps[i].tw < 1)
            st->comps[i].tw = 1;
        if (st->comps[i].th < 1)
            st->comps[i].th = 1;
        if (!st->comps[i].coeff) {
            st->comps[i].bx = mcx * st->comps[i].h;
            st->comps[i].by = mcy * st->comps[i].v;
            if (st->comps[i].bx < 1)
                st->comps[i].bx = 1;
            if (st->comps[i].by < 1)
                st->comps[i].by = 1;
            if ((size_t)st->comps[i].bx > HPE_IMAGE_DIM_MAX || (size_t)st->comps[i].by > HPE_IMAGE_DIM_MAX)
                return 0;
            st->comps[i].coeff = (int *)hpe_calloc(
                (size_t)st->comps[i].bx * st->comps[i].by * JPEG_BLOCK_COEFFS, sizeof(int));
            if (!st->comps[i].coeff)
                return 0;
        }
    }
    return 1;
}

/**
 * @brief 解析 SOS 扫描头 / Parse an SOS scan header
 *
 * @param[in,out] st JPEG 状态 / JPEG state
 * @param[in,out] br 字节读取器 / Byte reader
 * @param[out]    sc 接收扫描参数 / Receives the scan parameters
 *
 * @return 成功返回 1，参数非法返回 0 / 1 on success, 0 on invalid parameters
 */
static int jpeg_parse_scan_header(JpegState *st, ByteReader *br, JpegScan *sc)
{
    int a = 0;
    sc->nscan = br_u8(br);
    if (br->error || sc->nscan < 1 || sc->nscan > JPEG_MAX_COMPONENTS)
        return 0;
    for (a = 0; a < sc->nscan; a++) {
        int cs = br_u8(br);
        int tdta = br_u8(br);
        int idx = -1, c = 0;
        for (c = 0; c < st->ncomp; c++) {
            if (st->comps[c].id == cs)
                idx = c;
        }
        if (idx < 0)
            return 0;
        sc->comp[a] = idx;
        sc->dc[a] = (tdta >> 4) & 0x0F;
        sc->ac[a] = tdta & 0x0F;
        st->comps[idx].dc_tbl = sc->dc[a];
        st->comps[idx].ac_tbl = sc->ac[a];
    }
    sc->ss = br_u8(br);
    sc->se = br_u8(br);
    a = br_u8(br);
    sc->ah = (a >> 4) & 0x0F; /* successive approximation: high bit position */
    sc->al = a & 0x0F;        /* ... and the low one for this scan */
    return !br->error;
}

/**
 * @brief 计算扫描的 MCU 边界并复位预测器 / Compute the scan's MCU bounds and reset the predictors
 *
 * @param[in,out] st JPEG 状态 / JPEG state
 * @param[out]    sc 接收 MCU 边界 / Receives the MCU bounds
 *
 * @note 单分量扫描不交错，其 MCU 即一个块 / A one-component scan is not interleaved and its MCU is a single block
 */
static void jpeg_scan_dims(JpegState *st, JpegScan *sc)
{
    int i = 0;
    sc->non_interleaved = (sc->nscan == 1);
    if (sc->non_interleaved) {
        sc->mcus_x = st->comps[sc->comp[0]].tw;
        sc->mcus_y = st->comps[sc->comp[0]].th;
    } else {
        sc->mcus_x = (st->width + st->max_h * 8 - 1) / (st->max_h * 8);
        sc->mcus_y = (st->height + st->max_v * 8 - 1) / (st->max_v * 8);
    }
    for (i = 0; i < st->ncomp; i++)
        st->comps[i].dc_pred = 0; /* predictors restart with every scan */
}

/**
 * @brief 解码基线（顺序）块 / Decode one baseline (sequential) block
 *
 * @param[in,out] st JPEG 状态 / JPEG state
 * @param[in]     sc 扫描参数 / The scan parameters
 * @param[in,out] bits 位读取器 / Bit reader
 * @param[in]     ci 扫描内位置 / Position within the scan
 * @param[in]     cc 分量下标 / Component index
 * @param[out]    blk 接收 64 个系数 / Receives the 64 coefficients
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 */
static int jpeg_decode_block_seq(JpegState *st, const JpegScan *sc, JpegBits *bits, int ci,
                                 int cc, int *blk)
{
    int s = 0, k = 0;
    memset(blk, 0, JPEG_BLOCK_COEFFS * sizeof(int));
    if (!st->huff_dc_valid[sc->dc[ci]] || !st->huff_ac_valid[sc->ac[ci]])
        return 0;
    s = jpeg_huff_decode(bits, &st->huff_dc[sc->dc[ci]]);
    if (s < 0)
        return 0;
    st->comps[cc].dc_pred += jpeg_extend(bits, s);
    blk[0] = st->comps[cc].dc_pred;
    for (k = 1; k < JPEG_BLOCK_COEFFS;) {
        int rs = jpeg_huff_decode(bits, &st->huff_ac[sc->ac[ci]]);
        int r = 0, sz = 0;
        if (rs < 0)
            return 0;
        r = (rs >> 4) & 0x0F;
        sz = rs & 0x0F;
        if (sz == 0) {
            if (r == 15) {
                k += 16;
                continue;
            }
            break; /* EOB */
        }
        k += r;
        if (k > JPEG_BLOCK_MAX_COEFF)
            break;
        blk[k_jpeg_zigzag[k]] = jpeg_extend(bits, sz);
        k++;
    }
    return 1;
}

/**
 * @brief 解码渐进式 DC 扫描块 / Decode one progressive DC-scan block
 *
 * @param[in,out] st JPEG 状态 / JPEG state
 * @param[in]     sc 扫描参数 / The scan parameters
 * @param[in,out] bits 位读取器 / Bit reader
 * @param[in]     ci 扫描内位置 / Position within the scan
 * @param[in]     cc 分量下标 / Component index
 * @param[out]    blk 接收 64 个系数 / Receives the 64 coefficients
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 *
 * @note 首趟发送差分，细化趟只发送一个幅值增益位 / The first pass sends a difference and the refinement pass sends a single magnitude bit
 */
static int jpeg_decode_block_dc_prog(JpegState *st, const JpegScan *sc, JpegBits *bits, int ci,
                                     int cc, int *blk)
{
    if (sc->ah == 0) {
        int s = 0, diff = 0;
        if (!st->huff_dc_valid[sc->dc[ci]])
            return 0;
        s = jpeg_huff_decode(bits, &st->huff_dc[sc->dc[ci]]);
        if (s < 0)
            return 0;
        diff = jpeg_extend(bits, s);
        st->comps[cc].dc_pred += diff;
        blk[0] = st->comps[cc].dc_pred << sc->al;
    } else {
        int bit = jpeg_bits(bits, 1);
        if (bit < 0)
            return 0;
        if (bit)
            blk[0] |= (1 << sc->al);
    }
    return 1;
}

/**
 * @brief 解码渐进式 AC 首趟块 / Decode one progressive AC first-pass block
 *
 * @param[in,out] st JPEG 状态 / JPEG state
 * @param[in,out] sc 扫描参数，更新 EOB 游程 / Scan parameters, updated with the EOB run
 * @param[in,out] bits 位读取器 / Bit reader
 * @param[in]     ci 扫描内位置 / Position within the scan
 * @param[out]    blk 接收 64 个系数 / Receives the 64 coefficients
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 */
static int jpeg_decode_block_ac_first(JpegState *st, JpegScan *sc, JpegBits *bits, int ci, int *blk)
{
    int kk = 0;
    if (!st->huff_ac_valid[sc->ac[ci]])
        return 0;
    if (sc->eobrun > 0) {
        sc->eobrun--;
        return 1;
    }
    for (kk = sc->ss; kk <= sc->se && !bits->eof;) {
        int rs = jpeg_huff_decode(bits, &st->huff_ac[sc->ac[ci]]);
        int r = 0, sz = 0;
        if (rs < 0)
            return 0;
        r = (rs >> 4) & 0x0F;
        sz = rs & 0x0F;
        if (sz == 0) {
            if (r != 15) {
                /* EOBn: the band of this block is finished and so are the next
                 * 2^r + extra *blocks*. That count includes the one being
                 * decoded, so blocks still to skip is one less — forgetting the
                 * -1 silently swallows a whole block's coefficients. */
                sc->eobrun = (1 << r) - 1;
                if (r > 0) {
                    int extra = jpeg_bits(bits, r);
                    if (extra < 0)
                        return 0;
                    sc->eobrun += extra;
                }
                break;
            }
            kk += 16; /* ZRL: 16 zeros */
            continue;
        }
        kk += r;
        if (kk > sc->se)
            break;
        blk[k_jpeg_zigzag[kk]] = jpeg_extend(bits, sz) << sc->al;
        kk++;
    }
    return 1;
}

/**
 * @brief 对一个已非零系数施加修正位 / Apply one correction bit to an already-nonzero coefficient
 *
 * @param[in,out] bits 位读取器 / Bit reader
 * @param[in,out] coef 系数 / The coefficient
 * @param[in]     p1 正修正量 / Positive correction
 * @param[in]     m1 负修正量 / Negative correction
 *
 * @return 成功返回 1，比特耗尽返回 0 / 1 on success, 0 when the stream ran out mid-bit
 */
static int jpeg_refine_coef(JpegBits *bits, int *coef, int p1, int m1)
{
    int bit = jpeg_bits(bits, 1);
    if (bit < 0)
        return 0;
    if (bit && (*coef & p1) == 0)
        *coef += (*coef >= 0) ? p1 : m1;
    return 1;
}

/**
 * @brief 沿 zig-zag 走带并施加修正位 / Walk the band along zig-zag order, feeding correction bits
 *
 * @param[in,out] bits 位读取器 / Bit reader
 * @param[in,out] blk 系数块 / The coefficient block
 * @param[in,out] kkp 当前走带位置 / Current walk position
 * @param[in]     se 带结束下标 / Band end index
 * @param[in,out] rp 待跳过的零个数 / Zero slots still to skip
 * @param[in]     p1 正修正量 / Positive correction
 * @param[in]     m1 负修正量 / Negative correction
 *
 * @return 成功返回 1，比特耗尽返回 0 / 1 on success, 0 when the stream ran out
 */
static int jpeg_refine_walk(JpegBits *bits, int *blk, int *kkp, int se, int *rp, int p1, int m1)
{
    int kk = *kkp, r = *rp;
    for (;;) {
        int *coef = NULL;
        if (kk > se)
            break;
        coef = &blk[k_jpeg_zigzag[kk]];
        if (*coef != 0) {
            if (!jpeg_refine_coef(bits, coef, p1, m1)) {
                *kkp = kk;
                *rp = r;
                return 0;
            }
        } else if (--r < 0) {
            break;
        }
        kk++;
    }
    *kkp = kk;
    *rp = r;
    return 1;
}

/**
 * @brief 解码渐进式 AC 细化趟块 / Decode one progressive AC refinement-pass block
 *
 * @param[in,out] st JPEG 状态 / JPEG state
 * @param[in,out] sc 扫描参数，更新 EOB 游程 / Scan parameters, updated with the EOB run
 * @param[in,out] bits 位读取器 / Bit reader
 * @param[in]     ci 扫描内位置 / Position within the scan
 * @param[out]    blk 接收 64 个系数 / Receives the 64 coefficients
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 */
static int jpeg_decode_block_ac_refine(JpegState *st, JpegScan *sc, JpegBits *bits, int ci, int *blk)
{
    int p1 = 1 << sc->al;
    int m1 = -(1 << sc->al);
    int kk = sc->ss;
    if (!st->huff_ac_valid[sc->ac[ci]])
        return 0;
    if (sc->eobrun == 0) {
        for (; kk <= sc->se && !bits->eof; kk++) {
            int rs = jpeg_huff_decode(bits, &st->huff_ac[sc->ac[ci]]);
            int r = 0, sz = 0, s = 0;
            if (rs < 0)
                return 0;
            r = (rs >> 4) & 0x0F;
            sz = rs & 0x0F;
            if (sz) {
                int bit = jpeg_bits(bits, 1);
                if (bit < 0)
                    return 0;
                s = bit ? p1 : m1;
            } else if (r != 15) {
                sc->eobrun = 1 << r;
                if (r > 0) {
                    int extra = jpeg_bits(bits, r);
                    if (extra < 0)
                        return 0;
                    sc->eobrun += extra;
                }
                break;
            }
            if (!jpeg_refine_walk(bits, blk, &kk, sc->se, &r, p1, m1))
                return 0;
            if (s && kk <= sc->se)
                blk[k_jpeg_zigzag[kk]] = s;
        }
    }
    /* rest of the band for an EOB block: only correction bits for nonzero entries */
    for (; kk <= sc->se && !bits->eof; kk++) {
        int *coef = &blk[k_jpeg_zigzag[kk]];
        if (*coef != 0 && !jpeg_refine_coef(bits, coef, p1, m1))
            return 0;
    }
    if (sc->eobrun > 0)
        sc->eobrun--;
    return 1;
}

/**
 * @brief 按扫描类型分派解码一个块 / Dispatch one block to the decoder its scan type calls for
 *
 * @param[in,out] st JPEG 状态 / JPEG state
 * @param[in,out] sc 扫描参数 / The scan parameters
 * @param[in,out] bits 位读取器 / Bit reader
 * @param[in]     ci 扫描内位置 / Position within the scan
 * @param[in]     cc 分量下标 / Component index
 * @param[out]    blk 接收 64 个系数 / Receives the 64 coefficients
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 */
static int jpeg_decode_block(JpegState *st, JpegScan *sc, JpegBits *bits, int ci, int cc, int *blk)
{
    if (!st->progressive)
        return jpeg_decode_block_seq(st, sc, bits, ci, cc, blk);
    if (sc->ss == 0)
        return jpeg_decode_block_dc_prog(st, sc, bits, ci, cc, blk);
    if (sc->ah == 0)
        return jpeg_decode_block_ac_first(st, sc, bits, ci, blk);
    return jpeg_decode_block_ac_refine(st, sc, bits, ci, blk);
}

/**
 * @brief 解码单个 MCU 内某分量的所有块 / Decode one component's blocks inside a single MCU
 *
 * @param[in,out] st JPEG 状态 / JPEG state
 * @param[in,out] sc 扫描参数 / The scan parameters
 * @param[in,out] bits 位读取器 / Bit reader
 * @param[in]     mx MCU 列号 / MCU column index
 * @param[in]     my MCU 行号 / MCU row index
 * @param[in]     ci 扫描内位置 / Position within the scan
 * @param[in,out] scratch 临时块缓冲 / Scratch block buffer
 *
 * @return 成功返回 1，失败返回 0 以中止整个扫描 / 1 on success, 0 to abort the whole scan
 *
 * @note 超出分量真实范围的块仍被解码以保持比特流同步，结果丢弃到临时块 / A block past the component's true extent is still decoded to keep the bit stream in phase, with the result thrown away into the scratch block
 */
static int jpeg_scan_component(JpegState *st, JpegScan *sc, JpegBits *bits, int mx, int my, int ci,
                               int *scratch)
{
    int cc = sc->comp[ci];
    int bh = sc->non_interleaved ? 1 : st->comps[cc].h;
    int bv = sc->non_interleaved ? 1 : st->comps[cc].v;
    int byi = 0;
    for (byi = 0; byi < bv && !bits->eof; byi++) {
        int bxi = 0;
        for (bxi = 0; bxi < bh && !bits->eof; bxi++) {
            int bx = mx * bh + bxi;
            int by = my * bv + byi;
            int *blk = NULL;
            /* A block beyond the component's true extent is part of an
             * interleaved MCU but was never written to the file... except that
             * it *was*: the encoder still emits h*v blocks per MCU. Decode it so
             * the bit stream stays in phase, then throw the result away by
             * pointing at a scratch block instead of the array. Skipping the
             * decode instead desynchronises the scan. */
            if (bx >= st->comps[cc].tw || by >= st->comps[cc].th)
                blk = scratch;
            else
                blk = st->comps[cc].coeff + ((size_t)by * st->comps[cc].bx + bx) * JPEG_BLOCK_COEFFS;
            if (!jpeg_decode_block(st, sc, bits, ci, cc, blk))
                return 0;
        }
    }
    return 1;
}

/**
 * @brief 在重启标记处重新同步 / Resynchronise at a restart marker
 *
 * @param[in,out] st JPEG 状态 / JPEG state
 * @param[in,out] sc 扫描参数 / The scan parameters
 * @param[in,out] bits 位读取器 / Bit reader
 *
 * @note 跳过标记两个字节并复位 DC 预测器与 EOB 游程 / Steps over the two marker bytes and resets the DC predictors and the EOB run
 */
static void jpeg_restart(JpegState *st, JpegScan *sc, JpegBits *bits)
{
    int ci = 0;
    while (!bits->eof && bits->marker == 0)
        jpeg_bits(bits, 1);
    if (bits->marker >= JPEG_MARKER_RST0 && bits->marker <= JPEG_MARKER_RST7)
        bits->br.pos += 2; /* skip 0xFF and the marker byte */
    bits->eof = 0;
    bits->marker = 0;
    bits->bitbuf = 0;
    bits->bitcnt = 0;
    for (ci = 0; ci < sc->nscan; ci++)
        st->comps[sc->comp[ci]].dc_pred = 0;
    sc->eobrun = 0;
}

/**
 * @brief 遍历扫描的每个 MCU / Walk every MCU of a scan
 *
 * @param[in,out] st JPEG 状态 / JPEG state
 * @param[in,out] sc 扫描参数 / The scan parameters
 * @param[in,out] bits 位读取器 / Bit reader
 */
static void jpeg_scan_mcus(JpegState *st, JpegScan *sc, JpegBits *bits)
{
    int scratch[64] = {0};
    int mx = 0, my = 0, mcu = 0;
    for (my = 0; my < sc->mcus_y; my++) {
        for (mx = 0; mx < sc->mcus_x; mx++, mcu++) {
            int ci = 0;
            if (st->restart_interval && mcu > 0 && (mcu % st->restart_interval) == 0)
                jpeg_restart(st, sc, bits);
            for (ci = 0; ci < sc->nscan && !bits->eof; ci++) {
                if (!jpeg_scan_component(st, sc, bits, mx, my, ci, scratch))
                    return;
            }
        }
    }
}

/**
 * @brief 解析 SOS、分配网格并解码一次扫描 / Parse an SOS header, size the grids and decode the scan
 *
 * @param[in,out] st JPEG 状态 / JPEG state
 * @param[in,out] br 字节读取器 / Byte reader
 * @param[out]    entropy_start 接收熵数据起始偏移 / Receives the entropy start offset
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 */
static int jpeg_do_scan(JpegState *st, ByteReader *br, size_t *entropy_start)
{
    JpegScan sc = {0};
    JpegBits bits = {0};
    memset(&sc, 0, sizeof(sc));
    if (!jpeg_parse_scan_header(st, br, &sc))
        return 0;
    *entropy_start = br->pos;
    jpeg_bits_init(&bits, br->data, br->len, br->pos);
    if (!jpeg_init_grids(st))
        return 0;
    jpeg_scan_dims(st, &sc);
    jpeg_scan_mcus(st, &sc, &bits);
    return 1;
}

/**
 * @brief 把各分量系数网格 IDCT 到独立平面 / IDCT each component's coefficient grid into its own plane
 *
 * @param[in]     st JPEG 状态 / JPEG state
 * @param[out]    planes 接收各分量平面 / Receives the per-component planes
 * @param[out]    plane_w 接收各平面宽度 / Receives each plane's width
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 */
static int jpeg_idct_planes(JpegState *st, uint8_t **planes, int *plane_w)
{
    int c = 0;
    for (c = 0; c < st->ncomp; c++) {
        int cw = 0, ch = 0, bxi = 0, byi = 0;
        if (!st->comps[c].coeff)
            return 0;
        cw = st->comps[c].bx * 8;
        ch = st->comps[c].by * 8;
        planes[c] = (uint8_t *)hpe_alloc((size_t)cw * ch);
        if (!planes[c])
            return 0;
        plane_w[c] = cw;
        for (byi = 0; byi < st->comps[c].by; byi++) {
            for (bxi = 0; bxi < st->comps[c].bx; bxi++) {
                const int *blk = st->comps[c].coeff + ((size_t)byi * st->comps[c].bx + bxi) * JPEG_BLOCK_COEFFS;
                jpeg_idct(blk, planes[c] + (size_t)byi * 8 * cw + (size_t)bxi * 8, cw,
                          st->quant_valid[st->comps[c].tq] ? st->quant[st->comps[c].tq] : NULL);
            }
        }
    }
    return 1;
}

/**
 * @brief 把上采样输出下标映射到源下标与权重 / Map an upsample output index to a source index and weight
 *
 * @param[in]     o 输出下标 / Output index
 * @param[in]     s 上采样倍数 / Upsample factor
 * @param[in]     src_n 源样本数 / Source sample count
 * @param[out]    idx 接收源下标 / Receives the source index
 * @param[out]    f 接收权重 0~256 / Receives the weight in 0..256
 *
 * @note 采样点位于 (o + 0.5) / s - 0.5，边界被夹取 / The sample sits at (o + 0.5) / s - 0.5 with clamped edges
 */
static void jpeg_lerp_pos(int o, int s, int src_n, int *idx, int *f)
{
    int n = 2 * o + 1 - s, den = 2 * s;
    if (n <= 0) {
        *idx = 0;
        *f = 0;
        return;
    }
    *idx = n / den;
    *f = (n - *idx * den) * JPEG_FRAC_ONE / den;
    if (*idx >= src_n - 1) {
        *idx = src_n - 1;
        *f = 0;
    }
}

/**
 * @brief 按权重对两个邻样本做三角插值 / Triangularly resample two neighbours by weight
 *
 * @param[in]     a 左或上样本 / The left or upper sample
 * @param[in]     b 右或下样本 / The right or lower sample
 * @param[in]     f 权重 0~256 / Weight in 0..256
 *
 * @return 插值后的样本 / The interpolated sample
 */
static uint8_t jpeg_lerp(uint8_t a, uint8_t b, int f)
{
    if (!f)
        return a;
    return (uint8_t)(((JPEG_FRAC_ONE - f) * a + f * b + IMAGE_CHANNEL_HALF) >> 8);
}

/**
 * @brief 上采样的水平趟 / Horizontal pass of the upsample
 *
 * @param[in]     src 源平面 / Source plane
 * @param[in]     src_w 源宽度 / Source width
 * @param[in]     rows 行数 / Row count
 * @param[in]     out_w 输出宽度 / Output width
 * @param[in]     sh 水平倍数 / Horizontal scale
 * @param[out]    hbuf 接收水平插值结果 / Receives the horizontally resampled rows
 */
static void jpeg_upsample_h(const uint8_t *src, int src_w, int rows, int out_w, int sh,
                            uint8_t *hbuf)
{
    int x = 0, y = 0;
    for (y = 0; y < rows; y++) {
        const uint8_t *row = src + (size_t)y * src_w;
        for (x = 0; x < out_w; x++) {
            int i = 0, f = 0;
            jpeg_lerp_pos(x, sh, src_w, &i, &f);
            hbuf[(size_t)y * out_w + x] = jpeg_lerp(row[i], f ? row[i + 1] : row[i], f);
        }
    }
}

/**
 * @brief 上采样的垂直趟 / Vertical pass of the upsample
 *
 * @param[in]     hbuf 水平趟结果 / The horizontal-pass result
 * @param[in]     out_w 输出宽度 / Output width
 * @param[in]     src_h 源高度 / Source height
 * @param[in]     out_h 输出高度 / Output height
 * @param[in]     sv 垂直倍数 / Vertical scale
 * @param[out]    dst 接收最终平面 / Receives the final plane
 */
static void jpeg_upsample_v(const uint8_t *hbuf, int out_w, int src_h, int out_h, int sv,
                            uint8_t *dst)
{
    int x = 0, y = 0;
    for (y = 0; y < out_h; y++) {
        int i = 0, f = 0;
        const uint8_t *r0 = NULL, *r1 = NULL;
        jpeg_lerp_pos(y, sv, src_h, &i, &f);
        r0 = hbuf + (size_t)i * out_w;
        r1 = f ? hbuf + (size_t)(i + 1) * out_w : r0;
        for (x = 0; x < out_w; x++)
            dst[(size_t)y * out_w + x] = jpeg_lerp(r0[x], r1[x], f);
    }
}

/**
 * @brief 把一个子采样分量上采样到全分辨率 / Upsample one subsampled component to full resolution
 *
 * @param[in]     st JPEG 状态 / JPEG state
 * @param[in]     c 分量下标 / Component index
 * @param[in,out] planes 各分量平面 / The per-component planes
 * @param[in,out] plane_w 各平面宽度 / Each plane's width
 *
 * @return 成功返回 1，分配失败返回 0 / 1 on success, 0 on allocation failure
 *
 * @note 非整数倍或已全分辨率时原样返回 1；使用双线性（三角）滤波 / Returns 1 unchanged for a non-integer ratio or an already full-resolution plane and uses bilinear (triangular) filtering
 */
static int jpeg_upsample_component(JpegState *st, int c, uint8_t **planes, int *plane_w)
{
    int sh = 0, sv = 0, ch = 0;
    uint8_t *hbuf = NULL, *dst = NULL;
    if (st->max_h % st->comps[c].h || st->max_v % st->comps[c].v)
        return 1; /* non-integer ratio: keep the plain nearest mapping */
    sh = st->max_h / st->comps[c].h;
    sv = st->max_v / st->comps[c].v;
    if (sh <= 1 && sv <= 1)
        return 1; /* already full resolution */
    if (sh < 1)
        sh = 1;
    if (sv < 1)
        sv = 1;
    ch = st->comps[c].by * 8;
    hbuf = (uint8_t *)hpe_alloc((size_t)st->width * (size_t)ch);
    if (!hbuf)
        return 0;
    jpeg_upsample_h(planes[c], plane_w[c], ch, st->width, sh, hbuf);
    dst = (uint8_t *)hpe_alloc((size_t)st->width * (size_t)st->height);
    if (!dst) {
        hpe_free(hbuf);
        return 0;
    }
    jpeg_upsample_v(hbuf, st->width, ch, st->height, sv, dst);
    hpe_free(hbuf);
    hpe_free(planes[c]);
    planes[c] = dst;
    plane_w[c] = st->width;
    return 1;
}

/**
 * @brief 把全分辨率平面转换为 RGBA / Convert the full-resolution planes to RGBA
 *
 * @param[in]     st JPEG 状态 / JPEG state
 * @param[in]     planes 各分量平面 / The per-component planes
 * @param[in]     plane_w 各平面宽度 / Each plane's width
 * @param[out]    pixels 接收 RGBA 像素 / Receives RGBA pixels
 *
 * @note 灰度文件的色度取中性值 128 / Chroma is left neutral at 128 for a grayscale file
 */
static void jpeg_to_rgb(JpegState *st, uint8_t **planes, const int *plane_w, uint32_t *pixels)
{
    int x = 0, y = 0;
    int yc = 0, cbc = -1, crc = -1;
    if (st->ncomp >= 3) {
        yc = 0;
        cbc = 1;
        crc = 2;
    }
    for (y = 0; y < st->height; y++) {
        for (x = 0; x < st->width; x++) {
            int yy = planes[yc][(size_t)y * plane_w[yc] + x];
            int cb = IMAGE_CHROMA_MID, cr = IMAGE_CHROMA_MID;
            int r = 0, g = 0, b = 0;
            if (cbc >= 0)
                cb = planes[cbc][(size_t)y * plane_w[cbc] + x];
            if (crc >= 0)
                cr = planes[crc][(size_t)y * plane_w[crc] + x];
            r = yy + ((cr - IMAGE_CHROMA_MID) * JPEG_CR_TO_R) / IMAGE_CHROMA_FIXED;
            g = yy - ((cb - IMAGE_CHROMA_MID) * JPEG_CB_TO_G + (cr - IMAGE_CHROMA_MID) * JPEG_CR_TO_G) / IMAGE_CHROMA_FIXED;
            b = yy + ((cb - IMAGE_CHROMA_MID) * JPEG_CB_TO_B) / IMAGE_CHROMA_FIXED;
            if (r < 0)
                r = 0;
            if (r > HPE_CHANNEL_MAX)
                r = HPE_CHANNEL_MAX;
            if (g < 0)
                g = 0;
            if (g > HPE_CHANNEL_MAX)
                g = HPE_CHANNEL_MAX;
            if (b < 0)
                b = 0;
            if (b > HPE_CHANNEL_MAX)
                b = HPE_CHANNEL_MAX;
            pixels[(size_t)y * st->width + x] =
                pack_rgba((uint32_t)r, (uint32_t)g, (uint32_t)b, HPE_CHANNEL_MAX);
        }
    }
}

/**
 * @brief 遍历 JPEG 段流并填充状态 / Walk the JPEG segment stream, filling the state
 *
 * @param[out]    st 接收解析结果 / Receives the parsed state
 * @param[in,out] br 已定位到 SOI 的读取器 / Reader positioned at the SOI
 *
 * @return 完整解析返回 1，出错返回 0 / 1 on a complete parse, 0 on error
 */
static int jpeg_parse_segments(JpegState *st, ByteReader *br)
{
    br->pos = 2; /* skip SOI */
    for (;;) {
        int marker = jpeg_next_marker(br);
        uint32_t seglen = 0;
        size_t seg_end = 0;
        if (marker < 0)
            return 0;
        if (marker == JPEG_MARKER_SOI || marker == JPEG_MARKER_TEM || (marker >= JPEG_MARKER_RST0 && marker <= JPEG_MARKER_RST7))
            continue;
        if (marker == JPEG_MARKER_EOI) {
            /* end of image: normal once at least one scan has been decoded,
             * premature before that */
            return st->have_scan;
        }
        seglen = br_u16be(br);
        if (br->error || seglen < 2)
            return 0;
        seg_end = br->pos + seglen - 2;
        if (seg_end > br->len)
            return 0;

        if (marker == JPEG_MARKER_SOF0 || marker == JPEG_MARKER_SOF1 || marker == JPEG_MARKER_SOF2) {
            if (!jpeg_parse_sof(st, br, marker))
                return 0;
        } else if (marker == JPEG_MARKER_DQT) {
            jpeg_parse_dqt(st, br, seg_end);
        } else if (marker == JPEG_MARKER_DHT) {
            jpeg_parse_dht(st, br, seg_end);
        } else if (marker == JPEG_MARKER_DRI) {
            st->restart_interval = (int)br_u16be(br);
            if (br->error)
                return 0;
        } else if (marker == JPEG_MARKER_SOS) {
            size_t entropy_start = 0;
            if (!jpeg_do_scan(st, br, &entropy_start))
                return 0;
            st->have_scan = 1;
            /* Resync from the start of this scan's entropy data. The scan loop
             * stops as soon as it has emitted the number of MCUs it computed,
             * which leaves the bit reader parked at an arbitrary point inside
             * the payload — or even past a marker it never pulled bits for. */
            if (!jpeg_resync(br, entropy_start))
                return 1; /* no further marker: the file ends here */
            continue;
        }
        /* every other segment is skipped wholesale */
        br->pos = seg_end;
        if (br->error)
            return 0;
    }
}

/**
 * @brief IDCT、上采样并色彩转换到 RGBA / IDCT, upsample and colour-convert into RGBA
 *
 * @param[in]     st JPEG 状态 / JPEG state
 * @param[out]    out_pixels 接收 RGBA 像素缓冲 / Receives the RGBA pixel buffer
 * @param[in,out] planes 各分量平面 / The per-component planes
 * @param[in,out] plane_w 各平面宽度 / Each plane's width
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 */
static int jpeg_reconstruct(JpegState *st, uint32_t **out_pixels, uint8_t **planes, int *plane_w)
{
    uint32_t *pixels = NULL;
    int c = 0;
    if (st->width == 0 || st->height == 0 || st->ncomp == 0)
        return 0;
    if (!st->quant_valid[0])
        return 0;
    if (!jpeg_idct_planes(st, planes, plane_w))
        return 0;
    for (c = 0; c < st->ncomp; c++) {
        if (!jpeg_upsample_component(st, c, planes, plane_w))
            return 0;
    }
    pixels = (uint32_t *)hpe_alloc((size_t)st->width * st->height * sizeof(uint32_t));
    if (!pixels)
        return 0;
    jpeg_to_rgb(st, planes, plane_w, pixels);
    *out_pixels = pixels;
    return 1;
}

/**
 * @brief 解码 JPEG 图像 / Decode a JPEG image
 *
 * @param[in,out] br 已定位到文件头的读取器 / Reader positioned at the file start
 * @param[out]    out 接收解码结果 / Receives the decoded image
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 */
static int decode_jpeg(ByteReader *br, HpeImage *out)
{
    JpegState st = {0};
    uint32_t *pixels = NULL;
    uint8_t *planes[JPEG_MAX_COMPONENTS] = {0};
    int plane_w[JPEG_MAX_COMPONENTS] = {0};
    int i = 0, c = 0;

    memset(&st, 0, sizeof(st));
    memset(planes, 0, sizeof(planes));

    if (jpeg_parse_segments(&st, br) &&
        jpeg_reconstruct(&st, &pixels, planes, plane_w)) {
        for (c = 0; c < st.ncomp; c++) {
            hpe_free(st.comps[c].coeff);
            hpe_free(planes[c]);
        }
        out->width = st.width;
        out->height = st.height;
        out->pixels = pixels;
        out->owned = 1;
        out->format = HPE_IMG_JPEG;
        out->frame_count = 1;
        return 1;
    }

    for (i = 0; i < st.ncomp; i++) {
        hpe_free(st.comps[i].coeff);
        hpe_free(planes[i]);
    }
    hpe_free(pixels);
    return 0;
}
/* ------------------------------------------------------------------ */


/* scaling                                                             */

/**
 * @brief 把索引夹到 `[0, n-1]` / Clamp an index to `[0, n-1]`
 *
 * @param[in]     i 待夹取的索引 / Index to clamp
 * @param[in]     n 有效元素个数 / Number of valid elements
 *
 * @return 夹取后的索引 / The clamped index
 *
 * @note `n <= 0` 时返回 0 / Returns 0 when `n <= 0`
 *
 * @see hpe_image_scale
 */
static int scale_clamp(int i, int n)
{
    if (n <= 0)
        return 0;
    if (i < 0)
        return 0;
    if (i > n - 1)
        return n - 1;
    return i;
}

/**
 * @brief 在源图上按像素中心双线性采样一个目标像素 / Bilinearly sample one destination pixel at pixel centres
 *
 * @param[in]     src 源图像 / Source image
 * @param[in]     x0 左列索引（已夹取）/ Left column index, already clamped
 * @param[in]     y0 上行索引（已夹取）/ Upper row index, already clamped
 * @param[in]     x1 右列索引（已夹取）/ Right column index, already clamped
 * @param[in]     y1 下行索引（已夹取）/ Lower row index, already clamped
 * @param[in]     fx 水平小数 / Horizontal fraction
 * @param[in]     fy 垂直小数 / Vertical fraction
 *
 * @return 打包后的 `0xAARRGGBB` 目标像素（权重和为 0 时为 0）/ The packed `0xAARRGGBB` destination pixel, or 0 when the weight sum is 0
 *
 * @note 每个样本权重乘以其自身 alpha，透明像素不会把颜色拖向黑色 / Each sample's weight is scaled by its own alpha so transparent pixels do not drag the colour towards black
 *
 * @see hpe_image_scale pack_rgba
 */
static uint32_t scale_sample(const HpeImage *src, int x0, int y0, int x1, int y1, float fx, float fy)
{
    uint32_t p00 = src->pixels[(size_t)y0 * src->width + x0];
    uint32_t p10 = src->pixels[(size_t)y0 * src->width + x1];
    uint32_t p01 = src->pixels[(size_t)y1 * src->width + x0];
    uint32_t p11 = src->pixels[(size_t)y1 * src->width + x1];
    float w00 = (1.0f - fx) * (1.0f - fy) * (float)((p00 >> 24) & 0xFF);
    float w10 = fx * (1.0f - fy) * (float)((p10 >> 24) & 0xFF);
    float w01 = (1.0f - fx) * fy * (float)((p01 >> 24) & 0xFF);
    float w11 = fx * fy * (float)((p11 >> 24) & 0xFF);
    float wsum = w00 + w10 + w01 + w11;
    float r = 0, g = 0, b = 0, wa = 0;

    if (wsum <= 0.0f)
        return 0;
    r = (float)((p00 >> 16) & 0xFF) * w00 + (float)((p10 >> 16) & 0xFF) * w10 +
        (float)((p01 >> 16) & 0xFF) * w01 + (float)((p11 >> 16) & 0xFF) * w11;
    g = (float)((p00 >> 8) & 0xFF) * w00 + (float)((p10 >> 8) & 0xFF) * w10 +
        (float)((p01 >> 8) & 0xFF) * w01 + (float)((p11 >> 8) & 0xFF) * w11;
    b = (float)(p00 & 0xFF) * w00 + (float)(p10 & 0xFF) * w10 + (float)(p01 & 0xFF) * w01 +
        (float)(p11 & 0xFF) * w11;
    wa = wsum / HPE_CHANNEL_MAXF;
    return pack_rgba((uint32_t)((r / wsum) + 0.5f), (uint32_t)((g / wsum) + 0.5f),
                     (uint32_t)((b / wsum) + 0.5f), (uint32_t)(wa + 0.5f));
}

/**
 * @brief 把图像缩放为指定尺寸 / Scale an image to a given size
 *
 * @param[in]     src 源图像 / Source image
 * @param[in]     w 目标宽度 / Target width
 * @param[in]     h 目标高度 / Target height
 * @param[out]    out 接收缩放结果 / Receives the scaled image
 *
 * @return 成功返回 1，参数非法或分配失败返回 0 / 1 on success, 0 on invalid arguments or allocation failure
 *
 * @note 按像素中心双线性采样，并保留源图像格式与帧数 / Samples bilinearly at pixel centres and preserves the source format and frame count
 */
int hpe_image_scale(const HpeImage *src, int w, int h, HpeImage *out)
{
    uint32_t *dst = NULL;
    int x = 0, y = 0;

    if (!src || !src->pixels || !out || w <= 0 || h <= 0 || src->width <= 0 || src->height <= 0)
        return 0;
    dst = (uint32_t *)hpe_alloc((size_t)w * (size_t)h * sizeof(uint32_t));
    if (!dst)
        return 0;

    for (y = 0; y < h; y++) {
        /* sample at pixel centres so the result is symmetric */
        float sy = ((float)y + 0.5f) * (float)src->height / (float)h - 0.5f;
        int y0 = (int)floorf(sy);
        float fy = sy - (float)y0;
        int y1 = y0 + 1;
        y0 = scale_clamp(y0, src->height);
        y1 = scale_clamp(y1, src->height);
        for (x = 0; x < w; x++) {
            float sx = ((float)x + 0.5f) * (float)src->width / (float)w - 0.5f;
            int x0 = (int)floorf(sx);
            float fx = sx - (float)x0;
            int x1 = x0 + 1;
            dst[(size_t)y * w + x] =
                scale_sample(src, scale_clamp(x0, src->width), y0, scale_clamp(x1, src->width), y1,
                             fx, fy);
        }
    }

    out->width = w;
    out->height = h;
    out->pixels = dst;
    out->owned = 1;
    out->format = src->format;
    out->frame_count = src->frame_count;
    return 1;
}

/**
 * @brief 释放解码图像持有的像素 / Release the pixels owned by a decoded image
 *
 * @param[in,out] img 待释放的图像，可为 NULL / Image to release, may be NULL
 *
 * @note 只释放 owned 的像素并把结构重置为空 / Only owned pixels are freed and the struct is reset to empty
 */
void hpe_image_free(HpeImage *img)
{
    if (!img)
        return;
    if (img->owned && img->pixels)
        hpe_free(img->pixels);
    img->pixels = NULL;
    img->width = 0;
    img->height = 0;
    img->owned = 0;
}
/* ------------------------------------------------------------------ */


/* decoding entry points                                               */

/**
 * @brief 按嗅探到的魔数分派解码器 / Dispatch on the sniffed magic to the matching decoder
 *
 * @param[in]     data 图像字节 / Image bytes
 * @param[in]     len 字节数 / Byte count
 * @param[in]     hint 字节不可判定时的格式提示 / Format hint used when the bytes are inconclusive
 * @param[out]    out 接收解码结果 / Receives the decoded image
 *
 * @return 成功返回 1，失败或格式未知返回 0 / 1 on success, 0 on failure or an unknown format
 */
static int decode_any(const uint8_t *data, size_t len, HpeImageFormat hint, HpeImage *out)
{
    ByteReader br = {0};
    HpeImageFormat f = hpe_image_sniff_format(data, len);
    if (f == HPE_IMG_UNKNOWN)
        f = hint;
    if (f == HPE_IMG_UNKNOWN)
        return 0;
    br_init(&br, data, len);
    switch (f) {
    case HPE_IMG_PNG:
        return decode_png(&br, out);
    case HPE_IMG_JPEG:
        return decode_jpeg(&br, out);
    case HPE_IMG_GIF:
        return decode_gif(&br, out);
    case HPE_IMG_BMP:
        return decode_bmp(&br, out);
    default:
        return 0;
    }
}

/**
 * @brief 从内存解码一张图像 / Decode an image from memory
 *
 * @param[in]     data 图像字节 / Image bytes
 * @param[in]     len 字节数 / Byte count
 * @param[in]     hint 格式提示 / Format hint
 * @param[out]    out 接收解码结果 / Receives the decoded image
 *
 * @return 成功返回 1，参数非法或解码失败返回 0 / 1 on success, 0 on invalid arguments or a decode failure
 */
int hpe_image_decode(const uint8_t *data, size_t len, HpeImageFormat hint, HpeImage *out)
{
    if (!data || len < 8 || !out)
        return 0;
    return decode_any(data, len, hint, out);
}

/**
 * @brief 从文件加载并解码图像 / Load and decode an image from a file
 *
 * @param[in]     path 文件路径 / File path
 * @param[in]     hint 格式提示 / Format hint
 * @param[out]    out 接收解码结果 / Receives the decoded image
 *
 * @return 成功返回 1，失败返回 0 / 1 on success, 0 on failure
 *
 * @note `hint` 为 HPE_IMG_UNKNOWN 时按扩展名推断 / The format is inferred from the extension when `hint` is HPE_IMG_UNKNOWN
 */
int hpe_image_load_file(const char *path, HpeImageFormat hint, HpeImage *out)
{
    size_t size = 0;
    char *buf = NULL;
    int ok = 0;
    if (!path || !out)
        return 0;
    buf = hpe_read_file(path, &size);
    if (!buf)
        return 0;
    if (getenv("HPE_TRACE_IMAGE"))
        fprintf(stderr, "image decode: %s (%zu bytes)\n", path, size);
    if (hint == HPE_IMG_UNKNOWN)
        hint = hpe_image_format_from_path(path);
    ok = decode_any((const uint8_t *)buf, size, hint, out);
    hpe_free(buf);
    return ok;
}

/* decoded-image cache                                                 */

typedef struct ImageCacheEntry {
    char *path;
    HpeImageFormat hint;
    int want_w, want_h;
    HpeImage image;
    struct ImageCacheEntry *next;
} ImageCacheEntry;

struct HpeImageCache {
    ImageCacheEntry *head;
    int count;
};

/**
 * @brief 创建一个解码图像缓存 / Create a decoded-image cache
 *
 * @return 新建的空缓存；分配失败返回 NULL / The new empty cache, or NULL on allocation failure
 */
HpeImageCache *hpe_image_cache_new(void)
{
    return (HpeImageCache *)hpe_calloc(1, sizeof(HpeImageCache));
}

/**
 * @brief 释放缓存及其内所有图像 / Free a cache and every image it holds
 *
 * @param[in,out] cache 待释放的缓存，可为 NULL / Cache to free, may be NULL
 */
void hpe_image_cache_free(HpeImageCache *cache)
{
    ImageCacheEntry *e = NULL;
    if (!cache)
        return;
    e = cache->head;
    while (e) {
        ImageCacheEntry *next = e->next;
        hpe_image_free(&e->image);
        hpe_free(e->path);
        hpe_free(e);
        e = next;
    }
    hpe_free(cache);
}

/**
 * @brief 返回缓存中的图像个数 / Return the number of images in the cache
 *
 * @param[in]     cache 缓存 / The cache
 *
 * @return 条目数；`cache` 为 NULL 时返回 0 / The entry count, or 0 when `cache` is NULL
 */
int hpe_image_cache_count(const HpeImageCache *cache)
{
    return cache ? cache->count : 0;
}

/**
 * @brief 按路径取得解码图像，未命中则解码并缓存 / Get a decoded image by path, decoding and caching it on a miss
 *
 * @param[in,out] cache 缓存 / The cache
 * @param[in]     path 文件路径 / File path
 * @param[in]     hint 格式提示 / Format hint
 * @param[in]     want_w 期望宽度，<=0 表示原宽 / Desired width, <=0 for the intrinsic one
 * @param[in]     want_h 期望高度，<=0 表示原高 / Desired height, <=0 for the intrinsic one
 *
 * @return 缓存内的图像指针；失败返回 NULL / A pointer to the cached image, or NULL on failure
 *
 * @note 缓存键保存调用方的原始 hint，且需宽高同时给定才会缩放 / The cache key keeps the caller's original hint and scaling needs both width and height given
 */
const HpeImage *hpe_image_cache_get(HpeImageCache *cache, const char *path, HpeImageFormat hint,
                                    int want_w, int want_h)
{
    ImageCacheEntry *e = NULL;
    HpeImage decoded = {0};
    HpeImageFormat stored = {0};
    if (!cache || !path)
        return NULL;

    for (e = cache->head; e; e = e->next) {
        if (e->want_w == want_w && e->want_h == want_h && e->hint == hint &&
            strcmp(e->path, path) == 0) {
            if (getenv("HPE_TRACE_IMAGE"))
                fprintf(stderr, "cache hit: %s (count=%d)\n", path, cache->count);
            return &e->image;
        }
    }
    if (getenv("HPE_TRACE_IMAGE"))
        fprintf(stderr, "cache miss: %s (count=%d)\n", path, cache->count);

    /* the key keeps the caller's hint verbatim: lookups always come in with the
     * same argument, so storing the sniffed format would make every later
     * lookup with HPE_IMG_UNKNOWN miss forever / 缓存键保存调用方的原始 hint：
     * 查找参数恒定，若存嗅探出的格式则后续 UNKNOWN 查找永不命中 */
    stored = hint;
    if (hint == HPE_IMG_UNKNOWN)
        hint = hpe_image_format_from_path(path);
    memset(&decoded, 0, sizeof(decoded));
    if (!hpe_image_load_file(path, hint, &decoded))
        return NULL;

    if (want_w > 0 && want_h > 0 && (decoded.width != want_w || decoded.height != want_h)) {
        HpeImage scaled = {0};
        memset(&scaled, 0, sizeof(scaled));
        if (hpe_image_scale(&decoded, want_w, want_h, &scaled)) {
            hpe_image_free(&decoded);
            decoded = scaled;
        }
    }

    e = (ImageCacheEntry *)hpe_calloc(1, sizeof(ImageCacheEntry));
    if (!e) {
        hpe_image_free(&decoded);
        return NULL;
    }
    e->path = hpe_strdup(path);
    e->hint = stored;
    e->want_w = want_w;
    e->want_h = want_h;
    e->image = decoded;
    e->next = cache->head;
    cache->head = e;
    cache->count++;
    return &e->image;
}

/* document resource resolution                                        */

/* The base directory the current document resolves relative image URLs
 * against. Layout and paint both need it, and neither reaches into the engine,
 * so it lives here next to the cache -- the same pattern hpe_font.c uses for
 * its process-global font cache. */
static char g_image_base_dir[1024] = {0};
static HpeImageCache *g_image_cache = NULL;

/**
 * @brief 设置解析相对图像 URL 的基准目录 / Set the base directory for resolving relative image URLs
 *
 * @param[in]     dir 基准目录，NULL 视为空 / Base directory, NULL becomes empty
 */
void hpe_image_set_base_dir(const char *dir)
{
    snprintf(g_image_base_dir, sizeof(g_image_base_dir), "%s", dir ? dir : "");
}

/**
 * @brief 返回当前的图像基准目录 / Return the current image base directory
 *
 * @return 以 NUL 结尾的基准目录 / The NUL-terminated base directory
 */
const char *hpe_image_base_dir(void)
{
    return g_image_base_dir;
}

/**
 * @brief 去掉 URL 两端空白与成对引号 / Strip surrounding whitespace and an optional quote pair
 *
 * @param[in,out] src 指向 URL 起始的指针，就地前移到去空白后的首字符 / Pointer to the URL start, advanced past leading whitespace
 * @param[in]     out 接收去引号后的字节数 / Receives the length after quote removal
 *
 * @return 去空白与引号后的文本长度（不含结尾 NUL）/ Length after stripping, excluding any terminating NUL
 *
 * @note 只处理 ASCII 空白（空格 / Tab / CR / LF）；首尾引号须成对且相同才剥 / Handles ASCII whitespace only; a quote pair is stripped only when both ends match
 *
 * @see hpe_image_resolve_url
 */
static size_t strip_url_noise(const char **src, size_t *out)
{
    const char *s = *src;
    size_t n = 0;
    while (*s && (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r'))
        s++;
    n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\n' || s[n - 1] == '\r'))
        n--;
    if (n >= 2 && (s[0] == '"' || s[0] == '\'') && s[n - 1] == s[0]) {
        s++;
        n -= 2;
    }
    *src = s;
    *out = n;
    return n;
}

/**
 * @brief 判断 URL 是否带 scheme（排除 Windows 盘符）/ Test whether a URL carries a scheme, excluding a Windows drive letter
 *
 * @param[in]     buf URL 文本（已去空白引号）/ URL text, already stripped
 * @param[in]     n 文本长度 / Text length
 *
 * @return scheme 冒号位置（0 基），无 scheme 或为盘符时返回 -1 / The scheme colon index, or -1 when absent or a drive letter
 *
 * @note `C:\...` / `c:\...` 视为绝对路径而非 scheme / `C:\...` and `c:\...` are treated as absolute paths, not schemes
 *
 * @see hpe_image_resolve_url
 */
static int url_scheme_colon(const char *buf, size_t n)
{
    size_t i = 0, j = 0;
    int is_drive = 0;
    for (i = 0; i + 1 < n; i++)
        if (buf[i] == ':')
            break;
    if (i + 1 >= n)
        return -1;
    /* a single leading letter followed by ':' is a drive letter, not a scheme */
    is_drive = (i == 1 && ((buf[0] >= 'A' && buf[0] <= 'Z') ||
                           (buf[0] >= 'a' && buf[0] <= 'z')));
    if (is_drive)
        return -1;
    for (j = 0; j < i; j++) {
        char c = buf[j];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
              c == '+' || c == '-' || c == '.'))
            return -1;
    }
    return (int)i;
}

/**
 * @brief 解析 `file:` URL，其余 scheme 一律不支持 / Resolve a `file:` URL; every other scheme is unsupported
 *
 * @param[in]     buf URL 文本 / URL text
 * @param[in]     colon scheme 冒号位置 / Scheme colon index
 * @param[out]    out 接收解析结果的缓冲 / Buffer that receives the resolved path
 * @param[in]     out_size 缓冲容量 / Buffer capacity
 *
 * @return 解析出非空路径返回 1，否则 0 / 1 when a non-empty path was produced, otherwise 0
 *
 * @note `file:///x` 的多余前导 `/` 会被剥离 / Redundant leading slashes of `file:///x` are stripped
 *
 * @see hpe_image_resolve_url url_scheme_colon
 */
static int url_resolve_scheme(const char *buf, int colon, char *out, size_t out_size)
{
    const char *p = NULL;
    if (!(colon == 5 && hpe_str_ieq_n(buf, "file:", 5)))
        return 0;
    p = buf + 5;
    while (*p == '/')
        p++;
    snprintf(out, out_size, "%s", p);
    return out[0] != '\0';
}

/**
 * @brief 把图像 URL 解析为可加载的路径 / Resolve an image URL to a loadable path
 *
 * @param[in]     src 源 URL / Source URL
 * @param[out]    out 接收解析结果 / Receives the resolved path
 * @param[in]     out_size 输出缓冲容量 / Output buffer capacity
 *
 * @return 解析出路径返回 1，否则 0 / 1 when a path was produced, otherwise 0
 *
 * @note 支持绝对路径、相对路径与 `file:` URL；其它 scheme 不支持，纯片段引用返回 0 / Handles absolute paths, relative paths and `file:` URLs, rejects every other scheme and returns 0 for a fragment-only reference
 */
int hpe_image_resolve_url(const char *src, char *out, size_t out_size)
{
    char buf[1024] = {0};
    size_t n = 0;
    int colon = 0;

    if (!src || !out || out_size == 0)
        return 0;
    out[0] = '\0';
    strip_url_noise(&src, &n);
    if (n == 0 || n >= sizeof(buf))
        return 0;
    memcpy(buf, src, n);
    buf[n] = '\0';

    if (buf[0] == '#') /* a fragment-only reference names nothing to load */
        return 0;
    colon = url_scheme_colon(buf, n);
    if (colon >= 0)
        return url_resolve_scheme(buf, colon, out, out_size);

    if (hpe_path_is_absolute(buf)) {
        snprintf(out, out_size, "%s", buf);
        return 1;
    }
    hpe_path_join(out, out_size, g_image_base_dir[0] ? g_image_base_dir : ".", buf);
    return 1;
}

/**
 * @brief 返回进程共享的图像缓存，必要时创建 / Return the process-shared image cache, creating it on demand
 *
 * @return 共享缓存指针 / Pointer to the shared cache
 */
HpeImageCache *hpe_image_shared_cache(void)
{
    if (!g_image_cache)
        g_image_cache = hpe_image_cache_new();
    return g_image_cache;
}

/**
 * @brief 释放共享缓存并清空基准目录 / Free the shared cache and clear the base directory
 */
void hpe_image_shutdown(void)
{
    if (g_image_cache) {
        hpe_image_cache_free(g_image_cache);
        g_image_cache = NULL;
    }
    g_image_base_dir[0] = '\0';
}
