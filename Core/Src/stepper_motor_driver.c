/*
 * stepper_motor_driver.c
 * Unified multi-motor stepper driver (STM32 HAL)
 * All hardware mapping comes from stepper_motor_driver.h macros.
 * Michael Zaugg
 */
#include "stepper_motor_driver.h"
#include "main.h"
#include <string.h>
#include <stdbool.h>

#ifndef STEPS_PER_UPDATE
  #ifdef STEPPER_EDGES_PER_STEP
    #define STEPS_PER_UPDATE  (STEPPER_EDGES_PER_STEP)
  #else
    #define STEPS_PER_UPDATE  2
  #endif
#endif

/* ---------- Public telemetry ---------- */
volatile int32_t g_stepper_pos_steps[STEPPER_NUM_MOTORS] = {0};
volatile float   g_stepper_pos_deg[STEPPER_NUM_MOTORS]   = {0};
volatile uint8_t g_stepper_running[STEPPER_NUM_MOTORS]   = {0};

#ifndef STEPPER_EDGES_PER_STEP
#define STEPPER_EDGES_PER_STEP  2  /* set 1 if your driver steps on rising only; set 2 if it steps on both edges */
#endif


/* ================== Internal HW descriptor ================== */
typedef struct {
    TIM_HandleTypeDef *htim;
    uint32_t           tim_channel;
    GPIO_TypeDef      *dir_port;
    uint16_t           dir_pin;
    GPIO_TypeDef      *ena_port;
    uint16_t           ena_pin;
    bool               dir_high_is_right;
    bool               ena_high_is_enable;
    uint32_t           tim_base_hz;
    uint32_t           min_hz;
    uint32_t           max_hz;
} StepperHW;

extern TIM_HandleTypeDef M1_TIM_HANDLE;
#if (STEPPER_NUM_MOTORS >= 2)
extern TIM_HandleTypeDef M2_TIM_HANDLE;
#endif

static const StepperHW kHW[STEPPER_NUM_MOTORS] = {
    { &M1_TIM_HANDLE, M1_TIM_CHANNEL,
      M1_DIR_PORT, M1_DIR_PIN,
      M1_ENA_PORT, M1_ENA_PIN,
      M1_DIR_HIGH_IS_RIGHT, M1_ENA_HIGH_IS_ENABLE,
      STEPPER_TIM_BASE_HZ, STEPPER_MIN_HZ, STEPPER_MAX_HZ },
#if (STEPPER_NUM_MOTORS >= 2)
    { &M2_TIM_HANDLE, M2_TIM_CHANNEL,
      M2_DIR_PORT, M2_DIR_PIN,
      M2_ENA_PORT, M2_ENA_PIN,
      M2_DIR_HIGH_IS_RIGHT, M2_ENA_HIGH_IS_ENABLE,
      STEPPER_TIM_BASE_HZ, STEPPER_MIN_HZ, STEPPER_MAX_HZ },
#endif
};

/* ================== Per-motor runtime state ================== */
typedef struct {
    const StepperHW   *hw;
    volatile bool      running;
    volatile uint32_t  current_hz;
    volatile uint32_t  steps_remaining;
    volatile bool      move_active;

    volatile int32_t   position_steps;
    volatile uint32_t  steps_per_rev;
    volatile StepDir   last_dir;
    volatile uint8_t edge_accum;
} StepperState;

static StepperState g_motors[STEPPER_NUM_MOTORS];

/* ================== Helpers ================== */
static inline StepperState* M(uint8_t id) {
    if (id == 0 || id > (uint8_t)STEPPER_NUM_MOTORS) return NULL;
    return &g_motors[id - 1];
}
static inline uint32_t clamp_u32(uint32_t v, uint32_t lo, uint32_t hi) {
    return (v < lo) ? lo : (v > hi) ? hi : v;
}
static inline void publish_state(uint8_t idx, StepperState *m)
{
    float deg = 0.0f;

    if (m->steps_per_rev) {
        deg = 360.0f * (float)m->position_steps / (float)m->steps_per_rev;

        /* Auto-zero if outside 360 window */
        if (deg > 360.0f || deg < -360.0f) {
            m->position_steps = 0;
            deg = 0.0f;
        }
    }

    g_stepper_pos_steps[idx] = m->position_steps;
    g_stepper_pos_deg[idx]   = deg;
    g_stepper_running[idx]   = m->running ? 1u : 0u;
}
static void set_dir_level(StepperState *m, StepDir dir) {
    bool right = (dir == RIGHT);
    bool level = m->hw->dir_high_is_right ? right : !right;
    HAL_GPIO_WritePin(m->hw->dir_port, m->hw->dir_pin, level ? GPIO_PIN_SET : GPIO_PIN_RESET);
    m->last_dir = dir;
}
static void program_timer_freq(StepperState *m, uint32_t f_hz) {
    if (f_hz < 1U) f_hz = 1U;
    uint32_t arr = (m->hw->tim_base_hz / f_hz);
    if (arr == 0U) arr = 1U;
    arr -= 1U;
    __HAL_TIM_SET_AUTORELOAD(m->hw->htim, arr);
    __HAL_TIM_SET_COMPARE(m->hw->htim, m->hw->tim_channel, (arr + 1U) / 2U);
    __HAL_TIM_SET_COUNTER(m->hw->htim, 0U);
    m->hw->htim->Instance->EGR = TIM_EGR_UG;
}

