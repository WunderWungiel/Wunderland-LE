#ifndef __WUNDERLANDMYSTUFF_H__
#define __WUNDERLANDMYSTUFF_H__

#include <e32base.h>
#include <badesca.h>
#include "WunderlandApiTypes.h"

class CWunderlandApiResponse;

// My stuff: the packages installed on the phone that the store has, from
// the SIS registry and POST /updates.
// ScanL() reads the registry; NextBatchL() gives the next (at most 100)
// installed packages to send; AddResultsL() takes the answer to that batch;
// once NextBatchL() has nothing left, Finish() makes the results the list.
// The list stays as it was until then, so a reload doesn't empty it.
// Order: Wunderland Store itself first when it has an update, then the
// other updates, then the different versions (versions the store can't
// compare), then the rest; by title within each.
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
        };

    static CWunderlandMyStuff* NewL();
    ~CWunderlandMyStuff();

    // Reads the installed packages again; drops the results of an earlier
    // scan that wasn't finished. Leaves if the registry can't be read.
    void ScanL();
    // The next batch to send, into aBatch (emptied first; it points into
    // this object until the next ScanL()). EFalse if all have been sent.
    TBool NextBatchL(RArray<TWunderlandInstalledApp>& aBatch);
    // The answer to the last batch. Leaves on an error response.
    void AddResultsL(const CWunderlandApiResponse& aResponse);
    // All batches are in: the results become the list, sorted.
    void Finish();

    TInt Count() const;
    const CEntry& At(TInt aIndex) const;
    TInt UpdateCount() const;     // entries with an update (newer or different)

private:
    CWunderlandMyStuff();
    void ConstructL();
    static TInt Compare(const CEntry& aFirst, const CEntry& aSecond);
    static TInt Rank(const CEntry& aEntry);
    TBool HasPending(TInt aId) const;
    RPointerArray<CEntry>& Pending();
    const RPointerArray<CEntry>& Entries() const;

private:
    // From the last ScanL(): parallel
    RArray<TUint32> iUids;
    CDesCArrayFlat* iVersions;   // owned
    TInt iNext;                  // the first package not sent yet
    // Both owned. iLists[iShown] is the list; the other one collects the
    // results of this scan (Pending()). Finish() swaps them.
    RPointerArray<CEntry> iLists[2];
    TInt iShown;
    };

#endif // __WUNDERLANDMYSTUFF_H__
