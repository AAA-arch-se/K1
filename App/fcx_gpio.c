#include "fcx_gpio.h"

/*
定义全局变量，分别记录前后箱体的期望检测引脚号
0表示异常/锁定状态
1~4表示正常解锁进度
>4表示该面解锁完成，可重新开始
*/
uint8_t expected_pin_front = 1;   //前面箱体 PA1~PA4
uint8_t expected_pin_back = 1;    //后面箱体 PA5~PA8

/*
8个检测引脚，前面箱体4个：PA1~PA4，后面箱体4个：PA5~PA8---浮空输入
预留2个引脚，PA9~PA10---浮空输入
MIO30引脚PB3---推挽输出
MIO31引脚PB4---浮空输入
*/
void FCX_Gpio_Config(void)
{
	//使能时钟A，箱体引脚
	rcu_periph_clock_enable(RCU_GPIOA);
	//使能时钟B，发送引脚
	rcu_periph_clock_enable(RCU_GPIOB);
	//配置浮空输入
	gpio_mode_set(GPIOA,GPIO_MODE_INPUT,GPIO_PUPD_NONE, GPIO_PIN_1|GPIO_PIN_2
								|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7
									|GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10);
	//PB3配置为推挽输出
	gpio_mode_set(GPIOB,GPIO_MODE_OUTPUT,GPIO_PUPD_NONE,GPIO_PIN_3);
	gpio_output_options_set(GPIOB,GPIO_OTYPE_PP,GPIO_OSPEED_50MHZ,GPIO_PIN_3);
	//PB4配置为浮空输入
	gpio_mode_set(GPIOB,GPIO_MODE_INPUT,GPIO_PUPD_NONE,GPIO_PIN_4);
}

//读取PA引脚状态
uint8_t FCX_GpioA_ReadPin(uint8_t num)
{
	return gpio_input_bit_get(GPIOA,BIT(num));
}

//读取MIO31状态
uint8_t FCX_MIO31_ReadPin(void)
{
	return gpio_input_bit_get(GPIOB,GPIO_PIN_4);
}

//控制MIO30高
void MIO30_SetHigh(void)
{
	gpio_bit_set(GPIOB,GPIO_PIN_3);
}

//控制MIO30低
void MIO30_SetLow(void)
{
	gpio_bit_reset(GPIOB,GPIO_PIN_3);
}

//PA引脚唤醒处理
//PA1~PA8任意引脚变高电平时触发，用于检测螺栓拆卸顺序
void PAx_Wakeup_Handler(uint8_t pin_num)
{
	//再次读取引脚电平，确认是高电平（消抖）
	if(FCX_GpioA_ReadPin(pin_num) == SET)
	{
		delay_ms(100);//延时100ms消抖
		if(FCX_GpioA_ReadPin(pin_num) == SET)//再次确认高电平
		{
			//判断任一面是否异常锁定
			if(expected_pin_front == 0 || expected_pin_back == 0)
			{
				return;//任一异常，不处理直接返回
			}

			//根据引脚号判断是前面箱体还是后面箱体
			if(pin_num >= 1 && pin_num <= 4)
			{
				//前面箱体 PA1~PA4
				//如果该面已解锁完成（>4），重置为1
				if(expected_pin_front > 4)
				{
					expected_pin_front = 1;
				}

				//判断顺序是否正确
				if(pin_num == expected_pin_front)
				{
					//顺序正确，更新期望值
					expected_pin_front++;
					//该面解锁完成，重置为1
					if(expected_pin_front > 4)
					{
						expected_pin_front = 1;
					}
				}
				else
				{
					//顺序错误，两面都锁定
					expected_pin_front = 0;
					expected_pin_back = 0;
				}
			}
			else if(pin_num >= 5 && pin_num <= 8)
			{
				//后面箱体 PA5~PA8
				//如果该面已解锁完成（>4），重置为1
				if(expected_pin_back > 4)
				{
					expected_pin_back = 1;
				}

				//判断顺序是否正确
				if(pin_num == expected_pin_back)
				{
					//顺序正确，更新期望值
					expected_pin_back++;
					//该面解锁完成，重置为1
					if(expected_pin_back > 4)
					{
						expected_pin_back = 1;
					}
				}
				else
				{
					//顺序错误，两面都锁定
					expected_pin_front = 0;
					expected_pin_back = 0;
				}
			}
		}
	}
}

//MIO31唤醒处理
//MIO31引脚变低电平时触发，用于外部板卡查询解锁状态
void MIO31_Wakeup_Handler(void)
{
	//再次读取引脚电平，确认是低电平（消抖）
	if(FCX_MIO31_ReadPin() == RESET)
	{
		delay_ms(10);//延时10ms消抖
		if(FCX_MIO31_ReadPin() == RESET)//再次确认低电平
		{
			//判断任一是否异常锁定
			if(expected_pin_front == 0 || expected_pin_back == 0)
			{
				//有异常，锁定状态，将MIO30拉低，重复闪烁2次高电平
				MIO30_SetLow();
				MIO30_SetHigh();
				MIO30_SetLow();
				MIO30_SetHigh();
			}
			else
			{
				//正常状态，将MIO30拉高
				MIO30_SetHigh();
			}
		}
	}
}


