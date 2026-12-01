/* Purpose: sound module main loop: measure the cry loudness on ADC5, send it to decision.
 * Owning module: sound.
 *
 * Sound sits between heartbeat and decision. As the repeater (ryb_comms.json) the library passes
 * every heartbeat packet on to decision by itself; snd_receive_heartbeat() only lets sound look
 * at it. The LCD shows the comms screen, refreshed by ryb_update().
 */

#include <stdint.h>
#include <stdio.h>

#include <libpynq.h>

#include "app/logic.h" /* src/ is on the include path */
#include "ryb/ryb.h"

#define SEND_EVERY_TICKS 1000 /* one tick is about 1 ms, so a send about once a second */
#define TREND_THRESHOLD 0.2   /* same dead band as gradient_to_inc_dec() in logic.c */

/* ---- received from heartbeat ------------------------------------------------------------- */

/* Written by the callback, read in the main loop. ryb_update() runs the callback on this thread,
 * so no locks are needed. */
static uint8_t last_bpm;
static ryb_trend_t last_bpm_trend = RYB_TREND_NA;
static int have_bpm;

/* Called by ryb_update() for each valid heartbeat packet. Keep it short: store, don't compute. */
void snd_receive_heartbeat(uint8_t bpm, ryb_trend_t trend)
{
    last_bpm = bpm;
    last_bpm_trend = trend;
    have_bpm = 1;
}

/* ---- conversions for the packet ----------------------------------------------------------- */

/* Loudness as 0..100 for the data field. Producers clamp (docs/interface-contract.md). */
static uint8_t percentage_to_volume(double percentage)
{
    if (percentage <= 0.0) {
        return 0u;
    }
    if (percentage >= 100.0) {
        return 100u;
    }
    return (uint8_t) (percentage + 0.5);
}

/* The gradient from volume_percentage_to_gradient() as the packet's trend field, with the same
 * threshold gradient_to_inc_dec() prints with. */
static ryb_trend_t gradient_to_trend(double dy_dx)
{
    if (dy_dx > TREND_THRESHOLD) {
        return RYB_TREND_INCREASING;
    }
    if (dy_dx < -TREND_THRESHOLD) {
        return RYB_TREND_DECREASING;
    }
    return RYB_TREND_NA;
}

/* ---- main ---------------------------------------------------------------------------------- */

int main(void)
{
    /* libpynq first, the RYB library second: libpynq's start-up may touch the io_switch and the
     * GPIO directions, and must not undo the LCD routing and comms pins ryb_begin() sets up. */
    pynq_init();
    adc_init();
    buttons_init();

    if (ryb_begin() != RYB_OK) { /* comms + LCD, pins and timing from ryb_comms.json */
        buttons_destroy();
        adc_destroy();
        pynq_destroy();
        return 1;
    }

    int tick = 0;

    while (get_button_state(BUTTON0) != BUTTON_PUSHED) {
        uint32_t raw = adc_read_channel_raw(ADC5);
        double filtered_raw = filter_of_raw((int) raw);
        struct value_hl hl = highest_and_lowest_input(filtered_raw);

        calibration_step(hl);

        double averaged_volume = filtered_raw_to_average_volume(filtered_raw);
        double percentage = volume_percentage(averaged_volume);

        /* comms + screen: runs snd_receive_heartbeat() for whatever arrived and redraws the LCD
         * five times a second. Cheap on the other passes, so call it every pass. */
        ryb_update();

        if (++tick >= SEND_EVERY_TICKS) {
            tick = 0;
            double dy_dx = volume_percentage_to_gradient(percentage);

            uint8_t volume = percentage_to_volume(percentage);
            ryb_trend_t trend = gradient_to_trend(dy_dx);
            ryb_send_appended(volume, trend); /* queued; the bit loop thread clocks it out */

            printf("Volume Percentage: %.2f%% | Raw: %u | Averaged Volume: %.1f | sent %u, trend %d\n",
                   percentage, (unsigned) raw, averaged_volume, (unsigned) volume, (int) trend);
            printf("high: %.0f | low: %.0f | dydx: %f\n", hl.high, hl.low, dy_dx);
            if (have_bpm) {
                printf("heartbeat: bpm %u, trend %d\n", (unsigned) last_bpm, (int) last_bpm_trend);
            }
            gradient_to_inc_dec(dy_dx);
        }
        sleep_msec(1);
    }

    /* The RYB library first: release the comms line and the LCD while libpynq still has the
     * GPIO mapped. */
    ryb_end();

    buttons_destroy();
    adc_destroy();
    pynq_destroy();
    return 0;
}