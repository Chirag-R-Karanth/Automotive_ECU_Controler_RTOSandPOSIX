#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "ecu.h"
#include <stdint.h>

#define REG(address) (*(volatile uint32_t *)(address))
static QueueHandle_t samples;
volatile Controller telemetry;

static void sensor(void *arg)
{
    (void)arg;
    TickType_t last = xTaskGetTickCount();
    unsigned phase = 0;
    for (;;) {
        Inputs in = {80, phase >= 50 && phase < 100 ? 115 : 90,
                     phase < 150 || phase >= 200};
        configASSERT(xQueueSend(samples, &in, portMAX_DELAY) == pdPASS);
        phase = (phase + 1) % 250;
        xTaskDelayUntil(&last, pdMS_TO_TICKS(20));
    }
}

static void control(void *arg)
{
    (void)arg;
    Controller c = {0};
    Inputs in;
    for (;;) {
        configASSERT(xQueueReceive(samples, &in, portMAX_DELAY) == pdPASS);
        ecu_step(&c, in);
        telemetry = c;
        // Discovery PD12 green, PD13 orange, PD14 red.
        unsigned mask = 1u << (12 + c.mode);
        REG(0x40020C18) = mask | ((0x7000u ^ mask) << 16);
    }
}

extern uint32_t _data, _edata, _load, _bss, _end;
void reset(void)
{
    uint32_t *from = &_load;
    for (uint32_t *p = &_data; p < &_edata; ++p) *p = *from++;
    for (uint32_t *p = &_bss; p < &_end; ++p) *p = 0;
    REG(0xE000ED08) = 0x08000000;
    REG(0x40023830) |= 1u << 3;
    (void)REG(0x40023830);
    REG(0x40020C00) = (REG(0x40020C00) & ~0x3f000000u) | 0x15000000u;
    samples = xQueueCreate(2, sizeof(Inputs));
    configASSERT(samples);
    configASSERT(xTaskCreate(sensor, "sensor", 256, NULL, 1, NULL) == pdPASS);
    configASSERT(xTaskCreate(control, "ecu", 256, NULL, 2, NULL) == pdPASS);
    vTaskStartScheduler();
    for (;;) {}
}
