/* Hope UI Engine - canvas toDataURL() PNG encoder (v0.34)
 *
 * The encoder emits an 8-bit RGBA PNG whose IDAT payload uses *stored* deflate
 * blocks. That keeps the writer tiny (no compressor) while staying fully
 * spec-conformant: every PNG decoder accepts stored blocks.
 */
#include "canvas/hpe_canvas.h"

#include <string.h>

#include "base/hpe_util.h"

/* PNG 签名 8 字节 / The 8-byte PNG signature. */
static const uint8_t k_png_sig[8] = "\x89PNG\r\n\x1a\n";
/* 位深与颜色类型：8 位 RGBA / Bit depth and colour type: 8-bit RGBA. */
#define PNG_BIT_DEPTH 8
#define PNG_COLOR_RGBA 6
/* deflate stored 块的最大负载 / Maximum payload of one stored deflate block. */
#define PNG_STORED_MAX 65535
/* zlib 头：CMF 0x78 + 满足 (CMF<<8|FLG)%31==0 的 FLG 0x01 / zlib header bytes. */
#define PNG_ZLIB_CMF 0x78
#define PNG_ZLIB_FLG 0x01
/* deflate 位头：BFINAL | BTYPE=00（stored）/ deflate block header for a stored block. */
#define PNG_BLOCK_STORED 0x00
#define PNG_BLOCK_STORED_FINAL 0x01
/* 每行前缀的 filter 类型 0（none）/ Per-row filter byte, 0 = none. */
#define PNG_FILTER_NONE 0
/* base64 每 3 字节输入输出 4 字符 / Bytes per base64 group. */
#define PNG_B64_GROUP 3
#define PNG_B64_QUAD 4
/* CRC32 / adler32 常数（规范值）/ Spec constants for CRC32 and adler32. */
#define PNG_CRC32_POLY 0xEDB88320u
#define PNG_CRC32_INIT 0xFFFFFFFFu
#define PNG_ADLER_MOD 65521u
#define PNG_WIDTH 4
#define PNG_U32_MASK 0xFFu

/** 可增长字节缓冲 / A growable byte buffer. */
typedef struct PngBuf {
    uint8_t *p;
    size_t len;
    size_t cap;
} PngBuf;

/**
 * @brief 向缓冲追加字节 / Append bytes to a buffer
 *
 * @param[in,out] b 目标缓冲 / Target buffer
 * @param[in]     d 源字节 / Source bytes
 * @param[in]     n 字节数 / Byte count
 *
 * @return 成功返回 0，内存不足返回 -1 / 0 on success, -1 when allocation fails
 */
static int buf_add(PngBuf *b, const uint8_t *d, size_t n)
{
    uint8_t *np = NULL;
    if (n == 0)
        return 0;
    np = (uint8_t *)hpe_grow(b->p, &b->cap, b->len + n, 1);
    if (!np)
        return -1;
    b->p = np;
    memcpy(b->p + b->len, d, n);
    b->len += n;
    return 0;
}

/**
 * @brief 追加一个 32 位大端整数 / Append one big-endian 32-bit integer
 *
 * @param[in,out] b 目标缓冲 / Target buffer
 * @param[in]     v 数值 / Value
 *
 * @return 成功返回 0 / 0 on success
 */
static int buf_u32be(PngBuf *b, uint32_t v)
{
    uint8_t tmp[PNG_WIDTH] = {
        (uint8_t)((v >> 24) & PNG_U32_MASK), (uint8_t)((v >> 16) & PNG_U32_MASK),
        (uint8_t)((v >> 8) & PNG_U32_MASK), (uint8_t)(v & PNG_U32_MASK)};
    return buf_add(b, tmp, sizeof(tmp));
}

/**
 * @brief 计算 CRC32（逐位，表省内存）/ Compute CRC32 bitwise
 *
 * @param[in] d 数据 / Data
 * @param[in] n 字节数 / Byte count
 *
 * @return CRC32 值 / The CRC32 value
 */
static uint32_t crc32_of(const uint8_t *d, size_t n)
{
    uint32_t crc = PNG_CRC32_INIT;
    size_t i = 0;
    int k = 0;
    for (i = 0; i < n; i++) {
        crc ^= d[i];
        for (k = 0; k < 8; k++)
            crc = (crc & 1u) ? (crc >> 1) ^ PNG_CRC32_POLY : crc >> 1;
    }
    return crc ^ PNG_CRC32_INIT;
}

/**
 * @brief 计算 adler32 / Compute adler32
 *
 * @param[in] d 数据 / Data
 * @param[in] n 字节数 / Byte count
 *
 * @return adler32 值 / The adler32 value
 */
static uint32_t adler32_of(const uint8_t *d, size_t n)
{
    uint32_t a = 1, b = 0;
    size_t i = 0;
    for (i = 0; i < n; i++) {
        a = (a + d[i]) % PNG_ADLER_MOD;
        b = (b + a) % PNG_ADLER_MOD;
    }
    return (b << 16) | a;
}

