/*
 * physics_interface.c
 *
 *  Created on: Nov 13, 2025
 *      Author: Blaine Freestone
 */

#include <physics_interface.h>

void getOptimalProjectileParameters(float distance_m, float *pitch_out, float *velocity_out) {
  if (DEBUG_MODE) {
	  *pitch_out = 45.0f;
	  *velocity_out = 5.0f;
	  printf("DEBUG: Pitch out determined at %.2f\n\rDEBUG: Velocity out determined at %.2f\n\r", *pitch_out, *velocity_out);
  }
  // TODO: Implement actual physics calculations based on measurements.
  *pitch_out = 45.0f;
  *velocity_out = 5.0f;
  printf("INFO: Pitch out determined at %.2f\n\rDEBUG: Velocity out determined at %.2f\n\r", *pitch_out, *velocity_out);
}
