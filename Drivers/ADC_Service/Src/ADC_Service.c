#include "bsp.h"
#include "stm32h5xx_ll_adc.h"
#include "ADC_Service.h"
#include "Moving_Avarage_Filter.h"
#include "Logger.h"
#include "stdio.h"

static const uint32_t adc_channel_map[5] =
{
    [PHASE_A_CHANNEL]     = ADC_CHANNEL_PHASE_A,
    [PHASE_B_CHANNEL]     = ADC_CHANNEL_PHASE_B,
    [PHASE_C_CHANNEL]     = ADC_CHANNEL_PHASE_C,
    [BUS_VOLTAGE_CHANNEL] = ADC_CHANNEL_BUS_VOLTAGE,
    [NTC_VOLTAGE_CHANNEL] = ADC_CHANNEL_NTC
};

#define ADC_FULL_SCALE            4095
#define ADC_VREF_MV               3300
#define BUS_VOLTAGE_DIVIDER_RATIO 126
#define ADC_OFFSET_SAMPLES_COUNT  50U
#define FILTER_KERNEL             3
#define ADC_OFFSET_TOP_MARGAIN    2200u
#define ADC_OFFSET_BOTTOM_MARGAIN 2000u

#define FLAG_ADC_OFFSETS_CALIBRATED  (1U << 0)
#define FLAG_ADC_INITIALISED         (1U << 1)
#define FLAG_SYNC_CONVERSION_ONGOING (1U << 2)
#define FLAG_FEEDBACK_DATA_READY     (1U << 3)

typedef struct {
  uint16_t a;
  uint16_t b;
  uint16_t c;
} Phase_Offsets_t;

static Phase_Offsets_t phase_offsets;

static MovingAvarage NTC_Filter;
static MovingAvarage DcBus_Filter;
static MovingAvarage Phase_A_Filter;
static MovingAvarage Phase_B_Filter;
static MovingAvarage Phase_C_Filter;

static ADC_OCP_Callback OverCurrentInterruptCallback;
static void (*AsyncConverionDoneCallback)(void);

static void ADC_Calibrate();

static ADC_Status_t    ADC_CalibratePhaseOffsets(void);
static void            ADC_GatherOffsetData(uint16_t * a_data,uint16_t * b_data, uint16_t * c_data);
static Phase_Offsets_t ADC_CalculatePhaseOffsets(uint16_t *a_data, uint16_t *b_data, uint16_t * c_data);
static ADC_Status_t    ADC_ValidatePhaseOffsets(Phase_Offsets_t offsets);

static volatile uint8_t ADC_Status = 0;

static volatile uint16_t g_async_adc_value = 0;
static volatile uint8_t  g_async_conversion_done = 0;

ADC_Status_t ADC_Init()
{
  NTC_Filter     = MovingAvarage_Init(FILTER_KERNEL);
  DcBus_Filter   = MovingAvarage_Init(FILTER_KERNEL);
  Phase_A_Filter = MovingAvarage_Init(FILTER_KERNEL);
  Phase_B_Filter = MovingAvarage_Init(FILTER_KERNEL);
  Phase_C_Filter = MovingAvarage_Init(FILTER_KERNEL);
  OverCurrentInterruptCallback = NULL;

  ADC_Calibrate();

  if(ADC_CalibratePhaseOffsets() == ADC_FAIL)
    return ADC_FAIL;

  ADC_Set_OCP_Threshold(6000);  // In need of config

  LL_ADC_INJ_SetTriggerSource(ADC_USED, LL_ADC_INJ_TRIG_EXT_TIM1_TRGO);
  LL_ADC_Enable(ADC_USED);
  LL_ADC_INJ_StartConversion(ADC_USED);
  LL_ADC_EnableIT_AWD2(ADC_USED);

  return ADC_SUCCESS;
}

