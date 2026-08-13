// wind_direction.cpp
#include <Arduino.h>
#include "wind_direction.h"
#include "board_pins.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

typedef struct wind_direction_t {
    int rx_pin;
    int tx_pin;
    char last_direction[16];
    float last_value;
    TaskHandle_t rx_task_handle;
    bool is_running;
    uart_port_t uart_num;
    uint32_t baud_rate;
} wind_direction_internal_t;

static bool parse_wind_direction_frame(const char *frame, char *direction, float *value);

static bool process_serial_bytes(wind_direction_internal_t *sensor) {
    static char frame[64] = {0};
    static size_t frame_idx = 0;
    static unsigned long last_rx_time = 0;

    if (sensor == NULL) {
        return false;
    }

    bool updated = false;

    if (frame_idx == 0) {
        last_rx_time = millis();
    }

    size_t available = 0;
    if (uart_get_buffered_data_len(sensor->uart_num, &available) != ESP_OK) {
        return false;
    }

    while (available > 0) {
        uint8_t c = 0;
        int bytes_read = uart_read_bytes(sensor->uart_num, &c, 1, pdMS_TO_TICKS(5));
        if (bytes_read <= 0) {
            break;
        }

        if (c == '\r' || c == '\n') {
            if (frame_idx == 0) {
                available = 0;
                break;
            }
        } else {
            if (frame_idx < sizeof(frame) - 1) {
                frame[frame_idx++] = (char)c;
            }
        }

        last_rx_time = millis();

        if (c == '#' || frame_idx == sizeof(frame) - 1) {
            frame[frame_idx] = '\0';
            char direction[16] = "unknown   ";
            float value = 0.0f;

            if (parse_wind_direction_frame(frame, direction, &value)) {
                strncpy(sensor->last_direction, direction, sizeof(sensor->last_direction) - 1);
                sensor->last_direction[sizeof(sensor->last_direction) - 1] = '\0';
                sensor->last_value = value;
                updated = true;
                printf("[WIND_DIR] Parsed direction: %s (%.1f) from '%s'\n", direction, value, frame);
            } else {
                printf("[WIND_DIR] Unrecognized frame: '%s'\n", frame);
            }

            frame_idx = 0;
            memset(frame, 0, sizeof(frame));
        }

        if (uart_get_buffered_data_len(sensor->uart_num, &available) != ESP_OK) {
            available = 0;
        }
    }

    if (frame_idx > 0 && (millis() - last_rx_time) > 100) {
        frame[frame_idx] = '\0';
        char direction[16] = "unknown   ";
        float value = 0.0f;

        if (parse_wind_direction_frame(frame, direction, &value)) {
            strncpy(sensor->last_direction, direction, sizeof(sensor->last_direction) - 1);
            sensor->last_direction[sizeof(sensor->last_direction) - 1] = '\0';
            sensor->last_value = value;
            updated = true;
            printf("[WIND_DIR] Parsed direction (timeout): %s (%.1f) from '%s'\n", direction, value, frame);
        } else {
            printf("[WIND_DIR] Unrecognized timeout frame: '%s'\n", frame);
        }

        frame_idx = 0;
        memset(frame, 0, sizeof(frame));
    }

    return updated;
}

static bool parse_wind_direction_frame(const char *frame, char *direction, float *value) {
    if (frame == NULL || direction == NULL || value == NULL) {
        return false;
    }

    const char *s = frame;
    while (*s == ' ' || *s == '\r' || *s == '\n' || *s == '\t') {
        s++;
    }

    const char *start = strchr(s, '*');
    const char *end = strchr(s, '#');
    const char *content = s;
    size_t content_len = strlen(s);

    if (start != NULL && end != NULL && end > start) {
        content = start + 1;
        content_len = end - content;
    } else if (start != NULL) {
        content = start + 1;
        content_len = strlen(content);
    } else if (end != NULL) {
        content_len = end - s;
    }

    char code = '\0';
    for (size_t i = 0; i < content_len; i++) {
        if (content[i] >= '1' && content[i] <= '8') {
            code = content[i];
            break;
        }
    }

    if (code == '\0') {
        return false;
    }

    float val = 0.0f;
    const char *dir = "unknown   ";
    switch (code) {
        case '1': dir = "utara     "; val = 1.0f; break;
        case '2': dir = "timur laut"; val = 2.0f; break;
        case '3': dir = "timur     "; val = 3.0f; break;
        case '4': dir = "tenggara  "; val = 4.0f; break;
        case '5': dir = "selatan   "; val = 5.0f; break;
        case '6': dir = "barat daya"; val = 6.0f; break;
        case '7': dir = "barat     "; val = 7.0f; break;
        case '8': dir = "barat laut"; val = 8.0f; break;
        default: return false;
    }

    strncpy(direction, dir, 15);
    direction[15] = '\0';
    *value = val;
    return true;
}


