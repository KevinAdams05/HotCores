/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#ifndef CORE_STATS_H
#define CORE_STATS_H

#include <stdint.h>
#include <string>
#include <vector>

#include "SensorText.h"

struct CpuSample {
	int64_t		activeTime = 0;		// microseconds since boot
	uint64_t	frequency = 0;		// Hz, 0 if unknown
};

struct RowStats {
	std::string	name;
	bool		hasTemperature = false;	// in the latest update
	float		current = 0;
	bool		hasRange = false;
	float		min = 0;
	float		max = 0;
	float		load = 0;				// 0 to 1
	uint64_t	frequency = 0;
	bool		hasUsage = true;		// false for a sensor elsewhere

	void SetTemperature(float celsius);
	void ClearTemperature() { hasTemperature = false; }
};

// Turns raw samples into one row for the package and one per physical core.
class CoreStats {
public:
	// Each entry lists the logical CPUs of one physical core.
	void SetCores(const std::vector<std::vector<int> >& cores);

	// "when" is in microseconds, on the same clock as activeTime advances.
	void Update(const SensorReading& reading,
		const std::vector<CpuSample>& cpus, int64_t when);
	// A sensor that is not in the processor, such as the one of the mainboard.
	// It gets a row of its own.
	void AddOther(const std::string& name);
	void UpdateOther(size_t index, const SensorReading& reading);
	void ResetRange();

	const RowStats& Package() const { return fPackage; }
	const std::vector<RowStats>& Cores() const { return fRows; }
	const std::vector<RowStats>& Others() const { return fOthers; }

private:
	std::vector<std::vector<int> > fCores;
	std::vector<RowStats>	fRows;
	RowStats				fPackage;
	std::vector<RowStats>	fOthers;
	std::vector<CpuSample>	fLastCpus;
	int64_t					fLastWhen = 0;
};

// Reports an overheat once, and again only after the temperature has dropped
// clearly below the threshold.
class OverheatMonitor {
public:
	bool Update(float celsius, float threshold);

private:
	bool fHot = false;
};

std::string FormatTemperature(float celsius, bool fahrenheit);
std::string CsvHeader(const CoreStats& stats);
std::string CsvRow(const CoreStats& stats, const std::string& timestamp);

#endif
