// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <f32file.h>
#include <s32file.h>
#include "WunderlandApiClient.h"
#include "WunderlandApplication.h"
#include "WunderlandInstalled.h"
#include "WunderlandMyStuff.h"
#include "WunderlandPrivateFile.h"

namespace
    {
    const TInt KVersionGranularity = 32;
    const TInt KMaxBatch = 100;   // POST /updates takes at most 100 entries
    const TInt KScanStep = 8;     // packages read per ScanStepL()

    // The kept list: always C:, like the account and settings files
    _LIT(KFileName, "mystuff.dat");
    const TUint8 KFileVersion = 3;      // 3 adds the install time
    const TUint8 KFileVersionNoTime = 2; // still read: the times are 0 until a load
    const TUint8 KFileVersionNoUid = 1; // still read: the UIDs and the times are 0 until a load

    // TTime Swi::RSisRegistryEntry::TrustTimeStampL() const: when the
    // package's trust was established, which is when it was installed. By
    // ordinal (WunderlandSisRegistry.h), so a phone without it only loses
    // the order. A const member function is called like this one (EABI).
    _LIT(KRegistryDll, "sisregistryclient.dll");
    const TInt KTimeStampOrdinal = 152;
    typedef TTime (*TTimeStampFunctionL)(const Swi::RSisRegistryEntry* aThis);
    // Limits for reading a damaged file
    const TInt KMaxEntries = 4096;
    const TInt KMaxPlatformLength = 32;
    const TInt KMaxTextLength = 256;
    const TInt KMaxUrlLength = 1024;

    // Through a TDesC&: operator<< picks the descriptor externalizer only
    // for the base class
    void WriteTextL(RWriteStream& aStream, const TDesC& aText, TInt aMaxLength)
        {
        const TPtrC text(aText.Left(aMaxLength));
        const TDesC& des = text;
        aStream << des;
        }

    void WriteFileL(RFs& aFs, const TDesC& aPath, const TDesC& aPlatform,
        const RPointerArray<CWunderlandMyStuff::CEntry>& aEntries)
        {
        RFileWriteStream stream;
        User::LeaveIfError(stream.Replace(aFs, aPath, EFileWrite));
        CleanupClosePushL(stream);
        const TInt count = Min(aEntries.Count(), KMaxEntries);
        stream.WriteUint8L(KFileVersion);
        WriteTextL(stream, aPlatform, KMaxPlatformLength);
        stream.WriteInt32L(count);
        for (TInt i = 0; i < count; ++i)
            {
            const CWunderlandMyStuff::CEntry& entry = *aEntries[i];
            stream.WriteInt32L(entry.iId);
            WriteTextL(stream, *entry.iTitle, KMaxTextLength);
            WriteTextL(stream, *entry.iCategory, KMaxTextLength);
            WriteTextL(stream, *entry.iVersion, KMaxTextLength);
            WriteTextL(stream, *entry.iIconUrl, KMaxUrlLength);
            stream.WriteInt8L(entry.iRating);
            stream.WriteInt8L(entry.iUpdate);
            stream.WriteInt8L(entry.iSelf ? 1 : 0);
            stream.WriteUint32L(entry.iUid);
            stream.WriteUint32L(I64HIGH(entry.iInstalled));
            stream.WriteUint32L(I64LOW(entry.iInstalled));
            }
        stream.CommitL();
        CleanupStack::PopAndDestroy(&stream);
        }
    }

CWunderlandMyStuff::CEntry::~CEntry()
    {
    delete iTitle;
    delete iCategory;
    delete iVersion;
    delete iIconUrl;
    }

