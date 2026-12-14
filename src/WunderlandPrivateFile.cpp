// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <f32file.h>
#include "WunderlandPrivateFile.h"

namespace
    {
    _LIT(KTempSuffix, ".tmp");
    }

void WunderlandPrivateFile::PathL(RFs& aFs, const TDesC& aName, TDes& aPath, TChar aDrive)
    {
    TFileName privatePath;
    User::LeaveIfError(aFs.PrivatePath(privatePath));   // from the root
    if (2 + privatePath.Length() + aName.Length() > aPath.MaxLength())
        {
        User::Leave(KErrBadName);
        }
    aPath.Zero();
    aPath.Append(aDrive);
    aPath.Append(':');
    aPath.Append(privatePath);
    aPath.Append(aName);
    }

void WunderlandPrivateFile::PrepareSaveL(RFs& aFs, const TDesC& aName, TDes& aPath, TDes& aTemp)
    {
    const TInt err = aFs.CreatePrivatePath(EDriveC);
    if (err != KErrNone && err != KErrAlreadyExists)
        {
        User::Leave(err);
        }
    PathL(aFs, aName, aPath);
    if (aPath.Length() + KTempSuffix().Length() > aTemp.MaxLength())
        {
        User::Leave(KErrBadName);
        }
    aTemp.Copy(aPath);
    aTemp.Append(KTempSuffix);
    }

void WunderlandPrivateFile::CommitSaveL(RFs& aFs, const TDesC& aPath, const TDesC& aTemp,
                                        TInt aWriteError)
    {
    TInt err = aWriteError;
    if (err == KErrNone)
        {
        err = aFs.Replace(aTemp, aPath);
        }
    if (err != KErrNone)
        {
        aFs.Delete(aTemp);
        User::Leave(err);
        }
    }
