/* Hope UI Engine - <audio>/<video> media state (v0.35) */
#ifndef HPE_HTML_MEDIA_H
#define HPE_HTML_MEDIA_H

#include "dom/hpe_dom.h"

/* 媒体控件度量（绘制与命中共用）/ Media control metrics shared by paint and hit testing */
#define HPE_MEDIA_BTN_W 24.0f     /*!< 播放按钮宽 / Play-button width */
#define HPE_MEDIA_BAR_LEFT 32.0f  /*!< 进度条左缘 / Progress-bar left edge */
#define HPE_MEDIA_BAR_RIGHT 12.0f /*!< 进度条右侧留白 / Progress-bar right margin */
#define HPE_MEDIA_BAR_H 4.0f      /*!< 进度条半高 / Progress-bar half height */

/** 媒体播放状态 / Playback state of a media element */
typedef struct {
    double duration;      /*!< 时长（秒），未知为 0 / Duration in seconds, 0 when unknown */
    double current_time;  /*!< 当前播放位置（秒）/ Current playback position in seconds */
    double volume;        /*!< 音量 0..1 / Volume in 0..1 */
    int paused;           /*!< 暂停中为 1 / 1 while paused */
    int ended;            /*!< 已播完为 1 / 1 after playback ended */
} HpeMediaState;

/**
 * @brief 取节点关联的媒体状态 / Get the playback state associated with a node
 *
 * @param[in,out] node `<audio>` / `<video>` 节点 / An `<audio>` or `<video>` node
 * @param[in]     create 不存在时是否创建 / Whether to create a missing entry
 *
 * @return 状态指针，不存在或节点类型不符返回 NULL / The state, or NULL when absent or of the wrong type
 *
 * @note 首次创建时从 `src` 探测本地 WAV 时长 / The first creation probes the local WAV duration from `src`
 */
HpeMediaState *hpe_media_state(HpeDomNode *node, int create);

/**
 * @brief 推进所有播放中的媒体 / Advance every playing media element
 *
 * @param[in] dt 经过的秒数 / Elapsed seconds
 *
 * @return 有媒体被推进返回 1，否则 0 / 1 when any media advanced, 0 otherwise
 */
int hpe_media_tick(double dt);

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
int hpe_media_click(HpeDomNode *node, float x, float y, float w, float h);

/** 清空媒体状态表（加载新文档时调用）/ Clear the state table when a new document loads */
void hpe_media_reset(void);

#endif /* HPE_HTML_MEDIA_H */
