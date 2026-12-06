/* Hope UI Engine - <audio>/<video> media state (v0.35)
 *
 * 无平台音频输出：这里只负责本地 WAV 头解析得到时长、播放时间轴推进与控件命中。
 * There is no platform audio output; this module parses local WAV headers for
 * duration, advances the timeline and resolves control hits.
 */
#include "html/hpe_html_media.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/hpe_util.h"
#include "platform/hpe_platform.h"
#include "render/hpe_image.h"

/* 同时跟踪的媒体元素上限 / Maximum number of tracked media elements */
#define HPE_MEDIA_MAX 32
/* src 缓存长度 / Cached src length */
#define HPE_MEDIA_URL_MAX 512
/* 本地路径缓冲长度 / Local path buffer length */
#define HPE_MEDIA_PATH_MAX 1024
/* RIFF 头固定长度 / Fixed RIFF header size */
#define HPE_WAV_RIFF_HEADER 12
/* 每个 chunk 的头部长度 / Per-chunk header size */
#define HPE_WAV_CHUNK_HEADER 8
/* fmt chunk 至少含 16 字节参数 / Minimum fmt chunk payload */
#define HPE_WAV_FMT_MIN 16
/* byte rate 在 fmt 载荷中的偏移 / Offset of byte rate inside the fmt payload */
#define HPE_WAV_BYTE_RATE_OFFSET 8
/* FourCC 长度 / FourCC length */
#define HPE_WAV_TAG_SIZE 4

typedef struct {
    HpeDomNode *node;
    char src[HPE_MEDIA_URL_MAX];
    HpeMediaState st;
} HpeMediaEntry;

static HpeMediaEntry g_media[HPE_MEDIA_MAX] = {{0}};
static int g_media_count = 0;

/**
 * @brief 读小端 32 位整数 / Read a little-endian 32-bit integer
 *
 * @param[in] p 字节指针 / Byte pointer
 *
 * @return 解析出的整数 / The decoded integer
 */
static unsigned int media_le32(const unsigned char *p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8) |
           ((unsigned int)p[2] << 16) | ((unsigned int)p[3] << 24);
}

/**
 * @brief 从 WAV 字节求时长 / Derive the duration from WAV bytes
 *
 * @param[in] p WAV 数据 / WAV bytes
 * @param[in] n 字节数 / Byte count
 *
 * @return 秒数，解析失败返回 0 / Duration in seconds, 0 on failure
 */
static double media_wav_duration(const unsigned char *p, size_t n)
{
    size_t i = HPE_WAV_RIFF_HEADER;
    unsigned int rate = 0;
    size_t bytes = 0;
    if (n < HPE_WAV_RIFF_HEADER || memcmp(p, "RIFF", HPE_WAV_TAG_SIZE) ||
        memcmp(p + 8, "WAVE", HPE_WAV_TAG_SIZE))
        return 0;
    while (i + HPE_WAV_CHUNK_HEADER <= n) {
        size_t len = (size_t)media_le32(p + i + HPE_WAV_TAG_SIZE);
        if (!memcmp(p + i, "fmt ", HPE_WAV_TAG_SIZE) &&
            i + HPE_WAV_CHUNK_HEADER + HPE_WAV_FMT_MIN <= n)
            rate = media_le32(p + i + HPE_WAV_CHUNK_HEADER + HPE_WAV_BYTE_RATE_OFFSET);
        if (!memcmp(p + i, "data", HPE_WAV_TAG_SIZE)) {
            bytes = len;
            break;
        }
        if (len > n - i - HPE_WAV_CHUNK_HEADER)
            break;
        i += HPE_WAV_CHUNK_HEADER + len + (len & 1);
    }
    return rate > 0 ? (double)bytes / (double)rate : 0.0;
}

/**
 * @brief 探测本地媒体文件的时长 / Probe a local media file for its duration
 *
 * @param[in] src 媒体 src / Media src
 *
 * @return 秒数，未知返回 0 / Duration in seconds, 0 when unknown
 */
static double media_probe(const char *src)
{
    char path[HPE_MEDIA_PATH_MAX] = {0};
    char *data = NULL;
    size_t n = 0;
    double d = 0.0;
    if (!src || !*src || !hpe_image_resolve_url(src, path, sizeof(path)))
        return 0.0;
    data = hpe_read_file(path, &n);
    if (!data)
        return 0.0;
    d = media_wav_duration((const unsigned char *)data, n);
    hpe_free(data);
    return d;
}

