#ifndef BSP_H
#define BSP_H

#include "stm32h5xx.h"
#include "stm32h5xx_ll_dma.h"
#include "stm32h5xx_ll_adc.h"

//______________GPIO__________________

#define GPIO_RELAY_PORT (GPIOC)
#define GPIO_RELAY_PIN  (LL_GPIO_PIN_6)

#define RUN_LED_GPIO_PORT   (GPIOC)
#define RUN_LED_GPIO_PIN    (LL_GPIO_PIN_15)
#define ERROR_LED_GPIO_PORT (GPIOC) 
#define ERROR_LED_GPIO_PIN  (LL_GPIO_PIN_14)
#define ESTOP_LED_GPIO_PORT (GPIOC)
#define ESTOP_LED_GPIO_PIN  (LL_GPIO_PIN_13)




#define LINE_RECEIVER_EN_PORT      (GPIOC)      
#define LINE_RECEIVER_EN_PIN       (LL_GPIO_PIN_2)      
#define ENCODER_PWR_SWITCH_EN_PORT (GPIOC)
#define ENCODER_PWR_SWITCH_EN_PIN  (LL_GPIO_PIN_0)
#define TRANSLATOR_EN_PORT         (GPIOA)
#define TRANSLATOR_EN_PIN          (LL_GPIO_PIN_4)

//_____________________MUX_________________________

#define MUX_ENCODER_A_PORT (GPIOC)
#define MUX_ENCODER_A_PIN  (LL_GPIO_PIN_9)
#define MUX_ENCODER_B_PORT (GPIOC)
#define MUX_ENCODER_B_PIN  (LL_GPIO_PIN_8)
#define MUX_ENCODER_0_PORT (GPIOA)
#define MUX_ENCODER_0_PIN  (LL_GPIO_PIN_12)

//____________________ENCODER_TIMERS________________

#define ENCODER_TIMER (TIM3)

//_______________PWM__________________________

#define ENABLE_DRIVE_PORT (GPIOA)
#define ENABLE_DRIVE_PIN  (LL_GPIO_PIN_11)

#define PWM_TIMER (TIM1)

//_____________LOG_UART________________________

#define LOG_UART        (UART5)
#define LOG_DMA         (GPDMA1)
#define LOG_DMA_CHANNEL (LL_DMA_CHANNEL_0)

//_____________CMD_UART_____________________

#define CMD_UART        (UART5)
#define CMD_DMA         (GPDMA1)
#define CMD_DMA_CHANNEL (LL_DMA_CHANNEL_1)

//____________________ADC___________________

#define ADC_USED                (ADC1)
#define ADC_CHANNEL_PHASE_A     (LL_ADC_CHANNEL_0)
#define ADC_CHANNEL_PHASE_B     (LL_ADC_CHANNEL_15)
#define ADC_CHANNEL_PHASE_C     (LL_ADC_CHANNEL_14)
#define ADC_CHANNEL_BUS_VOLTAGE (LL_ADC_CHANNEL_13)
#define ADC_CHANNEL_NTC         (LL_ADC_CHANNEL_1)

#endif