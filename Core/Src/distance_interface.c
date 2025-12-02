/*
 * time_of_flight_driver.c
 *
 *  Created on: Nov 13, 2025
 *      Author: Blaine Freestone
 */


#include <distance_interface.h>
#include "vl53l1_api.h"

static VL53L1_Dev_t tof_dev;
static uint8_t tof_initialized = 0;

int tof_init(I2C_HandleTypeDef *hi2c)
{
  if (DEBUG_MODE) {
	  printf("DEBUG: Time of Flight Sensor Initialized\n\r");
	  return 0;
  }
	VL53L1_Error status = VL53L1_ERROR_NONE;

	memset(&tof_dev, 0, sizeof(VL53L1_Dev_t));
	tof_dev.I2cHandle = hi2c;
	tof_dev.I2cDevAddr = 0x52; // Default (7-bit address 0x29 << 1)

	status = VL53L1_WaitDeviceBooted(&tof_dev);
	if (status) return -1;

	status = VL53L1_DataInit(&tof_dev);
	if (status) return -2;

	status = VL53L1_StaticInit(&tof_dev);
	if (status) return -3;

	status = VL53L1_SetDistanceMode(&tof_dev, VL53L1_DISTANCEMODE_LONG);
	if (status) return -4;

	status = VL53L1_SetMeasurementTimingBudgetMicroSeconds(&tof_dev, 50000);
	if (status) return -5;

	status = VL53L1_SetInterMeasurementPeriodMilliSeconds(&tof_dev, 55);
	if (status) return -6;

	status = VL53L1_StartMeasurement(&tof_dev);
	if (status) return -7;

	tof_initialized = 1;
	return 0;
}

// Debug Config
int curr_distance = 0;

int getDistance(float *distance_meters)
{
  if (DEBUG_MODE || OTHER_DEBUG_MODE) {
	  if (curr_distance >= 180 && curr_distance <= 182) {
		  *distance_meters = 0.5f;
	  } else {
		  *distance_meters = 5.0f;
	  }
	  printf("DEBUG: Distance Measured %.2f\n\r", *distance_meters);
	  curr_distance += 1;
	  return 0;
  }
    if (!tof_initialized || distance_meters == NULL)
        return -1;

    VL53L1_Error status = VL53L1_ERROR_NONE;
    VL53L1_RangingMeasurementData_t rangingData;
    uint8_t dataReady = 0;

    // Wait for new data ready
    status = VL53L1_GetMeasurementDataReady(&tof_dev, &dataReady);
    if (status || !dataReady)
        return -2;

    status = VL53L1_GetRangingMeasurementData(&tof_dev, &rangingData);
    if (status)
        return -3;

    if (rangingData.RangeStatus != 0)
        return -4;

    *distance_meters = rangingData.RangeMilliMeter / 1000.0f;
    printf("INFO: Distance Measured %.2f\n\r", *distance_meters);

    // Clear interrupt and start next measurement
    status = VL53L1_ClearInterruptAndStartMeasurement(&tof_dev);
    if (status)
        return -5;

    return 0;
}

