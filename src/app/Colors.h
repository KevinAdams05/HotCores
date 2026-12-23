/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#ifndef COLORS_H
#define COLORS_H

#include <InterfaceDefs.h>

// From green over amber to red as the temperature nears the critical one.
inline rgb_color
TemperatureColor(float celsius, float critical)
{
	if (critical <= 0)
		critical = 100;
	if (celsius >= critical - 10)
		return make_color(214, 48, 38);
	if (celsius >= critical - 30)
		return make_color(235, 146, 30);
	return make_color(70, 160, 73);
}

#endif
