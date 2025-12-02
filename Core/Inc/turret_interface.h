/*
 * turret_interface.h
 *
 *  Created on: Nov 13, 2025
 *      Author: Blaine Freestone
 */

// turret_control.h
#ifndef TURRET_CONTROL_H
#define TURRET_CONTROL_H

#include "main.h"
#include <stdbool.h>

void setTurretPitch(float pitch_deg);
void getTurretPitch(float *pitch_deg);

void setTurretRotation(float rotation_deg);
void getTurretRotation(float *rotation_deg);

bool turretIsBusy(void);

#endif
