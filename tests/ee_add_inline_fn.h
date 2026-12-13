/* tests/ee_add_inline_fn.c and tests/ee_libm_test.c: the functions with one constant operand */
#ifndef P4_EE_ADD_INLINE_FN_H
#define P4_EE_ADD_INLINE_FN_H

typedef struct {
    float k;
    float (*ak)(float);    /* a + k */
    float (*ka)(float);    /* k + a */
    float (*sak)(float);   /* a - k */
    float (*ska)(float);   /* k - a */
} P4tConstFns;

extern const P4tConstFns p4t_ee_consts[];
extern const unsigned p4t_ee_const_count;

#endif
