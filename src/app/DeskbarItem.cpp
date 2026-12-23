/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#include "DeskbarItem.h"

#include <Deskbar.h>
#include <Entry.h>
#include <image.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <String.h>
#include <View.h>
#include <Window.h>

#include <math.h>

#include "App.h"
#include "Colors.h"
#include "Settings.h"
#include "SystemSampler.h"

const char* const kDeskbarItemName = "HotCores";

static const uint32 kMsgPulse = 'puls';
static const uint32 kMsgOpen = 'open';
static const uint32 kMsgRemove = 'remv';


// Runs inside Deskbar, so it only draws and samples. Deskbar archives the view
// and instantiates it again, by class name and through the add_on signature.
class _EXPORT HotCoresDeskbarView : public BView {
public:
	HotCoresDeskbarView(BRect frame)
		:
		BView(frame, kDeskbarItemName, B_FOLLOW_LEFT | B_FOLLOW_TOP,
			B_WILL_DRAW | B_TRANSPARENT_BACKGROUND),
		fRunner(NULL)
	{
	}

	HotCoresDeskbarView(BMessage* archive)
		:
		BView(archive),
		fRunner(NULL)
	{
	}

	static BArchivable* Instantiate(BMessage* archive);

	virtual status_t Archive(BMessage* archive, bool deep = true) const
	{
		status_t status = BView::Archive(archive, deep);
		if (status == B_OK)
			status = archive->AddString("add_on", kSignature);
		if (status == B_OK)
			status = archive->ReplaceString("class", "HotCoresDeskbarView");
		return status;
	}

	virtual ~HotCoresDeskbarView()
	{
		delete fRunner;
	}

	virtual void AttachedToWindow()
	{
		BView::AttachedToWindow();
		AdoptParentColors();
		_Schedule();
	}

	virtual void Draw(BRect)
	{
		const RowStats& cpu = fSampler.Stats().Package();
		BString text("–");
		if (cpu.hasTemperature) {
			text.SetToFormat("%ld°", lroundf(fSettings.fahrenheit
				? cpu.current * 9 / 5 + 32 : cpu.current));
		}

		BRect bounds(Bounds());
		if (cpu.hasTemperature) {
			SetHighColor(TemperatureColor(cpu.current, fSampler.Critical()));
			FillRect(BRect(0, bounds.bottom - 1, bounds.right, bounds.bottom));
		}

		font_height height;
		GetFontHeight(&height);
		SetHighUIColor(B_PANEL_TEXT_COLOR);
		SetDrawingMode(B_OP_OVER);
		DrawString(text, BPoint(roundf((bounds.Width() - StringWidth(text)) / 2),
			roundf((bounds.Height() + height.ascent - height.descent) / 2)));
		SetDrawingMode(B_OP_COPY);
	}

	virtual void MouseDown(BPoint where)
	{
		int32 buttons = 0;
		if (Window()->CurrentMessage() != NULL)
			Window()->CurrentMessage()->FindInt32("buttons", &buttons);
		if ((buttons & B_SECONDARY_MOUSE_BUTTON) == 0) {
			be_roster->Launch(kSignature);
			return;
		}

		BPopUpMenu* menu = new BPopUpMenu("HotCores", false, false);
		menu->AddItem(new BMenuItem("Open HotCores", new BMessage(kMsgOpen)));
		menu->AddItem(new BMenuItem("Remove from Deskbar",
			new BMessage(kMsgRemove)));
		menu->SetTargetForItems(this);
		menu->SetAsyncAutoDestruct(true);
		menu->Go(ConvertToScreen(where), true, true, true);
	}

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kMsgPulse:
				fSampler.Update();
				_Schedule();
				Invalidate();
				break;
			case kMsgOpen:
				be_roster->Launch(kSignature);
				break;
			case kMsgRemove:
				RemoveFromDeskbar();
				break;
			default:
				BView::MessageReceived(message);
		}
	}

private:
	void _Schedule()
	{
		// picks up what was changed in the application
		int32 oldInterval = fSettings.interval;
		fSettings.Load();
		if (fRunner != NULL && fSettings.interval == oldInterval)
			return;
		delete fRunner;
		BMessage pulse(kMsgPulse);
		fRunner = new BMessageRunner(BMessenger(this), &pulse,
			fSettings.interval * 1000000LL);
	}

	SystemSampler	fSampler;
	Settings		fSettings;
	BMessageRunner*	fRunner;
};


BArchivable*
HotCoresDeskbarView::Instantiate(BMessage* archive)
{
	if (!validate_instantiation(archive, "HotCoresDeskbarView"))
		return NULL;
	return new HotCoresDeskbarView(archive);
}


extern "C" _EXPORT BView*
instantiate_deskbar_item(float /*maxWidth*/, float maxHeight)
{
	float width = ceilf(be_plain_font->StringWidth("188°")) + 4;
	return new HotCoresDeskbarView(BRect(0, 0, width - 1, maxHeight - 1));
}


bool
IsInDeskbar()
{
	return BDeskbar().HasItem(kDeskbarItemName);
}


status_t
AddToDeskbar()
{
	if (IsInDeskbar())
		return B_OK;

	// Found through the image, because --deskbar runs without a BApplication.
	image_info image;
	int32 cookie = 0;
	while (get_next_image_info(B_CURRENT_TEAM, &cookie, &image) == B_OK) {
		if (image.type != B_APP_IMAGE)
			continue;
		entry_ref ref;
		status_t status = get_ref_for_path(image.name, &ref);
		if (status == B_OK)
			status = BDeskbar().AddItem(&ref);
		// Deskbar also reports success when it could not create the view.
		return status == B_OK && !IsInDeskbar() ? B_ERROR : status;
	}
	return B_ENTRY_NOT_FOUND;
}


status_t
RemoveFromDeskbar()
{
	return BDeskbar().RemoveItem(kDeskbarItemName);
}
