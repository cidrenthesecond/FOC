#ifndef CONTROL_TASK_H
#define CONTROL_TASK_H


#include "stdbool.h"
#include "qtasks.h"


typedef struct{
    void(*before_launch)(void);
    void(*execute)(void);
    void(*applyBrake)(bool enabled);
    bool(*stopComplete)(void);
} ControlStrategy_t;

extern const ControlStrategy_t scalar_strategy;
extern const ControlStrategy_t scalar_sensored_strategy;

void Control_TaskInit();
void Control_Before_Launch();
void Control_Task_Callback(qEvent_t e);
void Control_Task_BeginBrake();
void Control_Task_CancelBrake();
void Control_Task_SetStrategy(const ControlStrategy_t *strategy);
void Control_Task_SetActive(bool set);
void Control_SetBrakingCompleteCallback(void (*callback)(void));


#endif