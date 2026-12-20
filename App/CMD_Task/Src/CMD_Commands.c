#include "stdint.h"
#include "stdint.h"
#include "Logger.h"
#include "stdlib.h"
#include <stdio.h>

#include "ADC_Service.h"
#include "Thermistor.h"
#include "PWM_Driver.h"
#include "ScalarControl.h"
#include "ScalarControlSensored.h"
#include "MainSM.h"

void ADC_Measure(int argc, char *argv[])
{
    if(argc == 0 || argc > 1)
        return;

    uint32_t argument = strtol(argv[0],NULL,10);
    
    switch (argument)
    {
        case 0:
        {
            uint16_t measurementRaw = ADC_ReadSingleChannelRaw(BUS_VOLTAGE_CHANNEL);
            uint32_t voltage = ADC_CalculateDcLinkVoltage(measurementRaw);

            char message[64];
            sprintf(message, "[ADC] : DC Bus Voltage : %u -> %u mV",measurementRaw,voltage);
            LOG(message);

            break;
        }
        case 1:
        {
            uint16_t measurementRaw   = ADC_ReadSingleChannelRaw(PHASE_A_CHANNEL);
            Phase_Currents_t currents = ADC_CalculatePhaseCurrents(measurementRaw, 0, 0);

            char message[64];
            sprintf(message, "[ADC] : Phase A current : %u -> %d mA",measurementRaw,currents.Current_A);
            LOG(message);
            break;
        }
        case 2:
        {
            uint16_t measurementRaw   = ADC_ReadSingleChannelRaw(PHASE_B_CHANNEL);
            Phase_Currents_t currents = ADC_CalculatePhaseCurrents(0, measurementRaw, 0);

            char message[64];
            sprintf(message, "[ADC] : Phase B current : %u -> %d mA",measurementRaw,currents.Current_B);
            LOG(message);
            break;
        }
        case 3:
        {
            uint16_t measurementRaw   = ADC_ReadSingleChannelRaw(PHASE_C_CHANNEL);
            Phase_Currents_t currents = ADC_CalculatePhaseCurrents(0, 0, measurementRaw);

            char message[64];
            sprintf(message, "[ADC] : Phase C current : %u -> %d mA",measurementRaw,currents.Current_C);
            LOG(message);
            break;
        }
        case 4:
        {
            uint16_t measurementRaw = ADC_ReadSingleChannelRaw(NTC_VOLTAGE_CHANNEL);
            uint32_t voltage        = ADC_CalculateNtcVoltage(measurementRaw);

            char message[64];
            sprintf(message, "[ADC] : NTC Voltage : %u -> %u mV",measurementRaw,voltage);
            LOG(message);
            
            break;
        }
        default:
            break;
    }
}

void NTC_Measure(int argc, char *argv[])
{
    (void)argc,(void)argv;
    uint16_t adcMeasurement = ADC_ReadSingleChannelRaw(NTC_VOLTAGE_CHANNEL);
    uint16_t voltage        = ADC_CalculateNtcVoltage(adcMeasurement);
    int16_t Temp = Thermistor_GetHeatsinkTemp(voltage);

    char message[32];
    sprintf(message, "[NTC] : HT Temp : %d mC",Temp);
    LOG(message);
}

void CMD_GetSwitchingFrequency(int argc, char *argv[])
{
    (void)argc,(void)argv;

    uint32_t switchingFrequency = PWM_GetSwitchingFrequency();
    char message[32];
    sprintf(message, "[PWM] : SF : %u Hz",switchingFrequency);
    LOG(message);
}

void CMD_ESTOP_Command(int argc, char *argv[])
{
    if(argc == 0)
        return;

    uint32_t argument = strtol(argv[0],NULL,10);

    if(argument == 0)
        PWM_ESTOP();
    else if (argument == 1)
        PWM_ReArm();
}

void System_ChangeMainSM(int argc, char*argv[])
{
    if(argc != 1)
        return;

    uint32_t argument = strtol(argv[0], NULL, 10);

    if(argument == 0)
        Main_RequestIDLE();
    else if(argument == 1)
        Main_RequestRUN();
    else
        LOG("cmd 2 : argument not handled");

    LOG("cmd 2 : executed");
}

void System_RequestErrorReset(int argc, char*argv[])
{
    (void)argc, (void)argv;

    LOG( "cmd 3 : executed");
    Main_RequestErrorReset();
}

void ScalarControl_ChangeSetPoint(int argc, char*argv[])
{
    if(argc != 1 || argv == NULL)
        return;

    float argument = strtof(argv[0], NULL);

    if(argument > 70.0f || argument < -70.0f)
        return;

    ScalarControl_SetSetpoint(argument);
}

void ScalarControlSensored_ChangeSetPoint(int argc, char*argv[])
{
    if(argc != 1 || argv == NULL)
        return;

    float argument = strtof(argv[0], NULL);

    if(argument > 3000.0f || argument < -3000.0f)
        return;

    ScalarControlSensored_SetSetpoint(argument);
}