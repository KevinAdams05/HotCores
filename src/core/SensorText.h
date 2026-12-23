/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#ifndef SENSOR_TEXT_H
#define SENSOR_TEXT_H

#include <map>
#include <string>

// What one of the *_thermal drivers reported. All values are in Celsius.
struct SensorReading {
	bool	hasCurrent = false;
	float	current = 0;
	bool	hasCritical = false;
	float	critical = 0;
	std::map<int, float> cpus;	// by logical CPU
};

// Parses the text the thermal drivers return from read(). Values that no
// working sensor can report are dropped.
SensorReading ParseSensorText(const std::string& text);

#endif