// --- Public API ---

wind_direction_handle_t wind_direction_create(int rx_pin, int tx_pin) {
    wind_direction_internal_t *sensor = (wind_direction_internal_t *)malloc(sizeof(wind_direction_internal_t));
    if (sensor == NULL) {
        return NULL;
    }

    sensor->rx_pin = rx_pin;
    sensor->tx_pin = tx_pin;
    strncpy(sensor->last_direction, "unknown   ", sizeof(sensor->last_direction) - 1);
    sensor->last_direction[sizeof(sensor->last_direction) - 1] = '\0';
    sensor->last_value = 0.0f;
    sensor->rx_task_handle = NULL;
    sensor->is_running = false;
    sensor->uart_num = WIND_DIR_UART_PORT;
    sensor->baud_rate = BAUD_RATE;

    return (wind_direction_handle_t)sensor;
}

void wind_direction_begin(wind_direction_handle_t handle) {
    if (handle == NULL) {
        return;
    }

    wind_direction_internal_t *sensor = (wind_direction_internal_t *)handle;
    sensor->is_running = true;

    if (sensor->rx_pin >= 0 && sensor->tx_pin >= 0) {
        uart_config_t uart_config = {};
        uart_config.baud_rate = sensor->baud_rate;
        uart_config.data_bits = UART_DATA_8_BITS;
        uart_config.parity = UART_PARITY_DISABLE;
        uart_config.stop_bits = UART_STOP_BITS_1;
        uart_config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
        uart_config.rx_flow_ctrl_thresh = 122;
        uart_config.source_clk = UART_SCLK_DEFAULT;

        uart_driver_install(sensor->uart_num, 256, 0, 0, NULL, 0);
        uart_param_config(sensor->uart_num, &uart_config);
        uart_set_pin(sensor->uart_num, sensor->tx_pin, sensor->rx_pin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
        uart_flush(sensor->uart_num);
        printf("[WIND_DIR] UART%d begin on RX=%d TX=%d\n", sensor->uart_num, sensor->rx_pin, sensor->tx_pin);
    } else {
        printf("[WIND_DIR] Invalid RX/TX pins, cannot start serial wind direction sensor.\n");
        sensor->is_running = false;
        return;
    }
}

bool wind_direction_read(wind_direction_handle_t handle, char *buffer, size_t max_len) {
    if (handle == NULL || buffer == NULL || max_len == 0) return false;
    wind_direction_internal_t* sensor = (wind_direction_internal_t*)handle;

    process_serial_bytes(sensor);

    strncpy(buffer, sensor->last_direction, max_len - 1);
    buffer[max_len - 1] = '\0';

    return strcmp(buffer, "unknown   ") != 0;
}

float wind_direction_read_val(wind_direction_handle_t handle) {
    if (handle == NULL) return 0.0f;
    wind_direction_internal_t* sensor = (wind_direction_internal_t*)handle;

    process_serial_bytes(sensor);

    return sensor->last_value;
}

void wind_direction_destroy(wind_direction_handle_t handle) {
    if (handle == NULL) return;
    wind_direction_internal_t* sensor = (wind_direction_internal_t*)handle;

    sensor->is_running = false;
    uart_driver_delete(sensor->uart_num);

    free(sensor);
}