/**
 * @brief 节点是否是媒体元素 / Test whether a node is a media element
 *
 * @param[in] node DOM 节点 / DOM node
 *
 * @return 是 `<audio>` / `<video>` 返回 1 / 1 for `<audio>` or `<video>`
 */
static int media_is_element(const HpeDomNode *node)
{
    return node && node->tag &&
           (!strcmp(node->tag, "audio") || !strcmp(node->tag, "video"));
}

/**
 * @brief 取节点关联的媒体状态 / Get the playback state associated with a node
 *
 * @param[in,out] node `<audio>` / `<video>` 节点 / An `<audio>` or `<video>` node
 * @param[in]     create 不存在时是否创建 / Whether to create a missing entry
 *
 * @return 状态指针或 NULL / The state or NULL
 */
HpeMediaState *hpe_media_state(HpeDomNode *node, int create)
{
    const char *src = NULL;
    int i = 0;
    if (!media_is_element(node))
        return NULL;
    src = hpe_dom_attr(node, "src");
    for (i = 0; i < g_media_count; i++) {
        HpeMediaEntry *e = &g_media[i];
        if (e->node != node)
            continue;
        if (src && strcmp(e->src, src)) {
            snprintf(e->src, sizeof(e->src), "%s", src);
            e->st.duration = media_probe(src);
            e->st.current_time = 0.0;
            e->st.ended = 0;
        }
        return &e->st;
    }
    if (!create || g_media_count >= HPE_MEDIA_MAX)
        return NULL;
    {
        HpeMediaEntry *e = &g_media[g_media_count++];
        memset(e, 0, sizeof(*e));
        e->node = node;
        e->st.paused = 1;
        e->st.volume = 1.0;
        if (src) {
            snprintf(e->src, sizeof(e->src), "%s", src);
            e->st.duration = media_probe(src);
        }
        return &e->st;
    }
}

/**
 * @brief 推进所有播放中的媒体 / Advance every playing media element
 *
 * @param[in] dt 经过的秒数 / Elapsed seconds
 */
int hpe_media_tick(double dt)
{
    int i = 0;
    int moved = 0;
    if (dt <= 0.0)
        return 0;
    for (i = 0; i < g_media_count; i++) {
        HpeMediaState *st = &g_media[i].st;
        if (st->paused || st->ended)
            continue;
        st->current_time += dt;
        if (st->duration > 0.0 && st->current_time >= st->duration) {
            st->current_time = st->duration;
            st->ended = 1;
            st->paused = 1;
        }
        moved = 1;
    }
    return moved;
}

/**
 * @brief 处理媒体控件上的点击 / Handle a click on a media control
 *
 * @param[in,out] node 媒体节点 / Media node
 * @param[in]     x 相对内容盒的横坐标 / X relative to the content box
 * @param[in]     y 相对内容盒的纵坐标 / Y relative to the content box
 * @param[in]     w 内容盒宽 / Content-box width
 * @param[in]     h 内容盒高 / Content-box height
 *
 * @return 命中播放按钮或进度条返回 1，否则 0 / 1 when a control was hit, 0 otherwise
 */
int hpe_media_click(HpeDomNode *node, float x, float y, float w, float h)
{
    HpeMediaState *st = hpe_media_state(node, 0);
    (void)w;
    if (!st)
        return 0;
    if (x >= 0.0f && x <= HPE_MEDIA_BTN_W && y >= 0.0f && y <= h) {
        if (st->ended) {
            st->current_time = 0.0;
            st->ended = 0;
        }
        st->paused = !st->paused;
        return 1;
    }
    if (st->duration > 0.0f && x >= HPE_MEDIA_BAR_LEFT &&
        x <= HPE_MEDIA_BAR_LEFT + (w - HPE_MEDIA_BAR_LEFT - HPE_MEDIA_BAR_RIGHT) &&
        y >= h * 0.5f - HPE_MEDIA_BAR_H && y <= h * 0.5f + HPE_MEDIA_BAR_H) {
        float span = w - HPE_MEDIA_BAR_LEFT - HPE_MEDIA_BAR_RIGHT;
        st->current_time = st->duration * (x - HPE_MEDIA_BAR_LEFT) / span;
        st->ended = 0;
        return 1;
    }
    return 0;
}

/**
 * @brief 清空媒体状态表 / Clear the media state table
 */
void hpe_media_reset(void)
{
    memset(g_media, 0, sizeof(g_media));
    g_media_count = 0;
}