/**
 * @brief 追加一个 PNG 块（长度 + 类型 + 数据 + CRC）/ Append one PNG chunk
 *
 * @param[in,out] out 输出缓冲 / Output buffer
 * @param[in]     type 4 字节块类型 / Four-byte chunk type
 * @param[in]     data 块数据，可为 `NULL` / Chunk data, may be NULL
 * @param[in]     len 数据长度 / Data length
 *
 * @return 成功返回 0，内存不足返回 -1 / 0 on success, -1 when allocation fails
 */
static int png_chunk(PngBuf *out, const char *type, const uint8_t *data, size_t len)
{
    uint8_t *body = NULL;
    size_t body_len = len + PNG_WIDTH;
    uint32_t crc = 0;
    if (buf_u32be(out, (uint32_t)len) != 0)
        return -1;
    body = (uint8_t *)hpe_calloc(body_len, 1);
    if (!body)
        return -1;
    memcpy(body, type, PNG_WIDTH);
    if (len)
        memcpy(body + PNG_WIDTH, data, len);
    crc = crc32_of(body, body_len);
    if (buf_add(out, body, body_len) != 0 || buf_u32be(out, crc) != 0) {
        hpe_free(body);
        return -1;
    }
    hpe_free(body);
    return 0;
}

/**
 * @brief 把画布像素打包成「过滤字节 + RGBA」的原始扫描线数据 / Pack the canvas into filtered RGBA rows
 *
 * @param[in]     c 绘制表面 / The drawing surface
 * @param[in,out] raw 输出缓冲 / Output buffer
 *
 * @return 成功返回 0，内存不足返回 -1 / 0 on success, -1 when allocation fails
 *
 * @note 每行前加一个 0（无过滤）；像素按 R,G,B,A 输出 / Each row is prefixed with filter 0 and pixels are
 *       written as R,G,B,A
 */
static int png_raw_rows(const HpeCanvas *c, PngBuf *raw)
{
    int y = 0, x = 0;
    size_t row_bytes = (size_t)c->pm.width * PNG_WIDTH;
    uint8_t *row = (uint8_t *)hpe_calloc(row_bytes + 1, 1);
    if (!row)
        return -1;
    for (y = 0; y < c->pm.height; y++) {
        row[0] = PNG_FILTER_NONE;
        for (x = 0; x < c->pm.width; x++) {
            uint32_t p = c->pm.pixels[(size_t)y * (size_t)c->pm.width + (size_t)x];
            row[1 + (size_t)x * PNG_WIDTH + 0] = (uint8_t)((p >> 16) & PNG_U32_MASK);
            row[1 + (size_t)x * PNG_WIDTH + 1] = (uint8_t)((p >> 8) & PNG_U32_MASK);
            row[1 + (size_t)x * PNG_WIDTH + 2] = (uint8_t)(p & PNG_U32_MASK);
            row[1 + (size_t)x * PNG_WIDTH + 3] = (uint8_t)((p >> 24) & PNG_U32_MASK);
        }
        if (buf_add(raw, row, row_bytes + 1) != 0) {
            hpe_free(row);
            return -1;
        }
    }
    hpe_free(row);
    return 0;
}

/**
 * @brief 把原始数据包进 zlib stored 流（含 adler32）/ Wrap raw bytes in a zlib stored stream
 *
 * @param[in]     raw 原始扫描线数据 / Raw scanline data
 * @param[in,out] z 输出缓冲 / Output buffer
 *
 * @return 成功返回 0，内存不足返回 -1 / 0 on success, -1 when allocation fails
 */
static int png_idat(const PngBuf *raw, PngBuf *z)
{
    size_t off = 0;
    uint8_t head[2] = {PNG_ZLIB_CMF, PNG_ZLIB_FLG};
    if (buf_add(z, head, sizeof(head)) != 0)
        return -1;
    while (off < raw->len) {
        size_t n = raw->len - off;
        uint8_t blk[5] = {0};
        size_t left = 0;
        if (n > PNG_STORED_MAX)
            n = PNG_STORED_MAX;
        left = off + n >= raw->len ? 0 : 1;
        blk[0] = (uint8_t)(left ? PNG_BLOCK_STORED : PNG_BLOCK_STORED_FINAL);
        blk[1] = (uint8_t)(n & PNG_U32_MASK);
        blk[2] = (uint8_t)((n >> 8) & PNG_U32_MASK);
        blk[3] = (uint8_t)(~n & PNG_U32_MASK);
        blk[4] = (uint8_t)((~n >> 8) & PNG_U32_MASK);
        if (buf_add(z, blk, sizeof(blk)) != 0 || buf_add(z, raw->p + off, n) != 0)
            return -1;
        off += n;
    }
    return buf_u32be(z, adler32_of(raw->p, raw->len));
}

/**
 * @brief base64 编码 / Base64-encode bytes
 *
 * @param[in]     src 源字节 / Source bytes
 * @param[in]     n 字节数 / Byte count
 * @param[in,out] out 输出缓冲（收到 NUL 之前的字符）/ Output buffer
 *
 * @return 写出的字符数 / Characters written
 */
