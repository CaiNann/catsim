#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <gpiod.h> 
#include <unistd.h>
#include "catsim.h"

#define GPIOCHIP_PATH "/dev/gpiochip0"

int main() {
    static const unsigned int VIBRATOR_PIN = 17;
    
    struct gpiod_chip *chip = gpiod_chip_open(GPIOCHIP_PATH);
    if (chip == NULL) {
        perror("Failed to open gpiod_chip");
        return -1;
    }

    struct gpiod_line_request *vibrator_line = setup_vibrator(chip, VIBRATOR_PIN);
    if (vibrator_line == NULL) {
        perror("Failed vibrator setup");
        gpiod_chip_close(chip);
        return -1;
    }
    
    gpiod_line_request_release(vibrator_line);
    return 0;
}

struct gpiod_line_request *setup_vibrator(struct gpiod_chip *chip, const unsigned int vibrator_pin) {
    
    struct gpiod_line_settings *line_settings = gpiod_line_settings_new();
    if (line_settings == NULL) {
        perror("Failed to create line settings");
        return NULL;
    }
    if (gpiod_line_settings_set_direction(line_settings, GPIOD_LINE_DIRECTION_OUTPUT) == -1) {
        perror("Failed to set line_settings direction");
        gpiod_line_settings_free(line_settings);
        return NULL;
    }
    if (gpiod_line_settings_set_output_value(line_settings, GPIOD_LINE_VALUE_INACTIVE) == -1) {
        perror("Failed to set line_settings output_value");
        gpiod_line_settings_free(line_settings);
        return NULL;
    }

    struct gpiod_line_config *line_config = gpiod_line_config_new();
    if (line_config == NULL) {
        perror("Failed to create line config");
        gpiod_line_settings_free(line_settings);
        return NULL;
    }

    if (gpiod_line_config_add_line_settings(line_config, &vibrator_pin, 1, line_settings) == -1) {
        perror("Failed to add line settings to config");
        gpiod_line_config_free(line_config);
        gpiod_line_settings_free(line_settings);
        return NULL;
    }

    struct gpiod_request_config *request_config = gpiod_request_config_new();
    if (request_config == NULL) {
        perror("Could not create request config");
        gpiod_line_config_free(line_config);
        gpiod_line_settings_free(line_settings);
        return NULL;
    }
    gpiod_request_config_set_consumer(request_config, "vibration-motor");

    struct gpiod_line_request *line_request = gpiod_chip_request_lines(chip, request_config, line_config);
    if (line_request == NULL) {
        perror("Failed to request lines");
        gpiod_request_config_free(request_config);
        gpiod_line_config_free(line_config);
        gpiod_line_settings_free(line_settings);
        return NULL;
    }
    
    gpiod_request_config_free(request_config);
    gpiod_line_config_free(line_config);
    gpiod_line_settings_free(line_settings);

    return line_request;
}