void ADC_PrepareForControlLoop()
{
  MovingAvarage_Reset(DcBus_Filter);
  MovingAvarage_Reset(Phase_A_Filter);
  MovingAvarage_Reset(Phase_B_Filter);
  MovingAvarage_Reset(Phase_C_Filter);

  ADC_Status &= ~FLAG_FEEDBACK_DATA_READY;

  LL_ADC_ClearFlag_JEOS(ADC_USED);
  LL_ADC_EnableIT_JEOS(ADC_USED);
  ADC_Status &= ~FLAG_FEEDBACK_DATA_READY;
  LL_ADC_ClearFlag_JEOS(ADC_USED);
  // LL_ADC_INJ_SetTriggerSource(ADC_USED, LL_ADC_INJ_TRIG_EXT_TIM1_TRGO);
  // LL_ADC_Enable(ADC_USED);
  LL_ADC_EnableIT_AWD2(ADC_USED);
  // LL_ADC_INJ_StartConversion(ADC_USED);
}

uint32_t ADC_IsFeedbackReady()
{
  return ADC_Status & FLAG_FEEDBACK_DATA_READY;
}

Analog_Feedback_t ADC_GetAnalogFeedback()
{
  Analog_Feedback_t result;

  uint16_t dcBus_measurement   = LL_ADC_INJ_ReadConversionData12(ADC_USED, LL_ADC_INJ_RANK_1);
  uint16_t phase_a_measurement = LL_ADC_INJ_ReadConversionData12(ADC_USED, LL_ADC_INJ_RANK_2); 
  uint16_t phase_b_measurement = LL_ADC_INJ_ReadConversionData12(ADC_USED, LL_ADC_INJ_RANK_3);
  uint16_t phase_c_measurement = LL_ADC_INJ_ReadConversionData12(ADC_USED, LL_ADC_INJ_RANK_4);

  ITM->PORT[0].u16 = phase_a_measurement;
  ITM->PORT[2].u16 = dcBus_measurement;

  phase_a_measurement = MovingAvarage_Filter(Phase_A_Filter, phase_a_measurement);
  phase_b_measurement = MovingAvarage_Filter(Phase_B_Filter, phase_b_measurement);
  phase_c_measurement = MovingAvarage_Filter(Phase_C_Filter, phase_c_measurement);
  dcBus_measurement   = MovingAvarage_Filter(DcBus_Filter, dcBus_measurement);

  ITM->PORT[1].u16 = phase_a_measurement;

  result.Currents = ADC_CalculatePhaseCurrents(phase_a_measurement, phase_b_measurement, phase_c_measurement);
  result.DcBus    = ADC_CalculateDcLinkVoltage(dcBus_measurement);

  ADC_Status &= ~FLAG_FEEDBACK_DATA_READY;

  return result;
}

uint16_t ADC_ReadSingleChannelRaw(ADC_Channel_t channel)
{
  LL_ADC_REG_StopConversion(ADC_USED);
  LL_ADC_ClearFlag_EOC(ADC1);

  uint32_t ll_channel = adc_channel_map[channel];

  LL_ADC_REG_SetSequencerRanks(ADC_USED, LL_ADC_REG_RANK_1, ll_channel);
  LL_ADC_REG_StartConversion(ADC_USED);

  while (!LL_ADC_IsActiveFlag_EOC(ADC_USED))
    ;

  LL_ADC_ClearFlag_EOC(ADC_USED);

  return LL_ADC_REG_ReadConversionData12(ADC_USED);
}

void ADC_StartSingleChannel_Async(ADC_Channel_t channel)
{
    uint32_t ll_channel = adc_channel_map[channel];

    // 1. Ustaw kanał w sekwencerze dla konwersji regularnej
    LL_ADC_REG_SetSequencerRanks(ADC_USED, LL_ADC_REG_RANK_1, ll_channel);
    
    // 2. Wyczyść flagę końca konwersji przed startem
    LL_ADC_ClearFlag_EOC(ADC_USED);
    
    // 3. Włącz przerwanie EOC (End of Conversion) dla ADC
    LL_ADC_EnableIT_EOC(ADC_USED);

    // 4. Zresetuj flagę statusu i wystartuj konwersję (funkcja natychmiast wraca, nie czeka!)
    g_async_conversion_done = 0;
    LL_ADC_REG_StartConversion(ADC_USED);
}

//______________DC Link_____________

