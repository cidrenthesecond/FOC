#include "bsp.h"
#include "GPIO_Driver.h"
#include "stm32h5xx_ll_gpio.h"
#include "stm32h5xx_ll_exti.h"



static void (*Encoder_Power_Fault_Callback)(void);
static void (*Error_Fixed_Button_Callback)(void);
static void (*Start_Stop_Button_Callback)(void);
static void (*ESTOP__Button_Callback)(void);
static void (*Encoder_Index_Callback)(void);


void GPIO_Relay_TurnOn()
{
	LL_GPIO_SetOutputPin(GPIO_RELAY_PORT, GPIO_RELAY_PIN);
}

void GPIO_Relay_TurnOff()
{
	LL_GPIO_ResetOutputPin(GPIO_RELAY_PORT, GPIO_RELAY_PIN);
}

int  GPIO_Relay_GetState()
{
	return LL_GPIO_IsOutputPinSet(GPIO_RELAY_PORT, GPIO_RELAY_PIN);
}

void GPIO_RUN_LED_TurnOn()
{
	LL_GPIO_SetOutputPin(RUN_LED_GPIO_PORT, RUN_LED_GPIO_PIN);
}

void GPIO_RUN_LED_TurnOff()
{
	LL_GPIO_ResetOutputPin(RUN_LED_GPIO_PORT, RUN_LED_GPIO_PIN);
}

void GPIO_Error_LED_TurnOn()
{
	LL_GPIO_SetOutputPin(ERROR_LED_GPIO_PORT, ERROR_LED_GPIO_PIN);
}

void GPIO_Error_LED_TurnOff()
{
	LL_GPIO_ResetOutputPin(ERROR_LED_GPIO_PORT, ERROR_LED_GPIO_PIN);
} 

void GPIO_ESTOP_LED_TurnOn()
{
	LL_GPIO_SetOutputPin(ESTOP_LED_GPIO_PORT,ESTOP_LED_GPIO_PIN);
}

void GPIO_ESTOP_LED_TurnOff()
{
	LL_GPIO_ResetOutputPin(ESTOP_LED_GPIO_PORT, ESTOP_LED_GPIO_PIN);
}


void GPIO_Enable_Encoder_PWR()
{
	LL_GPIO_SetOutputPin(ENCODER_PWR_SWITCH_EN_PORT, ENCODER_PWR_SWITCH_EN_PIN);
}
void GPIO_Disable_Encoder_PWR()
{
	LL_GPIO_ResetOutputPin(ENCODER_PWR_SWITCH_EN_PORT, ENCODER_PWR_SWITCH_EN_PIN);
}
void GPIO_Enable_Translator()
{
	LL_GPIO_SetOutputPin(TRANSLATOR_EN_PORT, TRANSLATOR_EN_PIN);
}
void GPIO_Disable_Translator()
{
	LL_GPIO_ResetOutputPin(TRANSLATOR_EN_PORT, TRANSLATOR_EN_PIN);
}

void MUX_Select_Encoder_Source(Encoder_Signal_Source_t source)
{
	if(source == DIRECT){
		LL_GPIO_ResetOutputPin(MUX_ENCODER_A_PORT, MUX_ENCODER_A_PIN);
		LL_GPIO_SetOutputPin(MUX_ENCODER_B_PORT, MUX_ENCODER_B_PIN);
		LL_GPIO_ResetOutputPin(MUX_ENCODER_0_PORT, MUX_ENCODER_0_PIN);
		LL_GPIO_ResetOutputPin(LINE_RECEIVER_EN_PORT, LINE_RECEIVER_EN_PIN);
	}
	else if (source == DIFERENTIAL) {
		LL_GPIO_SetOutputPin(MUX_ENCODER_A_PORT, MUX_ENCODER_A_PIN);
		LL_GPIO_ResetOutputPin(MUX_ENCODER_B_PORT, MUX_ENCODER_B_PIN);
		LL_GPIO_SetOutputPin(MUX_ENCODER_0_PORT, MUX_ENCODER_0_PIN);
		LL_GPIO_SetOutputPin(LINE_RECEIVER_EN_PORT, LINE_RECEIVER_EN_PIN);
	}
}

void GPIO_Set_EncoderPowerFault_Callback(void (*callback)(void))
{
	if(callback == NULL)
		return;

	Encoder_Power_Fault_Callback = callback;
}

void GPIO_Set_ErrorFixed_Callback(void (*callback)(void))
{
	if(callback == NULL)
		return;

	Error_Fixed_Button_Callback = callback;
}

void GPIO_Set_StartStop_Callback(void (*callback)(void))
{
	if(callback == NULL)
		return;

	Start_Stop_Button_Callback = callback;
}

void GPIO_Set_ESTOP_Callback(void (*callback)(void))
{
	if(callback == NULL)
		return;

	ESTOP__Button_Callback = callback;
}

void GPIO_Set_Encoder_Index_Callback(void (*callback)(void))
{
	if(callback == NULL)
		return;

	Encoder_Index_Callback = callback;
}


void EXTI2_IRQHandler(void)
{
  if (LL_EXTI_IsActiveRisingFlag_0_31(LL_EXTI_LINE_2 ) != RESET)
  {
    LL_EXTI_ClearRisingFlag_0_31(LL_EXTI_LINE_2);

	if(Encoder_Index_Callback)
		Encoder_Index_Callback();
  }
}


/**
  * @brief This function handles EXTI Line4 interrupt.
  */
void EXTI4_IRQHandler(void)
{
  if (LL_EXTI_IsActiveFallingFlag_0_31(LL_EXTI_LINE_4) != RESET)
  {
    LL_EXTI_ClearFallingFlag_0_31(LL_EXTI_LINE_4);

	if(Start_Stop_Button_Callback)
		Start_Stop_Button_Callback();
  }
}

/**
  * @brief This function handles EXTI Line12 interrupt.
  */
void EXTI12_IRQHandler(void)
{
  if (LL_EXTI_IsActiveFallingFlag_0_31(LL_EXTI_LINE_12) != RESET)
  {
    LL_EXTI_ClearFallingFlag_0_31(LL_EXTI_LINE_12);

	if(Error_Fixed_Button_Callback)
		Error_Fixed_Button_Callback();
  }

}
