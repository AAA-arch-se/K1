#include "fcx_deepsleep.h"

//进入深度睡眠

void FCX_DeepSleep_Init(void)
{
    //使能PMU时钟
    rcu_periph_clock_enable(RCU_PMU);
}

void FCX_Enter_DeepSleep(void)
{
    //清除唤醒标志
    pmu_flag_clear(PMU_FLAG_WAKEUP);

    //配置IRC16M计数器，等待时间约2ms（0x10）
    pmu_deepsleep_wait_time_config(0x10);

    //进入深度睡眠2模式，使用WFI指令唤醒
    pmu_to_deepsleepmode(PMU_LDNP_NORMALDRIVE, WFI_CMD, PMU_DEEPSLEEP2);
}

