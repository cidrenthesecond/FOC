#ifndef GPIO_DRIVER_H
#define GPIO_DRIVER_H

void GPIO_Relay_TurnOn();
void GPIO_Relay_TurnOff();
int  GPIO_Relay_GetState();

void GPIO_RUN_LED_TurnOff();
void GPIO_RUN_LED_TurnOn();
void GPIO_Error_LED_TurnOn();
void GPIO_Error_LED_TurnOff();
void GPIO_ESTOP_LED_TurnOn();
void GPIO_ESTOP_LED_TurnOff();

typedef enum {
    DIRECT,
    DIFERENTIAL
} Encoder_Signal_Source_t;

void MUX_Select_Encoder_Source(Encoder_Signal_Source_t source);

void GPIO_Enable_Encoder_PWR();
void GPIO_Disable_Encoder_PWR();
void GPIO_Enable_Translator();
void GPIO_Disable_Translator();

void GPIO_Set_ESTOP_Callback(void (*callback)(void));
void GPIO_Set_StartStop_Callback(void (*callback)(void));
void GPIO_Set_ErrorFixed_Callback(void (*callback)(void));
void GPIO_Set_EncoderPowerFault_Callback(void (*callback)(void));
void GPIO_Set_Encoder_Index_Callback(void (*callback)(void));





#endif