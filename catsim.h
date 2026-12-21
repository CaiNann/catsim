#ifndef CATSIM_H
#define CATSIM_H
#include "miniaudio.h"
#include <gpiod.h>

struct gpiod_line_request *setup_vibrator(struct gpiod_chip *, const unsigned int);
int setup_gyro(void);
int run(int, struct gpiod_line_request *, ma_engine *);
ma_engine *setup_audio(void);

#endif