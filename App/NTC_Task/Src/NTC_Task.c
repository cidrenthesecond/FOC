#include "NTC_Task.h"
#include "Thermistor.h"
#include "Logger.h"
#include "ADC_Service.h"
#include "ErrorHandler.h"

#include <stdio.h>
#include "qkernel.h"
#include "qtasks.h"
#include "qtypes.h"

static int16_t maxTemp_mC = 800;   // <= config
static int16_t minTemp_mC = -200;   // <= config
static void (*OnTemperatureOutOfRange)(void);
static uint16_t repetitions = 0;

static qTask_t NTC_Task;
static uint8_t isInitialized = 0;
static uint8_t isActive      = 0;
static uint8_t isMeasurementPending = 0;

void NTC_TaskInit(void)
{
    qOS_Add_Task(&NTC_Task, NTC_TaskCallback, qLowest_Priority, NTC_TASK_PERIOD, qIndefinite, qDisabled, NULL);
    ADC_Set_EOC_Callback(NTC_SendNotyfication);
    OnTemperatureOutOfRange = NULL;
    isActive             = 0;
    isMeasurementPending = 0;
    isInitialized        = 1;
}

void NTC_TaskCallback(qEvent_t e)
{
    (void)e;

    //If measurement didnt start then start it
    //If data isnt ready then task got preempted then start it
    if(!isMeasurementPending || !ADC_NTC_IsDataReady())
    {
        ADC_NTC_StartMeasurement();
        isMeasurementPending = 1;
        return;
    }
    
    uint16_t ntcVoltage = ADC_GetNtcVoltage();
    int16_t HeatSinkTemp_mC = Thermistor_GetHeatsinkTemp(ntcVoltage);
    isMeasurementPending    = 0;

    if(HeatSinkTemp_mC < minTemp_mC || HeatSinkTemp_mC > maxTemp_mC)
    {
        ErrorDetails_t details;
        details.ntc.temperature_mC = HeatSinkTemp_mC;
        details.ntc.min_mC         = minTemp_mC;
        details.ntc.max_mC         = maxTemp_mC;
        Error_Report(ERROR_EXTREME_TEMP, &details);
    }

    repetitions++;

    if(repetitions >= 60)
    {
        char log[60];
        sprintf(log, "[NTC] : HT Temp %d mC",HeatSinkTemp_mC);
        LOG(log);
        
        repetitions = 0;
    }
}

void NTC_SetActive(bool set)
{
    if(!isInitialized)
        return;

    if(set){
        qTask_Enable(&NTC_Task);
        isActive = 1;
    }
    else {
        qTask_Disable(&NTC_Task);
        isActive = 0;
    }
}

void NTC_SendNotyfication()
{
    qTask_Notification_Send(&NTC_Task, NULL);
}

// bool NTC_PollingCheckTemp()
// {
//     uint16_t measurement = ADC_ReadSingleChannelRaw(ADC_CHANNEL_NTC);
//     int16_t  temp        = ADC_Ca

// }



