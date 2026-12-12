#include "ecu.h"
#include <assert.h>

int main(void)
{
    Controller c = {0};
    ecu_step(&c, (Inputs){120, 98, true});
    assert(c.fan && c.torque_pct == 100);
    ecu_step(&c, (Inputs){90, 110, true});
    assert(c.mode == HOT && c.torque_pct == 25);
    ecu_step(&c, (Inputs){15, 101, true});
    assert(c.mode == HOT && c.torque_pct == 15);
    ecu_step(&c, (Inputs){90, 100, true});
    assert(c.mode == NORMAL && c.torque_pct == 90);
    ecu_step(&c, (Inputs){90, 93, true});
    assert(c.fan);
    ecu_step(&c, (Inputs){-1, 92, true});
    assert(!c.fan && !c.torque_pct);
    ecu_step(&c, (Inputs){80, 151, true});
    assert(c.mode == SENSOR_FAULT && c.fan && !c.torque_pct);
    ecu_step(&c, (Inputs){80, 90, true});
    ecu_step(&c, (Inputs){80, 90, false});
    for (int i = 0; i < 4; ++i) {
        ecu_step(&c, (Inputs){80, 105, true});
        assert(c.mode == SENSOR_FAULT);
    }
    ecu_step(&c, (Inputs){80, 105, true});
    assert(c.mode == HOT && c.torque_pct == 25);
}
