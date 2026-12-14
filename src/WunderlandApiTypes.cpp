// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include "WunderlandApiTypes.h"
#include "WunderlandJson.h"

namespace
    {
    // JSON keys
    _LIT8(KKeyCategory, "category");
    _LIT8(KKeyComparison, "comparison");
    _LIT8(KKeyContent, "content");
    _LIT8(KKeyContentType, "content_type");
    _LIT8(KKeyCount, "count");
    _LIT8(KKeyCurrent, "current");
    _LIT8(KKeyDescription, "description");
    _LIT8(KKeyDeviceName, "device_name");
    _LIT8(KKeyDirectUrl, "direct_url");
    _LIT8(KKeyDownload, "download");
    _LIT8(KKeyExternal, "external");
    _LIT8(KKeyHidden, "hidden");
    _LIT8(KKeyIconUrl, "icon_url");
    _LIT8(KKeyId, "id");
    _LIT8(KKeyLastUsedAt, "last_used_at");
    _LIT8(KKeyLinks, "links");
    _LIT8(KKeyMine, "mine");
    _LIT8(KKeyMyReview, "my_review");
    _LIT8(KKeyName, "name");
    _LIT8(KKeyPage, "page");
    _LIT8(KKeyPublisher, "publisher");
    _LIT8(KKeyRating, "rating");
    _LIT8(KKeyReview, "review");
    _LIT8(KKeyRevokedSessions, "revoked_sessions");
    _LIT8(KKeyRounded, "rounded");
    _LIT8(KKeyScreenshots, "screenshots");
    _LIT8(KKeyShowCategories, "show_categories");
    _LIT8(KKeySize, "size");
    _LIT8(KKeyText, "text");
    _LIT8(KKeyTitle, "title");
    _LIT8(KKeyToken, "token");
    _LIT8(KKeyTotal, "total");
    _LIT8(KKeyTotalPages, "total_pages");
    _LIT8(KKeyTypeId, "type_id");
    _LIT8(KKeyUid, "uid");
    _LIT8(KKeyUpdateAvailable, "update_available");
    _LIT8(KKeyUpdatedAt, "updated_at");
    _LIT8(KKeyUrl, "url");
    _LIT8(KKeyUser, "user");
    _LIT8(KKeyUsername, "username");
    _LIT8(KKeyVersion, "version");
    _LIT8(KKeyWeb, "web");

    _LIT(KComparisonNumeric, "numeric");
    _LIT(KComparisonString, "string");

    // NULL-safe member access
    const CWunderlandJsonValue* Get(const CWunderlandJsonValue* aObj, const TDesC8& aKey)
        {
        return aObj ? aObj->Member(aKey) : NULL;
        }

    const TDesC& Str(const CWunderlandJsonValue* aObj, const TDesC8& aKey)
        {
        return aObj ? aObj->MemberString(aKey) : KNullDesC();
        }

    TInt Int(const CWunderlandJsonValue* aObj, const TDesC8& aKey, TInt aDefault = 0)
        {
        return aObj ? aObj->MemberInt(aKey, aDefault) : aDefault;
        }

    TBool Bool(const CWunderlandJsonValue* aObj, const TDesC8& aKey)
        {
        return aObj ? aObj->MemberBool(aKey) : EFalse;
        }

    // Item aIndex of the array member aKey; NULL if out of range.
    const CWunderlandJsonValue* Item(const CWunderlandJsonValue* aObj, const TDesC8& aKey, TInt aIndex)
        {
        const CWunderlandJsonValue* array = Get(aObj, aKey);
        if (array && array->Type() == CWunderlandJsonValue::EArray
            && aIndex >= 0 && aIndex < array->Count())
            {
            return &array->At(aIndex);
            }
        return NULL;
        }

    TInt ArrayCount(const CWunderlandJsonValue* aObj, const TDesC8& aKey)
        {
        const CWunderlandJsonValue* array = Get(aObj, aKey);
        return (array && array->Type() == CWunderlandJsonValue::EArray) ? array->Count() : 0;
        }

    TInt Timestamp(const CWunderlandJsonValue* aObj, const TDesC8& aKey, TTime& aTime)
        {
        return WunderlandApi::ParseTimestamp(Str(aObj, aKey), aTime);
        }

    // aCount decimal digits at aPos, or -1
    TInt Digits(const TDesC& aText, TInt aPos, TInt aCount)
        {
        TInt value = 0;
        for (TInt i = aPos; i < aPos + aCount; ++i)
            {
            TUint c = aText[i];
            if (c < '0' || c > '9')
                {
                return -1;
                }
            value = value * 10 + (c - '0');
            }
        return value;
        }
    }

