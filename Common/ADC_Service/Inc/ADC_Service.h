#ifndef ADC_SERVICE_H
#define ADC_SERVICE_H

#include <stdint.h>

//Currents are returned in mA
//Voltages are returned in mV

typedef enum
{
    ADC_SUCCESS,
    ADC_FAIL
} ADC_Status_t;

typedef enum
{
    PHASE_A_CHANNEL,
    PHASE_B_CHANNEL,
    PHASE_C_CHANNEL,
    BUS_VOLTAGE_CHANNEL,
    NTC_VOLTAGE_CHANNEL,
} ADC_Channel_t;

typedef struct {
    int32_t Current_A;
    int32_t Current_B;
    int32_t Current_C;
} Phase_Currents_t;

typedef struct {
    Phase_Currents_t Currents;
    uint32_t         DcBus;
} Analog_Feedback_t;

typedef void (*ADC_OCP_Callback)(int32_t currentA, int32_t currentB, int32_t currentC);

ADC_Status_t ADC_Init();

void              ADC_PrepareForControlLoop();
uint32_t           ADC_IsFeedbackReady();
Analog_Feedback_t ADC_GetAnalogFeedback();

uint16_t ADC_ReadSingleChannelRaw(ADC_Channel_t channel);

uint32_t ADC_GetDcLinkVoltage();
uint32_t ADC_CalculateDcLinkVoltage(uint16_t adcMeasurement);

void    ADC_NTC_StartMeasurement();
uint8_t ADC_NTC_IsDataReady();
uint16_t ADC_GetNtcVoltage();
uint16_t ADC_CalculateNtcVoltage(uint16_t adcMeasurement);

Phase_Currents_t  ADC_GetPhaseCurrents();
Phase_Currents_t  ADC_CalculatePhaseCurrents(uint16_t ADC_Phase_A, uint16_t ADC_Phase_B, uint16_t ADC_Phase_C);

void ADC_Set_OCP_Threshold(uint16_t thresholdCurrent_ma);
void ADC_Set_OCP_ISR(ADC_OCP_Callback callback);

void ADC_Set_EOC_Callback(void (*callback)(void));

uint16_t GetNtcVoltage();

#endif
