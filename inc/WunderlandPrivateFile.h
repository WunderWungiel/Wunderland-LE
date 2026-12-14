// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDPRIVATEFILE_H__
#define __WUNDERLANDPRIVATEFILE_H__

#include <e32base.h>

class RFs;

// The app's own files in its private folder (account.dat, settings.dat,
// mystuff.dat). They live on C: wherever the app is installed: a private
// folder on a memory card is readable on a PC.
//
// Saving goes through a temporary file, so a failure never leaves half a
// file:
//     TFileName path;
//     TFileName temp;
//     WunderlandPrivateFile::PrepareSaveL(aFs, KFileName, path, temp);
//     TRAPD(err, WriteL(aFs, temp, ...));
//     WunderlandPrivateFile::CommitSaveL(aFs, path, temp, err);
namespace WunderlandPrivateFile
    {
    // <aDrive>:\private\E4F76EAD\<aName>
    void PathL(RFs& aFs, const TDesC& aName, TDes& aPath, TChar aDrive = 'C');
    // Creates the private folder on C: and gives the file's path and the
    // temporary file's (the same with ".tmp").
    void PrepareSaveL(RFs& aFs, const TDesC& aName, TDes& aPath, TDes& aTemp);
    // aWriteError is how writing aTemp went: KErrNone moves it over aPath;
    // otherwise (or if that fails) aTemp is deleted and the error left with.
    void CommitSaveL(RFs& aFs, const TDesC& aPath, const TDesC& aTemp, TInt aWriteError);
    }

#endif // __WUNDERLANDPRIVATEFILE_H__