uint32_t ADC_CalculateDcLinkVoltage(uint16_t adcMeasurement)
{
	return BUS_VOLTAGE_DIVIDER_RATIO * ADC_VREF_MV * adcMeasurement / ADC_FULL_SCALE;
}
uint32_t ADC_GetDcLinkVoltage()
{
  return ADC_CalculateDcLinkVoltage(ADC_ReadSingleChannelRaw(BUS_VOLTAGE_CHANNEL));
}

//_____________NTC______________

void ADC_NTC_StartMeasurement()
{
  ADC_StartSingleChannel_Async(NTC_VOLTAGE_CHANNEL);
}

uint8_t ADC_NTC_IsDataReady()
{
  return g_async_conversion_done;
}

uint16_t ADC_GetNtcVoltage()
{
  uint16_t measurement     = g_async_adc_value;
  uint16_t NTC_Measurement = MovingAvarage_Filter(NTC_Filter, measurement);
  g_async_conversion_done  = 0;
  return ADC_CalculateNtcVoltage(NTC_Measurement);
}

uint16_t ADC_CalculateNtcVoltage(uint16_t adcMeasurement)
{
  return adcMeasurement*ADC_VREF_MV / ADC_FULL_SCALE;
}

//____________Phase Currents______________



Phase_Currents_t ADC_CalculatePhaseCurrents(uint16_t ADC_Phase_A, uint16_t ADC_Phase_B, uint16_t ADC_Phase_C)
{
  Phase_Currents_t result;
  result.Current_A = ((int32_t)ADC_Phase_A - (int32_t)phase_offsets.a) *2420/1000;
  result.Current_B = ((int32_t)ADC_Phase_B - (int32_t)phase_offsets.b) *2420/1000;
  result.Current_C = ((int32_t)ADC_Phase_C - (int32_t)phase_offsets.c) *2420/1000;
  return result;
}


static void ADC_Calibrate()
{
  LL_ADC_StartCalibration(ADC_USED, LL_ADC_SINGLE_ENDED);

  while(LL_ADC_IsCalibrationOnGoing(ADC_USED))
	  ;
}

//________________Helper functions________________

static ADC_Status_t ADC_CalibratePhaseOffsets(void)
{
  uint16_t a_data[ADC_OFFSET_SAMPLES_COUNT];
  uint16_t b_data[ADC_OFFSET_SAMPLES_COUNT];
  uint16_t c_data[ADC_OFFSET_SAMPLES_COUNT];

  LL_ADC_Enable(ADC_USED);
  ADC_GatherOffsetData(a_data,b_data,c_data);
  LL_ADC_Disable(ADC_USED);
  Phase_Offsets_t calculatedOffsets = ADC_CalculatePhaseOffsets(a_data, b_data, c_data);
  
  if(ADC_ValidatePhaseOffsets(calculatedOffsets) == ADC_FAIL)
    return ADC_FAIL;

  phase_offsets.a = calculatedOffsets.a;
  phase_offsets.b = calculatedOffsets.b;
  phase_offsets.c = calculatedOffsets.c;

  char buffer[64] = {0};
  
  sprintf(buffer,"ADC: offsets: A %u, B %u, C %u.",
          calculatedOffsets.a,
          calculatedOffsets.b,
          calculatedOffsets.c);

  LOG(buffer);

  return ADC_SUCCESS;
}

static void ADC_GatherOffsetData(uint16_t * a_data,uint16_t * b_data, uint16_t * c_data)
{
  for(uint8_t i = 0; i < ADC_OFFSET_SAMPLES_COUNT; i++)
  {
    a_data[i] = ADC_ReadSingleChannelRaw(PHASE_A_CHANNEL);
    b_data[i] = ADC_ReadSingleChannelRaw(PHASE_B_CHANNEL);
    c_data[i] = ADC_ReadSingleChannelRaw(PHASE_C_CHANNEL);
  }
}

