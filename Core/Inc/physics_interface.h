/*
 * physics_interface.h
 *
 *  Created on: Nov 13, 2025
 *      Author: Blaine Freestone
 */

#ifndef INC_PHYSICS_INTERFACE_H_
#define INC_PHYSICS_INTERFACE_H_

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

void getOptimalProjectileParameters(float distance_m, float *pitch_out, float *velocity_out);

#ifdef __cplusplus
}
#endif

#endif /* INC_PHYSICS_INTERFACE_H_ */
