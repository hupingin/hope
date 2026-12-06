/* Hope UI Engine - CSS counters over the DOM (v0.35) */
#ifndef HPE_DOM_COUNTER_H
#define HPE_DOM_COUNTER_H

#include "dom/hpe_dom.h"

/**
 * @brief 求一个 DOM 节点处某个 CSS counter 的当前值 / Compute a CSS counter's value at a node
 *
 * @param[in] node 目标节点 / Target node
 * @param[in] name counter 名 / Counter name
 *
 * @return 当前值（从 counter-reset 的初值起累加 counter-increment）/ The current value
 *
 * @note 按文档前序遍历；同名 counter 的作用域遵循 CSS Counter Reset 的嵌套规则简化版 /
 *       Walks the document in tree order with a simplified nested-counter scope
 */
int hpe_dom_counter_value(const HpeDomNode *node, const char *name);

#endif /* HPE_DOM_COUNTER_H */
