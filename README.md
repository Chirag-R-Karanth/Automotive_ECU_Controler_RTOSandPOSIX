# Automotive ECU simulator

**[Start here — STM32 verification lab](verification/README.md)** · Run `make verify` after setup to check the firmware in Renode.

A five-second, closed-loop engine and cooling simulation in C11. Two POSIX
threads run a 50 Hz control loop. Inject a sensor dropout, heat spike or slow
controller and inspect the resulting torque commands and deadline misses.

**Quick demo** — Run `make dashboard` in a Linux terminal for live gauges, fault states and deadline statistics.

## Run on Fedora

```sh
sudo dnf install gcc make gawk
make
./ecu demo > run.csv
awk -F, 'NR == 1 || $6 != last || $10 { print; last = $6 }' run.csv
make test
```

The program buffers 250 records, then prints CSV to stdout and a summary to
stderr. Run without arguments for the combined demo. No hardware or elevated
scheduling privileges are needed.

| Argument | Experiment | What to look for |
| --- | --- | --- |
| drive | Pedal steps from 30% to 85% to 10% | RPM lags torque |
| heat | Extra heat from 1.00 to 1.70 s | Fan starts, torque falls, engine cools |
| fault | Sensor disconnected from 3.00 to 3.50 s | Zero torque until five consecutive valid samples |
| delay | Controller sleeps 35 ms at 4.20 s | At least one missed 20 ms deadline |
| demo | All three disturbances | Compare recovery from each event |

## How it works

```text
  engine thread  ─── sample ready ───▶  ECU thread
  RPM, coolant                          mode, fan, torque
                 ◀── command ready ───
```

The engine waits for each absolute CLOCK_MONOTONIC release. A pair of
semaphores transfers ownership of each record. The engine waits for the
command before advancing the model, so late cycles catch up in order.
The main thread joins both workers before printing. This keeps terminal
I/O outside the measured loop.

The CSV time_ms column is scheduled time. response_ms measures elapsed time
from that release through the ECU decision, including any backlog. A miss
means response exceeded 20 ms. The default Linux scheduler provides no
hard deadline guarantee. These RTOS concepts run on POSIX Linux.
The optional STM32 firmware is described below. Neither target connects to a vehicle.

## Controller rules

- In NORMAL, pedal demand maps to a torque request clamped to 0–100%.
- Fan switches on at 98 °C and off at 92 °C. Separate thresholds prevent chatter.
- HOT starts at 110 °C and limits torque to 25% until coolant reaches 100 °C.
- SENSOR_FAULT takes priority for disconnected or out-of-range readings
  outside −40 to 150 °C. It forces the fan on and requests zero torque.
  On the fifth valid reading, temperatures above 100 °C select HOT.
  The trace retains model temperature even when valid is zero.

The accelerated thermal model and thresholds are illustrative. Use only for
software experiments. The model has no physical calibration or safety validation.

## Reproduce and extend

On one Debian Linux test run the demo entered HOT at 1400 ms, recovered at
2180 ms, entered SENSOR_FAULT at 3000 ms and recovered at 3580 ms.
Timing varies with host load. The integration test checks the injected
delay without assuming a fixed total number of misses.

Start with tests/test.c and src/ecu.c. Try adding a warning at 105 °C
that clears at 101 °C. Write a test for the transition before changing the
controller. For an STM32F407VG port, keep ecu_step and replace the POSIX
runtime in src/main.c with FreeRTOS tasks and queues.

## V2 · SocketCAN

Run `make build/can` then `ECU_LIVE=1 ./ecu demo | build/can` for offline
CAN text. For virtual bus transmission install can-utils, run
`sudo modprobe vcan`, `sudo ip link add vcan0 type vcan` and
`sudo ip link set vcan0 up` once per boot. Monitor with `candump vcan0`
while running `ECU_LIVE=1 ./ecu demo | build/can vcan0` in another terminal.
Use only a virtual interface. ID 321 hex carries big-endian RPM (two bytes),
coolant + 40, pedal %, torque %, fan, validity and deadline miss.
Live mode prints after each decision, so pipe backpressure can affect timing.

## V3 · Priority inversion

Run `make build/inversion && build/inversion` for a smoke test. On a Linux
development host with permission for RT priority 3, run
`build/inversion --fifo`. Check `ulimit -r` if permission is denied.
All workers inherit one CPU affinity. Under FIFO the low task holds a lock,
the medium task wakes the high task, and the high task blocks on the lock.
Compare about 35 ms (medium plus low CPU work) with about 5 ms when
priority inheritance boosts the owner. Default scheduling does not impose
this ordering. This standalone experiment leaves the ECU scheduler unchanged.

## V4 · OBD-II scan simulation

Run `make build/obd`, then `./ecu demo | build/obd 03 | tail -1`.
Expect `4980 43 02 02 17 01 15` for two stored codes, P0217 (overheat)
and P0115 (coolant sensor circuit). Codes persist until the process ends.
Replace 03 with 010C (RPM × 4), 0105 (coolant + 40, NO DATA if invalid)
or 0149 (pedal position scaled to 255). Each row shows simulated time in
milliseconds followed by a hex application payload for that request.
This subset omits ISO-TP framing, physical transport and emissions validation.

## V5 · STM32F407VG and FreeRTOS

Use Arm GNU Toolchain with newlib headers, git and make. From the repo root:

```sh
git clone --depth 1 --branch V11.1.0 https://github.com/FreeRTOS/FreeRTOS-Kernel.git build/FreeRTOS-Kernel
make firmware
```

The target is the STM32F4 Discovery with STM32F407VG, reset clock 16 MHz
HSI and no bootloader. The ELF includes a vector table, startup code and
FreeRTOS Cortex-M4F port. A 20 ms sensor task sends synthetic readings
through a queue to a higher-priority task running the same ecu_step as Linux.

For bench validation load build/f407.elf with an ST-Link debugger on a
dedicated development board. Loading replaces the existing firmware.
Reset and watch PD12 green (normal), PD13 orange (hot), green, then PD14
red (fault) in a repeating five-second cycle. Inspect telemetry in the
debugger for the torque limit and five-sample fault recovery. Other boards
need matching GPIO assignments. Renode checks passed. Physical board testing remains open.

## V6 · Live dashboard

Run `make dashboard` in a terminal at least 65 columns wide. Watch torque
drop during overheating and the coolant gauge disappear on sensor loss.
The last frame stays visible. Read build/summary.log for the transition
times. For other scenarios use `ECU_LIVE=1 ./ecu heat 2>build/summary.log | build/dashboard`
after the first build. Redirecting dashboard output preserves every frame as
plain text. Without ECU_LIVE the simulator buffers samples for offline analysis.
