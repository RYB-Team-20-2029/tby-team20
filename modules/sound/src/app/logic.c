#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include "logic.h"

static int min = 65535;
static int max = 0;

static int calibration_min = 65535;
static int calibration_max = 0;

double filter_of_raw(int raw)
{
    return abs(raw -32768);
    /*
    if(raw > min)
    {
        return raw;
    }
    else
    {
        return 0;
    }
    */
    /*
    int diff = raw - 32768;
    if (diff >= 3300) //removes quiet noise btw // might change it into offset
    {
        reading = 1000;
        return (diff - 3300) * 32768.0 / (32768 - 3300);
    }
    if (diff <= -3300)
    {
        reading = 1000;
        return (diff + 3300) * 32768.0 / (32768 - 3300);
    }
    */
}

struct value_hl highest_and_lowest_input(double filtered_raw)
{
    static double h[Window] = {0};
    static int start = 0;
    struct value_hl result;

    h[start] = filtered_raw;
    start = (start + 1) % Window;
    result.high = h[0];
    result.low = h[0];

    for (int j = 1; j < Window; j++)
    {
        if (h[j] > result.high)
        {
            result.high = h[j];
        }
        if (h[j] < result.low)
        {
            result.low = h[j];
        }
    }
    return result;
}

void auto_calibration(struct value_hl hl)
{
    // it would be better if before this it records highest and previous highest
    // and compares them to see if it is extremely big; if not it proceeds, if it is it returns the 2nd highest.
    if (hl.high > calibration_max)
    {
        calibration_max = (int)(hl.high * 1);
    }
    if (hl.low < calibration_min)
    {
        calibration_min = (int)(hl.low * 1);
    }
}

void calibration_step(struct value_hl hl)
{
    static const long windows[3] = {5000, 30000, 90000}; // window lengths in loops (1 ms each)
    static int stage = 0;
    static long calib_ticks = 0;

    if (stage >= 3)
    {
        return;
    }

    auto_calibration(hl);
    calib_ticks++;
    if (calib_ticks >= windows[stage])
    {
        min = calibration_min;
        max = calibration_max;
        printf("calibration stage is at: %d\n", stage + 1);
        printf("max: %d | min: %d\n", max, min);
        calib_ticks = 0;
        stage++;
        if (stage < 3)
        {
            calibration_max = 0;
            calibration_min = 65535;
        }
    }
}

double filtered_raw_to_average_volume(double filtered_raw)
{
    static double average_volume = 0.0;
    average_volume += (fabs(filtered_raw) - average_volume) / 1000; //change value if gradient is very unstable
    return average_volume;
}

double volume_percentage(double averaged_volume)
{
    if (max <= 0)
    {
        return 0;
    }

    static double percentage = 0;
    percentage = (double)((averaged_volume * 100) / max);

    if (percentage > 100)
    {
        percentage = 100;
    }
    return percentage;
}

double volume_percentage_to_gradient(double percentage)
{
    static int g[5] = {0};
    for (int i = 0; i < 4; i++)
    {
        g[i] = g[i + 1];
    }
    g[4] = percentage;
    double dy_dx = (g[4] - g[0]) / 4.0;
    return dy_dx;
}

void gradient_to_inc_dec(double dy_dx)
{
    if (dy_dx > 0.2)
    {
        printf("increasing\n");
    }
    else if (dy_dx < -0.2)
    {
        printf("decreasing\n");
    }
    else
    {
        printf("slope is 0'ish\n");
    }
}

/* future plan in case its unstable.
int pattern_recognition(void)
{

}
*/
