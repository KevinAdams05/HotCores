/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#include "SensorText.h"

#include <locale>
#include <sstream>


static bool
IsPlausible(float celsius)
{
	return celsius > -60 && celsius < 200;
}


// Reads the number after "label". The drivers always write a decimal point, but
// Deskbar sets the user's locale, and scanf() would then expect a comma in some.
static bool
ParseValue(const std::string& line, const char* label, float& value)
{
	size_t start = line.find(label);
	if (start == std::string::npos)
		return false;
	std::istringstream stream(line.substr(start + std::string(label).size()));
	stream.imbue(std::locale::classic());
	return (bool)(stream >> value);
}


SensorReading
ParseSensorText(const std::string& text)
{
	SensorReading reading;
	// The drivers include the terminating NUL in what they return.
	std::istringstream stream(text.substr(0, text.find('\0')));
	std::string line;
	while (std::getline(stream, line)) {
		float value;
		if (ParseValue(line, "Current Temperature:", value)) {
			if (IsPlausible(value)) {
				reading.hasCurrent = true;
				reading.current = value;
			}
		} else if (ParseValue(line, "Critical Temperature:", value)) {
			if (IsPlausible(value) && value > 0) {
				reading.hasCritical = true;
				reading.critical = value;
			}
		} else {
			std::istringstream fields(line);
			fields.imbue(std::locale::classic());
			std::string word;
			char colon;
			int cpu;
			if (fields >> word >> cpu >> colon >> value && word == "CPU"
				&& colon == ':' && cpu >= 0 && IsPlausible(value))
				reading.cpus[cpu] = value;
		}
	}
	return reading;
}
