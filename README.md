# HotCores

A CPU temperature monitor for RenkuOS, in the spirit of Core Temp for Windows.

![The HotCores window with the temperature, load, and frequency of four cores](docs/images/hotcores.png)

*HotCores in a virtual machine with simulated temperatures.*

**Status: early development (0.2.0).**

## What it does

- Shows the temperature, load, and frequency of each core and of the whole
  processor, with the lowest and highest temperature seen.
- Shows the temperature in Deskbar.
- Warns with a notification when the processor comes close to its critical
  temperature.
- Logs to a CSV file in `~/HotCores logs/`.
- Shows Celsius or Fahrenheit and updates every 1, 2, 5, or 10 seconds.

`HotCores --print` writes one reading to the terminal. `HotCores --deskbar` and
`HotCores --remove-deskbar` add and remove the Deskbar item.

## Supported processors

HotCores reads the thermal drivers of the system and has no driver of its own.

| Processor | Driver | What you get |
|---|---|---|
| Intel | `intel_cpu_thermal` | Each core, the package, and the critical temperature |
| AMD (Zen and later) | `amd_thermal` | One temperature for the whole processor |
| Toshiba AC100 (Arm) | `adt7461` | One temperature for the whole processor, or only the mainboard's where the processor's sensor does not work |
| Others | `acpi_thermal` | An ACPI thermal zone, which may not be the processor |

`intel_cpu_thermal` is part of RenkuOS since December 2026. Without it, an
Intel system falls back to ACPI. Virtual machines usually have no sensor.

There are packages for three systems:

| System | Package | Limits |
|---|---|---|
| 64-bit PC | `x86_64` | None |
| 32-bit PC | `x86_gcc2` | No Deskbar item, because Deskbar is a GCC 2 program there |
| 64-bit Arm | `arm64` | No temperatures, because there is no supported sensor yet |

The 32-bit PC and Arm packages have been tested only in virtual machines. There
is no package for 32-bit Arm systems such as the Toshiba AC100, so build HotCores
there. Its sensor needs the `adt7461` driver, which is not part of RenkuOS yet.

## Building

On RenkuOS, with `haiku_devel` installed:

```sh
make
make test
make package
```

On 32-bit RenkuOS, use `setarch x86 make package`.

`make test` also works on Linux. `make packages` cross-builds all three packages
there. It needs a folder with the RenkuOS headers, libraries, and tools, which
`RENKU_SDK` names. See the top of the [Makefile](Makefile).

To run the app with saved sensor output, set
`HOTCORES_SENSOR_ROOT` to a folder that holds, for example,
`intel_cpu_thermal/0`.

## License

MIT. See [LICENSE](LICENSE). HotCores is not affiliated with Core Temp or ALCPU.
