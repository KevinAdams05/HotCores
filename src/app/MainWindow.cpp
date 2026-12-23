/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#include "MainWindow.h"

#include <Alert.h>
#include <Application.h>
#include <Directory.h>
#include <FindDirectory.h>
#include <LayoutBuilder.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <Notification.h>
#include <Path.h>
#include <StringView.h>

#include <string.h>
#include <time.h>

#include "CoresView.h"
#include "DeskbarItem.h"

static const uint32 kMsgUpdate = 'updt';
static const uint32 kMsgReset = 'rset';
static const uint32 kMsgLog = 'tlog';
static const uint32 kMsgUnit = 'unit';
static const uint32 kMsgInterval = 'intv';
static const uint32 kMsgWarn = 'warn';
static const uint32 kMsgDeskbar = 'desk';

static const int32 kIntervals[] = { 1, 2, 5, 10 };
static const int32 kWarnDistances[] = { 5, 10, 15, 20 };


static BStringView*
Label(const char* text)
{
	BStringView* view = new BStringView(NULL, text);
	view->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	return view;
}


static std::string
TimeStamp(const char* format)
{
	char text[64];
	time_t now = time(NULL);
	struct tm local;
	localtime_r(&now, &local);
	strftime(text, sizeof(text), format, &local);
	return text;
}


MainWindow::MainWindow()
	:
	BWindow(BRect(100, 100, 500, 300), "HotCores", B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_ASYNCHRONOUS_CONTROLS),
	fRunner(NULL),
	fLogging(false)
{
	fSettings.Load();

	BMenuBar* menuBar = new BMenuBar("menu");
	_BuildMenu(menuBar);

	BString cores;
	cores.SetToFormat("%d cores, %d threads", fSampler.CountCores(),
		fSampler.CountThreads());
	fCoresView = new CoresView();
	fCriticalView = Label("");

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(menuBar)
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_SMALL_SPACING)
			.SetInsets(B_USE_WINDOW_INSETS)
			.Add(new BStringView(NULL, "Processor:"), 0, 0)
			.Add(Label(fSampler.Model().c_str()), 1, 0)
			.Add(new BStringView(NULL, "Topology:"), 0, 1)
			.Add(Label(cores), 1, 1)
			.Add(new BStringView(NULL, "Sensor:"), 0, 2)
			.Add(Label(fSampler.SensorName()), 1, 2)
			.Add(new BStringView(NULL, "Critical temperature:"), 0, 3)
			.Add(fCriticalView, 1, 3)
			.SetColumnWeight(1, 1)
		.End()
		.Add(fCoresView);

	_Show();
	if (fSettings.frame.IsValid()) {
		MoveTo(fSettings.frame.LeftTop());
		ResizeTo(fSettings.frame.Width(), fSettings.frame.Height());
		MoveOnScreen();
	} else
		CenterOnScreen();
	_Schedule();
}


MainWindow::~MainWindow()
{
	delete fRunner;
}


void
MainWindow::_BuildMenu(BMenu* menuBar)
{
	BMenu* menu = new BMenu("File");
	menu->AddItem(new BMenuItem("Reset minimum and maximum",
		new BMessage(kMsgReset), 'R'));
	fLogItem = new BMenuItem("Log to a CSV file", new BMessage(kMsgLog), 'L');
	menu->AddItem(fLogItem);
	menu->AddSeparatorItem();
	BMenuItem* about = new BMenuItem("About HotCores",
		new BMessage(B_ABOUT_REQUESTED));
	about->SetTarget(be_app);
	menu->AddItem(about);
	menu->AddItem(new BMenuItem("Quit", new BMessage(B_QUIT_REQUESTED), 'Q'));
	menuBar->AddItem(menu);

	menu = new BMenu("Settings");
	BMessage* message = new BMessage(kMsgUnit);
	message->AddBool("fahrenheit", false);
	fCelsiusItem = new BMenuItem("Celsius", message);
	menu->AddItem(fCelsiusItem);
	message = new BMessage(kMsgUnit);
	message->AddBool("fahrenheit", true);
	fFahrenheitItem = new BMenuItem("Fahrenheit", message);
	menu->AddItem(fFahrenheitItem);
	menu->AddSeparatorItem();

	fIntervalMenu = new BMenu("Update every");
	for (int32 interval : kIntervals) {
		BString label;
		label.SetToFormat("%d second%s", (int)interval,
			interval == 1 ? "" : "s");
		message = new BMessage(kMsgInterval);
		message->AddInt32("value", interval);
		fIntervalMenu->AddItem(new BMenuItem(label, message));
	}
	menu->AddItem(fIntervalMenu);

	fWarnMenu = new BMenu("Overheat warning");
	message = new BMessage(kMsgWarn);
	message->AddInt32("value", -1);
	fWarnMenu->AddItem(new BMenuItem("Off", message));
	for (int32 distance : kWarnDistances) {
		BString label;
		label.SetToFormat("%d °C below critical", (int)distance);
		message = new BMessage(kMsgWarn);
		message->AddInt32("value", distance);
		fWarnMenu->AddItem(new BMenuItem(label, message));
	}
	menu->AddItem(fWarnMenu);
	menu->AddSeparatorItem();

	fDeskbarItem = new BMenuItem("Show in Deskbar", new BMessage(kMsgDeskbar));
	menu->AddItem(fDeskbarItem);
	menuBar->AddItem(menu);
}