// ---------------------------------------------------------------------------

TInt WunderlandApi::ParseTimestamp(const TDesC& aText, TTime& aTime)
    {
    // 2026-11-17T10:04:00Z
    // 01234567890123456789
    const TInt KTimestampLength = 20;
    if (aText.Length() != KTimestampLength
        || aText[4] != '-' || aText[7] != '-' || aText[10] != 'T'
        || aText[13] != ':' || aText[16] != ':' || aText[19] != 'Z')
        {
        return KErrCorrupt;
        }
    TInt year = Digits(aText, 0, 4);
    TInt month = Digits(aText, 5, 2);
    TInt day = Digits(aText, 8, 2);
    TInt hour = Digits(aText, 11, 2);
    TInt minute = Digits(aText, 14, 2);
    TInt second = Digits(aText, 17, 2);
    if (year < 0 || month < 1 || month > 12 || day < 1 || hour < 0 || minute < 0 || second < 0)
        {
        return KErrCorrupt;
        }
    TDateTime dateTime;
    // TDateTime months and days count from 0.
    TInt err = dateTime.Set(year, static_cast<TMonth>(month - 1), day - 1, hour, minute, second, 0);
    if (err == KErrNone)
        {
        aTime = dateTime;
        }
    return err == KErrNone ? KErrNone : KErrCorrupt;
    }

// ---------------------------------------------------------------------------

TWunderlandPageMeta::TWunderlandPageMeta(const CWunderlandJsonValue* aJson) : iJson(aJson) {}
TInt TWunderlandPageMeta::Page() const        { return Int(iJson, KKeyPage); }
TInt TWunderlandPageMeta::Total() const       { return Int(iJson, KKeyTotal); }
TInt TWunderlandPageMeta::TotalPages() const  { return Int(iJson, KKeyTotalPages); }
TBool TWunderlandPageMeta::HasNextPage() const { return Page() < TotalPages(); }

// ---------------------------------------------------------------------------

TWunderlandServerInfo::TWunderlandServerInfo(const CWunderlandJsonValue* aJson) : iJson(aJson) {}
const TDesC& TWunderlandServerInfo::Link(const TDesC8& aName) const
    {
    return Str(Get(iJson, KKeyLinks), aName);
    }

// ---------------------------------------------------------------------------

TWunderlandUser::TWunderlandUser(const CWunderlandJsonValue* aJson) : iJson(aJson) {}
const TDesC& TWunderlandUser::Username() const  { return Str(iJson, KKeyUsername); }
// ---------------------------------------------------------------------------

TWunderlandLogin::TWunderlandLogin(const CWunderlandJsonValue* aJson) : iJson(aJson) {}
const TDesC& TWunderlandLogin::Token() const    { return Str(iJson, KKeyToken); }
TWunderlandUser TWunderlandLogin::User() const  { return TWunderlandUser(Get(iJson, KKeyUser)); }

// ---------------------------------------------------------------------------

TWunderlandContentType::TWunderlandContentType(const CWunderlandJsonValue* aJson) : iJson(aJson) {}
const TDesC& TWunderlandContentType::Id() const     { return Str(iJson, KKeyId); }
const TDesC& TWunderlandContentType::Name() const   { return Str(iJson, KKeyName); }
TBool TWunderlandContentType::ShowCategories() const { return Bool(iJson, KKeyShowCategories); }

// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------

TWunderlandCategory::TWunderlandCategory(const CWunderlandJsonValue* aJson) : iJson(aJson) {}
TInt TWunderlandCategory::Id() const             { return Int(iJson, KKeyId); }
const TDesC& TWunderlandCategory::Name() const   { return Str(iJson, KKeyName); }
const TDesC& TWunderlandCategory::TypeId() const { return Str(iJson, KKeyTypeId); }
// ---------------------------------------------------------------------------

