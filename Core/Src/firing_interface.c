/*
 * firing_interface.c
 *
 *  Created on: Nov 13, 2025
 *      Author: Blaine Freestone
 */

#include "main.h"
#include <firing_interface.h>

void fire(void) {
  if (DEBUG_MODE) {
	  printf("DEBUG: FIIIIIIRE!\n\r");
  }
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_RESET);
  printf("INFO: Plunger asserted.\n\r");
  osDelay(1000);
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_SET);
  printf("INFO: Plunger retracted.\n\r");
}
