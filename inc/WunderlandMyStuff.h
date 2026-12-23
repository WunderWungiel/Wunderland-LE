// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDMYSTUFF_H__
#define __WUNDERLANDMYSTUFF_H__

#include <e32base.h>
#include <badesca.h>
#include "WunderlandApiTypes.h"
#include "WunderlandSisRegistry.h"

class CWunderlandApiResponse;
class RFs;

// My stuff: the packages installed on the phone that the store has, from
// the SIS registry and POST /updates.
// StartScanL() and ScanStepL() read the registry a few packages at a time
// (it's synchronous: one step must not hold the UI up); NextBatchL() gives
// the next (at most 100) installed packages to send; AddResultsL() takes the answer to that batch;
// once NextBatchL() has nothing left, Finish() makes the results the list.
// The list stays as it was until then, so a reload doesn't empty it.
// The last list is kept in C:\private\E4F76EAD\mystuff.dat (SaveL), so the
// next start shows it at once (Load) while it's checked again.
// Order: Wunderland Store itself first when it has an update, then the
// other updates, then the different versions (versions the store can't
// compare), then the rest; by title within each. RecentAt() gives the most
// recently installed ones.
class CWunderlandMyStuff : public CBase
    {
public:
    enum TUpdate
        {
        EUpdateNone,
        EUpdateNewer,       // the store's version is higher
        EUpdateDifferent    // the versions couldn't be compared and differ
        };

    // One store item that is installed
    class CEntry : public CBase
        {
    public:
        ~CEntry();
        TInt iId;            // the store's content id
        HBufC* iTitle;       // owned
        HBufC* iCategory;    // owned; may be empty
        HBufC* iVersion;     // owned; the store's version, may be empty
        HBufC* iIconUrl;     // owned; may be empty
        TInt iRating;        // 0-5 whole stars
        TUpdate iUpdate;
        TBool iSelf;         // Wunderland Store itself
        TInt64 iInstalled;   // when it was installed (a TTime, UTC); 0: not known
        TUint32 iUid;        // the installed package's UID; 0: not known (an old kept list)
        };

    static CWunderlandMyStuff* NewL();
    ~CWunderlandMyStuff();

    // Starts reading the installed packages again: the list of UIDs now,
    // their versions in ScanStepL(). Drops the results of an earlier scan
    // that wasn't finished. Leaves if the registry can't be read.
    void StartScanL();
    // Reads the next few packages' versions. ETrue while more are left;
    // EFalse once all are read (the registry is closed then).
    TBool ScanStepL();
    // The next batch to send, into aBatch (emptied first; it points into
    // this object until the next StartScanL()). EFalse if all have been sent.
    TBool NextBatchL(RArray<TWunderlandInstalledApp>& aBatch);
    // The answer to the last batch. Leaves on an error response.
    void AddResultsL(const CWunderlandApiResponse& aResponse);
    // All batches are in: the results become the list, sorted.
    void Finish();

    // The list from the file, if it was saved for this platform ID (empty:
    // all platforms); EFalse and the list unchanged otherwise. Call it
    // only between loads.
    TBool Load(RFs& aFs, const TDesC& aPlatform);
    // Keeps the list in the file, for this platform ID.
    void SaveL(RFs& aFs, const TDesC& aPlatform) const;

    TInt Count() const;
    const CEntry& At(TInt aIndex) const;
    TInt UpdateCount() const;     // entries with an update (newer or different)
    // The most recently installed entries, the latest first. Those whose
    // time isn't known come last, in the list's order.
    enum { KMaxRecent = 3 };
    TInt RecentCount() const;     // KMaxRecent, or fewer if the list is shorter
    const CEntry& RecentAt(TInt aIndex) const;

private:
    CWunderlandMyStuff();
    void ConstructL();
    static TInt Compare(const CEntry& aFirst, const CEntry& aSecond);
    static TInt Rank(const CEntry& aEntry);
    TBool HasPending(TInt aId) const;
    void FindRecent();                              // iRecent for the list now
    TInt64 InstallTime(const Swi::RSisRegistryEntry& aEntry) const;
    void CloseRegistry();
    void ReadL(RFs& aFs, const TDesC& aPlatform);   // into Pending()
    RPointerArray<CEntry>& Pending();
    const RPointerArray<CEntry>& Entries() const;

private:
    // While scanning: the registry and every installed package's UID
    Swi::RSisRegistrySession iRegistry;
    TBool iRegistryOpen;
    RLibrary iRegistryLib;       // open along with iRegistry; for the install times
    TLibraryFunction iTimeStampL;   // NULL: this phone doesn't have it
    RArray<TUid> iInstalled;
    TInt iScanNext;              // the first one in iInstalled not read yet
    // From the last scan, the packages whose version was read: parallel
    RArray<TUint32> iUids;
    CDesCArrayFlat* iVersions;   // owned
    RArray<TInt64> iTimes;       // CEntry::iInstalled
    TInt iNext;                  // the first package not sent yet
    // Both owned. iLists[iShown] is the list; the other one collects the
    // results of this scan (Pending()). Finish() swaps them.
    RPointerArray<CEntry> iLists[2];
    TInt iShown;
    TInt iRecent[KMaxRecent];    // indexes into the list; the first RecentCount() are set
    };

#endif // __WUNDERLANDMYSTUFF_H__
