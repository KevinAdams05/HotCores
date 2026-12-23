/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#ifndef CORES_VIEW_H
#define CORES_VIEW_H

#include <View.h>

#include "CoreStats.h"

// The table with one row for the package and one per core.
class CoresView : public BView {
public:
								CoresView();

			void				SetTo(const CoreStats& stats, float critical,
									bool fahrenheit);

	virtual	void				Draw(BRect updateRect);
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();

private:
			float				_RowHeight() const;
			float				_ColumnWidth() const;
			void				_DrawRow(const RowStats& row, float top);
			void				_DrawText(const char* text, int column,
									float top);
			void				_DrawBar(int column, float top, float fraction,
									rgb_color color);

			CoreStats			fStats;
			float				fCritical;
			bool				fFahrenheit;
};

#endif
