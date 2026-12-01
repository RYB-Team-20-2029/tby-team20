/* Main loop for the Heartbeat submodule on the PYNQ.
   Replace the three stubs with your course GPIO call, your ARTR send and your LCD code. */
#include "functions.h"
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#define CYCLE_US 125000u

static int read_pulse_pin(void)
{
    /* TODO: read the GPIO pin that the heartbeat connector wires to, return 0 or 1 */
    return 0;
}

static void send_heart_rate(uint8_t value, hb_trend_t trend)
{
    /* TODO: pack and send with the shared ARTR library (address 00, value, trend) */
    (void)value; (void)trend;
}

static void show_on_lcd(double bpm, hb_trend_t trend, int lost)
{
    /* TODO: draw on the LCD. Printing is a placeholder. */
    printf("BPM %.1f trend %d%s\n", bpm, (int)trend, lost ? " NO SIGNAL" : "");
}

static uint64_t now_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000u + (uint64_t)ts.tv_nsec / 1000u;
}

int main(void)
{
    hb_t hb;
    hb_init(&hb);

    uint64_t next_tx = now_us() + CYCLE_US;

    for (;;) {
        uint64_t t = now_us();
        hb_update(&hb, read_pulse_pin(), t);

        if (t >= next_tx) {
            next_tx += CYCLE_US;

            uint8_t value;
            hb_trend_t trend;
            if (hb_get_output(&hb, &value, &trend)) {
                send_heart_rate(value, trend);
                show_on_lcd(hb_get_bpm(&hb), trend, hb_signal_lost(&hb, t));
            }
        }
        sleep(0.5);
    }
}
