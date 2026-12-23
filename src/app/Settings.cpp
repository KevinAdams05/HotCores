/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#include "Settings.h"

#include <File.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Path.h>


static status_t
GetPath(BPath& path)
{
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, &path, true);
	return status == B_OK ? path.Append("HotCores_settings") : status;
}


void
Settings::Load()
{
	BPath path;
	BFile file;
	BMessage message;
	if (GetPath(path) != B_OK || file.SetTo(path.Path(), B_READ_ONLY) != B_OK
		|| message.Unflatten(&file) != B_OK)
		return;

	fahrenheit = message.GetBool("fahrenheit", fahrenheit);
	interval = message.GetInt32("interval", interval);
	if (interval < 1 || interval > 60)
		interval = 1;
	warn = message.GetBool("warn", warn);
	warnDistance = message.GetInt32("warn distance", warnDistance);
	if (warnDistance < 0 || warnDistance > 50)
		warnDistance = 10;
	message.FindRect("frame", &frame);
}


status_t
Settings::Save() const
{
	BPath path;
	status_t status = GetPath(path);
	if (status != B_OK)
		return status;

	BMessage message('HCst');
	message.AddBool("fahrenheit", fahrenheit);
	message.AddInt32("interval", interval);
	message.AddBool("warn", warn);
	message.AddInt32("warn distance", warnDistance);
	message.AddRect("frame", frame);

	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status = file.InitCheck();
	return status == B_OK ? message.Flatten(&file) : status;
}
