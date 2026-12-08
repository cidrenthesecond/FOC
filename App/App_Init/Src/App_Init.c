#include "App_Init.h"

#include"Logger.h"
#include"Log_Transport.h"
#include"CMD_Task.h"
#include"PWM_Driver.h"
#include"ADC_Service.h"
#include"FPU.h"
#include "Relay.h"
#include "ErrorHandler.h"
#include "NTC_Task.h"
#include "ScalarControl.h"
#include "ScalarControlSensored.h"
#include "Control_Task.h"
#include "qstimers.h"
#include "LogResetReason.h"

typedef enum {
    INIT_LOGGER,
    INIT_FPU,
    INIT_PWM,
    INIT_CMD,
    INIT_NTC,
    INIT_ADC,
    INIT_RELAY,
    RELAY_CLOSING,
    INIT_SCALAR_CONTROL,
    INIT_SCALAR_SENSORED,
    INIT_CONTROL_TASK,
    INIT_FINISHED,
    INIT_ERROR
} SystemInitState_t;


static SystemInitState_t currentState    = 0;

static SystemInitStatus_t ProceedInitialisation();


SystemInitStatus_t System_Init()
{   
    SystemInitStatus_t result = INIT_PENDING;

    switch(currentState)
    {
        case INIT_LOGGER:
            LogTransport_Init();
            LOG_Init(Send_USART_DMA_LL, 10);
            LOG("[LOG] : Init");
            LOG_ResetReason();
            result = ProceedInitialisation();
            break;
        
        case INIT_FPU:
            FPU_enable();
            LOG("[FPU] : Init");
            result = ProceedInitialisation();
            break;

        case INIT_PWM:
            PWM_Init();
            LOG("[PWM] : Init");
            result = ProceedInitialisation();
            break;

        case INIT_CMD:
            CMD_Init();
            CMD_SetActive(true);
            LOG("[CMD] : Init");
            result = ProceedInitialisation();
            break;

        case INIT_NTC:
            NTC_TaskInit();
            LOG("[NTC] : Init");
            result = ProceedInitialisation();
            break;

        case INIT_SCALAR_CONTROL:
            ScalarControl_Init();
            LOG("Scalar Control init");
            result = ProceedInitialisation();
            break;

        case INIT_SCALAR_SENSORED:
            ScalarControlSensored_Init();
            LOG("Scalar sensored init");
            result = ProceedInitialisation();
            break;

        case INIT_CONTROL_TASK:
            Control_TaskInit();
            //Control_Task_SetStrategy(&scalar_strategy);
            Control_Task_SetStrategy(&scalar_sensored_strategy);
            result = ProceedInitialisation();
            break;

        case INIT_ADC:
            if(ADC_Init() == ADC_FAIL)
            {
                LOG("ADC Init Failed");
                ErrorDetails_t details = {0};
                Error_Report(ERROR_ADC_INIT, &details);
                result = INIT_FAIL;
                break;
            }
            ErrorHandler_AttachOCP();
            ADC_Set_OCP_Threshold(2000);
                
            LOG("[ADC] : Init");
            result = ProceedInitialisation();
            break;

        case INIT_RELAY:
            Relay_Init();
            LOG("[RELAY] : Init");

            result = ProceedInitialisation();
            break;

        case RELAY_CLOSING: 
        {
            uint32_t threshold_mv = 60000;//8000;
            Relay_SetThreshold(threshold_mv);

            qSTimer_t timeout = QSTIMER_INITIALIZER;
            qSTimer_Set(&timeout, 100);
            uint8_t relayStatus = 0;

            while(!qSTimer_Expired(&timeout) && !relayStatus)
            {
                Relay_SM();
                relayStatus = Relay_IsOn();
            }

            if(relayStatus)
                result = ProceedInitialisation();
            else 
            {
                LOG("Relay : Error");
                LOG("Relay : DC link voltage below threshold");

                ErrorDetails_t details;
                details.relay.measured_mV  = ADC_CalculateDcLinkVoltage(ADC_ReadSingleChannelRaw(BUS_VOLTAGE_CHANNEL));
                details.relay.threshold_mV = threshold_mv;
                Error_Report(ERROR_RELAY_INIT, &details);
                result = INIT_FAIL;
            }

            break;
        }
        default:
            LOG("ERROR : init entered case out of bounds");
            break;
    }

    return result;
}

static SystemInitStatus_t ProceedInitialisation()
{
    SystemInitStatus_t result = INIT_PENDING;
    currentState += 1;

    if(currentState == INIT_FINISHED)
        result = INIT_SUCCESS;

    return result;
}