void
MainWindow::MenusBeginning()
{
	fCelsiusItem->SetMarked(!fSettings.fahrenheit);
	fFahrenheitItem->SetMarked(fSettings.fahrenheit);
	fLogItem->SetMarked(fLogging);
	fDeskbarItem->SetMarked(IsInDeskbar());

	for (int32 i = 0; BMenuItem* item = fIntervalMenu->ItemAt(i); i++) {
		item->SetMarked(item->Message()->GetInt32("value", 0)
			== fSettings.interval);
	}
	for (int32 i = 0; BMenuItem* item = fWarnMenu->ItemAt(i); i++) {
		item->SetMarked(item->Message()->GetInt32("value", 0)
			== (fSettings.warn ? fSettings.warnDistance : -1));
	}
}


void
MainWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgUpdate:
			_Update();
			return;
		case kMsgReset:
			fSampler.ResetRange();
			_Show();
			return;
		case kMsgLog:
			_ToggleLog();
			return;
		case kMsgUnit:
			fSettings.fahrenheit = message->GetBool("fahrenheit", false);
			_Show();
			break;
		case kMsgInterval:
			fSettings.interval = message->GetInt32("value", 1);
			_Schedule();
			break;
		case kMsgWarn:
		{
			int32 distance = message->GetInt32("value", -1);
			fSettings.warn = distance >= 0;
			if (fSettings.warn)
				fSettings.warnDistance = distance;
			fOverheat = OverheatMonitor();
			break;
		}
		case kMsgDeskbar:
		{
			status_t status = IsInDeskbar()
				? RemoveFromDeskbar() : AddToDeskbar();
			if (status != B_OK)
				_ReportError("Could not change the Deskbar item", status);
			return;
		}
		default:
			BWindow::MessageReceived(message);
			return;
	}

	status_t status = fSettings.Save();
	if (status != B_OK)
		_ReportError("Could not save the settings", status);
}


bool
MainWindow::QuitRequested()
{
	fSettings.frame = Frame();
	fSettings.Save();
	be_app->PostMessage(B_QUIT_REQUESTED);
	return true;
}


void
MainWindow::_Update()
{
	fSampler.Update();
	_Show();
	_CheckOverheat();

	if (fLogging) {
		std::string row = CsvRow(fSampler.Stats(),
			TimeStamp("%Y-%m-%d %H:%M:%S"));
		ssize_t written = fLog.Write(row.data(), row.size());
		if (written != (ssize_t)row.size())
			_StopLog(written < 0 ? strerror(written) : "The disk is full");
	}
}


void
MainWindow::_Show()
{
	fCoresView->SetTo(fSampler.Stats(), fSampler.Critical(),
		fSettings.fahrenheit);
	fCriticalView->SetText(fSampler.Critical() > 0
		? FormatTemperature(fSampler.Critical(), fSettings.fahrenheit).c_str()
		: "Not reported");
}


void
MainWindow::_Schedule()
{
	delete fRunner;
	BMessage update(kMsgUpdate);
	fRunner = new BMessageRunner(BMessenger(this), &update,
		fSettings.interval * 1000000LL);
}


void
MainWindow::_CheckOverheat()
{
	const RowStats& cpu = fSampler.Stats().Package();
	if (!fSettings.warn || !cpu.hasTemperature
		|| !fOverheat.Update(cpu.current,
			fSettings.WarnThreshold(fSampler.Critical())))
		return;

	BString text;
	text.SetToFormat("The processor has reached %s.",
		FormatTemperature(cpu.current, fSettings.fahrenheit).c_str());
	BNotification notification(B_IMPORTANT_NOTIFICATION);
	notification.SetGroup("HotCores");
	notification.SetTitle("The processor is hot");
	notification.SetContent(text);
	notification.SetMessageID("hotcores-overheat");
	notification.Send();
}


void
MainWindow::_ToggleLog()
{
	if (fLogging) {
		_StopLog(NULL);
		return;
	}

	BPath path;
	status_t status = find_directory(B_USER_DIRECTORY, &path);
	if (status == B_OK)
		status = path.Append("HotCores logs");
	if (status == B_OK)
		status = create_directory(path.Path(), 0755);
	if (status == B_OK) {
		status = path.Append(
			TimeStamp("HotCores %Y-%m-%d %H%M%S.csv").c_str());
	}
	if (status == B_OK) {
		status = fLog.SetTo(path.Path(),
			B_WRITE_ONLY | B_CREATE_FILE | B_FAIL_IF_EXISTS);
	}
	if (status == B_OK) {
		std::string header = CsvHeader(fSampler.Stats());
		ssize_t written = fLog.Write(header.data(), header.size());
		if (written != (ssize_t)header.size())
			status = written < 0 ? written : B_DEVICE_FULL;
	}
	if (status != B_OK) {
		fLog.Unset();
		_ReportError("Could not start the log", status);
		return;
	}

	fLogging = true;
	SetTitle("HotCores (logging)");
}


void
MainWindow::_StopLog(const char* error)
{
	fLogging = false;
	fLog.Unset();
	SetTitle("HotCores");
	if (error != NULL) {
		BString text("Logging has stopped: ");
		text << error;
		(new BAlert("HotCores", text, "OK", NULL, NULL, B_WIDTH_AS_USUAL,
			B_WARNING_ALERT))->Go(NULL);
	}
}


void
MainWindow::_ReportError(const char* what, status_t status)
{
	BString text(what);
	text << ": " << strerror(status);
	(new BAlert("HotCores", text, "OK", NULL, NULL, B_WIDTH_AS_USUAL,
		B_WARNING_ALERT))->Go(NULL);
}
