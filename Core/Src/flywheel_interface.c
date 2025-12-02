/*
 * flywheel_interface.c
 *
 *  Created on: Nov 13, 2025
 *      Author: Blaine Freestone
 */

#include <flywheel_interface.h>

void setFlywheelSpeed(float velocity, TIM_HandleTypeDef htim) {
  if (DEBUG_MODE) {
	  printf("DEBUG: Flywheel speed set at %.2f\n\r", velocity);
  }
  __HAL_TIM_SET_COMPARE(&htim, TIM_CHANNEL_1, 65500); // boot up flywheels at max speed (~99% duty cycle)
  printf("INFO: Flywheel booted up at max speed.\n\r");
  osDelay(2000);
  // TODO: Create and call function that calculates the PWM value based on the velocity.
  __HAL_TIM_SET_COMPARE(&htim, TIM_CHANNEL_1, 41300); // set flywheels at correct speed
  printf("INFO: Flywheel speed stabilized.\n\r");
}

void stopFlywheels(TIM_HandleTypeDef htim) {
  if (DEBUG_MODE) {
	  printf("DEBUG: Flywheels stopped.\n\r");
  }
  setFlywheelSpeed(0.0f, htim);
  printf("INFO: Flywheels stopped.\n\r");
}
