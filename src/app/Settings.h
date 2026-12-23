/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#ifndef SETTINGS_H
#define SETTINGS_H

#include <Rect.h>
#include <SupportDefs.h>

struct Settings {
	bool	fahrenheit = false;
	int32	interval = 1;			// seconds
	bool	warn = true;
	int32	warnDistance = 10;		// degrees Celsius below the critical one
	BRect	frame;					// invalid until the window was moved

	void	Load();
	status_t Save() const;

	// Celsius. Without a reported limit, 100 degrees are assumed.
	float	WarnThreshold(float critical) const
				{ return (critical > 0 ? critical : 100) - warnDistance; }
};

#endif
