/*
 * turret_interface.c
 *
 *  Created on: Nov 13, 2025
 *      Author: Blaine Freestone
 */
#include "turret_interface.h"
#include "stepper_motor_driver.h"

#define MOVE_SPEED_HZ   500U
#define PITCH_MOTOR_ID  1
#define ROTATION_MOTOR_ID  2

// Debug config
int currPitch = 0;

void setTurretPitch(float pitch_deg)
{
  if (DEBUG_MODE) {
	  printf("DEBUG: Turret pitch set at %.2f\n\r", pitch_deg);
  }
    stepper_move_degrees(PITCH_MOTOR_ID, pitch_deg, MOVE_SPEED_HZ);
    printf("INFO: Turret pitch set at %.2f\n\r", pitch_deg);
}

void getTurretPitch(float *pitch_deg)
{
  if (DEBUG_MODE) {
	  *pitch_deg = currPitch;
	  printf("DEBUG: Pitch currently at %.2f\n\r", *pitch_deg);

	  currPitch += 5;
	  return;
  }
    *pitch_deg = stepper_get_position_degrees(PITCH_MOTOR_ID);
	 printf("INFO: Pitch currently at %.2f\n\r", *pitch_deg);
}

void setTurretRotation(float rotation_deg)
{
  if (DEBUG_MODE) {
	  printf("DEBUG: Turret rotation set to %.2f\n\r", rotation_deg);
	  return;
  }
#if (STEPPER_NUM_MOTORS >= 2)
    stepper_move_degrees(ROTATION_MOTOR_ID, rotation_deg, MOVE_SPEED_HZ);
    printf("INFO: Turret rotation set to %.2f\n\r", rotation_deg);
#else
    (void)rotation_deg;
#endif
}

void getTurretRotation(float *rotation_deg)
{
  if (DEBUG_MODE) {

  }
#if (STEPPER_NUM_MOTORS >= 2)
    *rotation_deg = stepper_get_position_degrees(ROTATION_MOTOR_ID);
    printf("Rotation At %.2f\n\r", rotation_deg);
#else
    *rotation_deg = 0.0f;
#endif
}

// Debug config
int busy_count = 1;

bool turretIsBusy(void)
{
  if (DEBUG_MODE) {
	  if (busy_count % 2 == 1) {
		  return true;
	  } else {
		  return false;
	  }
  }
    bool busy = stepper_is_busy(PITCH_MOTOR_ID);
#if (STEPPER_NUM_MOTORS >= 2)
    busy |= stepper_is_busy(ROTATION_MOTOR_ID);
#endif
    return busy;
}

void stopTurretRotation()
{
	stop_stepper(ROTATION_MOTOR_ID);
}