CWunderlandMyStuff* CWunderlandMyStuff::NewL()
    {
    CWunderlandMyStuff* self = new (ELeave) CWunderlandMyStuff;
    CleanupStack::PushL(self);
    self->ConstructL();
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandMyStuff::CWunderlandMyStuff()
    {
    }

void CWunderlandMyStuff::ConstructL()
    {
    iVersions = new (ELeave) CDesCArrayFlat(KVersionGranularity);
    }

CWunderlandMyStuff::~CWunderlandMyStuff()
    {
    iLists[0].ResetAndDestroy();
    iLists[1].ResetAndDestroy();
    delete iVersions;
    iTimes.Close();
    iUids.Close();
    iInstalled.Close();
    CloseRegistry();
    }

void CWunderlandMyStuff::CloseRegistry()
    {
    if (iRegistryOpen)
        {
        iRegistry.Close();
        iRegistryOpen = EFalse;
        }
    iTimeStampL = NULL;
    iRegistryLib.Close();   // no-op if it isn't open
    }

void CWunderlandMyStuff::StartScanL()
    {
    Pending().ResetAndDestroy();
    iNext = 0;
    iUids.Reset();
    iVersions->Reset();
    iTimes.Reset();
    iInstalled.Reset();
    iScanNext = 0;
    if (!iRegistryOpen)
        {
        User::LeaveIfError(iRegistry.Connect());
        iRegistryOpen = ETrue;
        if (iRegistryLib.Load(KRegistryDll) == KErrNone)
            {
            iTimeStampL = iRegistryLib.Lookup(KTimeStampOrdinal);
            }
        }
    TRAPD(err, iRegistry.InstalledUidsL(iInstalled));
    if (err != KErrNone)
        {
        iInstalled.Reset();
        CloseRegistry();
        User::Leave(err);
        }
    }

// 0 if it can't be read
TInt64 CWunderlandMyStuff::InstallTime(const Swi::RSisRegistryEntry& aEntry) const
    {
    if (!iTimeStampL)
        {
        return 0;
        }
    const TTimeStampFunctionL timeStampL = reinterpret_cast<TTimeStampFunctionL>(iTimeStampL);
    TTime time(0);
    TRAPD(err, time = timeStampL(&aEntry));
    return err == KErrNone ? time.Int64() : 0;
    }

TBool CWunderlandMyStuff::ScanStepL()
    {
    const TInt count = iInstalled.Count();
    const TInt end = Min(iScanNext + KScanStep, count);
    TBuf<KMaxVersionText> text;
    for (; iScanNext < end; ++iScanNext)
        {
        const TUid uid(iInstalled[iScanNext]);
        Swi::RSisRegistryEntry entry;
        if (entry.Open(iRegistry, uid) != KErrNone)
            {
            continue;   // removed meanwhile
            }
        TVersion version;
        TRAPD(err, version = entry.VersionL());
        const TInt64 time = InstallTime(entry);
        entry.Close();
        if (err != KErrNone)
            {
            continue;
            }
        WunderlandInstalled::FormatVersion(version, text);
        iVersions->AppendL(text);
        TInt appended = iUids.Append(uid.iUid);
        if (appended == KErrNone)
            {
            appended = iTimes.Append(time);
            if (appended != KErrNone)
                {
                iUids.Remove(iUids.Count() - 1);
                }
            }
        if (appended != KErrNone)
            {
            iVersions->Delete(iVersions->Count() - 1);   // keeps the three in step
            User::Leave(appended);
            }
        }
    if (iScanNext < count)
        {
        return ETrue;
        }
    iInstalled.Reset();
    CloseRegistry();
    return EFalse;
    }

TBool CWunderlandMyStuff::NextBatchL(RArray<TWunderlandInstalledApp>& aBatch)
    {
    aBatch.Reset();
    const TInt count = iUids.Count();
    while (iNext < count && aBatch.Count() < KMaxBatch)
        {
        const TPtrC version(iVersions->MdcaPoint(iNext));
        if (version.Length() > 0)   // the API wants 1-64 characters
            {
            aBatch.AppendL(TWunderlandInstalledApp(iUids[iNext], version));
            }
        ++iNext;
        }
    return aBatch.Count() > 0;
    }

// One entry per package sent, in the same order. Items the store doesn't
// have come back without content. Two packages of one store item make one
// entry.
void CWunderlandMyStuff::AddResultsL(const CWunderlandApiResponse& aResponse)
    {
    User::LeaveIfError(aResponse.Error());
    const TInt count = aResponse.Count();
    for (TInt i = 0; i < count; ++i)
        {
        const TWunderlandUpdate update(aResponse.ItemAt(i));
        if (!update.HasContent())
            {
            continue;
            }
        const TWunderlandContent item(update.Content());
        if (!item.IsValid() || HasPending(item.Id()))
            {
            continue;
            }
        CEntry* entry = new (ELeave) CEntry;
        CleanupStack::PushL(entry);
        entry->iId = item.Id();
        entry->iTitle = item.Title().AllocL();
        entry->iCategory = item.CategoryName().AllocL();
        entry->iVersion = item.Version().AllocL();
        entry->iIconUrl = item.IconUrl().AllocL();
        entry->iRating = item.Rating().Rounded();
        if (update.UpdateAvailable())
            {
            if (update.Comparison() == TWunderlandUpdate::EComparisonNumeric)
                {
                entry->iUpdate = EUpdateNewer;
                }
            else if (update.Comparison() == TWunderlandUpdate::EComparisonString)
                {
                entry->iUpdate = EUpdateDifferent;
                }
            }
        // uid as sent: "0x" and 8 hex digits
        TUint32 uid = 0;
        if (update.Uid().Length() > 0)
            {
            TLex lex(update.Uid());
            if (lex.Get() == '0' && (lex.Peek() == 'x' || lex.Peek() == 'X'))
                {
                lex.Get();
                lex.Val(uid, EHex);
                }
            }
        entry->iUid = uid;
        const TInt sent = iUids.Find(uid);
        entry->iInstalled = sent >= 0 ? iTimes[sent] : 0;
        entry->iSelf = (uid == static_cast<TUint32>(KUidWunderlandApp.iUid));
        Pending().AppendL(entry);
        CleanupStack::Pop(entry);
        }
    }

void CWunderlandMyStuff::Finish()
    {
    Pending().Sort(TLinearOrder<CEntry>(CWunderlandMyStuff::Compare));
    iLists[iShown].ResetAndDestroy();
    iShown = 1 - iShown;   // the results are the list; the old one's array collects the next
    FindRecent();
    }

// The latest few, by insertion; equal times keep the list's order
void CWunderlandMyStuff::FindRecent()
    {
    const RPointerArray<CEntry>& entries = Entries();
    const TInt count = entries.Count();
    TInt found = 0;
    for (TInt i = 0; i < count; ++i)
        {
        TInt at = found;
        while (at > 0 && entries[i]->iInstalled > entries[iRecent[at - 1]]->iInstalled)
            {
            --at;
            }
        if (at >= KMaxRecent)
            {
            continue;
            }
        if (found < KMaxRecent)
            {
            ++found;
            }
        for (TInt j = found - 1; j > at; --j)
            {
            iRecent[j] = iRecent[j - 1];
            }
        iRecent[at] = i;
        }
    }

TInt CWunderlandMyStuff::RecentCount() const
    {
    return Min(TInt(KMaxRecent), Count());
    }

const CWunderlandMyStuff::CEntry& CWunderlandMyStuff::RecentAt(TInt aIndex) const
    {
    return At(iRecent[aIndex]);
    }

TBool CWunderlandMyStuff::Load(RFs& aFs, const TDesC& aPlatform)
    {
    Pending().ResetAndDestroy();
    TRAPD(err, ReadL(aFs, aPlatform));
    if (err != KErrNone)
        {
        Pending().ResetAndDestroy();   // missing, damaged or for another platform
        return EFalse;
        }
    Finish();   // saved sorted; sorting again costs little
    return ETrue;
    }

// The file: version (uint8), platform ID, count (int32), then each entry:
// id (int32), title, category, version, icon URL, rating, update and self
// (int8 each), the package UID (uint32; not in version 1), the install time
// (two uint32, high half first; from version 3).
void CWunderlandMyStuff::ReadL(RFs& aFs, const TDesC& aPlatform)
    {
    TFileName path;
    WunderlandPrivateFile::PathL(aFs, KFileName, path);
    RFileReadStream stream;
    User::LeaveIfError(stream.Open(aFs, path, EFileRead | EFileShareReadersOnly));
    CleanupClosePushL(stream);
    const TUint8 version = stream.ReadUint8L();
    if (version != KFileVersion && version != KFileVersionNoTime && version != KFileVersionNoUid)
        {
        User::Leave(KErrCorrupt);
        }
    HBufC* platform = HBufC::NewLC(stream, KMaxPlatformLength);
    if (*platform != aPlatform)
        {
        User::Leave(KErrNotFound);   // "Show apps for" has changed since
        }
    CleanupStack::PopAndDestroy(platform);
    const TInt count = stream.ReadInt32L();
    if (count < 0 || count > KMaxEntries)
        {
        User::Leave(KErrCorrupt);
        }
    for (TInt i = 0; i < count; ++i)
        {
        CEntry* entry = new (ELeave) CEntry;
        CleanupStack::PushL(entry);
        entry->iId = stream.ReadInt32L();
        entry->iTitle = HBufC::NewL(stream, KMaxTextLength);
        entry->iCategory = HBufC::NewL(stream, KMaxTextLength);
        entry->iVersion = HBufC::NewL(stream, KMaxTextLength);
        entry->iIconUrl = HBufC::NewL(stream, KMaxUrlLength);
        entry->iRating = stream.ReadInt8L();
        const TInt update = stream.ReadInt8L();
        if (update != EUpdateNone && update != EUpdateNewer && update != EUpdateDifferent)
            {
            User::Leave(KErrCorrupt);
            }
        entry->iUpdate = static_cast<TUpdate>(update);
        entry->iSelf = (stream.ReadInt8L() != 0);
        entry->iUid = (version == KFileVersionNoUid) ? 0 : stream.ReadUint32L();
        if (version == KFileVersion)
            {
            const TUint32 high = stream.ReadUint32L();
            const TUint32 low = stream.ReadUint32L();
            entry->iInstalled = MAKE_TINT64(high, low);
            }
        Pending().AppendL(entry);
        CleanupStack::Pop(entry);
        }
    CleanupStack::PopAndDestroy(&stream);
    }

// Written to a temporary file first, so a failure never leaves half a file
void CWunderlandMyStuff::SaveL(RFs& aFs, const TDesC& aPlatform) const
    {
    TFileName path;
    TFileName temp;
    WunderlandPrivateFile::PrepareSaveL(aFs, KFileName, path, temp);
    TRAPD(err, WriteFileL(aFs, temp, aPlatform, Entries()));
    WunderlandPrivateFile::CommitSaveL(aFs, path, temp, err);
    }

RPointerArray<CWunderlandMyStuff::CEntry>& CWunderlandMyStuff::Pending()
    {
    return iLists[1 - iShown];
    }

const RPointerArray<CWunderlandMyStuff::CEntry>& CWunderlandMyStuff::Entries() const
    {
    return iLists[iShown];
    }

TInt CWunderlandMyStuff::Count() const
    {
    return Entries().Count();
    }

const CWunderlandMyStuff::CEntry& CWunderlandMyStuff::At(TInt aIndex) const
    {
    return *Entries()[aIndex];
    }

TInt CWunderlandMyStuff::UpdateCount() const
    {
    TInt n = 0;
    for (TInt i = 0; i < Entries().Count(); ++i)
        {
        if (Entries()[i]->iUpdate != EUpdateNone)
            {
            ++n;
            }
        }
    return n;
    }

TBool CWunderlandMyStuff::HasPending(TInt aId) const
    {
    const RPointerArray<CEntry>& pending = iLists[1 - iShown];
    for (TInt i = 0; i < pending.Count(); ++i)
        {
        if (pending[i]->iId == aId)
            {
            return ETrue;
            }
        }
    return EFalse;
    }

TInt CWunderlandMyStuff::Rank(const CEntry& aEntry)
    {
    if (aEntry.iUpdate == EUpdateNone)
        {
        return 3;
        }
    if (aEntry.iSelf)
        {
        return 0;
        }
    return aEntry.iUpdate == EUpdateNewer ? 1 : 2;
    }

TInt CWunderlandMyStuff::Compare(const CEntry& aFirst, const CEntry& aSecond)
    {
    const TInt rank = Rank(aFirst) - Rank(aSecond);
    if (rank != 0)
        {
        return rank;
        }
    return aFirst.iTitle->CompareF(*aSecond.iTitle);
    }
