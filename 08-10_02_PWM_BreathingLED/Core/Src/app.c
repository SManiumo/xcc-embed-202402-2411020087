#include "app.h"

uint8_t led_mode = MODE_CONST;
volatile uint8_t key_flag = 0;
uint16_t ccr_val = 800;
int16_t breath_step = BREATH_STEP;
uint32_t tick_cnt = 0;
uint32_t blink_tick = 0;
uint32_t breath_tick = 0;

//TIM6 1ms中断回调
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if(htim->Instance == TIM6)
    {
        tick_cnt++;
    }
}

//PE0外部中断回调
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if(GPIO_Pin == GPIO_PIN_0)
    {
        key_flag = 1;
    }
}

void App_Run(void)
{
    static uint32_t key_tick = 0;
    static uint8_t key_release = 1;

    if(key_flag == 1)
    {
        __disable_irq();
        key_flag = 0;
        __enable_irq();
        key_tick = tick_cnt;
    }

    if((tick_cnt - key_tick) >= KEY_DEBOUNCE_TICK)
    {
        if(HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_0) == GPIO_PIN_RESET && key_release == 1)
        {
            led_mode ++;
            if(led_mode >= MODE_MAX)
            {
                led_mode = 0;
            }
            ccr_val = 0;
            breath_step = BREATH_STEP;
            blink_tick = tick_cnt;
            breath_tick = tick_cnt;
            if(led_mode == MODE_CONST)
            {
                ccr_val = 800;
            }
            key_release = 0;
        }
        else if(HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_0) == GPIO_PIN_SET)
        {
            key_release = 1;
        }
    }

    switch (led_mode)
    {
        case MODE_CONST:
            htim10.Instance->CCR1 = 800;
            break;
        case MODE_BLINK:
            if((tick_cnt - blink_tick) >= BLINK_INTERVAL)
            {
                blink_tick = tick_cnt;
                if(ccr_val == 800)
                    ccr_val = 0;
                else
                    ccr_val = 800;
            }
            htim10.Instance->CCR1 = ccr_val;
            break;
        case MODE_BREATH:
            if((tick_cnt - breath_tick) >= BREATH_2S_INTERVAL)
            //if((tick_cnt - breath_tick) >= BREATH_4S_INTERVAL)
            {
                breath_tick = tick_cnt;
                ccr_val += breath_step;
                if(ccr_val >= 800)
                {
                    ccr_val = 800;
                    breath_step = -BREATH_STEP;
                }
                else if(ccr_val <= 0)
                {
                    ccr_val = 0;
                    breath_step = BREATH_STEP;
                }
            }
            htim10.Instance->CCR1 = ccr_val;
            break;
        default:
            led_mode = MODE_CONST;
            break;
    }

}
