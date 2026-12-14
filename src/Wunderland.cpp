// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
// Wunderland.cpp - application entry point
#include <eikstart.h>
#include "WunderlandApplication.h"

LOCAL_C CApaApplication* NewApplication()
    {
    return new CWunderlandApplication;   // the framework handles NULL
    }

GLDEF_C TInt E32Main()
    {
    return EikStart::RunApplication(NewApplication);
    }
