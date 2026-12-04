/* Host-Test: Ersatz fuer den HAL-Header (keine Register, keine Interrupts) */
#ifndef STM32F4XX_HAL_H
#define STM32F4XX_HAL_H
#define __disable_irq() ((void)0)
#define __enable_irq() ((void)0)
#endif
