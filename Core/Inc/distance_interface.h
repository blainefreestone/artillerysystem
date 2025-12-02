/*
 * time_of_flight_driver.h
 *
 *  Created on: Nov 13, 2025
 *      Author: Blaine Freestone
 */

#ifndef TOF_DRIVER_H
#define TOF_DRIVER_H

#include "main.h"
#include "stm32l4xx_hal.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes the Time-of-Flight (VL53L1) sensor.
 * Must be called once before getDistance().
 *
 * @param hi2c Pointer to the I2C handle used by the sensor.
 * @return 0 on success, nonzero on failure.
 */
int tof_init(I2C_HandleTypeDef *hi2c);

/**
 * @brief Reads the latest distance measurement from the ToF sensor.
 *
 * @param distance_meters Pointer to a float where distance in meters will be stored.
 * @return 0 on success, nonzero on failure.
 */
int getDistance(float *distance_meters);

#ifdef __cplusplus
}
#endif

#endif // TOF_DRIVER_H
