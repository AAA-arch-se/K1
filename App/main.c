#include "gd32l23x.h"
#include "systick.h"
#include <stdio.h>
#include "gd32l23x_eval.h"
#include "fcx_gpio.h"
#include "fcx_exti.h"
#include "fcx_delay.h"
#include "fcx_deepsleep.h"

int main(void)
{
    //GPIO初始化
    FCX_Gpio_Config();

    //EXTI外部中断初始化
    FCX_Exti_Config();

    //深度睡眠初始化
    FCX_DeepSleep_Init();

    //初始化完成，进入深度睡眠
    while(1)
    {
        FCX_Enter_DeepSleep();
    }
}

