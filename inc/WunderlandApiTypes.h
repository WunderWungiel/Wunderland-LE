// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDAPITYPES_H__
#define __WUNDERLANDAPITYPES_H__

#include <e32base.h>

class CWunderlandJsonValue;

// Typed, read-only views over the objects of the Wunderland Store JSON API v1
// (docs/api.md in https://github.com/WunderWungiel/Wunderland-Store).
//
// A view holds a pointer into a parsed response and copies nothing, so it is
// only valid while that response (or the CWunderlandJsonValue taken from it)
// is alive. A view over NULL or over the wrong JSON type is allowed: every
// accessor then returns 0 / EFalse / KNullDesC. Unknown fields are ignored,
// as the API asks.
//
// Text accessors return the string as the server sent it. Fields that may be
// null in the API return KNullDesC for null.

namespace WunderlandApi
    {
    // Parses an API timestamp ("2026-11-17T10:04:00Z", UTC) into aTime.
    // Returns KErrCorrupt if aText isn't in that exact form.
    TInt ParseTimestamp(const TDesC& aText, TTime& aTime);
    }

// Pagination info for lists such as /content and /reviews ("meta").
class TWunderlandPageMeta
    {
public:
    TWunderlandPageMeta(const CWunderlandJsonValue* aJson);
    TInt Page() const;
    TInt Total() const;
    TInt TotalPages() const;
    TBool HasNextPage() const;   // Page() < TotalPages()
private:
    const CWunderlandJsonValue* iJson;
    };

// GET /
class TWunderlandServerInfo
    {
public:
    TWunderlandServerInfo(const CWunderlandJsonValue* aJson);
    const TDesC& Link(const TDesC8& aName) const;   // "latest", "terms", "privacy", ...
private:
    const CWunderlandJsonValue* iJson;
    };

// User account (GET /me, and "user" of POST /auth/token)
class TWunderlandUser
    {
public:
    TWunderlandUser(const CWunderlandJsonValue* aJson);
    const TDesC& Username() const;
private:
    const CWunderlandJsonValue* iJson;
    };

// POST /auth/token: the token (shown only here) and the user
class TWunderlandLogin
    {
public:
    TWunderlandLogin(const CWunderlandJsonValue* aJson);
    const TDesC& Token() const;      // opaque: store it as it is
    TWunderlandUser User() const;
private:
    const CWunderlandJsonValue* iJson;
    };

// Content type (GET /content-types)
class TWunderlandContentType
    {
public:
    TWunderlandContentType(const CWunderlandJsonValue* aJson);
    const TDesC& Id() const;          // "apps", "games", ...
    const TDesC& Name() const;
    TBool ShowCategories() const;     // EFalse: browse /content?type= directly
private:
    const CWunderlandJsonValue* iJson;
    };

// Category (GET /categories)
class TWunderlandCategory
    {
public:
    TWunderlandCategory(const CWunderlandJsonValue* aJson);
    TInt Id() const;
    const TDesC& Name() const;
    const TDesC& TypeId() const;
private:
    const CWunderlandJsonValue* iJson;
    };

// Rating: inside content items, and GET /content/{id}/rating (which adds
// the user's own rating).
class TWunderlandRating
    {
public:
    TWunderlandRating(const CWunderlandJsonValue* aJson);
    TInt Count() const;
    TInt Rounded() const;            // 0-5 whole stars, as the web store shows
    // The signed-in user's own rating, 1-5; 0 if none (or no token was
    // sent). Rating endpoint only.
    TInt Mine() const;
    const TDesC& MyReviewText() const;
private:
    const CWunderlandJsonValue* iJson;
    };

// Published written review (GET /content/{id}/reviews).
class TWunderlandReview
    {
public:
    TWunderlandReview(const CWunderlandJsonValue* aJson);
    const TDesC& Username() const;
    TInt Rating() const;              // 1-5 stars
    const TDesC& Text() const;         // plain text, '\n' line breaks
    TInt UpdatedAt(TTime& aTime) const; // last text edit, UTC
private:
    const CWunderlandJsonValue* iJson;
    };

