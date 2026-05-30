#ifndef FCX_EXTI_H
#define FCX_EXTI_H

#include <stdio.h>
#include "gd32l23x.h"
#include "fcx_gpio.h"


void FCX_Exti_Config(void);
void EXTI1_IRQHandler(void);
void EXTI2_IRQHandler(void);
void EXTI3_IRQHandler(void);
void EXTI4_IRQHandler(void);
void EXTI5_9_IRQHandler(void);
#endif

