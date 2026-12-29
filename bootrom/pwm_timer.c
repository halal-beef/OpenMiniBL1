#include <stdint.h>
#include <string.h>

#include <bl1_info.h>

#include <exynos9830.h>

#include <memory.h>

void delay(uint32_t mode, uint32_t duration)
{
    ((void(*)(uint32_t, uint32_t))(uintptr_t)readl(PTR_PWM_TIMER_SLEEP))(mode, duration);
}