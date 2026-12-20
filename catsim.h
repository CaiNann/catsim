#ifndef CATSIM_H
#define CATSIM_H

struct gpiod_line_request *setup_vibrator(struct gpiod_chip *, const unsigned int);
int setup_gyro();
int run(int, struct gpiod_line_request *);

#endif