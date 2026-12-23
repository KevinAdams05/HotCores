/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#ifndef DESKBAR_ITEM_H
#define DESKBAR_ITEM_H

#include <SupportDefs.h>

extern const char* const kDeskbarItemName;

bool		IsInDeskbar();
status_t	AddToDeskbar();
status_t	RemoveFromDeskbar();

#endif
