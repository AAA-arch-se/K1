#ifndef FCX_GPIO_H
#define FCX_GPIO_H

#include <stdio.h>
#include "gd32l23x.h"
#include "fcx_delay.h"

//定义全局变量，分别记录前后箱体的期望检测引脚号
//0表示异常/锁定状态，1~4表示正常解锁进度，>4表示该面解锁完成
extern uint8_t expected_pin_front;   //前面箱体 PA1~PA4
extern uint8_t expected_pin_back;    //后面箱体 PA5~PA8

void FCX_Gpio_Config(void);
uint8_t FCX_GpioA_ReadPin(uint8_t num);
uint8_t FCX_MIO31_ReadPin(void);
void MIO30_SetHigh(void);
void MIO30_SetLow(void);
void PAx_Wakeup_Handler(uint8_t pin_num);
void MIO31_Wakeup_Handler(void);
#endif

