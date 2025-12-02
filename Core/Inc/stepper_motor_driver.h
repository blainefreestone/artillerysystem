/*
 * stepper_motor_driver.h
 * Unified multi-motor stepper driver (STM32 HAL, STEP/DIR/ENA)
 * Michael Zaugg
 *
 *
 *
 *
 *
 * Timer 2 Channel 1 & Timer 3 channel 2 Needs to be set as PWM Output with 79 prescale, 999 counter period, and 500 Pulse
 * with global interrupt checked and with Preemption Priority = 1 and Sub Priority = 2 for both
 *
 *
 */
#ifndef INC_STEPPER_MOTOR_DRIVER_H_
#define INC_STEPPER_MOTOR_DRIVER_H_

#include <stdint.h>
#include <stdbool.h>
#include "stm32l4xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ====================== CONFIG: Global ====================== */
#ifndef STEPPER_NUM_MOTORS
# define STEPPER_NUM_MOTORS 2   //Set this to how many motors you have, 1 or 2
#endif

#ifndef STEPPER_TIM_BASE_HZ
# define STEPPER_TIM_BASE_HZ 1000000UL /* 1 MHz */
#endif

#ifndef STEPPER_MIN_HZ
# define STEPPER_MIN_HZ 10UL
#endif
#ifndef STEPPER_MAX_HZ
# define STEPPER_MAX_HZ 20000UL
#endif

/* =================== CONFIG: Motor 1 mapping =================== */
#define M1_TIM_HANDLE      htim2            //Which Timer are you using?
#define M1_TIM_CHANNEL     TIM_CHANNEL_1    //Which Channel?
#define M1_DIR_PORT        GPIOA            //DIR pin GPIO Port
#define M1_DIR_PIN         DIR_Pin          //DIR pin name
#define M1_ENA_PORT        GPIOA            //ENA GPIO Port
#define M1_ENA_PIN         ENA_Pin          //ENA pin name
#define M1_DIR_HIGH_IS_RIGHT   1            //Is high right or left? 1 or 0
#define M1_ENA_HIGH_IS_ENABLE  0            //Is the motor enable high or low, 1 or 0

/* =================== CONFIG: Motor 2 mapping Same thing as Motor 1 for each pin =================== */
#if (STEPPER_NUM_MOTORS >= 2)
#define M2_TIM_HANDLE      htim3
#define M2_TIM_CHANNEL     TIM_CHANNEL_2
#define M2_DIR_PORT        GPIOA
#define M2_DIR_PIN         m2_DIR_Pin
#define M2_ENA_PORT        GPIOA
#define M2_ENA_PIN         m2_ENA_Pin
#define M2_DIR_HIGH_IS_RIGHT   1
#define M2_ENA_HIGH_IS_ENABLE  0
#endif

/* ====================== Public API ====================== */
typedef enum { LEFT = 0, RIGHT = 1 } StepDir;

typedef enum {
    STEPPER_OK = 0,
    STEPPER_ERR = -1
} StepStatus;

/* init */
StepStatus StepperDriver_Init(void);

// run/stop
StepStatus move_stepper(uint8_t id, StepDir dir, uint32_t hz);     // continuously spins
StepStatus set_speed(uint8_t id, uint32_t hz);
void       stop_stepper(uint8_t id);
/* enable pin */
void       enable_stepper(uint8_t id, bool enable);

/* bounded moves */
StepStatus move_steps(uint8_t id, uint32_t steps, uint32_t hz);
StepStatus move_steps_dir(uint8_t id, StepDir dir, uint32_t steps, uint32_t hz);

/* position & units */
void       stepper_set_zero(uint8_t id);
int32_t    stepper_get_position_steps(uint8_t id);
void       stepper_set_steps_per_rev(uint8_t id, uint32_t steps_per_rev);
float      stepper_get_position_degrees(uint8_t id);
bool       stepper_move_degrees(uint8_t id, float degrees, uint32_t hz);

/* busy/queries */
bool       stepper_is_busy(uint8_t id);
bool       stepper_any_busy(void);
bool       stepper_is_running(uint8_t id);
uint32_t   stepper_current_hz(uint8_t id);
uint32_t   stepper_steps_remaining(uint8_t id);

/* IRQ hook */
void StepperDriver_TIM_UpdateIRQ(TIM_HandleTypeDef *htim);

/* ----- Public live telemetry (updated every step) ----- */
extern volatile int32_t g_stepper_pos_steps[STEPPER_NUM_MOTORS];
extern volatile float   g_stepper_pos_deg[STEPPER_NUM_MOTORS];
extern volatile uint8_t g_stepper_running[STEPPER_NUM_MOTORS];

#ifdef __cplusplus
}
#endif
#endif /* INC_STEPPER_MOTOR_DRIVER_H_ */
