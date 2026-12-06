/* Hope UI Engine - CSS counters over the DOM (v0.35)
 *
 * 计数器按 CSS Counter Reset 的简化作用域计算：从文档根前序遍历，遇到
 * `counter-reset` 压入新作用域，遇到 `counter-increment` 累加当前作用域的值，
 * 查询节点时返回栈顶同名计数器的值。
 * Counters use a simplified scope model: a pre-order walk pushes a new scope at
 * `counter-reset`, increments the top-most matching counter, and reports the
 * value in effect at the queried node.
 */
#include "dom/hpe_dom_counter.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/hpe_util.h"

/* 计数器作用域上限 / Maximum counter scope depth */
#define HPE_COUNTER_SCOPE_MAX 32
/* 作用域内计数器槽位上限 / Maximum counters per scope */
#define HPE_COUNTER_SLOTS_MAX 16

typedef struct {
    char name[32];
    int value;
} CounterSlot;

typedef struct {
    CounterSlot slots[HPE_COUNTER_SLOTS_MAX];
    int count;
} CounterScope;

typedef struct {
    CounterScope scopes[HPE_COUNTER_SCOPE_MAX];
    int depth;
    const HpeDomNode *target;
    const char *want;
    int result;
    int found;
} CounterWalk;

/**
 * @brief 从声明值中查找一个命名计数器的增量 / Find a named counter's increment in a declaration
 *
 * @param[in] value 声明值 / Declaration value
 * @param[in] name 要查的名字 / Name to look for
 * @param[out] out 增量 / Increment
 *
 * @return 找到返回 1 / 1 when found
 */
static int decl_find(const char *value, const char *name, int *out)
{
    char buf[256] = {0};
    char *save = NULL, *tok = NULL;
    int i = 0, n = 0;
    char *toks[16] = {0};
    if (!value || strlen(value) >= sizeof(buf))
        return 0;
    snprintf(buf, sizeof(buf), "%s", value);
    tok = strtok_r(buf, " \t,", &save);
    while (tok && n < 16) {
        toks[n++] = tok;
        tok = strtok_r(NULL, " \t,", &save);
    }
    for (i = 0; i < n; i++) {
        if (!strcmp(toks[i], name)) {
            *out = (i + 1 < n) ? atoi(toks[i + 1]) : 1;
            return 1;
        }
    }
    return 0;
}

/**
 * @brief 在当前作用域中设置或累加计数器 / Set or increment a counter in the current scope
 *
 * @param[in,out] w 遍历状态 / Walk state
 * @param[in] value 声明值 / Declaration value
 * @param[in] reset 1 表示 counter-reset / 1 for `counter-reset`
 */
static void counter_apply(CounterWalk *w, const char *value, int reset)
{
    CounterScope *sc = &w->scopes[w->depth > 0 ? w->depth : 0];
    int i = 0;
    int v = 0;
    for (i = 0; i < sc->count; i++) {
        if (decl_find(value, sc->slots[i].name, &v)) {
            if (reset)
                sc->slots[i].value = v;
            else
                sc->slots[i].value += v;
        }
    }
    if (reset) {
        /* 新声明的名字：从值里取第一个 token / New names: take the first token */
        char buf[256] = {0};
        char *first = NULL;
        if (!value || strlen(value) >= sizeof(buf) || sc->count >= HPE_COUNTER_SLOTS_MAX)
            return;
        snprintf(buf, sizeof(buf), "%s", value);
        first = strtok(buf, " ");
        if (first && sc->count < HPE_COUNTER_SLOTS_MAX) {
            snprintf(sc->slots[sc->count].name, sizeof(sc->slots[0].name), "%s", first);
            sc->slots[sc->count].value = atoi(strchr(value, ' ') ? strchr(value, ' ') + 1 : "0");
            sc->count++;
        }
    }
}

/**
 * @brief 前序遍历求值 / Evaluate counters in tree order
 *
 * @param[in,out] w 遍历状态 / Walk state
 * @param[in] node 当前节点 / Current node
 */
static void counter_walk(CounterWalk *w, const HpeDomNode *node)
{
    HpeDomNode *child = NULL;
    const char *decl = NULL;
    int i = 0;
    const char *inline_style = NULL;
    if (!node)
        return;
    if (!w->found && node == w->target) {
        for (i = w->depth; i >= 0; i--) {
            CounterScope *sc = &w->scopes[i];
            int k = 0;
            for (k = 0; k < sc->count; k++) {
                if (!strcmp(sc->slots[k].name, w->want)) {
                    w->result = sc->slots[k].value;
                    w->found = 1;
                    return;
                }
            }
        }
        w->result = 0;
        w->found = 1;
        return;
    }
    /* counter declarations come from the inline style only in this subset;
     * stylesheet declarations are resolved into the box style by the caller */
    inline_style = hpe_dom_attr(node, "style");
    if (inline_style) {
        decl = strstr(inline_style, "counter-reset:");
        if (decl)
            counter_apply(w, decl + sizeof("counter-reset:") - 1, 1);
        decl = strstr(inline_style, "counter-increment:");
        if (decl)
            counter_apply(w, decl + sizeof("counter-increment:") - 1, 0);
    }
    for (child = node->first_child; child; child = child->next_sibling)
        counter_walk(w, child);
}

/**
 * @brief 求一个 DOM 节点处某个 CSS counter 的当前值 / Compute a CSS counter's value at a node
 *
 * @param[in] node 目标节点 / Target node
 * @param[in] name counter 名 / Counter name
 *
 * @return 当前值 / The current value
 */
int hpe_dom_counter_value(const HpeDomNode *node, const char *name)
{
    CounterWalk w = {0};
    const HpeDomNode *root = node;
    if (!node || !name)
        return 0;
    while (root->parent)
        root = root->parent;
    w.target = node;
    w.want = name;
    counter_walk(&w, root);
    return w.result;
}
