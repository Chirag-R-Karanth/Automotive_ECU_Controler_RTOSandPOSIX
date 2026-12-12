#include "ecu.h"

void ecu_step(Controller *ecu, Inputs in)
{
    if (!in.sensor_valid || in.coolant_c < -40 || in.coolant_c > 150) {
        ecu->mode = SENSOR_FAULT;
        ecu->good_samples = 0;
    } else if (ecu->good_samples < 5) {
        ++ecu->good_samples;
    }

    // Require consecutive valid samples before trusting the sensor again.
    if (ecu->mode == SENSOR_FAULT && ecu->good_samples < 5) {
        ecu->fan = true;
        ecu->torque_pct = 0;
        return;
    }

    // After a fault use the conservative recovery threshold.
    bool hot = in.coolant_c >= 110 ||
               (ecu->mode != NORMAL && in.coolant_c > 100);
    ecu->mode = hot ? HOT : NORMAL;
    ecu->fan = in.coolant_c >= 98 || (ecu->fan && in.coolant_c > 92);
    int limit = hot ? 25 : 100;
    ecu->torque_pct = in.pedal_pct < 0 ? 0 :
                      in.pedal_pct > limit ? limit : in.pedal_pct;
}
