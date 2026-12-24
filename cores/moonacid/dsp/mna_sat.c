#include "mna_sat.h"
#include "mna_dsp_math.h"

void mna_os2x_init(mna_os2x_t *os)
{
    if (!os) return;
    os->up_z1 = 0.0f;
    os->dn_a[0] = os->dn_a[1] = 0.0f;
    os->dn_b[0] = os->dn_b[1] = 0.0f;
    os->prev_in = 0.0f;
}

float mna_sat_soft(float x, float drive)
{
    return mna_soft_clip(x * drive);
}

float mna_sat_asym_diode(float x, float drive)
{
    float d = x * drive;
    if (d >= 0.0f) {
        return mna_soft_clip(d * 1.15f);
    }
    return mna_soft_clip(d * 0.85f);
}

/* Lightweight 2x oversampling: linear-interpolated midpoint upsample + 3-tap LP downsample */
float mna_os2x_process(mna_os2x_t *os, float in, mna_nl_fn_t fn, float drive, void *ctx)
{
    if (!os || !fn) return in;
    float mid = 0.5f * (os->prev_in + in);
    os->prev_in = in;

    float y0 = fn(mid, drive, ctx);
    float y1 = fn(in, drive, ctx);

    /* Symmetric 3-tap half-band-like smoothing [0.25, 0.5, 0.25] */
    float out = 0.25f * os->up_z1 + 0.5f * y0 + 0.25f * y1;
    os->up_z1 = mna_flush_denormal(y1);
    return out;
}
