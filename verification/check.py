"""Run the real Cortex-M4 ELF in Renode and assert GPIO plus controller state."""
from pathlib import Path
import re
import subprocess
import sys

elf = Path("build/f407.elf")
symbols = subprocess.check_output(["arm-none-eabi-nm", str(elf)], text=True)
addresses = {line.split()[2]: int(line.split()[0], 16)
             for line in symbols.splitlines() if len(line.split()) == 3}
base = addresses["telemetry"]
tick = addresses["xTickCount"]
script = [
    "mach create",
    "machine LoadPlatformDescription @platforms/boards/stm32f4_discovery.repl",
    "nvic Frequency 16000000",
    "sysbus LoadELF @build/f407.elf",
    "cpu VectorTableOffset 0x08000000",
]
# Time in ms, mode, torque, fan, consecutive valid readings (saturates at 5).
points = [(500, 0, 80, 0, 5), (1500, 1, 25, 1, 5),
          (2500, 0, 80, 0, 5), (3500, 2, 0, 1, 0),
          (4070, 2, 0, 1, 4), (4090, 0, 80, 0, 5)]
checks = [(t + cycle, *values) for cycle in (0, 5000)
          for t, *values in points] + [(10100, 0, 80, 0, 5)]
previous = 0
for t, *_ in checks:
    script.extend([
        f'emulation RunFor "{(t - previous) / 1000:.3f}"',
        f"sysbus ReadDoubleWord {tick:#x}",
        "sysbus ReadDoubleWord 0x40020c14",
        f"sysbus ReadByte {base:#x}",
        f"sysbus ReadDoubleWord {base + 4:#x}",
        f"sysbus ReadByte {base + 8:#x}",
        f"sysbus ReadDoubleWord {base + 12:#x}",
    ])
    previous = t
path = Path("build/verify.resc")
path.write_text("\n".join(script + ["quit", ""]))
log = Path("build/renode.log")
with log.open("w") as output:
    run = subprocess.run(["renode", "--console", "--disable-xwt", "-p", str(path)],
                         stdout=output, stderr=subprocess.STDOUT,
                         stdin=subprocess.DEVNULL, timeout=120)
lines = log.read_text(errors="replace").splitlines()
values = [int(s, 16) for s in lines if re.fullmatch(r"0x[0-9a-fA-F]+", s.strip())]
if run.returncode or len(values) != len(checks) * 6 or any("[ERROR]" in s for s in lines):
    sys.exit(f"Renode failed or incomplete output ({len(values)} values). See {log}")
for i, (t, mode, torque, fan, good) in enumerate(checks):
    ticks, gpio, *state = values[6*i:6*i+6]
    observed = [gpio & 0x7000, *state]
    expected = [1 << (12 + mode), mode, torque, fan, good]
    if abs(ticks - t) > 5 or observed != expected:
        sys.exit(f"FAIL at {t} ms, ticks={ticks}, got {observed}, expected {expected}")
    print(f"{t:5} ms  tick={ticks:5}  PD{12+mode}  torque={torque:2}%  fan={fan}  good={good}")
print(f"PASS  {len(checks)} STM32F4 checkpoints")
