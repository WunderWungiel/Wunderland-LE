// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include "WunderlandApplication.h"
#include "WunderlandDocument.h"

TUid CWunderlandApplication::AppDllUid() const
    {
    return KUidWunderlandApp;
    }

CApaDocument* CWunderlandApplication::CreateDocumentL()
    {
    return CWunderlandDocument::NewL(*this);
    }
