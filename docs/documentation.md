# HotCores documentation and notes

This covers HotCores 0.2.0. The first half is for users. The second half is for whoever works on the
code next. For a short introduction, see the [README](../README.md).

## Using HotCores

### The window

The top of the window shows the processor, the number of cores and threads, the sensor in use, and
the critical temperature. The table below it has one row for the whole processor ("CPU") and one per
physical core. A Toshiba AC100 can also have a "Mainboard" row, with only a temperature.

| Column | Meaning |
|---|---|
| Temperature | The latest reading. The bar is green, amber within 30 °C of the critical temperature, and red within 10 °C. |
| Min, Max | The lowest and highest readings since the start or the last reset |
| Load | How busy the core was since the last update, averaged over its threads |
| Frequency | The fastest thread of the core. The CPU row shows the fastest core. |

A dash means that there is no reading. If the system reports no critical temperature, HotCores
assumes 100 °C for the colors and the warning.

### Menus

| Menu item | What it does |
|---|---|
| File > Reset minimum and maximum (Alt+R) | Starts the Min and Max columns again |
| File > Log to a CSV file (Alt+L) | Starts or stops a log in `~/HotCores logs/`. Each start makes a new file. |
| Settings > Celsius, Fahrenheit | Changes the unit in the window and in Deskbar |
| Settings > Update every | 1, 2, 5, or 10 seconds |
| Settings > Overheat warning | Off, or 5, 10, 15, or 20 °C below the critical temperature. The default is 10. |
| Settings > Show in Deskbar | Adds or removes the Deskbar item |

- **Deskbar:** click the temperature to open the window. Right-click it to open HotCores or to remove
  the item.
- **Overheat warning:** it is sent once, and again only after the processor has cooled to 5 °C below
  the warning temperature. It works only while the window is open. The Deskbar item does not warn.
- **Logs:** they are always in Celsius. Logging stops when HotCores quits.
- **Settings:** they are kept in `~/config/settings/HotCores_settings`.

### Command line

The app is installed as `/boot/system/apps/HotCores`.

| Option | What it does |
|---|---|
| `--print` | Prints one reading. The exit code is 1 if there is no CPU temperature. |
| `--deskbar` | Adds the Deskbar item |
| `--remove-deskbar` | Removes the Deskbar item |
| `--version` | Prints the version |

### Troubleshooting

| Problem | Likely cause |
|---|---|
| "No CPU temperature sensor found" | No thermal driver supports the processor. This is normal in a virtual machine, because the Intel driver does not start in one. |
| "ACPI thermal zone (may not be the CPU)" | The Intel or AMD driver is missing. On Intel, use a nightly made after December 16, 2026. |
| Dashes for each core on AMD | The AMD driver reports one temperature for the whole processor. |
| An AMD temperature that looks too high | Some processors report a control value (Tctl) above the real temperature, and the driver does not correct it yet. |

## Working on the code

### Layout

| Path | Contents |
|---|---|
| [src/core](../src/core) | Sensor text parser, statistics, warning logic, and CSV output. Plain C++17, also builds on Linux. |
| [src/app](../src/app) | The app: sampling, window, Deskbar item, and settings |
| [tests](../tests) | Unit tests and saved sensor output |
| [packaging](../packaging) | Template for the package information |
| [tools/make_icon.py](../tools/make_icon.py) | Generates `src/app/Icon.rdef`, the vector icon |

### Where the numbers come from

`SystemSampler` uses the first of these drivers that gives a temperature:

1. `/dev/power/intel_cpu_thermal`
2. `/dev/power/amd_thermal`
3. `/dev/power/acpi_thermal`

If none does, it tries `/dev/sensor/adt7461`, the sensor chip of the Toshiba AC100. On some units the
chip only measures the mainboard. The driver then gives its device name as "Board", and the reading gets
a row of its own instead of counting as the CPU temperature.

`pch_thermal` is left out on purpose, because it measures the chipset. All drivers return text, and
the parser drops values that no working sensor can report. Load and frequency come from
`get_cpu_info()`. The grouping of threads into cores comes from `get_cpu_topology_info()`.

