#include "NTC_Task.h"
#include "Logger.h"
#include "MainSM.h"
#include "PWM_Driver.h"
#include "Control_Task.h"
#include "LED_Task.h"
#include "GPIO_Driver.h"
#include "ErrorHandler.h"
#include "qfsm.h"
#include "qkernel.h"
#include <stdbool.h>
#include <stdio.h>
#include "App_Init.h"
#include "qtasks.h"


#define NEXT_STATE_SCHEDULED ((qSM_SigId_t)(1))

typedef struct {
    uint8_t systemInitalised  : 1;
    uint8_t resumeFromBraking : 1;
    uint8_t reserved          : 6;
} MainSM_Status_t;

static MainSM_Status_t mainSM_Status;

static qQueue_t MainSM_SignalQueue;
static qSM_Signal_t MainSM_SignalStorage[1];

static qTask_t     Main_Task;
static qSM_t       MainSM;
static qSM_State_t INIT, IDLE, RUN, ERROR, BRAKING;
static qSM_State_t *CurrentState;
static qSM_State_t *ScheduledState;

qSM_Status_t INIT_Callback(qSM_Handler_t h);
qSM_Status_t IDLE_Callback(qSM_Handler_t h);
qSM_Status_t RUN_Callback(qSM_Handler_t h);
qSM_Status_t ERROR_Callback(qSM_Handler_t h);
qSM_Status_t BRAKING_Callback(qSM_Handler_t h);

static bool RequestNextState(qSM_State_t *target);
static void ProccessScheduledState(qSM_Handler_t h);
static bool CanTransitionTo(const qSM_State_t *target);

const LED_Task_Interface_t RUN_LED_Interface = {
    .Led_ON  = GPIO_RUN_LED_TurnOn,
    .Led_OFF = GPIO_RUN_LED_TurnOff
};

static LED_Task_t RUN_LED_Task;

void Enter_MainStateMachine()
{
    mainSM_Status.systemInitalised = 0;
    CurrentState                   = &INIT;
    ScheduledState                 = NULL;

    qStateMachine_Setup(&MainSM, NULL, &INIT, NULL, NULL);

    qStateMachine_StateSubscribe(&MainSM, &IDLE, NULL, IDLE_Callback, NULL, NULL);  
    qStateMachine_StateSubscribe(&MainSM, &RUN, NULL, RUN_Callback, NULL, NULL);
    qStateMachine_StateSubscribe(&MainSM, &INIT, NULL, INIT_Callback, NULL, NULL);
    qStateMachine_StateSubscribe(&MainSM, &ERROR, NULL, ERROR_Callback, NULL, NULL);
    qStateMachine_StateSubscribe(&MainSM, &BRAKING, NULL, BRAKING_Callback, NULL, NULL);

    qQueue_Setup( &MainSM_SignalQueue,MainSM_SignalStorage, sizeof(qSM_Signal_t),1);

    qStateMachine_InstallSignalQueue(&MainSM, &MainSM_SignalQueue);   
    
    /* Task reaguje na zdarzenia asynchroniczne */
    qOS_Add_StateMachineTask(&Main_Task,&MainSM,qHigh_Priority,1,qEnabled,NULL);

    ErrorHandler_Init();
    ErrorHandler_SetErrorNotify(Main_RequestERROR);
    GPIO_Set_ErrorFixed_Callback(ErrorHandler_NotifyErrorClear);
    Control_SetBrakingCompleteCallback(Main_NotifyStopComplete);

    LED_Task_Init(&RUN_LED_Task, &RUN_LED_Interface, 1000);
    //GPIO_Set_ErrorFixed_Callback(Main_RequestErrorReset);
    GPIO_Set_StartStop_Callback(ToggleState);
    ErrorHandler_SetOnErrorsClearedCallback(Main_RequestErrorReset);
    // /* Jednorazowe wejście do INIT */
    // qSM_Signal_t initSignal = {.id = QSM_SIGNAL_NONE,.sigData = NULL};  
    // qStateMachine_Run(&MainSM, initSignal);
    CurrentState = &INIT;
}

qSM_Status_t INIT_Callback(qSM_Handler_t h)
{
    qSM_Status_t retVal = qSM_STATUS_EXIT_SUCCESS;
    SystemInitStatus_t initStatus;
    
    switch (h-> Signal)
    {
        case QSM_SIGNAL_ENTRY:
            LOG("Entered INIT state");
            break;
        case NEXT_STATE_SCHEDULED:
            ProccessScheduledState(h);
            break;
        case QSM_SIGNAL_NONE:
            initStatus = System_Init();

            if(initStatus == INIT_SUCCESS)
            {
                mainSM_Status.systemInitalised = 1;
                RequestNextState(&IDLE);
            }
            else if(initStatus == INIT_FAIL)
            {
                RequestNextState(&ERROR);
            }

            retVal = qSM_STATUS_SIGNAL_HANDLED;
        default:
            break;  
    }

    return retVal;
}

