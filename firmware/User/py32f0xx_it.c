#include "py32f0xx_hal.h"
#include "app_config.h"
void SysTick_Handler(void){HAL_IncTick();}
void NMI_Handler(void){}
void SVC_Handler(void){}
void PendSV_Handler(void){}
void HardFault_Handler(void)
{
#if !BENCH_MODE
    /* Attempt power cut only if the GPIO clock is already enabled. */
    if (__HAL_RCC_GPIOB_IS_CLK_ENABLED()) {
        GPIOB->BSRR = GPIO_PIN_0;
    }
#endif
    for(;;){}
}
