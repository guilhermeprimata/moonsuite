#include "mna_dsp_math.h"

#if defined(__GNUC__) || defined(__clang__)
__attribute__((noinline))
#endif
int32_t mna_mul_q31_noinline(int32_t a, int32_t b)
{
    return (int32_t)(((int64_t)a * (int64_t)b) >> 31);
}
