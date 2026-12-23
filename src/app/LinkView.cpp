/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#include "LinkView.h"

#include <AboutWindow.h>
#include <Cursor.h>
#include <Layout.h>
#include <Url.h>
#include <Window.h>


LinkView::LinkView(const char* text, const char* url)
	:
	BStringView("link", text),
	fUrl(url)
{
	SetFlags(Flags() | B_NAVIGABLE);
	SetToolTip(url);
}


void
LinkView::AttachedToWindow()
{
	BStringView::AttachedToWindow();
	SetHighUIColor(B_LINK_TEXT_COLOR);

	BFont font;
	GetFont(&font);
	font.SetFace(B_UNDERSCORE_FACE);
	SetFont(&font, B_FONT_FACE);

	BCursor cursor(B_CURSOR_ID_FOLLOW_LINK);
	SetViewCursor(&cursor);
}


void
LinkView::Draw(BRect updateRect)
{
	BStringView::Draw(updateRect);
	if (IsFocus() && Window()->IsActive()) {
		PushState();
		SetHighUIColor(B_NAVIGATION_BASE_COLOR);
		StrokeRect(Bounds());
		PopState();
	}
}


void
LinkView::MakeFocus(bool focus)
{
	BStringView::MakeFocus(focus);
	Invalidate();
}


void
LinkView::MouseDown(BPoint)
{
	_Open();
}


void
LinkView::KeyDown(const char* bytes, int32 numBytes)
{
	if (numBytes == 1 && (bytes[0] == B_SPACE || bytes[0] == B_ENTER))
		_Open();
	else
		BStringView::KeyDown(bytes, numBytes);
}


void
LinkView::_Open()
{
	// Shows an alert if no application can open the page.
	BUrl(fUrl, true).OpenWithPreferredApplication();
}


static BLayout*
FindLayoutOf(BLayout* layout, BView* view)
{
	for (int32 i = 0; layout != NULL && i < layout->CountItems(); i++) {
		BLayoutItem* item = layout->ItemAt(i);
		if (item->View() == view)
			return layout;
		BLayout* found = FindLayoutOf(dynamic_cast<BLayout*>(item), view);
		if (found != NULL)
			return found;
	}
	return NULL;
}


void
AddLinkToAbout(BAboutWindow* about, const char* text, const char* url)
{
	LinkView* link = new LinkView(text, url);

	// BAboutWindow can only add plain text, so look for the row of its button.
	BView* button = about->FindView("ok");
	BLayout* row = button != NULL && button->Parent() != NULL
		? FindLayoutOf(button->Parent()->GetLayout(), button) : NULL;
	if (row != NULL)
		row->AddView(0, link);
	else
		about->AddChild(link);
}
