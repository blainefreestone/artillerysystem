/*
 * flywheel_interface.h
 *
 *  Created on: Nov 13, 2025
 *      Author: Blaine Freestone
 */

#ifndef INC_FLYWHEEL_INTERFACE_H_
#define INC_FLYWHEEL_INTERFACE_H_

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

void setFlywheelSpeed(float velocity, TIM_HandleTypeDef htim);
void stopFlywheels(TIM_HandleTypeDef htim);

#ifdef __cplusplus
}
#endif

#endif /* INC_FLYWHEEL_INTERFACE_H_ */
