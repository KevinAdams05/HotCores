/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#ifndef LINK_VIEW_H
#define LINK_VIEW_H

#include <String.h>
#include <StringView.h>

class BAboutWindow;

// Text that opens a web page when it is clicked.
class LinkView : public BStringView {
public:
								LinkView(const char* text, const char* url);

	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MakeFocus(bool focus = true);
	virtual	void				MouseDown(BPoint where);
	virtual	void				KeyDown(const char* bytes, int32 numBytes);

private:
			void				_Open();

			BString				fUrl;
};

// Puts a link next to the OK button of an About window.
void AddLinkToAbout(BAboutWindow* about, const char* text, const char* url);

#endif
