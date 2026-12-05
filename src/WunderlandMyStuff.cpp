#include "WunderlandApiClient.h"
#include "WunderlandApplication.h"
#include "WunderlandInstalled.h"
#include "WunderlandMyStuff.h"

namespace
    {
    const TInt KVersionGranularity = 32;
    const TInt KMaxBatch = 100;   // POST /updates takes at most 100 entries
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
    }

void CWunderlandMyStuff::ScanL()
    {
    Pending().ResetAndDestroy();
    iNext = 0;
    TRAPD(err, WunderlandInstalled::ListL(iUids, *iVersions));
    if (err != KErrNone)
        {
        iUids.Reset();
        iVersions->Reset();
        User::Leave(err);
        }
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
