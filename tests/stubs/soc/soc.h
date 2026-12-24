#pragma once
#include <Arduino.h>
#define GPIO_OUT_W1TS_REG 1
#define GPIO_OUT_W1TC_REG 2
#define GPIO_IN_REG 3
#define REG_WRITE(r,v) do{if((r)==GPIO_OUT_W1TS_REG)mockOutputs|=(v);else mockOutputs&=~(v);}while(0)
#define REG_READ(r) (mockInputs)
