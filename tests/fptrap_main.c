/* The program tests/fptrap_test.py compiles with src/platform/ee_float.c to exercise P4PC_FPTRAP (the float-exception diagnostic at the end of that file).
 * usage: fptrap_main <case>...   cases: div0 invalid overflow convert packed libm repeat thread clean */
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <xmmintrin.h>

#include "p4pc/eefloat.h"
#include "p4pc/hostmath.h"

extern unsigned p4pc_fptrap_sites(void);

static volatile float zero = 0.0f, one = 1.0f, big = 3.0e38f, ten = 10.0f, inf_v, nan_v;

static __attribute__((noinline)) float site_div0(void) { return one / zero; }
static __attribute__((noinline)) float site_invalid(void) { return zero * inf_v; }
static __attribute__((noinline)) float site_overflow(void) { return big * ten; }
static __attribute__((noinline)) int site_convert(float f) { return (int)f; }
/* a packed divide whose unused lanes divide zero by zero: the exception is real, the lane is not the program's */
static __attribute__((noinline)) float site_packed(void)
{
    __m128 num = _mm_setr_ps(one, 0.0f, 0.0f, 0.0f), den = _mm_setr_ps(ten, 0.0f, 0.0f, 0.0f);

    __asm__ volatile("" : "+x"(num), "+x"(den));   /* keep every lane: the optimiser would narrow a divide of which one lane is used */
    num = _mm_div_ps(num, den);
    __asm__ volatile("" : "+x"(num));
    return _mm_cvtss_f32(num);
}

static __attribute__((noinline)) float site_libm(void) { return sinf(inf_v); }

static void *thread_main(void *arg)
{
    volatile float r = site_invalid();   /* the executable's own code on another thread: reported */

    (void)arg;
    r = site_libm();                     /* a library's: that thread is masked, nothing reported */
    (void)r;
    return NULL;
}

int main(int argc, char **argv)
{
    int i;

    p4pc_fpu_ee_mode();                  /* the game thread's mode before p4pc_ee_float_init, as in src/crt.c */
    inf_v = __builtin_inff();
    nan_v = __builtin_nanf("");
    p4pc_ee_float_init(0);
    for (i = 1; i < argc; i++) {
        float r = 0.0f;

        if (strcmp(argv[i], "div0") == 0) r = site_div0();
        else if (strcmp(argv[i], "invalid") == 0) r = site_invalid();
        else if (strcmp(argv[i], "overflow") == 0) r = site_overflow();
        else if (strcmp(argv[i], "convert") == 0) r = (float)site_convert(nan_v);
        else if (strcmp(argv[i], "libm") == 0) r = site_libm();
        else if (strcmp(argv[i], "packed") == 0) r = site_packed();
        else if (strcmp(argv[i], "repeat") == 0) {
            int k;

            for (k = 0; k < 5; k++) r += site_div0() > 0.0f ? 1.0f : 0.0f;
        } else if (strcmp(argv[i], "thread") == 0) {
            pthread_t t;

            pthread_create(&t, NULL, thread_main, NULL);
            pthread_join(t, NULL);
        } else if (strcmp(argv[i], "clean") == 0) r = one + ten;
        printf("case %s -> %g bits %08x sites %u\n", argv[i], r, *(const unsigned *)&r, p4pc_fptrap_sites());
        fflush(stdout);
    }
    return 0;
}