qSM_Status_t IDLE_Callback(qSM_Handler_t h)
{
    qSM_Status_t retVal = qSM_STATUS_EXIT_SUCCESS;
    switch (h->Signal) 
    {
        case QSM_SIGNAL_ENTRY:

            PWM_Stop();
            Control_Task_SetActive(false);
            LED_Task_SetActive(&RUN_LED_Task, false, 0);
            qTask_Disable(&Main_Task); //now only signals
            NTC_SetActive(true);
            LOG("Entered IDLE State");
            mainSM_Status.resumeFromBraking = 0;
            break;
        case NEXT_STATE_SCHEDULED:
            ProccessScheduledState(h);
            retVal = qSM_STATUS_SIGNAL_HANDLED;
            break;
        default:
            break;
    }

    return retVal;
}

qSM_Status_t RUN_Callback(qSM_Handler_t h)
{
    qSM_Status_t retVal = qSM_STATUS_EXIT_SUCCESS;
    switch (h->Signal)
    {
        case QSM_SIGNAL_ENTRY:

            LOG("Entered RUN State");
            if(mainSM_Status.resumeFromBraking)
            {
                Control_Task_CancelBrake();
                mainSM_Status.resumeFromBraking = 0;
            }
            else 
            {
                PWM_ReArm();
                LED_Task_SetActive(&RUN_LED_Task,true,ITERATIONS_INDEFINITE);
                Control_Task_SetActive(true);
                Control_Before_Launch();
                PWM_ReArm();
                PWM_Start();
            }

            break;
        case NEXT_STATE_SCHEDULED:
            ProccessScheduledState(h);
            retVal = qSM_STATUS_SIGNAL_HANDLED;
            break;
        case QSM_SIGNAL_EXIT:
            break;
        default:
            break;
    }
    return retVal;
}

qSM_Status_t BRAKING_Callback(qSM_Handler_t h)
{
    qSM_Status_t retVal = qSM_STATUS_EXIT_SUCCESS;

    switch (h->Signal)
    {
        case QSM_SIGNAL_ENTRY:
            LOG("Entered BRAKING State");
            Control_Task_BeginBrake();
            break;
        case NEXT_STATE_SCHEDULED:
            ProccessScheduledState(h);
            retVal = qSM_STATUS_SIGNAL_HANDLED;
            break;

        default:
            break;
    }

    return retVal;
}

qSM_Status_t ERROR_Callback(qSM_Handler_t h)
{
    qSM_Status_t retVal = qSM_STATUS_EXIT_SUCCESS;
    switch (h->Signal)
    {
        case QSM_SIGNAL_ENTRY:
            PWM_Stop();
            Control_Task_SetActive(false);
            LED_Task_SetActive(&RUN_LED_Task, false, 0);
            GPIO_Error_LED_TurnOn();
            LOG("Entered ERROR");
            break;
        case NEXT_STATE_SCHEDULED:
            ProccessScheduledState(h);
            retVal = qSM_STATUS_SIGNAL_HANDLED;
            break;
        case QSM_SIGNAL_EXIT:
            GPIO_Error_LED_TurnOff();
            break;
        default:
            break;
    }
    return retVal;
}

void ToggleState()
{
    if(!mainSM_Status.systemInitalised)
        return;

    if(CurrentState == &IDLE)
        RequestNextState(&RUN);
    else if(CurrentState == &RUN)
        RequestNextState(&BRAKING);
    else if(CurrentState == &BRAKING)
        RequestNextState(&RUN);
}

void Main_RequestErrorReset()
{
    if(CurrentState != &ERROR)
        return;

    if(mainSM_Status.systemInitalised)
        RequestNextState(&IDLE);
    else
        RequestNextState(&INIT);
}

void Main_NotifyStopComplete(void)
{
    if (CurrentState == &BRAKING)
        RequestNextState(&IDLE);
}

void Main_RequestRUN()
{
    RequestNextState(&RUN);
}

void Main_RequestIDLE()
{
    RequestNextState(&IDLE);
}

void Main_RequestERROR()
{
    RequestNextState(&ERROR);
}

static bool CanTransitionTo(const qSM_State_t *target)
{
    if (target == &ERROR)
        return CurrentState != &ERROR;

    if (CurrentState == &INIT)
        return target == &IDLE && mainSM_Status.systemInitalised;

    if (CurrentState == &IDLE)
        return target == &RUN;

    if (CurrentState == &RUN)
        return target == &BRAKING;

    if (CurrentState == &BRAKING)
        return target == &RUN || target == &IDLE;

    if (CurrentState == &ERROR)
    {
        return mainSM_Status.systemInitalised
            ? target == &IDLE
            : target == &INIT;
    }

    return false;
}

static bool RequestNextState(qSM_State_t *target)
{
    if (target == NULL || !CanTransitionTo(target))
        return false;

    if (ScheduledState != NULL)
    {
        /* Let ERROR replace a pending request; its signal is already queued. */
        if (target == &ERROR && ScheduledState != &ERROR)
        {
            mainSM_Status.resumeFromBraking = 0;
            ScheduledState = target;
            return qTrue;
        }

        return qFalse;
    }

    if(CurrentState == &BRAKING && target == &RUN)
        mainSM_Status.resumeFromBraking = 1;

    ScheduledState = target;
    qStateMachine_SendSignal(&MainSM, NEXT_STATE_SCHEDULED, NULL, qTrue);

    return qTrue;
}

static void ProccessScheduledState(qSM_Handler_t h)
{
    h -> NextState = ScheduledState;
    CurrentState   = ScheduledState;
    ScheduledState = NULL;
}