/* Hope UI Engine - <audio>/<video> placeholder controls (v0.35) */
#include "paint/hpe_paint_media.h"

#include <string.h>

#include "html/hpe_html_media.h"

/* 播放按钮相对控件条的边距 / Play-button inset inside the control strip */
#define HPE_MEDIA_BTN_INSET 4.0f
/* 播放按钮三角形的边长 / Side length of the play triangle */
#define HPE_MEDIA_TRI_SIZE 10
/* 暂停竖条的宽 / Width of one pause bar */
#define HPE_MEDIA_PAUSE_W 3
/* 暂停竖条的高 / Height of the pause bars */
#define HPE_MEDIA_PAUSE_H 10
/* 视频控件条高度 / Video control-strip height */
#define HPE_MEDIA_VIDEO_STRIP 28.0f

/* 占位画框：深灰画面 / Placeholder frame: dark grey picture */
#define HPE_MEDIA_VIDEO_FILL hpe_rgba(32, 32, 32, 255)
/* 控件底色 / Control-strip background */
#define HPE_MEDIA_AUDIO_FILL hpe_rgba(240, 240, 240, 255)
/* 播放按钮底色 / Play-button background */
#define HPE_MEDIA_BTN_FILL hpe_rgba(200, 200, 200, 255)
/* 进度条轨道 / Progress-bar track */
#define HPE_MEDIA_TRACK_FILL hpe_rgba(190, 190, 190, 255)
/* 已播放部分 / Played portion */
#define HPE_MEDIA_PLAYED_FILL hpe_rgba(41, 121, 255, 255)
/* 按钮图形颜色 / Button glyph colour */
#define HPE_MEDIA_GLYPH_FILL hpe_rgba(32, 32, 32, 255)

/**
 * @brief 画播放三角形 / Draw the play triangle
 *
 * @param[in,out] pm 目标像素缓冲 / Target pixel buffer
 * @param[in]     cx 三角形中心 x / Triangle centre x
 * @param[in]     cy 三角形中心 y / Triangle centre y
 */
static void media_triangle(HpePixmap *pm, int cx, int cy)
{
    int row = 0;
    int half = 0;
    for (row = 0; row < HPE_MEDIA_TRI_SIZE; row++) {
        half = row / 2;
        hpe_fill_rect_i(pm, cx - half, cy - HPE_MEDIA_TRI_SIZE / 2 + row,
                        2 * half + 1, 1, HPE_MEDIA_GLYPH_FILL);
    }
}

/**
 * @brief 画播放按钮 / Draw the play/pause button
 *
 * @param[in,out] pm 目标像素缓冲 / Target pixel buffer
 * @param[in]     x 按钮左缘 / Button left edge
 * @param[in]     y 按钮顶缘 / Button top edge
 * @param[in]     paused 暂停中为 1 / 1 while paused
 */
static void media_button(HpePixmap *pm, int x, int y, int paused)
{
    int cx = x + (int)HPE_MEDIA_BTN_W / 2;
    int cy = y + (int)HPE_MEDIA_BTN_W / 2;
    hpe_fill_rect_i(pm, x, y, (int)HPE_MEDIA_BTN_W, (int)HPE_MEDIA_BTN_W,
                    HPE_MEDIA_BTN_FILL);
    if (paused) {
        media_triangle(pm, cx + 1, cy);
        return;
    }
    hpe_fill_rect_i(pm, cx - 3, cy - HPE_MEDIA_PAUSE_H / 2, HPE_MEDIA_PAUSE_W,
                    HPE_MEDIA_PAUSE_H, HPE_MEDIA_GLYPH_FILL);
    hpe_fill_rect_i(pm, cx + 1, cy - HPE_MEDIA_PAUSE_H / 2, HPE_MEDIA_PAUSE_W,
                    HPE_MEDIA_PAUSE_H, HPE_MEDIA_GLYPH_FILL);
}

/**
 * @brief 画进度条 / Draw the progress bar
 *
 * @param[in,out] pm 目标像素缓冲 / Target pixel buffer
 * @param[in]     rect 控件条所在矩形 / Control-strip rectangle
 * @param[in]     st 播放状态 / Playback state
 */
static void media_progress(HpePixmap *pm, HpeRect rect, const HpeMediaState *st)
{
    float span = rect.w - HPE_MEDIA_BAR_LEFT - HPE_MEDIA_BAR_RIGHT;
    float bar_y = rect.y + rect.h * 0.5f;
    int x0 = 0, y0 = 0, w = 0;
    if (span <= 0.0f)
        return;
    x0 = (int)(rect.x + HPE_MEDIA_BAR_LEFT);
    y0 = (int)(bar_y - HPE_MEDIA_BAR_H);
    w = (int)span;
    hpe_fill_rect_i(pm, x0, y0, w, (int)HPE_MEDIA_BAR_H * 2, HPE_MEDIA_TRACK_FILL);
    if (st->duration > 0.0 && st->current_time > 0.0) {
        int done = (int)(span * st->current_time / st->duration);
        hpe_fill_rect_i(pm, x0, y0, done, (int)HPE_MEDIA_BAR_H * 2,
                        HPE_MEDIA_PLAYED_FILL);
    }
}

/**
 * @brief 绘制媒体元素的占位画框与控件 / Paint a media element's placeholder and controls
 *
 * @param[in,out] pm 目标像素缓冲 / Target pixel buffer
 * @param[in]     node 媒体节点 / Media node
 * @param[in]     rect 内容盒（设备坐标）/ Content box in device coordinates
 */
void hpe_paint_media(HpePixmap *pm, HpeDomNode *node, HpeRect rect)
{
    HpeMediaState *st = hpe_media_state(node, 0);
    HpeRect strip = rect;
    int is_video = 0;
    if (!st || rect.w <= 0.0f || rect.h <= 0.0f)
        return;
    is_video = node->tag && !strcmp(node->tag, "video");
    if (is_video) {
        hpe_fill_rect(pm, rect, HPE_MEDIA_VIDEO_FILL);
        if (rect.h <= HPE_MEDIA_VIDEO_STRIP)
            return;
        strip.y = rect.y + rect.h - HPE_MEDIA_VIDEO_STRIP;
        strip.h = HPE_MEDIA_VIDEO_STRIP;
    } else {
        hpe_fill_rect(pm, rect, HPE_MEDIA_AUDIO_FILL);
    }
    media_button(pm, (int)(strip.x + HPE_MEDIA_BTN_INSET),
                 (int)(strip.y + (strip.h - HPE_MEDIA_BTN_W) * 0.5f), st->paused);
    media_progress(pm, strip, st);
}
