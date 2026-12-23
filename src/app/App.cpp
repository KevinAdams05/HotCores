/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#include "App.h"

#include <AboutWindow.h>
#include <Application.h>

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "DeskbarItem.h"
#include "LinkView.h"
#include "MainWindow.h"


class App : public BApplication {
public:
	App()
		:
		BApplication(kSignature)
	{
	}

	virtual void ReadyToRun()
	{
		(new MainWindow())->Show();
	}

	virtual void AboutRequested()
	{
		BAboutWindow* about = new BAboutWindow("HotCores", kSignature);
		about->AddDescription("Shows how hot, busy, and fast each core of "
			"the processor is.");
		about->AddCopyright(2026, "Kevin Adams");
		AddLinkToAbout(about, "HotCores on GitHub", kWebsite);
		about->Show();
	}
};


static void
PrintRow(const RowStats& row)
{
	printf("%-10s", row.name.c_str());
	if (row.hasTemperature)
		printf("%6.1f C", row.current);
	else
		printf("%8s", "-");
	if (row.hasUsage)
		printf("%6.0f %%%8.0f MHz", row.load * 100, row.frequency / 1e6);
	putchar('\n');
}


static int
Print()
{
	SystemSampler sampler;
	// The load is the difference between two samples.
	snooze(500000);
	sampler.Update();

	printf("%s, %d cores, %d threads\n", sampler.Model().c_str(),
		sampler.CountCores(), sampler.CountThreads());
	printf("Sensor: %s\n", sampler.SensorName());
	if (sampler.Critical() > 0)
		printf("Critical: %.1f C\n", sampler.Critical());
	PrintRow(sampler.Stats().Package());
	for (const RowStats& row : sampler.Stats().Cores())
		PrintRow(row);
	for (const RowStats& row : sampler.Stats().Others())
		PrintRow(row);
	return sampler.Stats().Package().hasTemperature ? 0 : 1;
}


int
main(int argc, char** argv)
{
	const char* option = argc > 1 ? argv[1] : "";
	if (strcmp(option, "--print") == 0)
		return Print();
	if (strcmp(option, "--version") == 0) {
		puts("HotCores " APP_VERSION);
		return 0;
	}
	if (strcmp(option, "--deskbar") == 0
		|| strcmp(option, "--remove-deskbar") == 0) {
		status_t status = strcmp(option, "--deskbar") == 0
			? AddToDeskbar() : RemoveFromDeskbar();
		if (status != B_OK)
			fprintf(stderr, "HotCores: %s\n", strerror(status));
		return status == B_OK ? 0 : 1;
	}
	if (option[0] != '\0') {
		fprintf(stderr, "Usage: HotCores [--print | --deskbar | "
			"--remove-deskbar | --version]\n");
		return strcmp(option, "--help") == 0 ? 0 : 1;
	}

	App app;
	app.Run();
	return 0;
}
