#include <libpynq.h>
#include <stdio.h>
#include <stdint.h>
#include "./app/logic.h"

int main(void)
{
    pynq_init();
    adc_init();
    buttons_init();

    int tick = 0;

    while (get_button_state(BUTTON0) != BUTTON_PUSHED)
    {
        uint32_t raw = adc_read_channel_raw(ADC5);
        double filtered_raw = filter_of_raw(raw);
        struct value_hl hl = highest_and_lowest_input(filtered_raw);

        calibration_step(hl);

        double averaged_volume = filtered_raw_to_average_volume(filtered_raw);
        double percentage = volume_percentage(averaged_volume);
        //comms
        //screen

        if (++tick >= 1000)
        {
            tick = 0;
            double dy_dx = volume_percentage_to_gradient(percentage);
            printf("Volume Percentage: %.2f%% | Raw: %u | Averaged Volume: %.1f \n", percentage, raw, averaged_volume);
            printf("high: %.0f | low: %.0f | dydx: %f\n", hl.high, hl.low, dy_dx);
            gradient_to_inc_dec(dy_dx);
        }
        sleep_msec(1);
    }

    buttons_destroy();
    adc_destroy();
    pynq_destroy();
    return 0;
}

/*
cd ~/libpynq-5EWC0-2023-v0.2.6/applications/myproject
ls

head -n 3 main.c
touch ../end.mk ../shared.mk Makefile main.c
*/
