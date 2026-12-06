/* Hope UI Engine - constraint validation and FormData JS API */
#ifndef HPE_JS_FORM_API_H
#define HPE_JS_FORM_API_H

#include "dom/hpe_dom.h"
#include "js/hpe_js.h"

/* 校验提示文本缓冲容量 / Capacity of a validation message */
#define HPE_VALID_MSG_MAX 256

/** 控件的约束校验结果 / Constraint-validation result for a control */
typedef struct HpeValidity {
    int value_missing;  /* required 且为空 / required and empty */
    int type_mismatch;  /* type=email/url/number 格式不符 / Bad email/url/number */
    int pattern_mismatch; /* pattern 不符 / Pattern mismatch */
    int too_short;      /* minlength 不足 / Below minlength */
    int too_long;       /* maxlength 超出 / Above maxlength */
    int range_under;    /* min 之下 / Below min */
    int range_over;     /* max 之上 / Above max */
    int step_mismatch;  /* step 不符 / Step mismatch */
} HpeValidity;

/**
 * @brief 计算控件的约束校验状态 / Compute the constraint-validation state of a control
 *
 * @param[in] node 控件节点 / Control node
 *
 * @return 各校验标志 / The validation flags
 */
HpeValidity hpe_form_validity(const HpeDomNode *node);

/**
 * @brief 判断控件是否满足全部约束 / Test whether a control satisfies all constraints
 *
 * @param[in] v 校验状态 / Validation state
 *
 * @return 满足返回 1 / 1 when valid
 */
int hpe_form_validity_ok(const HpeValidity *v);

/**
 * @brief 取控件的校验提示文本 / Get the validation message of a control
 *
 * @param[in] node 控件节点 / Control node
 * @param[in] v 校验状态 / Validation state
 * @param[out] out 输出缓冲 / Output buffer
 * @param[in] cap 缓冲容量 / Buffer capacity
 */
void hpe_form_validation_message(const HpeDomNode *node, const HpeValidity *v,
                                 char *out, size_t cap);

/**
 * @brief 注册 FormData 全局构造器 / Register the FormData global constructor
 *
 * @param[in,out] js JS 运行时上下文 / JS runtime context
 *
 * @return FormData 构造器值 / The FormData constructor
 */
JsValue hpe_js_formdata_ctor(HpeJs *js);

#endif /* HPE_JS_FORM_API_H */