### Things to know

- **The Deskbar item runs inside Deskbar.** A crash there takes Deskbar down, so the view only
  samples and draws. It reads the settings file at every update, which is how it follows changes made
  in the window.
- **Deskbar archives the view and creates it again.** It needs `Archive()`, `Instantiate()`, and the
  `add_on` field. `BDeskbar::AddItem()` can report success without them although nothing appears, so
  `AddToDeskbar()` checks that the item is there.
- **Deskbar sets the user's locale.** Do not parse sensor text with `scanf()`, which can expect a
  decimal comma.
- **`make package` writes the resources again after `strip`,** because `strip` can remove them.

### Testing

`make test` runs the unit tests on RenkuOS, Haiku, or Linux. The decimal comma tests are skipped if
the system has no German locale.

To run the app without a sensor, point it at saved output:

```sh
mkdir -p /tmp/sensors/amd_thermal
cp tests/data/amd-synthetic.txt /tmp/sensors/amd_thermal/0
HOTCORES_SENSOR_ROOT=/tmp/sensors ./build/*/HotCores
```

If you overwrite that file while the app runs, the window follows. The Deskbar item does not see the
variable, because it runs in Deskbar.

### Making a release

1. Change the version in the [Makefile](../Makefile) and in the status line of the
   [README](../README.md).
2. Commit, and build with `make packages` from a clean checkout. This makes the x86_64, 32-bit, and
   arm64 packages on Linux.
3. Create a GitHub release with the tag `v<version>`, the three `.hpkg` files, and their SHA-256
   checksums.
4. Update the app on [Spritz Depot](https://spritzdepot.desktoponfire.com/publish).

## Notes on 0.2.0

New: 32-bit and arm64 packages, a link to GitHub in the About window, and support for the Toshiba AC100
by atomozero. Tested in QEMU with build00129
on all three architectures: the package installs, the window opens, the link opens WebPositive (by mouse
on x86_64 and arm64, by keyboard on 32-bit), and the app quits. arm64 was emulated. On 32-bit,
`--deskbar` fails with "Symbol not found", as expected.

The AC100 support was tested on that laptop by its author, with a unit that reports only the mainboard.
Here it was tested in QEMU with a fake sensor.

Not tested: the 32-bit and arm64 packages on real hardware, and an AC100 whose processor sensor works.

## Notes on 0.1.0 (December 23, 2026)

### What was tested

| Test | Where | Result |
|---|---|---|
| Unit tests | Linux, OptiPlex 7040 | Passed, 48 checks on the OptiPlex with the German locale |
| Temperatures, load, and CSV log | OptiPlex 7040, Intel Core i5-6500 | Passed. Two busy cores rose from about 30 °C to 45 °C, and the idle ones stayed near 30 °C. |
| Package installation with `pkgman` | OptiPlex 7040 | Passed |
| Deskbar item loads | OptiPlex 7040 | Loaded in Deskbar. The display was not checked. |
| Window, Settings menu, Fahrenheit, and notification | QEMU, simulated temperatures | Passed |
| Deskbar item after a Deskbar restart | QEMU | Passed, without a temperature to show |

### Not tested

- AMD processors, processors with Hyper-Threading, and hybrid processors
- Haiku
- The 32-bit package
- The Deskbar item after a reboot, and its mouse clicks and menu
- An overheat warning on real hardware

### Known problems

- On 32-bit RenkuOS, the Deskbar item is not expected to work. Deskbar is a GCC 2 program there, and
  HotCores needs a newer compiler.
- In QEMU, `pkgman install` had not finished after about 40 seconds, and a package copied into the
  packages folder did not activate. The cause is unknown. The same steps with `pkgman` took one second
  on the OptiPlex.

### Ideas for later

- Overheat warnings from the Deskbar item
- A temperature graph
- Translations
- Temperatures per core complex (CCD) and the Tctl correction on AMD. Both need changes in `amd_thermal`.
- Voltage (VID), TDP, and power. These need a driver, because `intel_energy` covers only some Atom
  processors.
