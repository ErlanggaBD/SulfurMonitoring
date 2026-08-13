// wind_direction.h
#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Opaque type for the sensor handle. Users only see this pointer.
typedef struct wind_direction_t* wind_direction_handle_t;

/**
 * @brief Creates and initializes the wind direction sensor context.
 * @param rx_pin The GPIO pin connected to the sensor RX.
 * @param tx_pin The GPIO pin connected to the sensor TX.
 * @return wind_direction_handle_t The handle to the initialized sensor context, or NULL on failure.
 */
wind_direction_handle_t wind_direction_create(int rx_pin, int tx_pin);

/**
 * @brief Sets up the necessary GPIO pin mode, interrupt, and background task.
 * @param handle Pointer to the sensor context created by wind_direction_create.
 */
void wind_direction_begin(wind_direction_handle_t handle);

/**
 * @brief Reads the latest wind direction string representation.
 * @param handle Pointer to the sensor context.
 * @param buffer Output buffer to copy the direction string into.
 * @param max_len Size of the destination buffer.
 * @return bool True if a valid direction is written, false otherwise.
 */
bool wind_direction_read(wind_direction_handle_t handle, char *buffer, size_t max_len);

/**
 * @brief Reads the latest wind direction numerical value (1.0f to 8.0f).
 * @param handle Pointer to the sensor context.
 * @return float The numerical value, or 0.0f if not yet available or invalid.
 */
float wind_direction_read_val(wind_direction_handle_t handle);

/**
 * @brief Cleans up the dynamically allocated wind direction context.
 * @param handle Pointer to the sensor context to be destroyed.
 */
void wind_direction_destroy(wind_direction_handle_t handle);

#ifdef __cplusplus
}
#endif