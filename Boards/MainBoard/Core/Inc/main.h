/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/

#include "stm32h5xx_ll_adc.h"
#include "stm32h5xx_ll_dma.h"
#include "stm32h5xx_ll_icache.h"
#include "stm32h5xx_ll_pwr.h"
#include "stm32h5xx_ll_crs.h"
#include "stm32h5xx_ll_rcc.h"
#include "stm32h5xx_ll_bus.h"
#include "stm32h5xx_ll_system.h"
#include "stm32h5xx_ll_exti.h"
#include "stm32h5xx_ll_cortex.h"
#include "stm32h5xx_ll_utils.h"
#include "stm32h5xx_ll_spi.h"
#include "stm32h5xx_ll_tim.h"
#include "stm32h5xx_ll_usart.h"
#include "stm32h5xx_ll_gpio.h"

#if defined(USE_FULL_ASSERT)
#include "stm32_assert.h"
#endif /* USE_FULL_ASSERT */

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define ESTOP_LED_Pin LL_GPIO_PIN_13
#define ESTOP_LED_GPIO_Port GPIOC
#define ERROR_LED_Pin LL_GPIO_PIN_14
#define ERROR_LED_GPIO_Port GPIOC
#define RUN_LED_Pin LL_GPIO_PIN_15
#define RUN_LED_GPIO_Port GPIOC
#define Encoder_Pwr_En_Pin LL_GPIO_PIN_0
#define Encoder_Pwr_En_GPIO_Port GPIOC
#define Encoder_Flg_Pin LL_GPIO_PIN_1
#define Encoder_Flg_GPIO_Port GPIOC
#define Encoder_Enable_Pin LL_GPIO_PIN_2
#define Encoder_Enable_GPIO_Port GPIOC
#define BUS_VOLTAGE_Pin LL_GPIO_PIN_3
#define BUS_VOLTAGE_GPIO_Port GPIOC
#define Current_A_Pin LL_GPIO_PIN_0
#define Current_A_GPIO_Port GPIOA
#define HT_TEMP_Pin LL_GPIO_PIN_1
#define HT_TEMP_GPIO_Port GPIOA
#define Current_C_Pin LL_GPIO_PIN_2
#define Current_C_GPIO_Port GPIOA
#define Current_B_Pin LL_GPIO_PIN_3
#define Current_B_GPIO_Port GPIOA
#define Translator_Enable_Pin LL_GPIO_PIN_4
#define Translator_Enable_GPIO_Port GPIOA
#define Encoder_B_Stamp_Pin LL_GPIO_PIN_5
#define Encoder_B_Stamp_GPIO_Port GPIOA
#define Encoder_B_Pin LL_GPIO_PIN_6
#define Encoder_B_GPIO_Port GPIOA
#define Encoder_A_Pin LL_GPIO_PIN_7
#define Encoder_A_GPIO_Port GPIOA
#define Encoder_A_Stamp_Pin LL_GPIO_PIN_4
#define Encoder_A_Stamp_GPIO_Port GPIOC
#define nCS_Pin LL_GPIO_PIN_5
#define nCS_GPIO_Port GPIOC
#define Bypas_Relay_Pin LL_GPIO_PIN_6
#define Bypas_Relay_GPIO_Port GPIOC
#define Software_Brake_Pin LL_GPIO_PIN_7
#define Software_Brake_GPIO_Port GPIOC
#define MUX_B_Pin LL_GPIO_PIN_8
#define MUX_B_GPIO_Port GPIOC
#define MUX_A_Pin LL_GPIO_PIN_9
#define MUX_A_GPIO_Port GPIOC
#define Disable_Drive_Pin LL_GPIO_PIN_11
#define Disable_Drive_GPIO_Port GPIOA
#define MUX_0_Pin LL_GPIO_PIN_12
#define MUX_0_GPIO_Port GPIOA
#define MODBUS_DE_Pin LL_GPIO_PIN_15
#define MODBUS_DE_GPIO_Port GPIOA
#define MODBUS_TX_Pin LL_GPIO_PIN_10
#define MODBUS_TX_GPIO_Port GPIOC
#define MODBUS_RX_Pin LL_GPIO_PIN_11
#define MODBUS_RX_GPIO_Port GPIOC
#define ERROR_ACK_Pin LL_GPIO_PIN_12
#define ERROR_ACK_GPIO_Port GPIOC
#define ERROR_ACK_EXTI_IRQn EXTI12_IRQn
#define Encoder_Index_Pin LL_GPIO_PIN_2
#define Encoder_Index_GPIO_Port GPIOD
#define RUN_BTN_Pin LL_GPIO_PIN_4
#define RUN_BTN_GPIO_Port GPIOB
#define RUN_BTN_EXTI_IRQn EXTI4_IRQn
#define DEBUG_RX_Pin LL_GPIO_PIN_5
#define DEBUG_RX_GPIO_Port GPIOB
#define DEBUG_TX_Pin LL_GPIO_PIN_6
#define DEBUG_TX_GPIO_Port GPIOB
#define MODBUS_RX_LED_Pin LL_GPIO_PIN_7
#define MODBUS_RX_LED_GPIO_Port GPIOB
#define MODBUS_TX_LED_Pin LL_GPIO_PIN_8
#define MODBUS_TX_LED_GPIO_Port GPIOB
#ifndef NVIC_PRIORITYGROUP_0
#define NVIC_PRIORITYGROUP_0         ((uint32_t)0x00000007) /*!< 0 bit  for pre-emption priority,
                                                                 4 bits for subpriority */
#define NVIC_PRIORITYGROUP_1         ((uint32_t)0x00000006) /*!< 1 bit  for pre-emption priority,
                                                                 3 bits for subpriority */
#define NVIC_PRIORITYGROUP_2         ((uint32_t)0x00000005) /*!< 2 bits for pre-emption priority,
                                                                 2 bits for subpriority */
#define NVIC_PRIORITYGROUP_3         ((uint32_t)0x00000004) /*!< 3 bits for pre-emption priority,
                                                                 1 bit  for subpriority */
#define NVIC_PRIORITYGROUP_4         ((uint32_t)0x00000003) /*!< 4 bits for pre-emption priority,
                                                                 0 bit  for subpriority */
#endif

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
