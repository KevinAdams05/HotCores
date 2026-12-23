/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#include "CoreStats.h"

#include <algorithm>
#include <math.h>
#include <stdio.h>

static const float kRearmDistance = 5;


void
RowStats::SetTemperature(float celsius)
{
	hasTemperature = true;
	current = celsius;
	min = hasRange ? std::min(min, celsius) : celsius;
	max = hasRange ? std::max(max, celsius) : celsius;
	hasRange = true;
}


void
CoreStats::SetCores(const std::vector<std::vector<int> >& cores)
{
	fCores = cores;
	fRows.assign(cores.size(), RowStats());
	for (size_t i = 0; i < fRows.size(); i++)
		fRows[i].name = "Core " + std::to_string(i);
	fPackage = RowStats();
	fPackage.name = "CPU";
	fLastCpus.clear();
}


void
CoreStats::Update(const SensorReading& reading,
	const std::vector<CpuSample>& cpus, int64_t when)
{
	const int64_t elapsed = when - fLastWhen;
	const bool hasLast = fLastCpus.size() == cpus.size() && elapsed > 0;

	float totalLoad = 0;
	size_t totalCount = 0;
	bool hasHottest = false;
	float hottest = 0;
	fPackage.frequency = 0;

	for (size_t i = 0; i < fCores.size(); i++) {
		RowStats& row = fRows[i];
		float load = 0;
		size_t count = 0;
		bool hasTemperature = false;
		float temperature = 0;
		row.frequency = 0;

		for (int cpu : fCores[i]) {
			// Threads of a core share its sensor, but are not read at the
			// same instant.
			auto found = reading.cpus.find(cpu);
			if (found != reading.cpus.end()) {
				temperature = hasTemperature
					? std::max(temperature, found->second) : found->second;
				hasTemperature = true;
			}
			if (cpu < 0 || (size_t)cpu >= cpus.size())
				continue;
			row.frequency = std::max(row.frequency, cpus[cpu].frequency);
			if (hasLast) {
				float busy = (float)(cpus[cpu].activeTime
					- fLastCpus[cpu].activeTime) / elapsed;
				load += std::min(1.0f, std::max(0.0f, busy));
			}
			count++;
		}

		row.load = count > 0 ? load / count : 0;
		totalLoad += load;
		totalCount += count;
		fPackage.frequency = std::max(fPackage.frequency, row.frequency);

		if (hasTemperature) {
			row.SetTemperature(temperature);
			hottest = hasHottest ? std::max(hottest, temperature) : temperature;
			hasHottest = true;
		} else
			row.ClearTemperature();
	}

	fPackage.load = totalCount > 0 ? totalLoad / totalCount : 0;
	if (reading.hasCurrent)
		fPackage.SetTemperature(reading.current);
	else if (hasHottest)
		fPackage.SetTemperature(hottest);
	else
		fPackage.ClearTemperature();

	fLastCpus = cpus;
	fLastWhen = when;
}


void
CoreStats::AddOther(const std::string& name)
{
	RowStats row;
	row.name = name;
	row.hasUsage = false;
	fOthers.push_back(row);
}


void
CoreStats::UpdateOther(size_t index, const SensorReading& reading)
{
	if (index >= fOthers.size())
		return;
	if (reading.hasCurrent)
		fOthers[index].SetTemperature(reading.current);
	else
		fOthers[index].ClearTemperature();
}


void
CoreStats::ResetRange()
{
	fPackage.hasRange = false;
	if (fPackage.hasTemperature)
		fPackage.SetTemperature(fPackage.current);
	for (RowStats& row : fRows) {
		row.hasRange = false;
		if (row.hasTemperature)
			row.SetTemperature(row.current);
	}
	for (RowStats& row : fOthers) {
		row.hasRange = false;
		if (row.hasTemperature)
			row.SetTemperature(row.current);
	}
}


bool
OverheatMonitor::Update(float celsius, float threshold)
{
	if (fHot) {
		if (celsius <= threshold - kRearmDistance)
			fHot = false;
		return false;
	}
	fHot = celsius >= threshold;
	return fHot;
}


std::string
FormatTemperature(float celsius, bool fahrenheit)
{
	char text[32];
	float value = fahrenheit ? celsius * 9 / 5 + 32 : celsius;
	snprintf(text, sizeof(text), "%ld °%c", lroundf(value),
		fahrenheit ? 'F' : 'C');
	return text;
}


std::string
CsvHeader(const CoreStats& stats)
{
	std::string line = "Time,CPU (C),CPU load (%),CPU frequency (MHz)";
	for (const RowStats& row : stats.Cores()) {
		line += "," + row.name + " (C)," + row.name + " load (%),"
			+ row.name + " frequency (MHz)";
	}
	for (const RowStats& row : stats.Others())
		line += "," + row.name + " (C)";
	return line + "\n";
}


static std::string
CsvCells(const RowStats& row)
{
	char text[64] = "";
	std::string cells = ",";
	if (row.hasTemperature) {
		snprintf(text, sizeof(text), "%.1f", row.current);
		cells += text;
	}
	if (!row.hasUsage)
		return cells;
	snprintf(text, sizeof(text), ",%.0f,", row.load * 100);
	cells += text;
	if (row.frequency > 0)
		cells += std::to_string(row.frequency / 1000000);
	return cells;
}


std::string
CsvRow(const CoreStats& stats, const std::string& timestamp)
{
	std::string line = timestamp + CsvCells(stats.Package());
	for (const RowStats& row : stats.Cores())
		line += CsvCells(row);
	for (const RowStats& row : stats.Others())
		line += CsvCells(row);
	return line + "\n";
}
