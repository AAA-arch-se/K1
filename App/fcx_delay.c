#include "fcx_delay.h"

//延时函数基于64MHz系统时钟

//微妙延时
void delay_us(uint32_t us)
{
	volatile uint32_t i;
	//64MHz约16次循环≈1μs
	for(i = 0; i < us * 16; i++)
	{
		__NOP();
	}
}

//毫秒延时
void delay_ms(uint32_t ms)
{
	volatile uint32_t i;
	for(i = 0; i < ms; i++)
	{
		delay_us(1000);
	}
}

