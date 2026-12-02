#ifndef __APP_H
#define __APP_H
#include "main.h"

#define MODE_CONST      0   //常亮
#define MODE_BLINK      1   //闪烁
#define MODE_BREATH     2   //呼吸
#define MODE_MAX        3

extern uint8_t led_mode;
extern volatile uint8_t key_flag;
extern uint16_t ccr_val;
extern int16_t breath_step;
extern uint32_t tick_cnt;
extern uint32_t blink_tick;
extern uint32_t breath_tick;

#define KEY_DEBOUNCE_TICK 20    //消抖20ms
#define BREATH_2S_INTERVAL 5
#define BREATH_4S_INTERVAL 10
#define BREATH_STEP 4
#define BLINK_INTERVAL 500

void App_Run(void);
#endif
extern TIM_HandleTypeDef htim10;
