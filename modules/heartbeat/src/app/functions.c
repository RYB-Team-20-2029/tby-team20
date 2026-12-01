#include "functions.h"
#include <math.h>
#include <string.h>

void hb_init(hb_t *h)
{
    memset(h, 0, sizeof *h);
    h->trend_pending = HB_TREND_STABLE;
}

static uint64_t median_us(const hb_t *h)
{
    uint64_t s[HB_HISTORY];
    int n = h->count;

    for (int i = 0; i < n; i++)
        s[i] = h->periods[i];

    for (int i = 1; i < n; i++) {            /* insertion sort */
        uint64_t k = s[i];
        int j = i - 1;
        while (j >= 0 && s[j] > k) {
            s[j + 1] = s[j];
            j--;
        }
        s[j + 1] = k;
    }

    if (n % 2)
        return s[n / 2];
    return (s[n / 2 - 1] + s[n / 2]) / 2;
}

void hb_update(hb_t *h, int level, uint64_t now_us)
{
    int rising = (level && !h->last_level);
    h->last_level = level;
    if (!rising)
        return;

    if (!h->have_edge) {                      /* first edge only starts the timer */
        h->have_edge = 1;
        h->last_edge_us = now_us;
        return;
    }

    uint64_t period = now_us - h->last_edge_us;
    if (period < HB_LOCKOUT_US)               /* glitch or chatter, ignore completely */
        return;

    h->last_edge_us = now_us;
    if (period > HB_MAX_PERIOD_US)            /* missed beat, resync without using the period */
        return;

    h->periods[h->head] = period;
    h->head = (h->head + 1) % HB_HISTORY;
    if (h->count < HB_HISTORY)
        h->count++;

    double bpm = 60e6 / (double)median_us(h);
    if (bpm < 60.0)  bpm = 60.0;
    if (bpm > 240.0) bpm = 240.0;

    uint8_t value = (uint8_t)lround((bpm - 60.0) * 255.0 / 180.0);

    if (h->valid) {
        int diff = (int)value - (int)h->value;
        if (diff > HB_TREND_DEADBAND)
            h->trend_pending = HB_TREND_INCREASING;
        else if (diff < -HB_TREND_DEADBAND)
            h->trend_pending = HB_TREND_DECREASING;
        else
            h->trend_pending = HB_TREND_STABLE;
    }

    h->bpm = bpm;
    h->value = value;
    h->valid = 1;
}

int hb_get_output(hb_t *h, uint8_t *value, hb_trend_t *trend)
{
    *value = h->value;
    *trend = h->trend_pending;
    h->trend_pending = HB_TREND_STABLE;
    return h->valid;
}

double hb_get_bpm(const hb_t *h)
{
    return h->valid ? h->bpm : 0.0;
}

int hb_signal_lost(const hb_t *h, uint64_t now_us)
{
    return !h->have_edge || (now_us - h->last_edge_us) > HB_LOST_US;
}