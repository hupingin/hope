/* Hope UI Engine - <audio>/<video> placeholder controls (v0.35) */
#ifndef HPE_PAINT_MEDIA_H
#define HPE_PAINT_MEDIA_H

#include "dom/hpe_dom.h"
#include "render/hpe_raster.h"

/**
 * @brief 绘制媒体元素的占位画框与控件 / Paint a media element's placeholder and controls
 *
 * @param[in,out] pm 目标像素缓冲 / Target pixel buffer
 * @param[in]     node 媒体节点 / Media node
 * @param[in]     rect 内容盒（设备坐标）/ Content box in device coordinates
 *
 * @note video 画深色画面与底部控件条，audio 画浅色控件条；两者都有播放按钮与进度条。
 *       No platform audio output: video gets a dark frame with a bottom control strip,
 *       audio a light control strip; both draw a play button and progress bar.
 */
void hpe_paint_media(HpePixmap *pm, HpeDomNode *node, HpeRect rect);

#endif /* HPE_PAINT_MEDIA_H */