// Download info of a content item.
class TWunderlandDownload
    {
public:
    TWunderlandDownload(const CWunderlandJsonValue* aJson);
    const TDesC& Url() const;         // use this one (redirects to the file)
    const TDesC& DirectUrl() const;   // informational only
    TInt Size() const;                // bytes, or KErrNotFound when unknown
    TBool IsExternal() const;         // hosted elsewhere: may need modern TLS, warn the user
private:
    const CWunderlandJsonValue* iJson;
    };

// Content item: a summary in lists, a detail from GET /content/{id}. The
// detail-only accessors return empty values on a summary.
class TWunderlandContent
    {
public:
    TWunderlandContent(const CWunderlandJsonValue* aJson);
    TBool IsValid() const;            // ETrue if this is an object with an id

    // Summary fields
    TInt Id() const;
    const TDesC& Title() const;
    const TDesC& TypeId() const;
    const TDesC& TypeName() const;
    const TDesC& CategoryName() const;
    const TDesC& Publisher() const;
    const TDesC& Version() const;     // KNullDesC if none; show as is
    const TDesC& IconUrl() const;
    TWunderlandRating Rating() const;
    TWunderlandDownload Download() const;
    const TDesC& WebUrl() const;

    // Detail fields
    const TDesC& Description() const;   // plain text, '\n' line breaks
    const TDesC& Uid() const;           // "0x2001C3A2" or KNullDesC
    TInt UidValue(TUint32& aUid) const; // Uid() as a number; KErrNotFound if none
    TInt ScreenshotCount() const;
    const TDesC& ScreenshotUrl(TInt aIndex) const;

private:
    const CWunderlandJsonValue* iJson;
    };

// One entry of the POST /updates result.
class TWunderlandUpdate
    {
public:
    enum TComparison
        {
        EComparisonNone,      // no matching item, or it has no version
        EComparisonNumeric,   // UpdateAvailable() means "newer"
        EComparisonString     // UpdateAvailable() means only "different"
        };

    TWunderlandUpdate(const CWunderlandJsonValue* aJson);
    const TDesC& Uid() const;
    TBool HasContent() const;
    TWunderlandContent Content() const;
    TComparison Comparison() const;
    TBool UpdateAvailable() const;
private:
    const CWunderlandJsonValue* iJson;
    };

// One entry of GET /me/ratings: the user's own rating of an item.
class TWunderlandMyRating
    {
public:
    TWunderlandMyRating(const CWunderlandJsonValue* aJson);
    TBool IsValid() const;            // ETrue if this is an object with a content object
    TInt Stars() const;               // 1-5; 0 if missing or out of range
    TBool HasReview() const;          // the user wrote a review with text
    TBool ReviewHidden() const;       // a moderator holds the review back
    TWunderlandContent Content() const;   // the item's summary
private:
    const CWunderlandJsonValue* iJson;
    };

// One entry of GET /me/tokens: a device the account is signed in on.
class TWunderlandToken
    {
public:
    TWunderlandToken(const CWunderlandJsonValue* aJson);
    TBool IsValid() const;            // ETrue if this is an object with an id
    TInt Id() const;                  // for StartRevokeTokenL()
    const TDesC& DeviceName() const;  // KNullDesC if none
    TBool IsCurrent() const;          // the token making the request: this phone
    TInt LastUsedAt(TTime& aTime) const;   // UTC; KErrCorrupt if missing
private:
    const CWunderlandJsonValue* iJson;
    };

// POST /me/password
class TWunderlandPasswordChange
    {
public:
    TWunderlandPasswordChange(const CWunderlandJsonValue* aJson);
    TInt RevokedSessions() const;     // other sessions signed out
private:
    const CWunderlandJsonValue* iJson;
    };

// One installed app for POST /updates.
class TWunderlandInstalledApp
    {
public:
    TWunderlandInstalledApp(TUint32 aUid, const TDesC& aVersion);
    TUint32 iUid;
    TPtrC iVersion;   // "2.09(0)" or "1.4.0"; 1-64 characters
    };

#endif // __WUNDERLANDAPITYPES_H__
