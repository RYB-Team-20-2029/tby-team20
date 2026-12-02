#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include <stdint.h>

/* Tuning constants, all times in microseconds */
#define HB_LOCKOUT_US      200000u   /* ignore edges closer than this to the last accepted edge */
#define HB_MAX_PERIOD_US  1100000u   /* longer gap means a missed beat, resync only */
#define HB_LOST_US        2000000u   /* no accepted edge for this long means no signal */
#define HB_HISTORY         5         /* periods kept for the median */
#define HB_TREND_DEADBAND  3         /* normalized steps (about 2 BPM) before a trend is reported */

/* Trend codes. Change these to match the codes in your ARTR library header. */
typedef enum {
    HB_TREND_STABLE     = 0,
    HB_TREND_INCREASING = 1,
    HB_TREND_DECREASING = 2
} hb_trend_t;

typedef struct {
    int        last_level;
    int        have_edge;
    uint64_t   last_edge_us;
    uint64_t   periods[HB_HISTORY];
    int        count;
    int        head;
    int        valid;
    double     bpm;
    uint8_t    value;
    hb_trend_t trend_pending;
} hb_t;

void hb_init(hb_t *h);

/* Call every 0.5 ms or faster with the pin level (0 or 1) and a monotonic time in microseconds */
void hb_update(hb_t *h, int level, uint64_t now_us);

/* Call every 125 ms. Returns 1 if a valid value exists. The trend is only reported
   in the cycle after a new beat and is stable otherwise (Section 1.3.1). */
int hb_get_output(hb_t *h, uint8_t *value, hb_trend_t *trend);

/* Latest heart rate for the display, 0 if unknown */
double hb_get_bpm(const hb_t *h);

/* 1 if no beat was accepted for HB_LOST_US */
int hb_signal_lost(const hb_t *h, uint64_t now_us);

#endif