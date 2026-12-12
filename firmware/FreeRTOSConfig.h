#pragma once
#define configUSE_PREEMPTION 1
#define configCPU_CLOCK_HZ 16000000UL
#define configTICK_RATE_HZ 1000
#define configMAX_PRIORITIES 4
#define configMINIMAL_STACK_SIZE 128
#define configTOTAL_HEAP_SIZE 16384
#define configUSE_IDLE_HOOK 0
#define configUSE_TICK_HOOK 0
#define configUSE_16_BIT_TICKS 0
#define configUSE_TIMERS 0
#define configKERNEL_INTERRUPT_PRIORITY 240
#define configMAX_SYSCALL_INTERRUPT_PRIORITY 80
#define INCLUDE_vTaskDelayUntil 1
#define configASSERT(x) do { if (!(x)) { __asm volatile("cpsid i"); for (;;) {} } } while (0)