static size_t b64_encode(const uint8_t *src, size_t n, uint8_t *out)
{
    static const char *tab = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t i = 0, o = 0;
    for (i = 0; i + 2 < n; i += PNG_B64_GROUP) {
        uint32_t v = ((uint32_t)src[i] << 16) | ((uint32_t)src[i + 1] << 8) | src[i + 2];
        out[o++] = (uint8_t)tab[(v >> 18) & 63u];
        out[o++] = (uint8_t)tab[(v >> 12) & 63u];
        out[o++] = (uint8_t)tab[(v >> 6) & 63u];
        out[o++] = (uint8_t)tab[v & 63u];
    }
    if (i < n) {
        uint32_t v = (uint32_t)src[i] << 16;
        if (i + 1 < n)
            v |= (uint32_t)src[i + 1] << 8;
        out[o++] = (uint8_t)tab[(v >> 18) & 63u];
        out[o++] = (uint8_t)tab[(v >> 12) & 63u];
        out[o++] = (uint8_t)(i + 1 < n ? tab[(v >> 6) & 63u] : '=');
        out[o++] = (uint8_t)'=';
    }
    out[o] = 0;
    return o;
}

/**
 * @brief 填写 IHDR 数据（宽、高、位深、颜色类型）/ Fill the IHDR payload
 *
 * @param[in]  w 宽度 / Width
 * @param[in]  h 高度 / Height
 * @param[out] out 13 字节 IHDR 数据 / The 13-byte IHDR payload
 */
static void png_fill_ihdr(int w, int h, uint8_t *out)
{
    out[0] = (uint8_t)((w >> 24) & PNG_U32_MASK);
    out[1] = (uint8_t)((w >> 16) & PNG_U32_MASK);
    out[2] = (uint8_t)((w >> 8) & PNG_U32_MASK);
    out[3] = (uint8_t)(w & PNG_U32_MASK);
    out[4] = (uint8_t)((h >> 24) & PNG_U32_MASK);
    out[5] = (uint8_t)((h >> 16) & PNG_U32_MASK);
    out[6] = (uint8_t)((h >> 8) & PNG_U32_MASK);
    out[7] = (uint8_t)(h & PNG_U32_MASK);
    out[8] = PNG_BIT_DEPTH;
    out[9] = PNG_COLOR_RGBA;
    out[10] = 0; /* 压缩方法 deflate / Deflate only */
    out[11] = 0; /* 过滤方法 0 / Filter method 0 */
    out[12] = 0; /* 非隔行 / Non-interlaced */
}

/**
 * @brief 生成完整 PNG 字节流 / Produce the complete PNG byte stream
 *
 * @param[in]     c 绘制表面 / The drawing surface
 * @param[in,out] out 输出缓冲 / Output buffer
 *
 * @return 成功返回 0，失败返回 -1 / 0 on success, -1 on failure
 */
static int png_stream(const HpeCanvas *c, PngBuf *out)
{
    PngBuf raw = {0}, z = {0};
    uint8_t ihdr[13] = {0};
    int rc = -1;
    png_fill_ihdr(c->pm.width, c->pm.height, ihdr);
    if (buf_add(out, k_png_sig, sizeof(k_png_sig)) != 0)
        goto done;
    if (png_chunk(out, "IHDR", ihdr, sizeof(ihdr)) != 0)
        goto done;
    if (png_raw_rows(c, &raw) != 0)
        goto done;
    if (png_idat(&raw, &z) != 0)
        goto done;
    if (png_chunk(out, "IDAT", z.p, z.len) != 0)
        goto done;
    if (png_chunk(out, "IEND", NULL, 0) != 0)
        goto done;
    rc = 0;
done:
    hpe_free(raw.p);
    hpe_free(z.p);
    return rc;
}

/**
 * @brief 把画布编码成 `data:image/png;base64,...` / Encode the canvas as a `data:image/png;base64,...` string
 *
 * @param[in] c 绘制表面 / The drawing surface
 *
 * @return 以 `hpe_alloc` 分配的字符串，失败返回 `NULL` / A string allocated with `hpe_alloc`, or `NULL`
 *
 * @note 空画布返回 `NULL`；调用方负责 `hpe_free` / An empty canvas yields `NULL`; the caller frees the result
 */
char *hpe_canvas_to_data_url(HpeCanvas *c)
{
    static const char *prefix = "data:image/png;base64,";
    PngBuf out = {0};
    char *res = NULL;
    size_t plen = strlen(prefix);
    if (!c || !c->pm.pixels || c->pm.width <= 0 || c->pm.height <= 0)
        return NULL;
    if (png_stream(c, &out) != 0) {
        hpe_free(out.p);
        return NULL;
    }
    res = (char *)hpe_calloc(plen + (out.len + 2) / PNG_B64_GROUP * PNG_B64_QUAD + 1, 1);
    if (res) {
        memcpy(res, prefix, plen);
        b64_encode(out.p, out.len, (uint8_t *)res + plen);
    }
    hpe_free(out.p);
    return res;
}
