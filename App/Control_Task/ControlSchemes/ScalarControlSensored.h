#ifndef SCALAR_CONTROL_SENSORED_H
#define SCALAR_CONTROL_SENSORED_H

#include "stdbool.h"

void ScalarControlSensored_Init();
void ScalarControlSensored_BeforeLaunch();
void ScalarControlSensored_Task();
void ScalarControlSensored_ApplyBrake(bool enabled);
bool ScalarControlSensored_IsBrakingComplete();
void ScalarControlSensored_SetSetpoint(float target);

#endif