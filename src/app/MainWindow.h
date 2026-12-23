/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <File.h>
#include <Window.h>

#include "Settings.h"
#include "SystemSampler.h"

class BMenu;
class BMenuItem;
class BMessageRunner;
class BStringView;
class CoresView;

class MainWindow : public BWindow {
public:
								MainWindow();
	virtual						~MainWindow();

	virtual	void				MessageReceived(BMessage* message);
	virtual	void				MenusBeginning();
	virtual	bool				QuitRequested();

private:
			void				_BuildMenu(BMenu* menuBar);
			void				_Update();
			void				_Show();
			void				_Schedule();
			void				_CheckOverheat();
			void				_ToggleLog();
			void				_StopLog(const char* error);
			void				_ReportError(const char* what,
									status_t status);

			Settings			fSettings;
			SystemSampler		fSampler;
			OverheatMonitor		fOverheat;
			BMessageRunner*		fRunner;
			BFile				fLog;
			bool				fLogging;

			CoresView*			fCoresView;
			BStringView*		fCriticalView;
			BMenu*				fIntervalMenu;
			BMenu*				fWarnMenu;
			BMenuItem*			fCelsiusItem;
			BMenuItem*			fFahrenheitItem;
			BMenuItem*			fDeskbarItem;
			BMenuItem*			fLogItem;
};

#endif