TWunderlandRating::TWunderlandRating(const CWunderlandJsonValue* aJson) : iJson(aJson) {}

TInt TWunderlandRating::Count() const     { return Int(iJson, KKeyCount); }
TInt TWunderlandRating::Rounded() const   { return Int(iJson, KKeyRounded); }
TInt TWunderlandRating::Mine() const
    {
    const TInt mine = Int(iJson, KKeyMine);   // null: 0
    return (mine >= 1 && mine <= 5) ? mine : 0;
    }

const TDesC& TWunderlandRating::MyReviewText() const
    {
    return Str(Get(iJson, KKeyMyReview), KKeyText);
    }

// ---------------------------------------------------------------------------

TWunderlandReview::TWunderlandReview(const CWunderlandJsonValue* aJson) : iJson(aJson) {}
const TDesC& TWunderlandReview::Username() const   { return Str(iJson, KKeyUsername); }
TInt TWunderlandReview::Rating() const             { return Int(iJson, KKeyRating); }
const TDesC& TWunderlandReview::Text() const       { return Str(iJson, KKeyText); }
TInt TWunderlandReview::UpdatedAt(TTime& aTime) const { return Timestamp(iJson, KKeyUpdatedAt, aTime); }
// ---------------------------------------------------------------------------

TWunderlandDownload::TWunderlandDownload(const CWunderlandJsonValue* aJson) : iJson(aJson) {}
const TDesC& TWunderlandDownload::Url() const       { return Str(iJson, KKeyUrl); }
const TDesC& TWunderlandDownload::DirectUrl() const { return Str(iJson, KKeyDirectUrl); }
TInt TWunderlandDownload::Size() const              { return Int(iJson, KKeySize, KErrNotFound); }
TBool TWunderlandDownload::IsExternal() const       { return Bool(iJson, KKeyExternal); }

// ---------------------------------------------------------------------------

TWunderlandContent::TWunderlandContent(const CWunderlandJsonValue* aJson) : iJson(aJson) {}

TBool TWunderlandContent::IsValid() const
    {
    const CWunderlandJsonValue* id = Get(iJson, KKeyId);
    return id && id->IsInteger();
    }

TInt TWunderlandContent::Id() const                 { return Int(iJson, KKeyId); }
const TDesC& TWunderlandContent::Title() const      { return Str(iJson, KKeyTitle); }
const TDesC& TWunderlandContent::TypeId() const     { return Str(Get(iJson, KKeyContentType), KKeyId); }
const TDesC& TWunderlandContent::TypeName() const   { return Str(Get(iJson, KKeyContentType), KKeyName); }
const TDesC& TWunderlandContent::CategoryName() const { return Str(Get(iJson, KKeyCategory), KKeyName); }
const TDesC& TWunderlandContent::Publisher() const  { return Str(iJson, KKeyPublisher); }
const TDesC& TWunderlandContent::Version() const    { return Str(iJson, KKeyVersion); }
const TDesC& TWunderlandContent::IconUrl() const    { return Str(iJson, KKeyIconUrl); }
TWunderlandRating TWunderlandContent::Rating() const { return TWunderlandRating(Get(iJson, KKeyRating)); }
TWunderlandDownload TWunderlandContent::Download() const
    {
    return TWunderlandDownload(Get(iJson, KKeyDownload));
    }

const TDesC& TWunderlandContent::WebUrl() const     { return Str(Get(iJson, KKeyLinks), KKeyWeb); }
const TDesC& TWunderlandContent::Description() const { return Str(iJson, KKeyDescription); }
const TDesC& TWunderlandContent::Uid() const        { return Str(iJson, KKeyUid); }

TInt TWunderlandContent::UidValue(TUint32& aUid) const
    {
    const TDesC& uid = Uid();
    const TInt KUidLength = 10;   // "0x" + 8 hex digits
    if (uid.Length() != KUidLength || uid[0] != '0' || (uid[1] != 'x' && uid[1] != 'X'))
        {
        return KErrNotFound;
        }
    TLex lex(uid.Mid(2));
    TUint value = 0;
    if (lex.Val(value, EHex) != KErrNone || !lex.Eos())
        {
        return KErrNotFound;
        }
    aUid = value;
    return KErrNone;
    }

