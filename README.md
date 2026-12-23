# HotCores

A CPU temperature monitor for RenkuOS, in the spirit of Core Temp for Windows.

**Status: early development (0.1.0).**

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

On 32-bit RenkuOS, the Deskbar item is not expected to work, because Deskbar
itself is a GCC 2 program there. The 32-bit build has not been tested yet.

## Building

On RenkuOS, with `haiku_devel` installed:

```sh
make
make test
make package
```

`make test` also works on Linux. To run the app with saved sensor output, set
`HOTCORES_SENSOR_ROOT` to a folder that holds, for example,
`intel_cpu_thermal/0`.

## License

MIT. See [LICENSE](LICENSE). HotCores is not affiliated with Core Temp or ALCPU.
