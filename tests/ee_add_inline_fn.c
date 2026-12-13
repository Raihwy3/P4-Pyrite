/* Compiled through tools/ee_float_cc.py like the game's units (tests/ee_libm_test.c links it): the float add and subtract below become the adders the game runs,
 * the inline host adder with its exact slow path in the build's default mode (`addhw`). tests/ee_libm_test.c compares them with p4pc_ee_add_bits. */
float p4t_ee_add(float a, float b) { return a + b; }

float p4t_ee_sub(float a, float b) { return a - b; }

/* sums that keep a value in a register across the add: the optimiser may reorder around the inline sequence, not fold it */
float p4t_ee_chain(float a, float b, float c) { return (a + b) - c; }

/* a compile-time constant operand (the optimiser sees its exponent); tests/ee_libm_test.c runs each against the
 * integer adder over many values of the other operand */
#include "ee_add_inline_fn.h"

#define P4T_FNS(NAME, K)                                                                                                                                  \
    static float ak_##NAME(float a) { return a + K; }                                                                                                     \
    static float ka_##NAME(float a) { return K + a; }                                                                                                     \
    static float sak_##NAME(float a) { return a - K; }                                                                                                    \
    static float ska_##NAME(float a) { return K - a; }

P4T_FNS(one, 1.0f)
P4T_FNS(mone, -1.0f)
P4T_FNS(half, 0.5f)
P4T_FNS(tenth, 0.1f)
P4T_FNS(small, 3.0e-5f)
P4T_FNS(big, 1.0e20f)
P4T_FNS(huge, 3.4e38f)
P4T_FNS(minnorm, 1.17549435e-38f)
P4T_FNS(zero, 0.0f)
P4T_FNS(mzero, -0.0f)
P4T_FNS(pi, 3.14159274f)
P4T_FNS(top, 0x1p127f)
P4T_FNS(inf, __builtin_inff())
P4T_FNS(nan, __builtin_nanf(""))

const P4tConstFns p4t_ee_consts[] = {
    {1.0f, ak_one, ka_one, sak_one, ska_one},
    {-1.0f, ak_mone, ka_mone, sak_mone, ska_mone},
    {0.5f, ak_half, ka_half, sak_half, ska_half},
    {0.1f, ak_tenth, ka_tenth, sak_tenth, ska_tenth},
    {3.0e-5f, ak_small, ka_small, sak_small, ska_small},
    {1.0e20f, ak_big, ka_big, sak_big, ska_big},
    {3.4e38f, ak_huge, ka_huge, sak_huge, ska_huge},
    {1.17549435e-38f, ak_minnorm, ka_minnorm, sak_minnorm, ska_minnorm},
    {0.0f, ak_zero, ka_zero, sak_zero, ska_zero},
    {-0.0f, ak_mzero, ka_mzero, sak_mzero, ska_mzero},
    {3.14159274f, ak_pi, ka_pi, sak_pi, ska_pi},
    {0x1p127f, ak_top, ka_top, sak_top, ska_top},
    {__builtin_inff(), ak_inf, ka_inf, sak_inf, ska_inf},
    {__builtin_nanf(""), ak_nan, ka_nan, sak_nan, ska_nan},
};
const unsigned p4t_ee_const_count = sizeof p4t_ee_consts / sizeof p4t_ee_consts[0];
