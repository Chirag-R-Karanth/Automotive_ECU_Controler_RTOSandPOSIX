#ifndef ECU_H
#define ECU_H
#include <stdbool.h>

typedef struct {
    int pedal_pct;
    int coolant_c;
    bool sensor_valid;
} Inputs;

typedef enum { NORMAL, HOT, SENSOR_FAULT } Mode;

typedef struct {
    Mode mode;
    int torque_pct;
    bool fan;
    unsigned good_samples;
} Controller;

void ecu_step(Controller *ecu, Inputs in);
#endif