/* ================== Public API ================== */
StepStatus StepperDriver_Init(void) {
    for (uint8_t i = 1; i <= (uint8_t)STEPPER_NUM_MOTORS; ++i) {
        StepperState *m = M(i);
        m->hw = &kHW[i - 1];
        m->running = false;
        m->move_active = false;
        m->steps_remaining = 0U;
        m->current_hz = clamp_u32(1000U, m->hw->min_hz, m->hw->max_hz);
        m->position_steps = 0;
        m->steps_per_rev = 200;
        m->last_dir = RIGHT;

        program_timer_freq(m, m->current_hz);

        if (m->hw->ena_port) {
            bool level = m->hw->ena_high_is_enable ? true : false;
            HAL_GPIO_WritePin(m->hw->ena_port, m->hw->ena_pin, level ? GPIO_PIN_SET : GPIO_PIN_RESET);
        }

        HAL_TIM_PWM_Stop(m->hw->htim, m->hw->tim_channel);
        HAL_TIM_Base_Stop_IT(m->hw->htim);
        __HAL_TIM_DISABLE_IT(m->hw->htim, TIM_IT_UPDATE);

        publish_state(i - 1, m);
    }
    return STEPPER_OK;
}

void enable_stepper(uint8_t id, bool enable) {
    StepperState *m = M(id);
    if (!m || !m->hw->ena_port) return;
    bool level = enable ? m->hw->ena_high_is_enable : !m->hw->ena_high_is_enable;
    HAL_GPIO_WritePin(m->hw->ena_port, m->hw->ena_pin, level ? GPIO_PIN_SET : GPIO_PIN_RESET);
    stepper_set_zero(id);
}

StepStatus move_stepper(uint8_t id, StepDir dir, uint32_t hz) {
    StepperState *m = M(id);
    if (!m) return STEPPER_ERR;

    HAL_TIM_PWM_Stop(m->hw->htim, m->hw->tim_channel);
    HAL_TIM_Base_Stop_IT(m->hw->htim);
    m->running = false;
    m->move_active = false;
    m->steps_remaining = 0U;
    __HAL_TIM_DISABLE_IT(m->hw->htim, TIM_IT_UPDATE);

    set_dir_level(m, dir);
    m->current_hz = clamp_u32(hz, m->hw->min_hz, m->hw->max_hz);
    program_timer_freq(m, m->current_hz);
    HAL_Delay(2);

    __HAL_TIM_CLEAR_FLAG(m->hw->htim, TIM_FLAG_UPDATE);
    __HAL_TIM_ENABLE_IT(m->hw->htim, TIM_IT_UPDATE);
    HAL_TIM_Base_Start_IT(m->hw->htim);
    if (HAL_TIM_PWM_Start(m->hw->htim, m->hw->tim_channel) != HAL_OK) return STEPPER_ERR;

    m->running = true;
    publish_state(id - 1, m);
    return STEPPER_OK;
}

StepStatus set_speed(uint8_t id, uint32_t hz) {
    StepperState *m = M(id);
    if (!m) return STEPPER_ERR;
    m->current_hz = clamp_u32(hz, m->hw->min_hz, m->hw->max_hz);
    program_timer_freq(m, m->current_hz);
    publish_state(id - 1, m);
    return STEPPER_OK;
}

void stop_stepper(uint8_t id) {
    StepperState *m = M(id);
    if (!m) return;
    HAL_TIM_PWM_Stop(m->hw->htim, m->hw->tim_channel);
    HAL_TIM_Base_Stop_IT(m->hw->htim);
    __HAL_TIM_DISABLE_IT(m->hw->htim, TIM_IT_UPDATE);
    m->running = false;
    m->move_active = false;
    m->steps_remaining = 0U;
    publish_state(id - 1, m);
}

StepStatus move_steps(uint8_t id, uint32_t steps, uint32_t hz) {
    StepperState *m = M(id);
    if (!m || steps == 0U) return STEPPER_ERR;

    m->steps_remaining = steps;
    m->move_active = true;
    publish_state(id - 1, m);

    if (!m->running) {
        m->current_hz = clamp_u32(hz, m->hw->min_hz, m->hw->max_hz);
        program_timer_freq(m, m->current_hz);
        HAL_Delay(2);
        __HAL_TIM_CLEAR_FLAG(m->hw->htim, TIM_FLAG_UPDATE);
        __HAL_TIM_ENABLE_IT(m->hw->htim, TIM_IT_UPDATE);
        HAL_TIM_Base_Start_IT(m->hw->htim);
        if (HAL_TIM_PWM_Start(m->hw->htim, m->hw->tim_channel) != HAL_OK) return STEPPER_ERR;
        m->running = true;
        publish_state(id - 1, m);
    } else {
        set_speed(id, hz);
    }
    return STEPPER_OK;
}

