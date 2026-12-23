/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#include <fstream>
#include <iterator>
#include <locale.h>
#include <math.h>
#include <stdio.h>

#include "CoreStats.h"

static int sFailures = 0;
static int sChecks = 0;

#define CHECK(condition) \
	do { \
		sChecks++; \
		if (!(condition)) { \
			sFailures++; \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
		} \
	} while (0)

static bool Near(float a, float b) { return fabsf(a - b) < 0.01f; }


static std::string
Load(const char* name)
{
	std::ifstream file(std::string("tests/data/") + name, std::ios::binary);
	CHECK(file.good());
	return std::string(std::istreambuf_iterator<char>(file), {});
}


static void
TestParser()
{
	SensorReading intel = ParseSensorText(Load("intel-i5-6500.txt"));
	CHECK(intel.hasCurrent && Near(intel.current, 33));
	CHECK(intel.hasCritical && Near(intel.critical, 100));
	CHECK(intel.cpus.size() == 4 && Near(intel.cpus[1], 33));

	SensorReading amd = ParseSensorText(Load("amd-synthetic.txt"));
	CHECK(amd.hasCurrent && Near(amd.current, 47.5));
	CHECK(!amd.hasCritical && amd.cpus.empty());

	SensorReading acpi = ParseSensorText(Load("acpi-optiplex-7040.txt"));
	CHECK(Near(acpi.current, 27.8) && Near(acpi.critical, 119));

	CHECK(!ParseSensorText("").hasCurrent);
	CHECK(!ParseSensorText("garbage\nCPU x: 3\n").hasCurrent);
	// An unsigned wrap in a driver must not show up as a temperature.
	CHECK(!ParseSensorText("  Current Temperature: 429496729.6 C\n").hasCurrent);
	// A buffer cut in the middle of a line
	CHECK(ParseSensorText("  CPU 0: 30 C\n  CPU 1").cpus.size() == 1);
}


static void
TestStats()
{
	CoreStats stats;
	stats.SetCores({{0, 2}, {1, 3}});
	SensorReading reading;
	reading.cpus = {{0, 40}, {2, 42}, {1, 50}, {3, 49}};

	std::vector<CpuSample> cpus(4);
	for (CpuSample& cpu : cpus)
		cpu.frequency = 1000000000;
	stats.Update(reading, cpus, 1000000);
	CHECK(Near(stats.Cores()[0].current, 42));
	CHECK(Near(stats.Cores()[1].current, 50));
	CHECK(Near(stats.Package().current, 50));	// no package value: hottest
	CHECK(Near(stats.Package().load, 0));		// no earlier sample

	cpus[0].activeTime = 1000000;
	cpus[2].activeTime = 500000;
	cpus[1].activeTime = 5000000;				// more than elapsed: clamped
	cpus[3].frequency = 3000000000ULL;
	reading.hasCurrent = true;
	reading.current = 60;
	reading.cpus = {{0, 30}, {2, 31}};
	stats.Update(reading, cpus, 2000000);
	CHECK(Near(stats.Cores()[0].load, 0.75));
	CHECK(Near(stats.Cores()[1].load, 0.5));
	CHECK(Near(stats.Package().load, 0.625));
	CHECK(stats.Package().frequency == 3000000000ULL);
	CHECK(Near(stats.Package().current, 60));
	CHECK(Near(stats.Cores()[0].min, 31) && Near(stats.Cores()[0].max, 42));
	CHECK(!stats.Cores()[1].hasTemperature && stats.Cores()[1].hasRange);

	CHECK(CsvRow(stats, "T") == "T,60.0,62,3000,31.0,75,1000,,50,3000\n");

	stats.ResetRange();
	CHECK(Near(stats.Cores()[0].max, 31) && !stats.Cores()[1].hasRange);

	stats.AddOther("Mainboard");
	SensorReading board;
	board.hasCurrent = true;
	board.current = 38;
	stats.UpdateOther(0, board);
	board.current = 36;
	stats.UpdateOther(0, board);
	stats.UpdateOther(1, board);				// there is none: ignored
	CHECK(stats.Others().size() == 1 && Near(stats.Others()[0].max, 38));
	CHECK(Near(stats.Package().current, 60));	// not the processor's
	CHECK(CsvRow(stats, "T") == "T,60.0,62,3000,31.0,75,1000,,50,3000,36.0\n");
	stats.UpdateOther(0, SensorReading());
	CHECK(!stats.Others()[0].hasTemperature);
	stats.ResetRange();
	CHECK(!stats.Others()[0].hasRange);
}


static void
TestOverheat()
{
	OverheatMonitor monitor;
	CHECK(!monitor.Update(89, 90));
	CHECK(monitor.Update(90, 90));
	CHECK(!monitor.Update(95, 90));
	CHECK(!monitor.Update(86, 90));		// not cool enough to warn again
	CHECK(!monitor.Update(91, 90));
	CHECK(!monitor.Update(85, 90));
	CHECK(monitor.Update(90, 90));
}


int
main()
{
	TestParser();
	// Again with a decimal comma, as in Deskbar on a German system
	if (setlocale(LC_ALL, "de_DE.UTF-8") != NULL) {
		TestParser();
		setlocale(LC_ALL, "C");
	} else
		printf("SKIPPED: no de_DE.UTF-8 locale\n");
	TestStats();
	TestOverheat();
	CHECK(FormatTemperature(100, true) == "212 °F");
	CHECK(FormatTemperature(33.4, false) == "33 °C");
	printf("%d checks, %d failures\n", sChecks, sFailures);
	return sFailures == 0 ? 0 : 1;
}