static Phase_Offsets_t ADC_CalculatePhaseOffsets(uint16_t *a_data, uint16_t *b_data, uint16_t * c_data)
{
  uint32_t a_sum = 0, b_sum = 0, c_sum = 0;

  for(uint8_t i = 0 ; i < ADC_OFFSET_SAMPLES_COUNT; i++)
  {
    a_sum += a_data[i];
    b_sum += b_data[i];
    c_sum += c_data[i];
  }

  Phase_Offsets_t result;
  result.a = a_sum /ADC_OFFSET_SAMPLES_COUNT;
  result.b = b_sum /ADC_OFFSET_SAMPLES_COUNT;
  result.c = c_sum /ADC_OFFSET_SAMPLES_COUNT;
  return result;
}

static ADC_Status_t ADC_ValidatePhaseOffsets(Phase_Offsets_t offsets)
{
  if(offsets.a <= ADC_OFFSET_BOTTOM_MARGAIN || offsets.a >= ADC_OFFSET_TOP_MARGAIN)
    return ADC_FAIL;
  if(offsets.b <= ADC_OFFSET_BOTTOM_MARGAIN || offsets.b >= ADC_OFFSET_TOP_MARGAIN)
    return ADC_FAIL;
  if(offsets.c <= ADC_OFFSET_BOTTOM_MARGAIN || offsets.c >= ADC_OFFSET_TOP_MARGAIN)
    return ADC_FAIL;

  return ADC_SUCCESS;
}

//_______________OCP__________________

void ADC_Set_OCP_Threshold(uint16_t thresholdCurrent_ma)
{
  if(ADC_Status & ~FLAG_ADC_OFFSETS_CALIBRATED)
    return;

  uint16_t thresholdOffset = thresholdCurrent_ma*1000/2420;//3128;
  uint16_t midpointAvgg    = (phase_offsets.a+phase_offsets.b+phase_offsets.c)/3;
  uint16_t thresholdHigh   = midpointAvgg + thresholdOffset;
  uint16_t thresholdLow    = midpointAvgg - thresholdOffset;

  LL_ADC_ConfigAnalogWDThresholds(ADC_USED, LL_ADC_AWD2, (thresholdHigh>>4), (thresholdLow>>4));
}

void ADC_Set_OCP_ISR(ADC_OCP_Callback callback)
{
  if(callback == NULL)
    return;

  OverCurrentInterruptCallback = callback;
}

void ADC_Set_EOC_Callback(void (*callback)(void))
{
  if(callback == NULL)
    return;

  AsyncConverionDoneCallback = callback;
}

static Phase_Currents_t ADC_ReadOcpCurrents()
{
  uint16_t phase_a, phase_b, phase_c;

  phase_a = LL_ADC_INJ_ReadConversionData12(ADC_USED, LL_ADC_INJ_RANK_2);
  phase_b = LL_ADC_INJ_ReadConversionData12(ADC_USED, LL_ADC_INJ_RANK_3);
  phase_c = LL_ADC_INJ_ReadConversionData12(ADC_USED, LL_ADC_INJ_RANK_4);

  return ADC_CalculatePhaseCurrents(phase_a, phase_b, phase_c);
}

/**
  * @brief This function handles ADC_USED global interrupt.
  */

void ADC1_IRQHandler(void)
{
  if(LL_ADC_IsActiveFlag_AWD2(ADC_USED))
  {
    Phase_Currents_t c = ADC_ReadOcpCurrents();

    if(OverCurrentInterruptCallback != NULL)
      OverCurrentInterruptCallback(c.Current_A,c.Current_B,c.Current_C);
    
    LL_ADC_ClearFlag_AWD2(ADC_USED);

    LL_ADC_DisableIT_AWD2(ADC_USED);
  }
  if(LL_ADC_IsActiveFlag_EOC(ADC_USED))
  {
    g_async_adc_value = LL_ADC_REG_ReadConversionData12(ADC_USED);  
    LL_ADC_ClearFlag_EOC(ADC_USED);
    LL_ADC_DisableIT_EOC(ADC_USED);
    g_async_conversion_done = 1;
    if(AsyncConverionDoneCallback != NULL)
      AsyncConverionDoneCallback();
  }
  if(LL_ADC_IsActiveFlag_JEOS(ADC_USED))
  {
    ADC_Status |= FLAG_FEEDBACK_DATA_READY;
    LL_ADC_ClearFlag_JEOS(ADC_USED);
  }
}