StepStatus move_steps_dir(uint8_t id, StepDir dir, uint32_t steps, uint32_t hz) {
    StepperState *m = M(id);
    if (!m || steps == 0U) return STEPPER_ERR;

    HAL_TIM_PWM_Stop(m->hw->htim, m->hw->tim_channel);
    HAL_TIM_Base_Stop_IT(m->hw->htim);
    __HAL_TIM_DISABLE_IT(m->hw->htim, TIM_IT_UPDATE);
    m->running = false;
    m->move_active = false;
    m->steps_remaining = 0U;

    set_dir_level(m, dir);
    m->current_hz = clamp_u32(hz, m->hw->min_hz, m->hw->max_hz);
    program_timer_freq(m, m->current_hz);
    HAL_Delay(2);

    m->steps_remaining = steps;
    m->move_active = true;

    __HAL_TIM_CLEAR_FLAG(m->hw->htim, TIM_FLAG_UPDATE);
    __HAL_TIM_ENABLE_IT(m->hw->htim, TIM_IT_UPDATE);
    HAL_TIM_Base_Start_IT(m->hw->htim);
    if (HAL_TIM_PWM_Start(m->hw->htim, m->hw->tim_channel) != HAL_OK) return STEPPER_ERR;
    m->running = true;

    publish_state(id - 1, m);
    return STEPPER_OK;
}

/* ================== Position/Units API ================== */
void stepper_set_zero(uint8_t id) {
    StepperState *m = M(id);
    if (!m) return;
    m->position_steps = 0;
    publish_state(id - 1, m);
}
int32_t stepper_get_position_steps(uint8_t id) {
    StepperState *m = M(id);
    return m ? m->position_steps : 0;
}
void stepper_set_steps_per_rev(uint8_t id, uint32_t steps_per_rev) {
    StepperState *m = M(id);
    if (!m) return;
    if (steps_per_rev == 0U) steps_per_rev = 1U;
    m->steps_per_rev = steps_per_rev;
    publish_state(id - 1, m);
}
float stepper_get_position_degrees(uint8_t id) {
    StepperState *m = M(id);
    if (!m || m->steps_per_rev == 0U) return 0.0f;
    return (360.0f * (float)m->position_steps) / (float)m->steps_per_rev;
}
bool stepper_move_degrees(uint8_t id, float degrees, uint32_t hz) {
    StepperState *m = M(id);
    if (!m || m->steps_per_rev == 0U) return false;
    StepDir dir = (degrees >= 0.0f) ? RIGHT : LEFT;
    float mag = (degrees >= 0.0f) ? degrees : -degrees;
    uint32_t steps = (uint32_t)(mag * (float)m->steps_per_rev / 360.0f + 0.5f);
    if (steps == 0U) return true;
    return (move_steps_dir(id, dir, steps, hz) == STEPPER_OK);
}

/* ================== Busy/Queries ================== */
bool stepper_is_busy(uint8_t id) {
    StepperState *m = M(id);
    return m ? m->move_active && (m->steps_remaining > 0U) : false;
}
bool stepper_any_busy(void) {
    for (uint8_t i = 1; i <= (uint8_t)STEPPER_NUM_MOTORS; ++i) {
        if (stepper_is_busy(i)) return true;
    }
    return false;
}
bool stepper_is_running(uint8_t id) {
    StepperState *m = M(id);
    return m ? m->running : false;
}
uint32_t stepper_current_hz(uint8_t id) {
    StepperState *m = M(id);
    return m ? m->current_hz : 0U;
}
uint32_t stepper_steps_remaining(uint8_t id) {
    StepperState *m = M(id);
    return m ? m->steps_remaining : 0U;
}

/* ================== IRQ routing ================== */
void StepperDriver_TIM_UpdateIRQ(TIM_HandleTypeDef *htim)
{
    for (uint8_t i = 1; i <= (uint8_t)STEPPER_NUM_MOTORS; ++i) {
        StepperState *m = M(i);
        if (!m) continue;
        if (m->hw->htim->Instance != htim->Instance) continue;

        uint32_t delta = STEPS_PER_UPDATE;

        if (m->last_dir == RIGHT)  { m->position_steps += (int32_t)delta; }
        else                       { m->position_steps -= (int32_t)delta; }

        if (m->move_active && m->steps_remaining) {
            if (m->steps_remaining <= delta) {
                m->steps_remaining = 0U;
                m->move_active = false;
                stop_stepper(i);
                publish_state(i - 1, m);
                return;
            } else {
                m->steps_remaining -= delta;
            }
        }

        publish_state(i - 1, m);
        return;
    }
}
