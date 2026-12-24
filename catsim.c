#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <gpiod.h> 
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <i2c/smbus.h>
#include "catsim.h"
#include "miniaudio.h"

#define GPIOCHIP_PATH "/dev/gpiochip0"
#define I2C_BUS "/dev/i2c-1"
#define GYRO_ADDR 0x68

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

    int gyro_i2c_file = setup_gyro();
    if (gyro_i2c_file == -1) {
        perror("Failed gyro setup");
        gpiod_chip_close(chip);
        gpiod_line_request_release(vibrator_line);
        return -1;
    }

    ma_engine *audio_engine = setup_audio();
    if (audio_engine == NULL) {
        perror("Failed audio setup");
        gpiod_chip_close(chip);
        gpiod_line_request_release(vibrator_line);
        close(gyro_i2c_file);
        return -1;
    }

    int result = run(gyro_i2c_file, vibrator_line, audio_engine);
    
    gpiod_chip_close(chip);
    close(gyro_i2c_file);
    gpiod_line_request_release(vibrator_line);
    free(audio_engine);
    
    if (result == -1) {
        perror("Run failed");
        return -1;
    }
    return 0;
}

int run(int gyro_i2c_file, struct gpiod_line_request *vibrator_line, ma_engine *audio_engine) {
    printf("gryo file: %d\n", gyro_i2c_file);
    //wake up the sensor
    if (i2c_smbus_write_byte_data(gyro_i2c_file, 0x6B, 0) < 0) {
        perror("Failed to wake up gyro sensor");
        return -1;
    } 

    char *sounds[] = {"audio/meow0.wav", "audio/meow1.wav", "audio/meow2.wav", "audio/meow3.wav"};
    int r = 0;

    //read gyro data
    int32_t bytes_read = 0;
    u_int8_t values[6] = {0};
    float x_value = 0;
    float y_value = 0;
    float z_value = 0;
    while (1) {
        bytes_read = i2c_smbus_read_i2c_block_data(gyro_i2c_file, 0x3B, 6, values);
        if (bytes_read <= 0) {
            perror("Failed to read bytes from sensor");
            return -1;
        }
        //printf("values[0]: %d, values[1]: %d, values[2]: %d, values[3]: %d, values[4]: %d, values[5]: %d\n", values[0], values[1], values[2], values[3], values[4], values[5]);
        x_value = (int16_t)((values[0] << 8) | values[1]) / 16384.0;
        y_value = (int16_t)((values[2] << 8) | values[3]) / 16384.0;
        z_value = (int16_t)((values[4] << 8) | values[5]) / 16384.0;
        float magnitude = x_value * x_value + y_value * y_value + z_value * z_value;
        fprintf(stdout, "x: %0.2f, y: %0.2f, z: %0.2f\n", x_value, y_value, z_value);
        fprintf(stdout, "magnitude: %0.2f\n", magnitude);
        if (magnitude > 5 || magnitude < 0.2) {
            //set request line to high
            if (gpiod_line_request_set_value(vibrator_line, 17, GPIOD_LINE_VALUE_ACTIVE) < 0) {
                perror("Failed to set vibration line to high");
                return -1;
            }
            //play meow sounds
            ma_result result = ma_engine_play_sound(audio_engine, sounds[r], NULL);
            if (result != MA_SUCCESS) {
                fprintf(stderr, "Failed to play meow sound: %s\n", ma_result_description(result));
                return -1;
            }
            r = (r + 1) % 4;
            //sleep a bit?
            sleep(2);
            //set request line to low
            if (gpiod_line_request_set_value(vibrator_line, 17, GPIOD_LINE_VALUE_INACTIVE) < 0) {
                perror("Failed to set vibration line to low");
                return -1;
            }
            sleep(2);
        }
    }
}

ma_engine *setup_audio() {
    ma_result result;
    ma_engine *audio_engine = malloc(sizeof(ma_engine));

    result = ma_engine_init(NULL, audio_engine);
    if (result != MA_SUCCESS) {
        perror("Failed to initialize audio engine");
        free(audio_engine);
        return NULL;
    }
    return audio_engine;
}

int setup_gyro() {
    int gyro_file = open(I2C_BUS, O_RDWR);
    if (gyro_file == -1) {
        perror("Failed to open I2C bus");
        return -1;
    }

    if (ioctl(gyro_file, I2C_SLAVE, GYRO_ADDR) < 0) {
        perror("Failed to acquire bus access");
        close(gyro_file);
        return -1;
    }
    return gyro_file;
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
