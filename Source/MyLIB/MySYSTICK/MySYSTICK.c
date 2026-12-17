#include "LPC17xx.h"

#define SystemCoreClock 100000000U

static volatile uint32_t ms_ticks = 0;

void SysTick_Handler(void)
{
    ms_ticks++;
}

void SysTick_Init_1ms(void)
{
    /* Imposta un interrupt ogni 1 ms in base al clock di sistema corrente */
    SysTick_Config(SystemCoreClock / 1000U);
}

uint32_t Millis(void)
{
    return ms_ticks;
}

void DelayMS(uint32_t delay_ms)
{
    uint32_t start = ms_ticks;
    while ((ms_ticks - start) < delay_ms)
    {
        /* Attesa basata sul tick hardware di SysTick */
    }
}