#ifndef LOGIC_H
#define LOGIC_H

struct value_hl
{
    double high;
    double low;
};

#define Window 30

double filter_of_raw(int raw);
struct value_hl highest_and_lowest_input(double filtered_raw);
void auto_calibration(struct value_hl hl);
void calibration_step(struct value_hl hl);
double filtered_raw_to_average_volume(double filtered_raw);
double volume_percentage(double averaged_volume);
double volume_percentage_to_gradient(double percentage);
void gradient_to_inc_dec(double dy_dx);

#endif 
