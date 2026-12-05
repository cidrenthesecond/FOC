#ifndef SCALAR_CONTROL_H
#define SCALAR_CONTROL_H

#include "stdbool.h"

void ScalarControl_Init();
void ScalarControl_BeforeLaunch();
void ScalarControl_Task();
void ScalarControl_ApplyBrake(bool enabled);
bool ScalarControl_IsStopComplete(void);
void ScalarControl_SetSetpoint(float target);

#endif