TInt TWunderlandContent::ScreenshotCount() const    { return ArrayCount(iJson, KKeyScreenshots); }

const TDesC& TWunderlandContent::ScreenshotUrl(TInt aIndex) const
    {
    return Str(Item(iJson, KKeyScreenshots, aIndex), KKeyUrl);
    }

// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------

TWunderlandUpdate::TWunderlandUpdate(const CWunderlandJsonValue* aJson) : iJson(aJson) {}
const TDesC& TWunderlandUpdate::Uid() const              { return Str(iJson, KKeyUid); }
TBool TWunderlandUpdate::HasContent() const
    {
    const CWunderlandJsonValue* content = Get(iJson, KKeyContent);
    return content && content->Type() == CWunderlandJsonValue::EObject;
    }

TWunderlandContent TWunderlandUpdate::Content() const
    {
    return TWunderlandContent(Get(iJson, KKeyContent));
    }

TWunderlandUpdate::TComparison TWunderlandUpdate::Comparison() const
    {
    const TDesC& comparison = Str(iJson, KKeyComparison);
    if (comparison == KComparisonNumeric) return EComparisonNumeric;
    if (comparison == KComparisonString) return EComparisonString;
    return EComparisonNone;
    }

TBool TWunderlandUpdate::UpdateAvailable() const { return Bool(iJson, KKeyUpdateAvailable); }

// ---------------------------------------------------------------------------

TWunderlandMyRating::TWunderlandMyRating(const CWunderlandJsonValue* aJson) : iJson(aJson) {}

TBool TWunderlandMyRating::IsValid() const
    {
    if (!iJson || iJson->Type() != CWunderlandJsonValue::EObject)
        {
        return EFalse;
        }
    const CWunderlandJsonValue* content = Get(iJson, KKeyContent);
    return content && content->Type() == CWunderlandJsonValue::EObject;
    }

TInt TWunderlandMyRating::Stars() const
    {
    const TInt stars = Int(iJson, KKeyRating);
    return (stars >= 1 && stars <= 5) ? stars : 0;
    }

TBool TWunderlandMyRating::HasReview() const
    {
    return Str(Get(iJson, KKeyReview), KKeyText).Length() > 0;   // null review: none
    }

TBool TWunderlandMyRating::ReviewHidden() const
    {
    return Bool(Get(iJson, KKeyReview), KKeyHidden);
    }

TWunderlandContent TWunderlandMyRating::Content() const
    {
    return TWunderlandContent(Get(iJson, KKeyContent));
    }

// ---------------------------------------------------------------------------

TWunderlandToken::TWunderlandToken(const CWunderlandJsonValue* aJson) : iJson(aJson) {}

TBool TWunderlandToken::IsValid() const
    {
    if (!iJson || iJson->Type() != CWunderlandJsonValue::EObject)
        {
        return EFalse;
        }
    const CWunderlandJsonValue* id = Get(iJson, KKeyId);
    return id && id->IsInteger();
    }

TInt TWunderlandToken::Id() const                   { return Int(iJson, KKeyId); }
const TDesC& TWunderlandToken::DeviceName() const   { return Str(iJson, KKeyDeviceName); }
TBool TWunderlandToken::IsCurrent() const           { return Bool(iJson, KKeyCurrent); }
TInt TWunderlandToken::LastUsedAt(TTime& aTime) const { return Timestamp(iJson, KKeyLastUsedAt, aTime); }

// ---------------------------------------------------------------------------

TWunderlandPasswordChange::TWunderlandPasswordChange(const CWunderlandJsonValue* aJson) : iJson(aJson) {}
TInt TWunderlandPasswordChange::RevokedSessions() const { return Int(iJson, KKeyRevokedSessions); }

// ---------------------------------------------------------------------------

TWunderlandInstalledApp::TWunderlandInstalledApp(TUint32 aUid, const TDesC& aVersion)
    : iUid(aUid), iVersion(aVersion)
    {
    }
