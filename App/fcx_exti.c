#include "fcx_exti.h"

/*
PA1~PA8八个IO口设置外部中断触发
MIO31对应PB4设置外部中断触发
*/
void FCX_Exti_Config(void)
{
	rcu_periph_clock_enable(RCU_SYSCFG);//使能SYSCFG时钟
	
	//PA1~PA8八个IO口设置映射关系
	syscfg_exti_line_config(EXTI_SOURCE_GPIOA,EXTI_SOURCE_PIN1);
	syscfg_exti_line_config(EXTI_SOURCE_GPIOA,EXTI_SOURCE_PIN2);
	syscfg_exti_line_config(EXTI_SOURCE_GPIOA,EXTI_SOURCE_PIN3);
	syscfg_exti_line_config(EXTI_SOURCE_GPIOA,EXTI_SOURCE_PIN4);
	syscfg_exti_line_config(EXTI_SOURCE_GPIOA,EXTI_SOURCE_PIN5);
	syscfg_exti_line_config(EXTI_SOURCE_GPIOA,EXTI_SOURCE_PIN6);
	syscfg_exti_line_config(EXTI_SOURCE_GPIOA,EXTI_SOURCE_PIN7);
	syscfg_exti_line_config(EXTI_SOURCE_GPIOA,EXTI_SOURCE_PIN8);
	//MIO31对应PB4设置映射关系
	syscfg_exti_line_config(EXTI_SOURCE_GPIOB,EXTI_SOURCE_PIN4);

	//PA1~PA8设置上升沿触发，PB4设置双边沿触发（PA4和PB4共用EXTI4）+清除中断标志
	exti_init(EXTI_1,EXTI_INTERRUPT,EXTI_TRIG_RISING);
	exti_interrupt_flag_clear(EXTI_1);
	exti_init(EXTI_2,EXTI_INTERRUPT,EXTI_TRIG_RISING);
	exti_interrupt_flag_clear(EXTI_2);
	exti_init(EXTI_3,EXTI_INTERRUPT,EXTI_TRIG_RISING);
	exti_interrupt_flag_clear(EXTI_3);
	exti_init(EXTI_4,EXTI_INTERRUPT,EXTI_TRIG_BOTH);
	exti_interrupt_flag_clear(EXTI_4);
	exti_init(EXTI_5,EXTI_INTERRUPT,EXTI_TRIG_RISING);
	exti_interrupt_flag_clear(EXTI_5);
	exti_init(EXTI_6,EXTI_INTERRUPT,EXTI_TRIG_RISING);
	exti_interrupt_flag_clear(EXTI_6);
	exti_init(EXTI_7,EXTI_INTERRUPT,EXTI_TRIG_RISING);
	exti_interrupt_flag_clear(EXTI_7);
	exti_init(EXTI_8,EXTI_INTERRUPT,EXTI_TRIG_RISING);
	exti_interrupt_flag_clear(EXTI_8);
	
	//配置NVIC中断优先级
	nvic_irq_enable(EXTI1_IRQn,1);
	nvic_irq_enable(EXTI2_IRQn,1);
	nvic_irq_enable(EXTI3_IRQn,1);
	nvic_irq_enable(EXTI4_IRQn,1);
	nvic_irq_enable(EXTI5_9_IRQn,1);
}

//EXTI1中断服务函数
void EXTI1_IRQHandler(void)
{
	//高电平唤醒
	if(SET == exti_interrupt_flag_get(EXTI_1))
	{
		PAx_Wakeup_Handler(1);
		exti_interrupt_flag_clear(EXTI_1);
	}
}

//EXTI2中断服务函数
void EXTI2_IRQHandler(void)
{
	if(SET == exti_interrupt_flag_get(EXTI_2))
	{
		PAx_Wakeup_Handler(2);
		exti_interrupt_flag_clear(EXTI_2);
	}
}

//EXTI3中断服务函数
void EXTI3_IRQHandler(void)
{
	if(SET == exti_interrupt_flag_get(EXTI_3))
	{
		PAx_Wakeup_Handler(3);
		exti_interrupt_flag_clear(EXTI_3);
	}
}

//EXTI4中断服务函数
//PA4和PB4共用一个EXTI4，配置为双边沿触发，在中断中判断是哪个引脚触发
void EXTI4_IRQHandler(void)
{
	//PA4和PB4共用一个exti，需进行判断
	if(SET == exti_interrupt_flag_get(EXTI_4))
	{
		if(FCX_GpioA_ReadPin(4) == SET)//PA4高电平触发
		{
			PAx_Wakeup_Handler(4);
		}
		else if(FCX_MIO31_ReadPin() == RESET)//PB4低电平触发
		{
			MIO31_Wakeup_Handler();
		}
		exti_interrupt_flag_clear(EXTI_4);
	}
}

//EXTI5~EXTI9中断服务函数
void EXTI5_9_IRQHandler(void)
{
	if(SET == exti_interrupt_flag_get(EXTI_5))
	{
		PAx_Wakeup_Handler(5);
		exti_interrupt_flag_clear(EXTI_5);
	}
	if(SET == exti_interrupt_flag_get(EXTI_6))
	{
		PAx_Wakeup_Handler(6);
		exti_interrupt_flag_clear(EXTI_6);
	}
	if(SET == exti_interrupt_flag_get(EXTI_7))
	{
		PAx_Wakeup_Handler(7);
		exti_interrupt_flag_clear(EXTI_7);
	}
	if(SET == exti_interrupt_flag_get(EXTI_8))
	{
		PAx_Wakeup_Handler(8);
		exti_interrupt_flag_clear(EXTI_8);
	}
}



