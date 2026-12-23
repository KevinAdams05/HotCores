/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#include "CoresView.h"

#include <LayoutUtils.h>

#include <algorithm>
#include <math.h>
#include <stdio.h>

#include "Colors.h"

enum {
	kNameColumn,
	kTemperatureColumn,
	kMinColumn,
	kMaxColumn,
	kLoadColumn,
	kFrequencyColumn,
	kColumnCount
};

static const char* kTitles[kColumnCount]
	= { "", "Temperature", "Min", "Max", "Load", "Frequency" };


CoresView::CoresView()
	:
	BView("cores", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fCritical(0),
	fFahrenheit(false)
{
	SetViewUIColor(B_LIST_BACKGROUND_COLOR);
	SetLowUIColor(B_LIST_BACKGROUND_COLOR);
}


void
CoresView::SetTo(const CoreStats& stats, float critical, bool fahrenheit)
{
	const bool resized = stats.Cores().size() != fStats.Cores().size()
		|| stats.Others().size() != fStats.Others().size();
	fStats = stats;
	fCritical = critical;
	fFahrenheit = fahrenheit;
	if (resized)
		InvalidateLayout();
	Invalidate();
}


void
CoresView::Draw(BRect updateRect)
{
	const float height = _RowHeight();
	SetHighUIColor(B_LIST_ITEM_TEXT_COLOR);
	for (int i = 0; i < kColumnCount; i++)
		_DrawText(kTitles[i], i, 0);
	SetHighColor(tint_color(LowColor(), B_DARKEN_2_TINT));
	StrokeLine(BPoint(0, height - 1), BPoint(Bounds().right, height - 1));

	_DrawRow(fStats.Package(), height);
	for (size_t i = 0; i < fStats.Cores().size(); i++) {
		float top = height * (i + 2);
		if (top <= updateRect.bottom && top + height >= updateRect.top)
			_DrawRow(fStats.Cores()[i], top);
	}
	for (size_t i = 0; i < fStats.Others().size(); i++) {
		float top = height * (i + fStats.Cores().size() + 2);
		if (top <= updateRect.bottom && top + height >= updateRect.top)
			_DrawRow(fStats.Others()[i], top);
	}
}


BSize
CoresView::MinSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMinSize(),
		BSize(ceilf(_ColumnWidth() * kColumnCount),
			_RowHeight()
				* (fStats.Cores().size() + fStats.Others().size() + 2)));
}


BSize
CoresView::MaxSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
		BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
}


BSize
CoresView::PreferredSize()
{
	return BLayoutUtils::ComposeSize(ExplicitPreferredSize(), MinSize());
}


float
CoresView::_RowHeight() const
{
	font_height height;
	GetFontHeight(&height);
	return ceilf((height.ascent + height.descent) * 1.6f);
}


float
CoresView::_ColumnWidth() const
{
	return StringWidth("Temperature") * 1.25f;
}


void
CoresView::_DrawRow(const RowStats& row, float top)
{
	_DrawText(row.name.c_str(), kNameColumn, top);

	if (row.hasTemperature) {
		_DrawBar(kTemperatureColumn, top,
			row.current / (fCritical > 0 ? fCritical : 100),
			TemperatureColor(row.current, fCritical));
		_DrawText(FormatTemperature(row.current, fFahrenheit).c_str(),
			kTemperatureColumn, top);
	} else
		_DrawText("–", kTemperatureColumn, top);

	_DrawText(row.hasRange
		? FormatTemperature(row.min, fFahrenheit).c_str() : "–",
		kMinColumn, top);
	_DrawText(row.hasRange
		? FormatTemperature(row.max, fFahrenheit).c_str() : "–",
		kMaxColumn, top);

	if (!row.hasUsage)
		return;

	char text[32];
	snprintf(text, sizeof(text), "%.0f %%", row.load * 100);
	_DrawBar(kLoadColumn, top, row.load, make_color(74, 134, 200));
	_DrawText(text, kLoadColumn, top);

	if (row.frequency > 0)
		snprintf(text, sizeof(text), "%.2f GHz", row.frequency / 1e9);
	else
		snprintf(text, sizeof(text), "–");
	_DrawText(text, kFrequencyColumn, top);
}


void
CoresView::_DrawText(const char* text, int column, float top)
{
	font_height height;
	GetFontHeight(&height);
	const float width = (Bounds().Width() + 1) / kColumnCount;
	const float baseline = top
		+ (_RowHeight() + height.ascent - height.descent) / 2;

	SetHighUIColor(B_LIST_ITEM_TEXT_COLOR);
	SetDrawingMode(B_OP_OVER);
	float x = column * width + be_plain_font->Size() / 2;
	if (column != kNameColumn)
		x = (column + 0.5f) * width - StringWidth(text) / 2;
	DrawString(text, BPoint(roundf(x), roundf(baseline)));
	SetDrawingMode(B_OP_COPY);
}


void
CoresView::_DrawBar(int column, float top, float fraction, rgb_color color)
{
	const float width = (Bounds().Width() + 1) / kColumnCount;
	BRect bar(column * width + 4, top + 3, (column + 1) * width - 5,
		top + _RowHeight() - 4);

	SetHighColor(mix_color(LowColor(), color, 40));
	FillRect(bar);
	fraction = std::min(1.0f, std::max(0.0f, fraction));
	bar.right = bar.left + bar.Width() * fraction;
	// Pale enough for the text on top in light and dark color schemes
	SetHighColor(mix_color(LowColor(), color, 150));
	FillRect(bar);
}
