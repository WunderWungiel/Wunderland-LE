#include <f32file.h>
#include <s32file.h>
#include "WunderlandApiClient.h"
#include "WunderlandApplication.h"
#include "WunderlandInstalled.h"
#include "WunderlandMyStuff.h"

namespace
    {
    const TInt KVersionGranularity = 32;
    const TInt KMaxBatch = 100;   // POST /updates takes at most 100 entries
    const TInt KScanStep = 8;     // packages read per ScanStepL()

    // The kept list: always C:, like the account and settings files
    _LIT(KFileName, "mystuff.dat");
    _LIT(KTempSuffix, ".tmp");
    const TUint8 KFileVersion = 1;
    // Limits for reading a damaged file
    const TInt KMaxEntries = 4096;
    const TInt KMaxPlatformLength = 32;
    const TInt KMaxTextLength = 256;
    const TInt KMaxUrlLength = 1024;

    void FilePathL(RFs& aFs, TDes& aPath)
        {
        TFileName privatePath;
        User::LeaveIfError(aFs.PrivatePath(privatePath));   // from the root
        aPath.Zero();
        aPath.Append('C');
        aPath.Append(':');
        aPath.Append(privatePath);
        aPath.Append(KFileName);
        }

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
    iUids.Close();
    iInstalled.Close();
    if (iRegistryOpen)
        {
        iRegistry.Close();
        }
    }

void CWunderlandMyStuff::StartScanL()
    {
    Pending().ResetAndDestroy();
    iNext = 0;
    iUids.Reset();
    iVersions->Reset();
    iInstalled.Reset();
    iScanNext = 0;
    if (!iRegistryOpen)
        {
        User::LeaveIfError(iRegistry.Connect());
        iRegistryOpen = ETrue;
        }
    TRAPD(err, iRegistry.InstalledUidsL(iInstalled));
    if (err != KErrNone)
        {
        iInstalled.Reset();
        iRegistry.Close();
        iRegistryOpen = EFalse;
        User::Leave(err);
        }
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
        entry.Close();
        if (err != KErrNone)
            {
            continue;
            }
        WunderlandInstalled::FormatVersion(version, text);
        iVersions->AppendL(text);
        const TInt appended = iUids.Append(uid.iUid);
        if (appended != KErrNone)
            {
            iVersions->Delete(iVersions->Count() - 1);   // keeps the two in step
            User::Leave(appended);
            }
        }
    if (iScanNext < count)
        {
        return ETrue;
        }
    iInstalled.Reset();
    iRegistry.Close();
    iRegistryOpen = EFalse;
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
// (int8 each).
void CWunderlandMyStuff::ReadL(RFs& aFs, const TDesC& aPlatform)
    {
    TFileName path;
    FilePathL(aFs, path);
    RFileReadStream stream;
    User::LeaveIfError(stream.Open(aFs, path, EFileRead | EFileShareReadersOnly));
    CleanupClosePushL(stream);
    if (stream.ReadUint8L() != KFileVersion)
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
        Pending().AppendL(entry);
        CleanupStack::Pop(entry);
        }
    CleanupStack::PopAndDestroy(&stream);
    }

// Written to a temporary file first, so a failure never leaves half a file
void CWunderlandMyStuff::SaveL(RFs& aFs, const TDesC& aPlatform) const
    {
    TInt err = aFs.CreatePrivatePath(EDriveC);
    if (err != KErrNone && err != KErrAlreadyExists)
        {
        User::Leave(err);
        }
    TFileName path;
    FilePathL(aFs, path);
    TFileName temp(path);
    temp.Append(KTempSuffix);
    TRAP(err, WriteFileL(aFs, temp, aPlatform, Entries()));
    if (err == KErrNone)
        {
        err = aFs.Replace(temp, path);
        }
    if (err != KErrNone)
        {
        aFs.Delete(temp);
        User::Leave(err);
        }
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
