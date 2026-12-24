// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <akndef.h>
#include <aknappui.h>
#include <avkon.hrh>
#include <avkon.rsg>
#include <eikbtgpc.h>
#include <eikenv.h>
#include <eikon.hrh>
#include <gdi.h>
#include <aknnotewrappers.h>
#include <aknwaitdialog.h>
#include <aknmessagequerydialog.h>
#include <aknpopupheadingpane.h>
#include <aknlistquerydialog.h>
#include <aknquerydialog.h>
#include <badesca.h>
#include "WunderlandAccountPage.h"
#include "WunderlandAccountStore.h"
#include "WunderlandDeviceName.h"
#include "WunderlandApiTypes.h"
#include "WunderlandAppList.h"
#include "WunderlandApplication.h"
#include "WunderlandBrowser.h"
#include "WunderlandCategoryList.h"
#include "WunderlandContainer.h"
#include "WunderlandContentListPage.h"
#include "WunderlandContentTypePage.h"
#include "WunderlandDrawUtils.h"
#include "WunderlandItemPage.h"
#include "WunderlandLE_0xE4F76EAD.rsg"
#include "WunderlandScreenshotViewer.h"
#include "WunderlandDescriptionPage.h"
#include "WunderlandReviewsPage.h"
#include "WunderlandSearchPage.h"
#include "WunderlandSearchResultsPage.h"
#include "WunderlandFormPage.h"
#include "WunderlandDrives.h"
#include "WunderlandSettings.h"
#include "WunderlandSettingsPage.h"
#include "WunderlandMyStuff.h"
#include "WunderlandChoicePage.h"
#include "WunderlandTabBar.h"
#include "WunderlandTooltip.h"

namespace
    {
    const TInt KCategoryGranularity = 16;
    const TInt KTooltipTimeout = 1000000;   // microseconds the tab tooltip stays up
    const TInt KPageSize = 10;              // entries per loaded page (the API's default)
    const TInt KReferenceMaxAge = 1;        // hours categories are kept (the API's max-age)
    const TInt KRelatedLimit = 10;          // related items asked for (the API's default)
    const TInt KMaxItemHistory = 20;        // item pages Back can return to
    const TInt KItemTitleGranularity = 4;

    using WunderlandDraw::KLoadingText;
    using WunderlandDraw::KLoadFailedText;
    _LIT(KNoContentTypes, "No content types");
    _LIT(KNoCategories, "No categories");

    _LIT8(KLinkLatest, "latest");           // GET /: links.latest, the home list
    _LIT8(KLinkTerms, "terms");             // GET /: the legal pages (web pages)
    _LIT8(KLinkPrivacy, "privacy");
    _LIT8(KLinkCopyright, "copyright");
    _LIT(KNoLegalPage, "Can't open this page now. Check the connection and try again from Home.");
    _LIT(KPageParams, "page=%d&per_page=%d");
    const TInt KMaxPageParams = 40;         // KPageParams with two 32-bit numbers
    _LIT(KPlatformParam, "&platform=");
    const TInt KMaxPlatformParam = 32;      // KPlatformParam and the longest id
    const TInt KMaxDownloadName = 64;       // characters of a downloaded file's name

    _LIT(KNoDownload, "This item has no file to download");
    _LIT(KDownloadBusy, "Another download is running. Wait for it to finish or cancel it.");

    // Signing in and out
    _LIT(KSigningIn, "Signing in");
    _LIT(KEnterEmailPassword, "Enter your e-mail address and password");
    _LIT(KWrongCredentials, "Wrong e-mail address or password");
    _LIT(KNotConfirmed, "Your account isn't confirmed yet. Open the link in the e-mail we sent you, then sign in.");
    _LIT(KCheckFields, "Check your e-mail address and password");
    _LIT(KSignInNoConnection, "Can't connect to the store. Check the connection and try again.");
    _LIT(KSignInFailed, "Can't sign in now. Try again later.");
    _LIT(KSignedOutByServer, "You have been signed out. Please sign in again.");
    _LIT(KCodeInvalidCredentials, "invalid_credentials");   // error.code of POST /auth/token
    _LIT(KCodeEmailNotConfirmed, "email_not_confirmed");
    _LIT(KCodeInvalidParameter, "invalid_parameter");

    // Signing up (POST /auth/register)
    _LIT(KCreatingAccount, "Creating account");
    _LIT(KEnterSignUpFields, "Enter a username, e-mail address and password");
    _LIT(KBadUsername, "A username has 7 or more letters (A-Z) and digits, and nothing else");
    _LIT(KPasswordTooLong, "The password is too long");
    _LIT(KCheckUsername, "Check your username");
    _LIT(KCheckEmail, "Check your e-mail address");
    _LIT(KCheckPassword, "Check your password");
    _LIT(KCheckSignUpFields, "Check your username, e-mail address and password");
    _LIT(KEmailTaken, "There's already an account with this e-mail address");
    _LIT(KUsernameTaken, "This username is taken. Choose another one.");
    _LIT(KMailUnavailable, "Can't send the confirmation e-mail now. No account was created. Try again later.");
    _LIT(KSignUpFailed, "Can't create the account now. Try again later.");
    _LIT(KAccountCreatedTitle, "Account created");
    _LIT(KAccountCreated, "We sent a link to %S. Open it within 24 hours to confirm your account, then sign in.");
    _LIT(KCodeConflict, "conflict");
    _LIT(KCodeMailUnavailable, "mail_unavailable");
    _LIT(KFieldUsername, "username");
    _LIT(KFieldEmail, "email");
    _LIT(KFieldPassword, "password");
    const TInt KMinUsername = 7;   // the store's rule

    // Forgot password (POST /auth/password-reset)
    _LIT(KSendingResetLink, "Sending");
    _LIT(KEnterEmail, "Enter your e-mail address");
    _LIT(KResetSentTitle, "Forgot password");
    // The API's own wording: the answer doesn't say whether the address has an account
    _LIT(KResetSent, "If an account with that e-mail address exists, we've sent it a link to reset the password.");
    _LIT(KResetFailed, "Can't send the e-mail now. Try again later.");
    _LIT(KItemFileName, "item%d");          // when the URL gives no usable name

    // Rating an item (PUT /content/{id}/rating)
    _LIT(KSendingRating, "Submitting review");
    _LIT(KChooseStars, "Choose 1 to 5 stars");
    _LIT(KSignInToRate, "Sign in to rate. You can sign in on the Account tab.");
    _LIT(KRated, "Thanks for your feedback");
    _LIT(KReviewTextParameter, "review_text");
    _LIT(KInvalidReview, "Use valid review text up to 2,000 characters.");
    _LIT(KRateGone, "This item is no longer in the store");
    _LIT(KRateFailed, "Can't submit now. Try again later.");
    // Taking a rating back (DELETE /content/{id}/rating)
    _LIT(KDeleteRatingQuery, "Delete your rating and review?");
    _LIT(KDeletingRating, "Deleting");
    _LIT(KRatingDeleted, "Rating deleted");
    _LIT(KDeleteRatingFailed, "Can't delete the rating now. Try again later.");
    _LIT(KMyStuffTitle, "My stuff");
    _LIT(KUpdatesTitle, "Updates");
    _LIT(KMyRatingsTitle, "My ratings");
    _LIT(KNoRatings, "You haven't rated anything yet");
    _LIT(KReviewHidden, "Review hidden by a moderator");
    _LIT(KWithReview, "With review");
    // Changing the password (POST /me/password)
    _LIT(KChangingPassword, "Changing password");
    _LIT(KFillAllThree, "Fill in all three fields.");
    _LIT(KPasswordsDontMatch, "The new passwords don't match.");
    _LIT(KPasswordChanged, "Password changed.");
    _LIT(KPasswordChangedOne, "Password changed. Signed out on 1 other device.");
    _LIT(KPasswordChangedMany, "Password changed. Signed out on %d other devices.");
    const TInt KMaxChangedNote = 64;   // KPasswordChangedMany with a 32-bit number
    _LIT(KWrongCurrentPassword, "The current password is wrong.");
    _LIT(KCheckNewPassword, "Check the new password.");
    _LIT(KChangePasswordFailed, "Can't change the password now. Try again later.");
    // My devices (GET /me/tokens, DELETE /me/tokens/{id})
    _LIT(KMyDevicesTitle, "My devices");
    _LIT(KMyDevicesHeading, "Signed in on");
    _LIT(KDevicesFailed, "Loading failed. Select to retry");
    _LIT(KThisPhone, "This phone");   // also Show apps for's choice
    _LIT(KUnknownDevice, "Unknown device");
    _LIT(KSignOutThisPhone, "Sign out of this phone?");
    _LIT(KSignOutDevice, "Sign out %S?");
    _LIT(KSigningOutDevice, "Signing out");
    _LIT(KDeviceSignedOut, "%S signed out");
    _LIT(KRevokeFailed, "Can't sign that device out now. Try again later.");
    const TInt KDeviceGranularity = 4;
    const TInt KMaxDateText = 16;   // "30 Sep 2026"
    // English month abbreviations, whatever the phone's language (TMonth order)
    const TText* const KMonthNames[] =
        {
        _S("Jan"), _S("Feb"), _S("Mar"), _S("Apr"), _S("May"), _S("Jun"),
        _S("Jul"), _S("Aug"), _S("Sep"), _S("Oct"), _S("Nov"), _S("Dec")
        };
    _LIT(KDateFormat, "%d %S %d");
    _LIT(KCodeUnauthorized, "unauthorized");
    _LIT(KCodeNotFound, "not_found");

    // The last segment of a URL ("handynotes.sis" of .../files/handynotes.sis),
    // keeping only ASCII letters, digits, '.', '-' and '_', so it's a safe file
    // name; empty if nothing is left.
    void FileNameFromUrl(const TDesC& aUrl, TDes& aName)
        {
        aName.Zero();
        TPtrC url(aUrl);
        TInt end = url.Locate('?');
        if (end >= 0)
            {
            url.Set(url.Left(end));
            }
        end = url.Locate('#');
        if (end >= 0)
            {
            url.Set(url.Left(end));
            }
        const TInt slash = url.LocateReverse('/');
        if (slash >= 0)
            {
            url.Set(url.Mid(slash + 1));
            }
        for (TInt i = 0; i < url.Length() && aName.Length() < aName.MaxLength(); ++i)
            {
            const TUint c = url[i];
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')
                || c == '.' || c == '-' || c == '_')
                {
                aName.Append(c);
                }
            }
        if (aName.Length() > 0 && aName[0] == '.')
            {
            aName.Zero();   // no name, only an extension (or "..")
            }
        }

    // The store's username rule: 7 or more ASCII letters and digits.
    TBool IsValidUsername(const TDesC& aName)
        {
        if (aName.Length() < KMinUsername)
            {
            return EFalse;
            }
        for (TInt i = 0; i < aName.Length(); ++i)
            {
            const TUint c = aName[i];
            if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')))
                {
                return EFalse;
                }
            }
        return ETrue;
        }

    // aText's length in UTF-8, as the store counts a password's.
    TInt Utf8Length(const TDesC& aText)
        {
        TInt bytes = 0;
        const TInt length = aText.Length();
        for (TInt i = 0; i < length; ++i)
            {
            const TUint c = aText[i];
            if (c < 0x80)
                {
                bytes += 1;
                }
            else if (c < 0x800)
                {
                bytes += 2;
                }
            else if (c >= 0xD800 && c <= 0xDFFF)
                {
                bytes += 2;   // half of a surrogate pair, 4 bytes in all
                }
            else
                {
                bytes += 3;
                }
            }
        return bytes;
        }
    }

CWunderlandContainer* CWunderlandContainer::NewL(const TRect& aRect)
    {
    CWunderlandContainer* self = new (ELeave) CWunderlandContainer;
    CleanupStack::PushL(self);
    self->ConstructL(aRect);
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandContainer::CWunderlandContainer()
    : iMyRatingsKeepRow(-1), iCurrentDevice(-1), iOverlay(EOverlayNone), iItemReturn(EOverlayNone), iItemReturnRow(-1), iOpenType(-1),
      iListType(-1), iCategoriesWanted(-1), iCategoriesLoading(-1)
    {
    }

CWunderlandContainer::CContentType* CWunderlandContainer::CContentType::NewLC(
    const TDesC& aId, const TDesC& aName, TBool aShowCategories)
    {
    CContentType* self = new (ELeave) CContentType;
    CleanupStack::PushL(self);
    self->ConstructL(aId, aName);
    self->iShowCategories = aShowCategories;
    return self;
    }

void CWunderlandContainer::CContentType::ConstructL(const TDesC& aId, const TDesC& aName)
    {
    iId = aId.AllocL();
    iName = aName.AllocL();
    }

CWunderlandContainer::CContentType::~CContentType()
    {
    iCategoryIds.Close();
    delete iCategoryNames;
    delete iName;
    delete iId;
    }

void CWunderlandContainer::ConstructL(const TRect& aRect)
    {
    CreateWindowL();

    iTabBar = CWunderlandTabBar::NewL(*this);
    iTabBar->SetObserver(this);
    iAppList = CWunderlandAppList::NewL(*this);
    iAppList->SetObserver(this);
    _LIT(KHomeTitle, "Latest");
    iAppList->SetTitle(KHomeTitle);
    iCategoryList = CWunderlandCategoryList::NewL(*this);
    iCategoryList->SetObserver(this);
    iCategoryList->SetRetryObserver(this);
    iSearchPage = CWunderlandSearchPage::NewL(*this, *this);
    iSearchPage->SetObserver(this);
    iAccountPage = CWunderlandAccountPage::NewL(*this);
    iAccountPage->SetObserver(this);
    iSignInPage = CWunderlandFormPage::NewL(*this, CWunderlandFormPage::EFormSignIn);
    iSignInPage->MakeVisible(EFalse);
    iSignInPage->SetObserver(this);
    iSignUpPage = CWunderlandFormPage::NewL(*this, CWunderlandFormPage::EFormSignUp);
    iSignUpPage->MakeVisible(EFalse);
    iSignUpPage->SetObserver(this);
    iChangePasswordPage = CWunderlandFormPage::NewL(*this, CWunderlandFormPage::EFormChangePassword);
    iChangePasswordPage->MakeVisible(EFalse);
    iChangePasswordPage->SetObserver(this);
    iSettingsPage = CWunderlandSettingsPage::NewL(*this);
    iSettingsPage->MakeVisible(EFalse);
    iSettingsPage->SetObserver(this);
    iChoicePage = CWunderlandChoicePage::NewL(*this);
    iChoicePage->MakeVisible(EFalse);
    iChoicePage->SetObserver(this);
    iDevicesPage = CWunderlandChoicePage::NewL(*this);
    iDevicesPage->MakeVisible(EFalse);
    iDevicesPage->SetObserver(this);
    iDevicesPage->SetRetryObserver(this);
    iDevicesPage->SetChoiceMode(EFalse);
    iDeviceNames = new (ELeave) CDesCArrayFlat(KDeviceGranularity);
    iContentTypePage = CWunderlandContentTypePage::NewL(*this);
    iContentTypePage->SetObserver(this);
    iContentTypePage->SetRetryObserver(this);
    iContentTypePage->MakeVisible(EFalse);
    iResultsPage = CWunderlandSearchResultsPage::NewL(*this, *this);
    iResultsPage->MakeVisible(EFalse);
    iResultsPage->SetObserver(this);
    iListPage = CWunderlandContentListPage::NewL(*this);
    iListPage->MakeVisible(EFalse);
    iListPage->List().SetObserver(this);
    iMyStuffPage = CWunderlandContentListPage::NewL(*this);
    iMyStuffPage->MakeVisible(EFalse);
    iMyStuffPage->SetTitleL(KMyStuffTitle);
    iMyStuffPage->List().SetObserver(this);
    iMyRatingsPage = CWunderlandContentListPage::NewL(*this);
    iMyRatingsPage->MakeVisible(EFalse);
    iMyRatingsPage->SetTitleL(KMyRatingsTitle);
    iMyRatingsPage->List().SetObserver(this);
    iMyStuff = CWunderlandMyStuff::NewL();
    iItemPage = CWunderlandItemPage::NewL(*this);
    iItemPage->MakeVisible(EFalse);
    iItemPage->SetObserver(this);
    iItemPage->SetRetryObserver(this);
    iItemPage->SetItemObserver(this);
    iViewer = CWunderlandScreenshotViewer::NewL(*this, *iItemPage);
    iViewer->MakeVisible(EFalse);
    iDescPage = CWunderlandDescriptionPage::NewL(*this);
    iDescPage->MakeVisible(EFalse);
    iReviewsPage = CWunderlandReviewsPage::NewL(*this, *iItemPage);
    iReviewsPage->MakeVisible(EFalse);
    iReviewsPage->SetObserver(this);
    iItemTitles = new (ELeave) CDesCArrayFlat(KItemTitleGranularity);
    iTooltip = CWunderlandTooltip::NewL(*this);
    iTooltip->MakeVisible(EFalse);
    iTooltipTimer = CPeriodic::NewL(CActive::EPriorityStandard);
    iAccountCreated = new (ELeave) CAsyncCallBack(
        TCallBack(CWunderlandContainer::AccountCreatedCallBack, this), CActive::EPriorityStandard);
    iResetSent = new (ELeave) CAsyncCallBack(
        TCallBack(CWunderlandContainer::ResetSentCallBack, this), CActive::EPriorityStandard);
    // Idle: after the redraw of Home's first page, since the registry is read
    // on this thread
    iStuffStart = new (ELeave) CAsyncCallBack(
        TCallBack(CWunderlandContainer::StuffStartCallBack, this), CActive::EPriorityIdle);
    iStuffScan = CIdle::NewL(CActive::EPriorityIdle);   // after input, redraws and the network
    iApi = CWunderlandApiClient::NewL(*this);
    iInstaller = CWunderlandInstaller::NewL(*this);
    iUninstaller = CWunderlandUninstaller::NewL(*this);
    iDeviceName = CWunderlandDeviceName::NewL();
    iHomeIcons = CWunderlandIconLoader::NewL(*iAppList, *iApi, *this);
    iResultsIcons = CWunderlandIconLoader::NewL(iResultsPage->List(), *iApi, *this);
    iListIcons = CWunderlandIconLoader::NewL(iListPage->List(), *iApi, *this);
    iItemIcons = CWunderlandIconLoader::NewL(*iItemPage, *iApi, *this);
    iRelatedIcons = CWunderlandIconLoader::NewL(iItemPage->List(), *iApi, *this);
    iShotIcons = CWunderlandIconLoader::NewL(*iViewer, *iApi, *this);
    iStuffIcons = CWunderlandIconLoader::NewL(iMyStuffPage->List(), *iApi, *this);
    iMyRatingsIcons = CWunderlandIconLoader::NewL(iMyRatingsPage->List(), *iApi, *this);
    EnableDragEvents();   // touch scrolling of the list

    iHomeFeed.iList = iAppList;
    iHomeFeed.iIcons = iHomeIcons;
    iResultsFeed.iList = &iResultsPage->List();
    iResultsFeed.iIcons = iResultsIcons;
    iListFeed.iList = &iListPage->List();
    iListFeed.iIcons = iListIcons;
    iRelatedFeed.iList = &iItemPage->List();
    iRelatedFeed.iIcons = iRelatedIcons;
    iMyRatingsFeed.iList = &iMyRatingsPage->List();
    iMyRatingsFeed.iIcons = iMyRatingsIcons;
    iAppList->SetLoader(this);
    iResultsPage->List().SetLoader(this);
    iListPage->List().SetLoader(this);
    iRelatedFeed.iList->SetLoader(this);
    iMyRatingsFeed.iList->SetLoader(this);

    UpdatePage();

    SetRect(aRect);   // lays out the children via SizeChanged()
    // Before the first list request: they all send it
    RFs& fs = iEikonEnv->FsSession();
    iPhonePlatform = WunderlandPlatform::Detect(fs);
    const TInt platform = WunderlandSettings::Platform(fs);
    iPlatform = (platform == WunderlandSettings::KPlatformAuto)
        ? iPhonePlatform : static_cast<WunderlandPlatform::TPlatform>(platform);
    iListSort = WunderlandSettings::ListSort(fs);
    LoadAccount();    // before any request: GET /me goes first
    // The first page loads once the app is up; its first entry then gets the
    // highlight, like Ovi Store (FocusFirstRow).
    ResetFeed(iHomeFeed);
    LoadContentTypes();   // the Categories tab; the first request may ask for an access point
    ActivateL();
    // ActivateL() only reaches the page that is a component control right
    // now; a page that isn't activated ignores its own DrawDeferred() calls.
    iAppList->ActivateL();
    iCategoryList->ActivateL();
    iSearchPage->ActivateL();
    iAccountPage->ActivateL();
    iSignInPage->ActivateL();
    iSignUpPage->ActivateL();
    iChangePasswordPage->ActivateL();
    iSettingsPage->ActivateL();
    iChoicePage->ActivateL();
    iDevicesPage->ActivateL();
    iContentTypePage->ActivateL();
    iResultsPage->ActivateL();
    iListPage->ActivateL();
    iMyStuffPage->ActivateL();
    iMyRatingsPage->ActivateL();
    iItemPage->ActivateL();
    iViewer->ActivateL();
    iDescPage->ActivateL();
    iReviewsPage->ActivateL();
    // The list kept from the last run, until the load after Home's first
    // page checks it again
    if (iMyStuff->Load(fs, PlatformId()))
        {
        iStuffShown = ETrue;
        TRAP_IGNORE(ShowMyStuffL());   // only leaves on OOM: the Loading row stays
        }
    }

CWunderlandContainer::~CWunderlandContainer()
    {
    delete iWaitNote;    // NULLs iWaitNote; no callback after this
    WipeLogin();
    WipeChangePassword();
    delete iAccountCreated;   // cancels it
    delete iResetSent;        // cancels it
    delete iStuffStart;       // cancels it
    delete iStuffScan;        // cancels it; before iMyStuff
    delete iCreatedEmail;
    delete iDeviceName;
    if (iToken)
        {
        iToken->Des().FillZ();
        delete iToken;
        }
    if (iLogoutToken)
        {
        iLogoutToken->Des().FillZ();   // not sent: it expires on the server
        delete iLogoutToken;
        }
    delete iInstaller;   // closes its note and installer; no callback after this
    delete iUninstaller;   // cancels a running uninstall; no callback after this
    delete iDownloadUrl;
    delete iDownloadName;
    delete iWebUrl;
    delete iResultsIcons;   // uses iApi and the results list
    delete iHomeIcons;      // uses iApi and the Home list
    delete iListIcons;      // uses iApi and the entry list
    delete iItemIcons;      // uses iApi and the item page
    delete iRelatedIcons;   // uses iApi and the related items
    delete iShotIcons;      // uses iApi and the viewer
    delete iStuffIcons;     // uses iApi and the My stuff page
    delete iMyRatingsIcons; // uses iApi and the My ratings page
    delete iMyStuff;
    delete iApi;   // cancels a request, so no callback reaches a half-deleted container
    iContentTypes.ResetAndDestroy();
    delete iLatestUrl;
    delete iTermsUrl;
    delete iPrivacyUrl;
    delete iCopyrightUrl;
    if (iTooltipTimer)
        {
        iTooltipTimer->Cancel();
        }
    delete iTooltipTimer;
    delete iTooltip;
    iItemIds.Close();
    delete iItemTitles;
    delete iViewer;         // uses the item page
    delete iDescPage;
    delete iReviewsPage;   // uses the item page's star images
    delete iItemPage;
    delete iListPage;
    delete iMyStuffPage;
    delete iMyRatingsPage;
    delete iResultsPage;
    delete iContentTypePage;
    delete iSearchPage;
    delete iChoicePage;
    delete iDevicesPage;
    iDeviceIds.Close();
    delete iDeviceNames;
    delete iRevokeName;
    delete iSettingsPage;
    iChoiceValues.Close();
    delete iChangePasswordPage;
    delete iSignUpPage;
    delete iSignInPage;
    delete iAccountPage;
    delete iCategoryList;
    delete iAppList;
    delete iTabBar;
    }

// ---------------------------------------------------------------------------
// Paged loading

CWunderlandContainer::TFeed* CWunderlandContainer::FeedFor(const CWunderlandAppList& aList)
    {
    if (&aList == iHomeFeed.iList)
        {
        return &iHomeFeed;
        }
    if (&aList == iResultsFeed.iList)
        {
        return &iResultsFeed;
        }
    if (&aList == iListFeed.iList)
        {
        return &iListFeed;
        }
    if (&aList == iRelatedFeed.iList)
        {
        return &iRelatedFeed;
        }
    if (&aList == iMyRatingsFeed.iList)
        {
        return &iMyRatingsFeed;
        }
    return NULL;
    }

void CWunderlandContainer::ResetFeed(TFeed& aFeed)
    {
    aFeed.iIcons->Reset();   // cancels an icon request; the rows go below
    if (iLoading == &aFeed)
        {
        iApi->CancelRequest();   // the running request is this feed's
        iLoading = NULL;
        }
    aFeed.iNextPage = 0;
    aFeed.iWanted = EFalse;
    aFeed.iList->Reset();
    if (&aFeed == &iMyRatingsFeed)
        {
        aFeed.iList->SetTitle(KNullDesC);   // "You haven't rated anything yet" goes
        }
    aFeed.iList->SetMoreAvailable(ETrue);   // the list asks for the first page
    StartNextRequest();   // something may have been waiting for the cancelled page
    }

// The list calls this when the user nears its end. If the page can't start,
// StartNextLoad() shows the retry row.
void CWunderlandContainer::HandleLoadMoreL(CWunderlandAppList& aList)
    {
    TFeed* feed = FeedFor(aList);
    if (!feed)
        {
        User::Leave(KErrNotFound);   // the list shows the "loading failed" row
        }
    feed->iWanted = ETrue;
    StartNextRequest();
    }

// One page at a time, through the API client; while it runs another request
// the page waits for StartNextRequest(). The list on screen goes first.
void CWunderlandContainer::StartNextLoad()
    {
    if (iLoading || iApi->IsBusy())
        {
        return;   // StartNextLoad() runs again when the client is idle
        }
    TFeed* feed = OpenFeed();
    if (!feed || !feed->iWanted)
        {
        feed = NULL;
        TFeed* const others[] = { &iHomeFeed, &iListFeed, &iResultsFeed, &iRelatedFeed, &iMyRatingsFeed };
        const TInt count = sizeof(others) / sizeof(others[0]);
        for (TInt i = 0; i < count && !feed; ++i)
            {
            if (others[i]->iWanted)
                {
                feed = others[i];
                }
            }
        }
    if (!feed)
        {
        return;
        }
    feed->iWanted = EFalse;
    TRAPD(err, StartLoadL(*feed));
    if (err == KErrNone)
        {
        iLoading = feed;
        }
    else
        {
        feed->iList->SetLoadFailed();   // offers a retry
        }
    }

// Search results: GET /content?q=&page=&per_page=. An entry list:
// GET /content?category= (the category's own type is implied; sending the
// type too only risks a 400) or ?type=. Both in the "Sort by" order. Related items: GET
// /content/{id}/related, one page. Home: links.latest with
// &page=&per_page= added, as the API asks (never a path of our own). All of
// them with the platform (PlatformId), unless it's all platforms. Before
// the first page GET / for the link, after which Home's page is wanted again
// (ServerInfoLoadedL). Both are answered in ApiResponseL().
void CWunderlandContainer::StartLoadL(TFeed& aFeed)
    {
    if (&aFeed == &iMyRatingsFeed)
        {
        // Leaves KErrNotReady when signed out: the list shows its retry row
        iApi->StartMyRatingsL(aFeed.iNextPage + 1, KPageSize);   // the API counts pages from 1
        return;
        }
    if (&aFeed == &iHomeFeed && !iLatestUrl)
        {
        iApi->StartServerInfoL();
        return;
        }
    if (&aFeed == &iHomeFeed && iLatestUrl->Length() > 0)
        {
        HBufC* url = HBufC::NewLC(iLatestUrl->Length() + 1 + KMaxPageParams + KMaxPlatformParam);
        TPtr ptr(url->Des());
        ptr.Copy(*iLatestUrl);
        ptr.Append(ptr.Locate('?') == KErrNotFound ? '?' : '&');
        ptr.AppendFormat(KPageParams, aFeed.iNextPage + 1, KPageSize);   // the API counts pages from 1
        if (PlatformId().Length() > 0)
            {
            ptr.Append(KPlatformParam);
            ptr.Append(PlatformId());
            }
        iApi->StartUrlL(*url, EWunderlandApiContentList);
        CleanupStack::PopAndDestroy(url);
        return;
        }
    if (&aFeed == &iRelatedFeed)
        {
        const TInt id = ItemId();
        if (id <= 0)
            {
            User::Leave(KErrNotFound);   // the item page was closed
            }
        iApi->StartRelatedL(id, PlatformId(), KRelatedLimit);
        return;
        }
    TWunderlandContentQuery query;
    if (&aFeed == &iResultsFeed)
        {
        query.iSearch.Set(iSearchQuery);
        }
    else if (&aFeed == &iListFeed)
        {
        if (iListType < 0 || iListType >= iContentTypes.Count())
            {
            User::Leave(KErrNotFound);   // the content types were reloaded
            }
        if (iListCategory > 0)
            {
            query.iCategory = iListCategory;
            }
        else
            {
            query.iType.Set(*iContentTypes[iListType]->iId);
            }
        }
    else
        {
        // A server without links.latest: the same list, newest first
        query.iSort = TWunderlandContentQuery::ESortCreatedAt;
        }
    if (&aFeed == &iResultsFeed || &aFeed == &iListFeed)
        {
        switch (iListSort)
            {
            case WunderlandSettings::ESortNewest:
                query.iSort = TWunderlandContentQuery::ESortCreatedAt;
                query.iOrder = TWunderlandContentQuery::EOrderDescending;
                break;
            case WunderlandSettings::ESortNameAz:
                query.iSort = TWunderlandContentQuery::ESortTitle;
                query.iOrder = TWunderlandContentQuery::EOrderAscending;
                break;
            case WunderlandSettings::ESortTopRated:
                query.iSort = TWunderlandContentQuery::ESortRating;
                query.iOrder = TWunderlandContentQuery::EOrderDescending;
                break;
            case WunderlandSettings::ESortRecentlyUpdated:
            default:
                query.iSort = TWunderlandContentQuery::ESortUpdatedAt;
                query.iOrder = TWunderlandContentQuery::EOrderDescending;
                break;
            }
        }
    query.iPlatform.Set(PlatformId());
    query.iPage = aFeed.iNextPage + 1;   // the API counts pages from 1
    query.iPerPage = KPageSize;
    iApi->StartContentListL(query);
    }

// GET / for Home: keeps links.latest and the legal pages' links (each empty
// if the server has none). All are copied before any is replaced.
void CWunderlandContainer::ServerInfoLoadedL(const CWunderlandApiResponse& aResponse)
    {
    User::LeaveIfError(aResponse.Error());
    const TWunderlandServerInfo info(aResponse.Data());
    HBufC* url = info.Link(KLinkLatest).AllocLC();
    HBufC* terms = info.Link(KLinkTerms).AllocLC();
    HBufC* privacy = info.Link(KLinkPrivacy).AllocLC();
    HBufC* copyright = info.Link(KLinkCopyright).AllocL();
    CleanupStack::Pop(privacy);
    CleanupStack::Pop(terms);
    CleanupStack::Pop(url);
    delete iLatestUrl;
    iLatestUrl = url;
    delete iTermsUrl;
    iTermsUrl = terms;
    delete iPrivacyUrl;
    iPrivacyUrl = privacy;
    delete iCopyrightUrl;
    iCopyrightUrl = copyright;
    }

// One page of GET /content (or the related items): a row per item (title, category, whole stars),
// its icon queued. A leave keeps iNextPage and removes the page's rows, so
// a retry asks for the same page again without doubling any.
void CWunderlandContainer::ContentPageLoadedL(TFeed& aFeed, const CWunderlandApiResponse& aResponse)
    {
    User::LeaveIfError(aResponse.Error());
    CWunderlandAppList& list = *aFeed.iList;
    const TInt oldCount = list.Count();
    const TBool first = (oldCount == 0);
    const TInt count = aResponse.Count();
    TRAPD(err,
        for (TInt i = 0; i < count; ++i)
            {
            const TWunderlandContent item(aResponse.ItemAt(i));
            if (!item.IsValid())
                {
                continue;   // not a content object
                }
            list.AppendL(item.Title(), item.CategoryName(), item.Rating().Rounded(), item.Id());
            // Optional: without it the row keeps its placeholder
            TRAP_IGNORE(aFeed.iIcons->AddL(list.Count() - 1, item.IconUrl()));
            }
    );
    if (err != KErrNone)
        {
        list.TruncateTo(oldCount);
        aFeed.iIcons->RemoveFrom(oldCount);   // queued for the dropped rows
        User::Leave(err);
        }
    aFeed.iIcons->Resume();   // the connection works again
    ++aFeed.iNextPage;
    // An empty page is past the end, whatever meta says. The related items
    // have no pages (meta has no total_pages: no next page).
    list.SetMoreAvailable(count > 0 && aResponse.Meta().HasNextPage());
    if (first)
        {
        FocusFirstRow(aFeed);
        }
    if (first && &aFeed == &iHomeFeed && iStuffLoad == EStuffNone && !iStuffStart->IsActive())
        {
        iStuffStart->CallBack();   // My stuff is ready before the Account tab is opened
        }
    }

// One page of GET /me/ratings: a row per rated item (title, the user's own
// stars), its icon queued. The subtitle: a hidden review, a review, or the
// item's category. A first page without entries says so in the list's
// title. A leave keeps iNextPage and removes the page's rows, so a retry
// asks for the same page again without doubling any.
void CWunderlandContainer::MyRatingsPageLoadedL(TFeed& aFeed, const CWunderlandApiResponse& aResponse)
    {
    User::LeaveIfError(aResponse.Error());
    CWunderlandAppList& list = *aFeed.iList;
    const TInt oldCount = list.Count();
    const TBool first = (oldCount == 0);
    const TInt count = aResponse.Count();
    TRAPD(err,
        for (TInt i = 0; i < count; ++i)
            {
            const TWunderlandMyRating mine(aResponse.ItemAt(i));
            if (!mine.IsValid())
                {
                continue;   // not a rating with its item
                }
            const TWunderlandContent item(mine.Content());
            if (!item.IsValid())
                {
                continue;
                }
            const TDesC* subtitle = &item.CategoryName();
            if (mine.ReviewHidden())
                {
                subtitle = &KReviewHidden();
                }
            else if (mine.HasReview())
                {
                subtitle = &KWithReview();
                }
            list.AppendL(item.Title(), *subtitle, mine.Stars(), item.Id());
            // Optional: without it the row keeps its placeholder
            TRAP_IGNORE(aFeed.iIcons->AddL(list.Count() - 1, item.IconUrl()));
            }
    );
    if (err != KErrNone)
        {
        list.TruncateTo(oldCount);
        aFeed.iIcons->RemoveFrom(oldCount);   // queued for the dropped rows
        User::Leave(err);
        }
    aFeed.iIcons->Resume();   // the connection works again
    ++aFeed.iNextPage;
    const TBool more = count > 0 && aResponse.Meta().HasNextPage();
    list.SetMoreAvailable(more);
    if (first && list.Count() == 0 && !list.IsLoading())
        {
        list.SetTitle(KNoRatings);
        list.DrawDeferred();
        }
    FocusMyRatingsRow(first, more);
    }

// The highlight after a page of My ratings. A fresh opening: the first row,
// once the first page is in. After a reload (a deletion, or back from an
// item whose rating changed): the row that was highlighted, so pages are
// loaded until it's there; the new last row if fewer are left; none on an
// empty list. Given up once the user has moved the highlight or the page
// isn't showing.
void CWunderlandContainer::FocusMyRatingsRow(TBool aFirst, TBool aMore)
    {
    const TInt keep = iMyRatingsKeepRow;
    const TInt count = iMyRatingsPage->Count();
    if (iOverlay != EOverlayMyRatings || iMyRatingsPage->Highlighted() >= 0)
        {
        iMyRatingsKeepRow = -1;
        }
    else if (keep < 0)
        {
        if (aFirst && count > 0)
            {
            iMyRatingsPage->SetHighlighted(0);
            }
        }
    else if (keep < count || !aMore)
        {
        iMyRatingsKeepRow = -1;
        if (count > 0)
            {
            iMyRatingsPage->SetHighlighted(Min(keep, count - 1));
            }
        }
    else
        {
        // The row is on a later page: ask for it now, not when scrolled to
        // (StartNextRequest() runs after this callback)
        iMyRatingsFeed.iWanted = ETrue;
        }
    }

// The first entry takes the highlight when the first page arrives, unless
// the user has put the focus elsewhere in the meantime.
void CWunderlandContainer::FocusFirstRow(TFeed& aFeed)
    {
    if (&aFeed == &iHomeFeed)
        {
        if (iOverlay == EOverlayNone && iTabBar->Active() == CWunderlandTabBar::ETabHome
            && !iTabBar->IsBarFocused() && iAppList->Highlighted() < 0 && iAppList->Count() > 0)
            {
            iAppList->SetHighlighted(0);
            }
        }
    else if (&aFeed == &iListFeed)
        {
        if (iOverlay == EOverlayContentList && iListPage->Highlighted() < 0 && iListPage->Count() > 0)
            {
            iListPage->SetHighlighted(0);
            }
        }
    else if (&aFeed == &iRelatedFeed)
        {
        // The item page highlights its Download button once its details are in
        }
    else if (iOverlay == EOverlaySearchResults && iResultsPage->Highlighted() < 0)
        {
        // First result, or the search bar when there are none
        iResultsPage->SetHighlighted(iResultsPage->Count() > 1 ? 1 : 0);
        }
    }

CWunderlandContainer::TFeed* CWunderlandContainer::OpenFeed()
    {
    switch (iOverlay)
        {
        case EOverlaySearchResults:
            return &iResultsFeed;
        case EOverlayContentList:
            return &iListFeed;
        case EOverlayItem:
            return &iRelatedFeed;
        case EOverlayMyRatings:
            return &iMyRatingsFeed;
        default:
            return NULL;
        }
    }

// The client must be idle. A full-screen list's icons only while its page
// is open; Home's otherwise, and after the open list's are done.
void CWunderlandContainer::StartNextIconL()
    {
    if (iOverlay == EOverlayItem && iViewerOpen && iShotIcons->StartNextL())
        {
        return;   // the screenshots on screen first
        }
    if (iOverlay == EOverlayItem && iItemIcons->StartNextL())
        {
        return;   // the item's icon and screenshots before its related items
        }
    if (iOverlay == EOverlayMyStuff && iStuffIcons->StartNextL())
        {
        return;
        }
    TFeed* feed = OpenFeed();
    if (feed && feed->iIcons->StartNextL())
        {
        return;
        }
    if (!iHomeIcons->StartNextL())
        {
        iStuffIcons->StartNextL();
        }
    }

// ---------------------------------------------------------------------------
// Store API: content types and categories
//
// The client runs one request at a time, shared with the pages of Home and
// the search results and their icons. StartNextRequest() starts whatever
// waits, in this order: the open item page's details, the categories of the
// open content type page, the content types, a list's page (StartNextLoad),
// then an icon. A running
// request isn't cancelled for another one, except categories of a type whose
// page was left for another type's page.
// The counts and the non-empty categories are for the platform "Show apps
// for" picks (PlatformId()); a new choice makes them load again.

void CWunderlandContainer::LoadContentTypes()
    {
    TRAPD(err, LoadContentTypesL());
    if (err != KErrNone)
        {
        iContentTypesFailed = ETrue;
        TRAP_IGNORE(iCategoryList->SetStatusL(KLoadFailedText, ETrue));
        }
    }

void CWunderlandContainer::LoadContentTypesL()
    {
    if (iContentTypesWanted || iContentTypesLoading)
        {
        return;   // already on the way
        }
    iContentTypesFailed = EFalse;
    iCategoryList->SetStatusL(KLoadingText);
    iContentTypesWanted = ETrue;
    StartNextRequest();
    }

// Starts the waiting request with the highest priority if the client is
// idle. A failure to start shows on the page it was for.
void CWunderlandContainer::StartNextRequest()
    {
    StartAccountRequest();   // first: the user waits on a note for a login
    LoadDevices();           // the user waits for My devices' rows
    LoadItem();
    LoadReviews();
    LoadUpdate();
    LoadMine();
    if (StuffInView())
        {
        LoadStuffBatch();   // the user waits for it
        }
    if (iCategoriesWanted >= iContentTypes.Count())
        {
        iCategoriesWanted = -1;   // the content types were reloaded meanwhile
        }
    if (!iApi->IsBusy() && iCategoriesWanted >= 0)
        {
        const TInt type = iCategoriesWanted;
        iCategoriesWanted = -1;
        TRAPD(err, iApi->StartCategoriesL(*iContentTypes[type]->iId, PlatformId()));
        if (err == KErrNone)
            {
            iCategoriesLoading = type;
            }
        else if (iOpenType == type)
            {
            TRAP_IGNORE(ShowCategoriesFailedL());
            }
        }
    if (!iApi->IsBusy() && iContentTypesWanted)
        {
        iContentTypesWanted = EFalse;
        TRAPD(err, iApi->StartContentTypesL());
        if (err == KErrNone)
            {
            iContentTypesLoading = ETrue;
            }
        else
            {
            iContentTypesFailed = ETrue;
            TRAP_IGNORE(iCategoryList->SetStatusL(KLoadFailedText, ETrue));
            }
        }
    StartNextLoad();   // a list's page if the client is still idle
    if (!iApi->IsBusy())
        {
        TRAP_IGNORE(StartNextIconL());   // icons wait for everything else
        }
    LoadStuffBatch();   // in the background: last (no-op if the client is busy)
    }

TBool CWunderlandContainer::StuffInView() const
    {
    if (iOverlay == EOverlayMyStuff)
        {
        return ETrue;
        }
    return iOverlay == EOverlayNone && iTabBar->Active() == CWunderlandTabBar::ETabAccount;
    }

void CWunderlandContainer::HandleIconLoaderReady()
    {
    StartNextRequest();   // the next icon, if the client is idle
    }

void CWunderlandContainer::HandleApiResponseL(CWunderlandApiResponse& aResponse)
    {
    if (aResponse.TokenRejected() && iToken)
        {
        // The client has dropped the token already; a retry of what failed
        // now goes without it.
        ForgetAccount();
        TRAP_IGNORE(ShowNoteL(KSignedOutByServer, EFalse));
        }
    TRAP_IGNORE(ApiResponseL(aResponse));
    StartNextRequest();   // the client is idle again
    }

void CWunderlandContainer::ApiResponseL(CWunderlandApiResponse& aResponse)
    {
    switch (aResponse.Request())
        {
        case EWunderlandApiServerInfo:
            {
            if (iLoading == &iHomeFeed)
                {
                iLoading = NULL;
                TRAPD(err, ServerInfoLoadedL(aResponse));
                if (err == KErrNone)
                    {
                    iHomeFeed.iWanted = ETrue;   // its first page, from StartNextRequest()
                    }
                else
                    {
                    iHomeFeed.iList->SetLoadFailed();   // a retry asks GET / again
                    }
                }
            break;
            }
        case EWunderlandApiContent:
            {
            const TInt id = iItemLoading;
            iItemLoading = 0;
            TRAPD(err, ItemLoadedL(id, aResponse));
            if (err != KErrNone)
                {
                ShowItemFailed(id);
                }
            break;
            }
        case EWunderlandApiUpdates:
            {
            // One request at a time: the item page's check or a My stuff batch
            if (iUpdateLoading > 0)
                {
                const TInt id = iUpdateLoading;
                iUpdateLoading = 0;
                UpdateLoaded(id, aResponse);
                }
            else if (iStuffLoad == EStuffLoading)
                {
                TRAPD(err, iMyStuff->AddResultsL(aResponse));
                if (err == KErrNone)
                    {
                    iStuffLoad = EStuffWanted;   // the next batch, or the end (LoadStuffBatch)
                    }
                else
                    {
                    StuffFailed();
                    }
                }
            break;
            }
        case EWunderlandApiContentList:
        case EWunderlandApiRelated:
        case EWunderlandApiMyRatings:
            {
            TFeed* feed = iLoading;
            if (feed)
                {
                iLoading = NULL;
                TInt err = KErrNone;
                if (feed == &iMyRatingsFeed)
                    {
                    TRAP(err, MyRatingsPageLoadedL(*feed, aResponse));
                    }
                else
                    {
                    TRAP(err, ContentPageLoadedL(*feed, aResponse));
                    }
                if (err != KErrNone)
                    {
                    feed->iList->SetLoadFailed();   // offers a retry
                    }
                }
            break;
            }
        case EWunderlandApiContentTypes:
            {
            iContentTypesLoading = EFalse;
            TRAPD(err, ContentTypesLoadedL(aResponse));
            if (err != KErrNone)
                {
                iContentTypes.ResetAndDestroy();
                iCategoryList->Reset();
                iContentTypesFailed = ETrue;
                iCategoryList->SetStatusL(KLoadFailedText, ETrue);
                }
            else
                {
                OpenWaitingContentL();
                }
            break;
            }
        case EWunderlandApiCategories:
            {
            const TInt type = iCategoriesLoading;
            TRAPD(err, CategoriesLoadedL(aResponse));
            iCategoriesLoading = -1;
            if (err != KErrNone && iOpenType == type)
                {
                ShowCategoriesFailedL();
                }
            break;
            }
        case EWunderlandApiLogin:
            {
            iLoginLoading = EFalse;
            CloseWaitNote();
            TRAPD(err, LoginLoadedL(aResponse));
            if (err != KErrNone)
                {
                ShowSignInFailedL(err, aResponse.HttpStatus(), aResponse.ErrorCode());
                }
            break;
            }
        case EWunderlandApiRegister:
            {
            iRegisterLoading = EFalse;
            CloseWaitNote();
            TRAPD(err, RegisterLoadedL(aResponse));
            if (err != KErrNone)
                {
                ShowSignUpFailedL(err, &aResponse);
                }
            break;
            }
        case EWunderlandApiPasswordReset:
            {
            iResetLoading = EFalse;
            CloseWaitNote();
            TRAPD(err, PasswordResetLoadedL(aResponse));
            if (err != KErrNone)
                {
                ShowResetFailedL(err, &aResponse);
                }
            break;
            }
        case EWunderlandApiReviews:
            {
            iReviewsLoading = EFalse;
            if (iReviewsOpen)
                {
                TRAPD(err, ReviewsLoadedL(aResponse));
                if (err != KErrNone)
                    {
                    iReviewsPage->SetLoadFailed();
                    }
                }
            break;
            }
        case EWunderlandApiRating:
            {
            const TInt id = iMineLoading;
            iMineLoading = 0;
            MineLoaded(id, aResponse);
            break;
            }
        case EWunderlandApiRate:
            {
            iRateLoading = EFalse;
            CloseWaitNote();
            TRAPD(err, RateLoadedL(aResponse));
            if (err != KErrNone)
                {
                ShowRateFailedL(err, &aResponse);
                }
            break;
            }
        case EWunderlandApiDeleteRating:
            {
            iDeleteRatingLoading = EFalse;
            CloseWaitNote();
            TRAPD(err, DeleteRatingLoadedL(aResponse));
            if (err != KErrNone)
                {
                ShowDeleteRatingFailedL(err, &aResponse);
                }
            break;
            }
        case EWunderlandApiChangePassword:
            {
            iChangeLoading = EFalse;
            CloseWaitNote();
            TRAPD(err, ChangePasswordLoadedL(aResponse));
            if (err != KErrNone)
                {
                ShowChangePasswordFailedL(err, &aResponse);
                }
            break;
            }
        case EWunderlandApiTokens:
            {
            if (iDevicesLoading)
                {
                iDevicesLoading = EFalse;
                TRAPD(err, DevicesLoadedL(aResponse));
                if (err != KErrNone)
                    {
                    TRAP_IGNORE(ShowDevicesFailedL());
                    }
                }
            break;
            }
        case EWunderlandApiRevokeToken:
            {
            iRevokeLoading = EFalse;
            CloseWaitNote();
            TRAPD(err, RevokeLoadedL(aResponse));
            if (err != KErrNone)
                {
                ShowRevokeFailedL(err, &aResponse);
                }
            delete iRevokeName;
            iRevokeName = NULL;
            break;
            }
        case EWunderlandApiMe:
            MeLoadedL(aResponse);
            break;
        case EWunderlandApiLogout:
            break;   // signed out here already; a failure leaves the token to expire
        case EWunderlandApiFile:
            // Each loader ignores a response to a request it didn't start
            iShotIcons->HandleResponse(aResponse);
            iItemIcons->HandleResponse(aResponse);
            iRelatedIcons->HandleResponse(aResponse);
            iResultsIcons->HandleResponse(aResponse);
            iListIcons->HandleResponse(aResponse);
            iHomeIcons->HandleResponse(aResponse);
            iStuffIcons->HandleResponse(aResponse);
            iMyRatingsIcons->HandleResponse(aResponse);
            break;
        default:
            break;
        }
    }

// Replaces the rows of the Categories tab. A leave leaves a partial list;
// the caller then empties it and shows the retry line.
void CWunderlandContainer::ContentTypesLoadedL(const CWunderlandApiResponse& aResponse)
    {
    User::LeaveIfError(aResponse.Error());
    iContentTypes.ResetAndDestroy();
    iCategoryList->Reset();
    const TInt count = aResponse.Count();
    for (TInt i = 0; i < count; ++i)
        {
        const TWunderlandContentType type(aResponse.ItemAt(i));
        if (type.Id().Length() == 0)
            {
            continue;   // not a content type object
            }
        CContentType* entry = CContentType::NewLC(type.Id(), type.Name(), type.ShowCategories());
        iContentTypes.AppendL(entry);
        CleanupStack::Pop(entry);
        iCategoryList->AppendL(type.Name());
        }
    iCategoryList->SetStatusL(iContentTypes.Count() > 0 ? KNullDesC() : KNoContentTypes());
    }

// Fills the categories of iCategoriesLoading and, if its page is open (also
// under an entry list or an item), the page. On a leave the type has no categories (iCategoryNames NULL).
void CWunderlandContainer::CategoriesLoadedL(const CWunderlandApiResponse& aResponse)
    {
    const TInt typeIndex = iCategoriesLoading;
    if (typeIndex < 0 || typeIndex >= iContentTypes.Count())
        {
        return;
        }
    CContentType& type = *iContentTypes[typeIndex];
    delete type.iCategoryNames;
    type.iCategoryNames = NULL;
    type.iCategoryIds.Reset();
    User::LeaveIfError(aResponse.Error());

    CDesCArrayFlat* names = new (ELeave) CDesCArrayFlat(KCategoryGranularity);
    CleanupStack::PushL(names);
    const TInt count = aResponse.Count();
    for (TInt i = 0; i < count; ++i)
        {
        const TWunderlandCategory category(aResponse.ItemAt(i));
        if (category.Name().Length() == 0)
            {
            continue;   // not a category object
            }
        names->AppendL(category.Name());
        type.iCategoryIds.AppendL(category.Id());
        }
    CleanupStack::Pop(names);
    type.iCategoryNames = names;
    type.iLoadedAt.UniversalTime();

    if (iOpenType == typeIndex)
        {
        iContentTypePage->SetCategoriesL(*names);
        iContentTypePage->SetStatusL(names->MdcaCount() > 0 ? KNullDesC() : KNoCategories());
        NameLinkedCategoryL();
        }
    }

void CWunderlandContainer::LoadCategories(TInt aType)
    {
    TRAPD(err, LoadCategoriesL(aType));
    if (err != KErrNone)
        {
        TRAP_IGNORE(ShowCategoriesFailedL());
        }
    }

void CWunderlandContainer::LoadCategoriesL(TInt aType)
    {
    if (aType < 0 || aType >= iContentTypes.Count())
        {
        return;
        }
    iContentTypePage->SetStatusL(KLoadingText);
    if (iCategoriesLoading == aType)
        {
        return;   // already on the way
        }
    if (iCategoriesLoading >= 0)
        {
        iApi->CancelRequest();   // another type's categories: its page was closed
        iCategoriesLoading = -1;
        }
    iCategoriesWanted = aType;   // replaces another type's that hadn't started
    StartNextRequest();
    }

// On the open content type page (also under an entry list or an item),
// unless its categories are on the way.
void CWunderlandContainer::ShowCategoriesFailedL()
    {
    if (iOpenType >= 0 && iOpenType != iCategoriesLoading)
        {
        iContentTypePage->SetStatusL(KLoadFailedText, ETrue);
        }
    }

TBool CWunderlandContainer::HasFreshCategories(TInt aType) const
    {
    const CContentType& type = *iContentTypes[aType];
    if (!type.iCategoryNames)
        {
        return EFalse;
        }
    TTime now;
    now.UniversalTime();
    // A clock set back counts as stale too
    return now >= type.iLoadedAt && now < type.iLoadedAt + TTimeIntervalHours(KReferenceMaxAge);
    }

TBool CWunderlandContainer::RetryOpenPageL()
    {
    if (iOverlay != EOverlayContentType || !iContentTypePage->CanRetry())
        {
        return EFalse;
        }
    LoadCategories(iOpenType);
    return ETrue;
    }

void CWunderlandContainer::HandleRetryL(CCoeControl& aPage)
    {
    if (&aPage == iCategoryList)
        {
        if (iContentTypesFailed)
            {
            LoadContentTypes();
            }
        }
    else if (&aPage == iContentTypePage)
        {
        RetryOpenPageL();
        }
    else if (&aPage == iItemPage)
        {
        RetryItemL();
        }
    else if (&aPage == iDevicesPage)
        {
        if (iOverlay == EOverlayMyDevices && iDevicesPage->CanRetry())
            {
            iDevicesKeepRow = 0;
            iDevicesPage->SetStatusL(KLoadingText, EFalse);
            iDevicesWanted = ETrue;
            StartNextRequest();
            }
        }
    }

void CWunderlandContainer::HandleBackL()
    {
    if (iViewerOpen)
        {
        CloseScreenshot();
        return;
        }
    if (iDescOpen)
        {
        CloseDescription();
        return;
        }
    if (iReviewsOpen)
        {
        CloseReviews();
        return;
        }
    switch (iOverlay)
        {
        case EOverlayContentType:
            CloseContentTypeL();
            break;
        case EOverlayContentList:
            CloseContentListL();
            break;
        case EOverlaySearchResults:
            CloseSearchResultsL();
            break;
        case EOverlayItem:
            CloseItemL();
            break;
        case EOverlaySignIn:
            CloseSignInL();
            break;
        case EOverlaySignUp:
            CloseSignUpL();
            break;
        case EOverlaySettings:
            if (iChoiceOpen)
                {
                CloseChoiceL();
                }
            else
                {
                CloseSettingsL();
                }
            break;
        case EOverlayMyStuff:
            CloseMyStuffL();
            break;
        case EOverlayMyRatings:
            CloseMyRatingsL();
            StartNextRequest();   // something may have waited for its cancelled page
            break;
        case EOverlayChangePassword:
            CloseChangePasswordL();
            break;
        case EOverlayMyDevices:
            CloseMyDevicesL();
            StartNextRequest();   // something may have waited for its cancelled load
            break;
        default:
            break;
        }
    }

TBool CWunderlandContainer::IsPageOpen() const
    {
    return iOverlay != EOverlayNone;
    }

// Closes the pages from the top down, as Back would, without reloading the
// item pages in between; then switches to Home (UpdatePage, through the tab
// bar's event). Home's list is kept as it is.
void CWunderlandContainer::GoHomeL()
    {
    CloseItemCovers();
    if (iOverlay == EOverlayItem)
        {
        // Only the first item page left: CloseItemL leaves the item pages
        while (iItemIds.Count() > 1)
            {
            iItemIds.Remove(iItemIds.Count() - 1);
            iItemTitles->Delete(iItemTitles->Count() - 1);
            }
        CloseItemL();
        }
    if (iOverlay == EOverlayContentList)
        {
        CloseContentListL();
        }
    if (iOverlay == EOverlayContentType)
        {
        CloseContentTypeL();
        }
    if (iOverlay == EOverlaySearchResults)
        {
        CloseSearchResultsL();
        }
    if (iOverlay == EOverlaySignUp)
        {
        CloseSignUpL();
        }
    if (iOverlay == EOverlaySignIn)
        {
        CloseSignInL();
        }
    if (iOverlay == EOverlaySettings)
        {
        if (iChoiceOpen)
            {
            CloseChoiceL();
            }
        CloseSettingsL();
        }
    if (iOverlay == EOverlayMyStuff)
        {
        CloseMyStuffL();
        }
    if (iOverlay == EOverlayMyRatings)
        {
        CloseMyRatingsL();
        StartNextRequest();   // something may have waited for its cancelled page
        }
    if (iOverlay == EOverlayChangePassword)
        {
        CloseChangePasswordL();
        }
    if (iOverlay == EOverlayMyDevices)
        {
        CloseMyDevicesL();
        StartNextRequest();   // something may have waited for its cancelled load
        }
    iTabBar->SwitchTabL(CWunderlandTabBar::ETabHome - iTabBar->Active());
    iTabBar->SetBarFocused(EFalse);
    // Empty while still loading: FocusFirstRow highlights the first row later
    iAppList->SetHighlighted(iAppList->Count() > 0 ? 0 : -1);
    UpdateTooltipL();   // hides it: the bar isn't focused
    DrawDeferred();
    }

// Covers the tab bar and the tab pages; the Categories tab stays active
// underneath with the opened row highlighted, ready for Back.
// A type without categories (show_categories false) has no page: its
// entries open instead.
// Categories loaded within the last hour are shown at once; otherwise they
// load under a "Loading..." line.
void CWunderlandContainer::OpenContentTypeL(TInt aType)
    {
    if (aType < 0 || aType >= iContentTypes.Count())
        {
        return;
        }
    const CContentType& type = *iContentTypes[aType];
    if (!type.iShowCategories)
        {
        OpenContentListL(aType, 0, *type.iName);
        return;
        }
    iContentTypePage->SetContentL(*type.iName);
    TBool load = EFalse;
    if (HasFreshCategories(aType))
        {
        iContentTypePage->SetCategoriesL(*type.iCategoryNames);
        if (type.iCategoryNames->MdcaCount() == 0)
            {
            iContentTypePage->SetStatusL(KNoCategories);
            }
        }
    else
        {
        load = ETrue;
        }
    SetSoftkeysL(R_AVKON_SOFTKEYS_OPTIONS_BACK);
    iOverlay = EOverlayContentType;
    iOpenType = aType;
    HideTooltip();
    iContentTypePage->MakeVisible(ETrue);
    iContentTypePage->SetHighlighted(0);
    if (load)
        {
        LoadCategories(aType);   // after iOpenType: a failure shows on this page
        }
    DrawDeferred();
    }

void CWunderlandContainer::CloseContentTypeL()
    {
    if (iOverlay != EOverlayContentType)
        {
        return;
        }
    SetSoftkeysL(R_AVKON_SOFTKEYS_OPTIONS_EXIT);
    iContentTypePage->SetHighlighted(-1);
    iContentTypePage->MakeVisible(EFalse);
    iTabBar->SetBarFocused(EFalse);
    iCategoryList->SetHighlighted(iOpenType);
    iOverlay = EOverlayNone;
    iOpenType = -1;
    DrawDeferred();
    }

// Row 0 ("See all") lists the whole type under its name, rows 1.. one
// category each under the category's name.
void CWunderlandContainer::OpenContentTypeRowL(TInt aRow)
    {
    if (iOverlay != EOverlayContentType || iOpenType < 0 || iOpenType >= iContentTypes.Count())
        {
        return;
        }
    const CContentType& type = *iContentTypes[iOpenType];
    if (aRow == 0)
        {
        OpenContentListL(iOpenType, 0, *type.iName);
        }
    else if (type.iCategoryNames && aRow - 1 < type.iCategoryIds.Count()
             && aRow - 1 < type.iCategoryNames->MdcaCount())
        {
        OpenContentListL(iOpenType, type.iCategoryIds[aRow - 1], type.iCategoryNames->MdcaPoint(aRow - 1));
        }
    }

// Covers everything, the content type page included (if it was opened from
// there, it stays underneath with its row highlighted, ready for Back).
void CWunderlandContainer::OpenContentListL(TInt aType, TInt aCategory, const TDesC& aTitle)
    {
    if (aType < 0 || aType >= iContentTypes.Count())
        {
        return;
        }
    iListPage->SetTitleL(aTitle);
    iListFromType = (iOverlay == EOverlayContentType);
    if (iListFromType)
        {
        iContentTypePage->MakeVisible(EFalse);
        }
    else
        {
        SetSoftkeysL(R_AVKON_SOFTKEYS_OPTIONS_BACK);
        HideTooltip();
        }
    iListType = aType;
    iListCategory = aCategory;
    iListNameWanted = EFalse;
    iOverlay = EOverlayContentList;
    iListPage->MakeVisible(ETrue);
    // No highlight until the first page arrives (FocusFirstRow)
    iListPage->SetHighlighted(-1);
    ResetFeed(iListFeed);   // drops another list's entries, loads these
    DrawDeferred();
    }

void CWunderlandContainer::CloseContentListL()
    {
    if (iOverlay != EOverlayContentList)
        {
        return;
        }
    // The entries stay until another list opens; a page or icon still on
    // the way just completes in the background.
    iListNameWanted = EFalse;
    iListPage->SetHighlighted(-1);
    iListPage->MakeVisible(EFalse);
    if (iListFromType)
        {
        iOverlay = EOverlayContentType;
        iContentTypePage->MakeVisible(ETrue);
        }
    else
        {
        SetSoftkeysL(R_AVKON_SOFTKEYS_OPTIONS_EXIT);
        iOverlay = EOverlayNone;
        iTabBar->SetBarFocused(EFalse);
        iCategoryList->SetHighlighted(iListType);
        }
    DrawDeferred();
    }

// From the Search tab or from the results page itself (a new search).
// Empty queries are ignored.
void CWunderlandContainer::HandleSearchL(const TDesC& aQuery)
    {
    TBuf<KWunderlandMaxQuery> query(aQuery.Left(KWunderlandMaxQuery));
    query.Trim();
    if (query.Length() == 0)
        {
        return;
        }
    OpenSearchResultsL(query);
    }

// Covers the tab bar and the tab pages; the Search tab stays active
// underneath, ready for Back. Both search bars keep the last query.
void CWunderlandContainer::OpenSearchResultsL(const TDesC& aQuery)
    {
    iSearchPage->SetQueryL(aQuery);
    iResultsPage->SetQueryL(aQuery);
    iSearchQuery = aQuery.Left(iSearchQuery.MaxLength());
    if (iOverlay != EOverlaySearchResults)
        {
        iSearchPage->SetHighlighted(-1);   // only one editor may have the focus
        SetSoftkeysL(R_AVKON_SOFTKEYS_OPTIONS_BACK);
        iOverlay = EOverlaySearchResults;
        HideTooltip();
        iResultsPage->MakeVisible(ETrue);
        }
    // No highlight until the first page arrives (FocusFirstRow)
    iResultsPage->SetHighlighted(-1);
    ResetFeed(iResultsFeed);   // drops the old results, loads the new ones
    DrawDeferred();
    }

void CWunderlandContainer::CloseSearchResultsL()
    {
    if (iOverlay != EOverlaySearchResults)
        {
        return;
        }
    SetSoftkeysL(R_AVKON_SOFTKEYS_OPTIONS_EXIT);
    iResultsPage->SetHighlighted(-1);
    iResultsPage->MakeVisible(EFalse);
    iOverlay = EOverlayNone;
    iTabBar->SetBarFocused(EFalse);
    iSearchPage->SetHighlighted(0);   // back on the field, selected (OK edits)
    DrawDeferred();
    }

// Covers the tab bar and the tab pages; the Account tab stays active
// underneath, ready for Cancel. The e-mail field is edited straight away.
void CWunderlandContainer::OpenSignInL()
    {
    if (iOverlay != EOverlayNone)
        {
        return;
        }
    SetSoftkeysL(R_WUNDERLAND_SOFTKEYS_SIGNIN_CANCEL);
    iOverlay = EOverlaySignIn;
    HideTooltip();
    iSignInPage->Reset();
    iSignInPage->MakeVisible(ETrue);
    iSignInPage->SetHighlighted(CWunderlandFormPage::ESignInEmail);
    DrawDeferred();
    }

// The password is dropped; the e-mail address stays for next time.
void CWunderlandContainer::CloseSignInL()
    {
    if (iOverlay != EOverlaySignIn)
        {
        return;
        }
    SetSoftkeysL(R_AVKON_SOFTKEYS_OPTIONS_EXIT);
    iSignInPage->Reset();   // also takes the focus off its editors
    iSignInPage->MakeVisible(EFalse);
    iOverlay = EOverlayNone;
    iTabBar->SetBarFocused(EFalse);
    iAccountPage->SetHighlighted(CWunderlandAccountPage::ERowSignIn);
    DrawDeferred();
    }

// Covers the sign-in page, which keeps what was typed into it. The username
// field is edited straight away.
void CWunderlandContainer::OpenSignUpL()
    {
    if (iOverlay != EOverlaySignIn)
        {
        return;
        }
    SetSoftkeysL(R_WUNDERLAND_SOFTKEYS_SIGNUP_CANCEL);
    iOverlay = EOverlaySignUp;
    iSignInPage->SetHighlighted(-1);   // takes the focus off its editors
    iSignInPage->MakeVisible(EFalse);
    iSignUpPage->Reset();
    iSignUpPage->MakeVisible(ETrue);
    iSignUpPage->SetHighlighted(CWunderlandFormPage::ESignUpUsername);
    DrawDeferred();
    }

// Back to the sign-in page's "Create" button. The password is dropped; the
// username and the e-mail address stay for next time.
void CWunderlandContainer::CloseSignUpL()
    {
    if (iOverlay != EOverlaySignUp)
        {
        return;
        }
    SetSoftkeysL(R_WUNDERLAND_SOFTKEYS_SIGNIN_CANCEL);
    iSignUpPage->Reset();   // also takes the focus off its editors
    iSignUpPage->MakeVisible(EFalse);
    iOverlay = EOverlaySignIn;
    iSignInPage->MakeVisible(ETrue);
    iSignInPage->SetHighlighted(CWunderlandFormPage::ESignInCreate);
    DrawDeferred();
    }

// Covers the tab bar and the tab pages; the Account tab stays active
// underneath with Settings highlighted, ready for Back.
void CWunderlandContainer::OpenSettingsL()
    {
    if (iOverlay != EOverlayNone)
        {
        return;
        }
    ShowSettingsL();
    SetSoftkeysL(R_AVKON_SOFTKEYS_SELECT_BACK);
    iOverlay = EOverlaySettings;
    HideTooltip();
    iSettingsPage->MakeVisible(ETrue);
    iSettingsPage->SetHighlighted(CWunderlandSettingsPage::ERowInstallTo);
    DrawDeferred();
    }

void CWunderlandContainer::CloseSettingsL()
    {
    if (iOverlay != EOverlaySettings)
        {
        return;
        }
    SetSoftkeysL(R_AVKON_SOFTKEYS_OPTIONS_EXIT);
    iSettingsPage->MakeVisible(EFalse);
    iSettingsPage->SetHighlighted(-1);
    iOverlay = EOverlayNone;
    iTabBar->SetBarFocused(EFalse);
    iAccountPage->SetHighlighted(iAccountPage->IndexOf(CWunderlandAccountPage::ERowSettings));
    DrawDeferred();
    }

// Covers the tab bar and the tab pages; the Account tab stays active
// underneath with "See all" or Updates highlighted, ready for Back.
void CWunderlandContainer::OpenMyStuffL(TBool aUpdatesOnly)
    {
    if (iOverlay != EOverlayNone)
        {
        return;
        }
    if (aUpdatesOnly != iStuffUpdatesOnly)
        {
        iMyStuffPage->SetTitleL(aUpdatesOnly ? KUpdatesTitle() : KMyStuffTitle());
        iStuffUpdatesOnly = aUpdatesOnly;
        iStuffIcons->RemoveFrom(0);   // the loaded icons stay cached
        FillMyStuffPageL();
        }
    SetSoftkeysL(R_AVKON_SOFTKEYS_OPTIONS_BACK);
    iOverlay = EOverlayMyStuff;
    HideTooltip();
    iMyStuffPage->MakeVisible(ETrue);
    iMyStuffPage->List().ScrollToTop();
    iMyStuffPage->SetHighlighted(iMyStuffPage->Count() > 0 ? 0 : -1);
    StartNextRequest();   // its icons; one on the way may have been cancelled
    DrawDeferred();
    }

void CWunderlandContainer::CloseMyStuffL()
    {
    if (iOverlay != EOverlayMyStuff)
        {
        return;
        }
    SetSoftkeysL(R_AVKON_SOFTKEYS_OPTIONS_EXIT);
    iMyStuffPage->MakeVisible(EFalse);
    iMyStuffPage->SetHighlighted(-1);
    iOverlay = EOverlayNone;
    iTabBar->SetBarFocused(EFalse);
    const TInt row = iAccountPage->IndexOf(iStuffUpdatesOnly
        ? CWunderlandAccountPage::ERowUpdates : CWunderlandAccountPage::ERowSeeAllStuff);
    iAccountPage->SetHighlighted(row >= 0 ? row : 1);   // gone meanwhile: the first list row
    DrawDeferred();
    }

// Covers the tab bar and the tab pages; the Account tab stays active
// underneath with My ratings highlighted, ready for Back. Always loaded
// again from the first page.
void CWunderlandContainer::OpenMyRatingsL()
    {
    if (iOverlay != EOverlayNone || !iToken)
        {
        return;
        }
    SetSoftkeysL(R_AVKON_SOFTKEYS_OPTIONS_BACK);
    iOverlay = EOverlayMyRatings;   // first: its page goes before the others
    HideTooltip();
    iMyRatingsStale = EFalse;
    iMyRatingsKeepRow = -1;
    iMyRatingsPage->SetHighlighted(-1);
    iMyRatingsPage->List().ScrollToTop();
    iMyRatingsPage->MakeVisible(ETrue);
    ResetFeed(iMyRatingsFeed);   // FocusFirstRow highlights the first row
    DrawDeferred();
    }

void CWunderlandContainer::CloseMyRatingsL()
    {
    if (iOverlay != EOverlayMyRatings)
        {
        return;
        }
    SetSoftkeysL(R_AVKON_SOFTKEYS_OPTIONS_EXIT);
    iMyRatingsPage->MakeVisible(EFalse);
    iOverlay = EOverlayNone;
    ClearMyRatings();
    iTabBar->SetBarFocused(EFalse);
    const TInt row = iAccountPage->IndexOf(CWunderlandAccountPage::ERowMyRatings);
    // Signed out meanwhile: the sign-in button
    iAccountPage->SetHighlighted(row >= 0 ? row : CWunderlandAccountPage::ERowSignIn);
    DrawDeferred();
    }

// Nothing of it loads while it's closed: the next opening starts afresh.
// Starts nothing else (ForgetAccount runs inside the API callback): the
// callers do.
void CWunderlandContainer::ClearMyRatings()
    {
    TFeed& feed = iMyRatingsFeed;
    feed.iIcons->Reset();   // cancels an icon request
    feed.iWanted = EFalse;
    if (iLoading == &feed)
        {
        iApi->CancelRequest();   // the running request is its page
        iLoading = NULL;
        }
    feed.iList->Reset();
    feed.iList->SetMoreAvailable(EFalse);
    iMyRatingsPage->SetHighlighted(-1);
    iMyRatingsStale = EFalse;
    iMyRatingsKeepRow = -1;
    }

// ---------------------------------------------------------------------------
// Change password
//
// POST /me/password, signed in only. This phone's token keeps working; the
// account's other sessions end. A wrong current password (401
// invalid_credentials) is only a note: it doesn't drop the token.

// Covers the tab bar and the tab pages; the Account tab stays active
// underneath with Change password highlighted, ready for Cancel. The
// current password field is edited straight away.
void CWunderlandContainer::OpenChangePasswordL()
    {
    if (iOverlay != EOverlayNone || !iToken)
        {
        return;
        }
    SetSoftkeysL(R_WUNDERLAND_SOFTKEYS_CHANGE_CANCEL);
    iOverlay = EOverlayChangePassword;
    HideTooltip();
    iChangePasswordPage->Reset();
    iChangePasswordPage->MakeVisible(ETrue);
    iChangePasswordPage->SetHighlighted(CWunderlandFormPage::EChangeCurrent);
    DrawDeferred();
    }

// The fields are emptied. The softkeys last: the page is closed even if
// they can't be set.
void CWunderlandContainer::CloseChangePasswordL()
    {
    if (iOverlay != EOverlayChangePassword)
        {
        return;
        }
    iChangePasswordPage->Reset();   // empties the fields, takes the focus off its editors
    iChangePasswordPage->MakeVisible(EFalse);
    iOverlay = EOverlayNone;
    iTabBar->SetBarFocused(EFalse);
    const TInt row = iAccountPage->IndexOf(CWunderlandAccountPage::ERowChangePassword);
    // Signed out meanwhile: the sign-in button
    iAccountPage->SetHighlighted(row >= 0 ? row : CWunderlandAccountPage::ERowSignIn);
    DrawDeferred();
    SetSoftkeysL(R_AVKON_SOFTKEYS_OPTIONS_EXIT);
    }

// The "Change" softkey. All three fields filled, the new one twice the same
// and within the store's 72 bytes, or a note and nothing is sent. The wait
// note stays until the answer.
void CWunderlandContainer::ChangePasswordL()
    {
    if (iOverlay != EOverlayChangePassword || AccountRequestPending() || !iToken)
        {
        return;
        }
    TBuf<KWunderlandMaxPassword> current;
    TBuf<KWunderlandMaxPassword> newPassword;
    TBuf<KWunderlandMaxPassword> confirm;
    iChangePasswordPage->GetFieldText(CWunderlandFormPage::EChangeCurrent, current);
    iChangePasswordPage->GetFieldText(CWunderlandFormPage::EChangeNew, newPassword);
    iChangePasswordPage->GetFieldText(CWunderlandFormPage::EChangeConfirm, confirm);
    const TDesC* problem = NULL;
    if (current.Length() == 0 || newPassword.Length() == 0 || confirm.Length() == 0)
        {
        problem = &KFillAllThree();
        }
    else if (newPassword != confirm)
        {
        problem = &KPasswordsDontMatch();
        }
    else if (Utf8Length(newPassword) > KWunderlandMaxPasswordBytes)
        {
        problem = &KPasswordTooLong();
        }
    confirm.FillZ();
    HBufC* currentCopy = NULL;
    HBufC* newCopy = NULL;
    TInt err = KErrNone;
    if (!problem)
        {
        // Empty buffers first, so a failed allocation never frees a password
        TRAP(err,
            currentCopy = HBufC::NewLC(current.Length());
            newCopy = HBufC::NewL(newPassword.Length());
            CleanupStack::Pop(currentCopy);
        );
        if (err == KErrNone)
            {
            currentCopy->Des().Copy(current);
            newCopy->Des().Copy(newPassword);
            }
        }
    current.FillZ();
    newPassword.FillZ();
    if (problem)
        {
        ShowNoteL(*problem, EFalse);
        return;
        }
    User::LeaveIfError(err);
    WipeChangePassword();
    iChangeCurrent = currentCopy;
    iChangeNew = newCopy;
    iChangeWanted = ETrue;
    TRAP(err, ShowWaitNoteL(KChangingPassword));
    if (err != KErrNone)
        {
        iChangeWanted = EFalse;
        WipeChangePassword();
        User::Leave(err);
        }
    StartNextRequest();
    }

// Changed: the page closes and a note says how many other sessions ended.
// The notes can't make it a failure any more.
void CWunderlandContainer::ChangePasswordLoadedL(const CWunderlandApiResponse& aResponse)
    {
    User::LeaveIfError(aResponse.Error());
    if (!aResponse.Data())
        {
        User::Leave(KErrCorrupt);
        }
    const TWunderlandPasswordChange change(aResponse.Data());
    const TInt revoked = change.RevokedSessions();
    TRAP_IGNORE(CloseChangePasswordL());   // only the softkeys can leave; the page is closed anyway
    if (revoked <= 0)
        {
        TRAP_IGNORE(ShowNoteL(KPasswordChanged, EFalse));
        }
    else if (revoked == 1)
        {
        TRAP_IGNORE(ShowNoteL(KPasswordChangedOne, EFalse));
        }
    else
        {
        TBuf<KMaxChangedNote> text;
        text.Format(KPasswordChangedMany, revoked);
        TRAP_IGNORE(ShowNoteL(text, EFalse));
        }
    }

// The page stays for another try. A wrong current password empties that
// field and edits it again; the user stays signed in. aResponse is NULL
// when the request couldn't be started. A refused token has its own note
// already, and signing out closed the page.
void CWunderlandContainer::ShowChangePasswordFailedL(TInt aError, const CWunderlandApiResponse* aResponse)
    {
    if (aError == KErrCancel || aError == KErrNotReady || (aResponse && aResponse->TokenRejected()))
        {
        return;   // the access point prompt was cancelled, or the user was signed out
        }
    const TDesC& code = aResponse ? aResponse->ErrorCode() : KNullDesC();
    const TInt status = aResponse ? aResponse->HttpStatus() : 0;
    const TDesC* text = &KChangePasswordFailed();
    if (status == 401 && code == KCodeInvalidCredentials)
        {
        text = &KWrongCurrentPassword();
        if (iOverlay == EOverlayChangePassword)
            {
            iChangePasswordPage->ClearField(CWunderlandFormPage::EChangeCurrent);
            iChangePasswordPage->SetHighlighted(CWunderlandFormPage::EChangeCurrent);
            }
        }
    else if (status == 400)
        {
        text = &KCheckNewPassword();
        }
    else if (status == 0 && aError != KErrNoMemory)
        {
        text = &KSignInNoConnection();   // no answer at all
        }
    ShowNoteL(*text, ETrue);
    }

void CWunderlandContainer::WipeChangePassword()
    {
    if (iChangeCurrent)
        {
        iChangeCurrent->Des().FillZ();
        delete iChangeCurrent;
        iChangeCurrent = NULL;
        }
    if (iChangeNew)
        {
        iChangeNew->Des().FillZ();
        delete iChangeNew;
        iChangeNew = NULL;
        }
    }

// ---------------------------------------------------------------------------
// My devices
//
// GET /me/tokens, signed in only: every device the account is signed in on,
// most recently used first. Another one can be signed out from here
// (DELETE /me/tokens/{id}); this phone gets the usual Sign out.

// Covers the tab bar and the tab pages; the Account tab stays active
// underneath with My devices highlighted, ready for Back. Always loaded
// again.
void CWunderlandContainer::OpenMyDevicesL()
    {
    if (iOverlay != EOverlayNone || !iToken)
        {
        return;
        }
    iDevicesPage->ResetL(KMyDevicesTitle, KMyDevicesHeading);
    iDeviceIds.Reset();
    iDeviceNames->Reset();
    iCurrentDevice = -1;
    iDevicesKeepRow = 0;
    iDevicesPage->SetStatusL(KLoadingText, EFalse);
    SetSoftkeysL(R_AVKON_SOFTKEYS_SELECT_BACK);
    iOverlay = EOverlayMyDevices;
    HideTooltip();
    iDevicesPage->MakeVisible(ETrue);
    iDevicesWanted = ETrue;
    DrawDeferred();
    StartNextRequest();
    }

// Its load stops. The softkeys last: the page is closed even if they can't
// be set.
void CWunderlandContainer::CloseMyDevicesL()
    {
    if (iOverlay != EOverlayMyDevices)
        {
        return;
        }
    iDevicesWanted = EFalse;
    if (iDevicesLoading)
        {
        iDevicesLoading = EFalse;
        iApi->CancelRequest();   // the running request is GET /me/tokens
        }
    iDevicesPage->SetHighlighted(-1);
    iDevicesPage->MakeVisible(EFalse);
    iOverlay = EOverlayNone;
    iTabBar->SetBarFocused(EFalse);
    const TInt row = iAccountPage->IndexOf(CWunderlandAccountPage::ERowMyDevices);
    // Signed out meanwhile: the sign-in button
    iAccountPage->SetHighlighted(row >= 0 ? row : CWunderlandAccountPage::ERowSignIn);
    DrawDeferred();
    SetSoftkeysL(R_AVKON_SOFTKEYS_OPTIONS_EXIT);
    }

void CWunderlandContainer::LoadDevices()
    {
    if (!iDevicesWanted || iApi->IsBusy())
        {
        return;
        }
    iDevicesWanted = EFalse;
    TRAPD(err, iApi->StartTokensL());
    if (err == KErrNone)
        {
        iDevicesLoading = ETrue;
        }
    else
        {
        TRAP_IGNORE(ShowDevicesFailedL());
        }
    }

// The rows in the server's order: the name, then "This phone" or the day
// it was last used (local time).
void CWunderlandContainer::DevicesLoadedL(const CWunderlandApiResponse& aResponse)
    {
    if (iOverlay != EOverlayMyDevices)
        {
        return;
        }
    User::LeaveIfError(aResponse.Error());
    iDevicesPage->ResetL(KMyDevicesTitle, KMyDevicesHeading);
    iDeviceIds.Reset();
    iDeviceNames->Reset();
    iCurrentDevice = -1;
    const TTimeIntervalSeconds offset(User::UTCOffset());
    const TInt count = aResponse.Count();
    for (TInt i = 0; i < count; ++i)
        {
        const TWunderlandToken token(aResponse.ItemAt(i));
        if (!token.IsValid())
            {
            continue;
            }
        const TPtrC name(token.DeviceName().Length() > 0 ? token.DeviceName() : KUnknownDevice());
        TBuf<KMaxDateText> detail;
        TTime used;
        if (token.IsCurrent())
            {
            detail.Copy(KThisPhone);
            }
        else if (token.LastUsedAt(used) == KErrNone)
            {
            used += offset;
            const TDateTime date(used.DateTime());
            const TPtrC month(KMonthNames[date.Month()]);
            detail.Format(KDateFormat, date.Day() + 1, &month, date.Year());
            }
        // All three or none, so the rows and ids stay in step
        iDeviceIds.AppendL(token.Id());
        TRAPD(err,
            iDeviceNames->AppendL(name);
            iDevicesPage->AppendL(name, detail);
        );
        if (err != KErrNone)
            {
            iDeviceIds.Remove(iDeviceIds.Count() - 1);
            if (iDeviceNames->Count() > iDeviceIds.Count())
                {
                iDeviceNames->Delete(iDeviceNames->Count() - 1);
                }
            User::Leave(err);
            }
        if (token.IsCurrent())
            {
            iCurrentDevice = iDeviceIds.Count() - 1;
            }
        }
    iDevicesPage->SetStatusL(KNullDesC, EFalse);
    const TInt rows = iDeviceIds.Count();
    iDevicesPage->SetHighlighted(rows == 0 ? -1 : Min(iDevicesKeepRow, rows - 1));
    DrawDeferred();
    }

// No rows and a status that Select, Down or a tap retries.
void CWunderlandContainer::ShowDevicesFailedL()
    {
    if (iOverlay != EOverlayMyDevices)
        {
        return;
        }
    iDevicesPage->ResetL(KMyDevicesTitle, KMyDevicesHeading);
    iDeviceIds.Reset();
    iDeviceNames->Reset();
    iCurrentDevice = -1;
    iDevicesPage->SetStatusL(KDevicesFailed, ETrue);
    DrawDeferred();
    }

// After a Yes. Another device is signed out under a wait note (Cancel drops
// it) once the client is idle; this phone is signed out here and now.
void CWunderlandContainer::SelectDeviceL(TInt aRow)
    {
    if (iOverlay != EOverlayMyDevices || AccountRequestPending() || !iToken
        || aRow < 0 || aRow >= iDeviceIds.Count())
        {
        return;
        }
    if (aRow == iCurrentDevice)
        {
        if (ConfirmL(KSignOutThisPhone) && iOverlay == EOverlayMyDevices && iToken)
            {
            CloseMyDevicesL();
            SignOutL();   // the Account tab's sign-in button
            }
        return;
        }
    const TInt id = iDeviceIds[aRow];
    HBufC* name = iDeviceNames->MdcaPoint(aRow).AllocLC();
    HBufC* query = HBufC::NewLC(KSignOutDevice().Length() + name->Length());
    query->Des().Format(KSignOutDevice, name);
    const TBool yes = ConfirmL(*query);
    CleanupStack::PopAndDestroy(query);
    // No, or the page closed / reloaded while the query was open
    if (!yes || iOverlay != EOverlayMyDevices || AccountRequestPending() || !iToken
        || aRow >= iDeviceIds.Count() || iDeviceIds[aRow] != id)
        {
        CleanupStack::PopAndDestroy(name);
        return;
        }
    CleanupStack::Pop(name);
    delete iRevokeName;
    iRevokeName = name;
    iRevokeWanted = id;
    TRAPD(err, ShowWaitNoteL(KSigningOutDevice));
    if (err != KErrNone)
        {
        iRevokeWanted = 0;
        User::Leave(err);
        }
    StartNextRequest();
    }

// Signed out: a note, and the list again (the highlight on the same row,
// or the new last one). Already gone (404): only the list again.
void CWunderlandContainer::RevokeLoadedL(const CWunderlandApiResponse& aResponse)
    {
    const TInt error = aResponse.Error();
    if (error != KErrNotFound)
        {
        User::LeaveIfError(error);
        }
    if (iOverlay == EOverlayMyDevices && !iDevicesLoading)
        {
        iDevicesKeepRow = Max(iDevicesPage->Highlighted(), 0);
        iDevicesWanted = ETrue;   // from StartNextRequest(), after this callback
        }
    if (error == KErrNone && iRevokeName)
        {
        // Done either way: a note that can't be shown isn't a failure
        TRAP_IGNORE(
            HBufC* text = HBufC::NewLC(KDeviceSignedOut().Length() + iRevokeName->Length());
            text->Des().Format(KDeviceSignedOut, iRevokeName);
            ShowNoteL(*text, EFalse);
            CleanupStack::PopAndDestroy(text);
        );
        }
    }

// The list stays as it was. aResponse is NULL when the request couldn't be
// started. A refused token has its own note already, and signing out closed
// the page.
void CWunderlandContainer::ShowRevokeFailedL(TInt aError, const CWunderlandApiResponse* aResponse)
    {
    if (aError == KErrCancel || aError == KErrNotReady || (aResponse && aResponse->TokenRejected()))
        {
        return;   // the access point prompt was cancelled, or the user was signed out
        }
    const TInt status = aResponse ? aResponse->HttpStatus() : 0;
    const TDesC* text = &KRevokeFailed();
    if (status == 0 && aError != KErrNoMemory)
        {
        text = &KSignInNoConnection();   // no answer at all
        }
    ShowNoteL(*text, ETrue);
    }

// ---------------------------------------------------------------------------
// My stuff
//
// Loaded in the background once Home's first page is in (or when the
// Account tab is opened first); the list kept from the last run shows until
// then. The registry is read a few packages per step of a CIdle, so keys,
// redraws and the network go first; the batches take the shared client
// last (after list pages, categories and icons) unless My stuff is showing
// (StartNextRequest). A reload asked for while one runs follows it.

void CWunderlandContainer::LoadMyStuff()
    {
    if (iStuffLoad == EStuffScanning || iStuffLoad == EStuffWanted || iStuffLoad == EStuffLoading)
        {
        iStuffAgain = ETrue;   // the registry may have changed since this one read it
        return;
        }
    iStuffAgain = EFalse;
    iStuffPlatform = iPlatform;   // a new "Show apps for" waits for the next load
    TRAPD(err, iMyStuff->StartScanL());
    if (err != KErrNone)
        {
        StuffFailed();
        return;
        }
    iStuffLoad = EStuffScanning;
    if (!iStuffShown)
        {
        TRAP_IGNORE(iAccountPage->SetStuffStatusL(CWunderlandAccountPage::EStuffLoading));
        }
    iStuffScan->Start(TCallBack(CWunderlandContainer::StuffScanCallBack, this));
    }

// A few packages per call, so keys, redraws and the network get their turn
// in between. Returns non-zero to be called again.
TInt CWunderlandContainer::StuffScanCallBack(TAny* aSelf)
    {
    CWunderlandContainer* self = static_cast<CWunderlandContainer*>(aSelf);
    TBool more = EFalse;
    TRAPD(err, more = self->iMyStuff->ScanStepL());
    if (err != KErrNone)
        {
        self->StuffFailed();
        return 0;
        }
    if (more)
        {
        return 1;
        }
    self->iStuffLoad = EStuffWanted;
    self->StartNextRequest();   // the first batch, once the client is free
    return 0;
    }

void CWunderlandContainer::LoadStuffBatch()
    {
    if (iStuffLoad != EStuffWanted || iApi->IsBusy())
        {
        return;
        }
    RArray<TWunderlandInstalledApp> batch;
    TBool more = EFalse;
    TRAPD(err, more = iMyStuff->NextBatchL(batch));
    if (err == KErrNone && more)
        {
        TRAP(err, iApi->StartUpdatesL(WunderlandPlatform::Id(iStuffPlatform), batch));   // empty: no filter
        }
    batch.Close();
    if (err != KErrNone)
        {
        StuffFailed();
        }
    else if (!more)
        {
        StuffFinished();
        }
    else
        {
        iStuffLoad = EStuffLoading;
        }
    }

TInt CWunderlandContainer::StuffStartCallBack(TAny* aSelf)
    {
    CWunderlandContainer* self = static_cast<CWunderlandContainer*>(aSelf);
    if (self->iStuffLoad == EStuffNone)   // not started by the Account tab meanwhile
        {
        self->LoadMyStuff();
        }
    return 0;
    }

void CWunderlandContainer::StuffFinished()
    {
    iMyStuff->Finish();
    iStuffLoad = EStuffDone;
    iStuffShown = ETrue;
    TRAP_IGNORE(ShowMyStuffL());   // only leaves on OOM: the old rows stay
    // Saved with the platform the batches asked for (SetPlatformL during
    // the load queued another one for the new platform)
    TRAP_IGNORE(iMyStuff->SaveL(iEikonEnv->FsSession(), WunderlandPlatform::Id(iStuffPlatform)));
    if (iStuffAgain)
        {
        LoadMyStuff();
        }
    }

// A reload that fails keeps the rows of the last one. A reload asked for
// meanwhile (an install, a new "Show apps for") is still tried, once:
// LoadMyStuff clears iStuffAgain before it starts.
void CWunderlandContainer::StuffFailed()
    {
    iStuffLoad = EStuffFailed;
    if (!iStuffShown)
        {
        TRAP_IGNORE(iAccountPage->SetStuffStatusL(CWunderlandAccountPage::EStuffFailed));
        }
    if (iStuffAgain)
        {
        LoadMyStuff();
        }
    }

// The Account tab gets the number of updates and the most recently installed
// apps; the page the whole list, sorted with the updates first.
void CWunderlandContainer::ShowMyStuffL()
    {
    const TInt highlighted = iMyStuffPage->Highlighted();
    iStuffIcons->Reset();
    FillMyStuffPageL();
    const TInt rows = iMyStuffPage->Count();
    if (iOverlay == EOverlayMyStuff && rows > 0)
        {
        iMyStuffPage->SetHighlighted(highlighted < 0 ? 0 : Min(highlighted, rows - 1));
        }

    if (iMyStuff->Count() == 0)
        {
        iAccountPage->SetStuffStatusL(CWunderlandAccountPage::EStuffEmpty);
        return;
        }
    iAccountPage->SetStuffL(*iMyStuff);
    }

// Every app (an update has the update sign and a subtitle that says so), or
// as the Updates page only the updates. They're the list's first ones, so a
// row's number is its entry's index either way. No highlight afterwards.
void CWunderlandContainer::FillMyStuffPageL()
    {
    _LIT(KUpdateTo, "Update: ");
    _LIT(KOtherVersion, "Other version: ");
    const TInt KSubtitleLength = 40;   // as the list keeps it

    CWunderlandAppList& list = iMyStuffPage->List();
    list.Reset();
    const TInt count = iStuffUpdatesOnly ? iMyStuff->UpdateCount() : iMyStuff->Count();
    TBuf<KSubtitleLength> subtitle;
    for (TInt i = 0; i < count; ++i)
        {
        const CWunderlandMyStuff::CEntry& entry = iMyStuff->At(i);
        if (entry.iUpdate == CWunderlandMyStuff::EUpdateNone)
            {
            subtitle = entry.iCategory->Left(KSubtitleLength);
            }
        else
            {
            subtitle.Copy(entry.iUpdate == CWunderlandMyStuff::EUpdateNewer ? KUpdateTo() : KOtherVersion());
            subtitle.Append(entry.iVersion->Left(KSubtitleLength - subtitle.Length()));
            }
        list.AppendL(*entry.iTitle, subtitle, entry.iRating, entry.iId);
        list.SetBadge(i, entry.iUpdate != CWunderlandMyStuff::EUpdateNone);
        TRAP_IGNORE(iStuffIcons->AddL(i, *entry.iIconUrl));   // optional: the placeholder stays
        }
    list.SetMoreAvailable(EFalse);
    iStuffIcons->Resume();
    }

// A drive that isn't in the phone now (a card taken out) is still shown by
// its letter: the setting keeps it, and a download asks then.
_LIT(KAskEveryTime, "Ask every time");

void CWunderlandContainer::ShowSettingsL()
    {
    RFs& fs = iEikonEnv->FsSession();
    const TUint drive = WunderlandSettings::InstallDrive(fs);
    TBuf<KWunderlandMaxDriveName> name;
    WunderlandDrives::TDrive info;
    if (drive == WunderlandSettings::KAskDrive)
        {
        name.Copy(KAskEveryTime);
        }
    else if (WunderlandDrives::Find(fs, TChar(drive), info))
        {
        WunderlandDrives::Name(info, name);
        }
    else
        {
        WunderlandDrives::NameFromLetter(TChar(drive), name);
        }
    iSettingsPage->SetValueL(CWunderlandSettingsPage::ERowInstallTo, name);
    ShowPlatformValueL();
    }

// "This phone (S60 5th Edition)", or the platform chosen
void CWunderlandContainer::ShowPlatformValueL()
    {
    _LIT(KThisPhoneFormat, "%S (%S)");
    const TInt setting = WunderlandSettings::Platform(iEikonEnv->FsSession());
    if (setting == WunderlandSettings::KPlatformAuto)
        {
        const TDesC& platform = WunderlandPlatform::Name(iPhonePlatform);
        HBufC* value = HBufC::NewLC(KThisPhone().Length() + platform.Length() + KThisPhoneFormat().Length());
        value->Des().Format(KThisPhoneFormat, &KThisPhone(), &platform);
        iSettingsPage->SetValueL(CWunderlandSettingsPage::ERowPlatform, *value);
        CleanupStack::PopAndDestroy(value);
        }
    else
        {
        iSettingsPage->SetValueL(CWunderlandSettingsPage::ERowPlatform,
            WunderlandPlatform::Name(static_cast<WunderlandPlatform::TPlatform>(setting)));
        }
    }

void CWunderlandContainer::ChangeSettingL(TInt aRow)
    {
    if (iOverlay != EOverlaySettings || iChoiceOpen
        || aRow < 0 || aRow >= CWunderlandSettingsPage::ERowCount)
        {
        return;
        }
    OpenChoiceL(aRow);
    }

// Covers the Settings page. Install to: "Ask every time", then the drives
// in the phone now with their free space. Show apps for: "This phone" (its
// platform on the right), each platform, "All platforms". The saved value
// has the dot and the highlight (none if it's a drive that isn't there
// now). Softkeys stay Select / Back.
void CWunderlandContainer::OpenChoiceL(TInt aRow)
    {
    iChoiceValues.Reset();
    TInt chosen = -1;
    RFs& fs = iEikonEnv->FsSession();
    if (aRow == CWunderlandSettingsPage::ERowPlatform)
        {
        _LIT(KTitle, "Show apps for");
        _LIT(KHeading, "Lists show the apps made for");
        const TInt current = WunderlandSettings::Platform(fs);
        iChoicePage->ResetL(KTitle, KHeading);
        iChoicePage->AppendL(KThisPhone, WunderlandPlatform::Name(iPhonePlatform));
        User::LeaveIfError(iChoiceValues.Append(WunderlandSettings::KPlatformAuto));
        // The platforms, then all of them (EAll, 0) last
        for (TInt i = 1; i <= WunderlandPlatform::KCount; i++)
            {
            const WunderlandPlatform::TPlatform platform =
                static_cast<WunderlandPlatform::TPlatform>(i % WunderlandPlatform::KCount);
            iChoicePage->AppendL(WunderlandPlatform::Name(platform), KNullDesC);
            User::LeaveIfError(iChoiceValues.Append(platform));
            }
        chosen = iChoiceValues.Find(current);
        }
    else
        {
        _LIT(KTitle, "Install to");
        _LIT(KHeading, "Downloads and installs go to");
        const TUint current = WunderlandSettings::InstallDrive(fs);
        RArray<WunderlandDrives::TDrive> drives;
        CleanupClosePushL(drives);
        WunderlandDrives::ListL(fs, drives);

        iChoicePage->ResetL(KTitle, KHeading);
        iChoicePage->AppendL(KAskEveryTime, KNullDesC);
        User::LeaveIfError(iChoiceValues.Append(WunderlandSettings::KAskDrive));
        chosen = (current == WunderlandSettings::KAskDrive) ? 0 : -1;
        for (TInt i = 0; i < drives.Count(); i++)
            {
            TBuf<KWunderlandMaxDriveName> name;
            WunderlandDrives::Name(drives[i], name);
            TBuf<KWunderlandMaxDriveName> free;
            WunderlandDrives::FormatFree(drives[i].iFree, free);
            iChoicePage->AppendL(name, free);
            const TUint letter = drives[i].iLetter;
            User::LeaveIfError(iChoiceValues.Append(letter));
            if (letter == current)
                {
                chosen = iChoiceValues.Count() - 1;
                }
            }
        CleanupStack::PopAndDestroy(&drives);
        }

    iChoiceRow = aRow;
    iChoiceOpen = ETrue;
    iSettingsPage->MakeVisible(EFalse);
    iChoicePage->MakeVisible(ETrue);
    iChoicePage->SetChosen(chosen);
    if (chosen < 0)
        {
        iChoicePage->SetHighlighted(0);
        }
    DrawDeferred();
    }

void CWunderlandContainer::CloseChoiceL()
    {
    if (!iChoiceOpen)
        {
        return;
        }
    iChoiceOpen = EFalse;
    iChoicePage->MakeVisible(EFalse);
    iChoicePage->SetHighlighted(-1);
    iChoiceValues.Reset();
    iSettingsPage->MakeVisible(ETrue);
    iSettingsPage->SetHighlighted(iChoiceRow);
    DrawDeferred();
    }

void CWunderlandContainer::PickChoiceL(TInt aIndex)
    {
    if (!iChoiceOpen || aIndex < 0 || aIndex >= iChoiceValues.Count())
        {
        return;
        }
    const TInt value = iChoiceValues[aIndex];
    if (iChoiceRow == CWunderlandSettingsPage::ERowPlatform)
        {
        SetPlatformL(value);
        }
    else
        {
        WunderlandSettings::SetInstallDriveL(iEikonEnv->FsSession(), value);
        }
    CloseChoiceL();
    ShowSettingsL();
    }

// Saved, then used from the next request. If the lists change: Home loads
// again from its first page (under the Settings page), and the categories
// (counted for the platform) are loaded again when their page opens. The
// other lists load again whenever they're opened.
void CWunderlandContainer::SetPlatformL(TInt aSetting)
    {
    WunderlandSettings::SetPlatformL(iEikonEnv->FsSession(), aSetting);
    const WunderlandPlatform::TPlatform platform = (aSetting == WunderlandSettings::KPlatformAuto)
        ? iPhonePlatform : static_cast<WunderlandPlatform::TPlatform>(aSetting);
    if (platform == iPlatform)
        {
        return;
        }
    iPlatform = platform;
    for (TInt i = 0; i < iContentTypes.Count(); i++)
        {
        iContentTypes[i]->iLoadedAt = TTime(0);   // stale: HasFreshCategories
        }
    if (iCategoriesLoading >= 0)
        {
        iApi->CancelRequest();   // for the old platform; its page isn't open
        iCategoriesLoading = -1;
        }
    if (iStuffLoad != EStuffNone || iStuffShown)
        {
        LoadMyStuff();   // POST /updates matches by platform; the kept list too
        }
    ResetFeed(iHomeFeed);   // starts the waiting requests again
    }

const TDesC& CWunderlandContainer::PlatformId() const
    {
    return WunderlandPlatform::Id(iPlatform);
    }

void CWunderlandContainer::HandleSelectL()
    {
    if (iOverlay == EOverlayMyDevices)
        {
        if (iDevicesPage->CanRetry())
            {
            HandleRetryL(*iDevicesPage);
            }
        else
            {
            SelectDeviceL(iDevicesPage->Highlighted());
            }
        return;
        }
    if (iOverlay != EOverlaySettings)
        {
        return;
        }
    if (iChoiceOpen)
        {
        PickChoiceL(iChoicePage->Highlighted());
        }
    else
        {
        ChangeSettingL(iSettingsPage->Highlighted());
        }
    }

// The link comes from GET /, which Home asks for at start-up. Without it
// (that request failed, or the server has no such link) a note says so;
// Home's retry asks GET / again. No browser: the error's own note.
void CWunderlandContainer::OpenLegalPageL(TLegalPage aPage)
    {
    const HBufC* url = iCopyrightUrl;
    if (aPage == ELegalTerms)
        {
        url = iTermsUrl;
        }
    else if (aPage == ELegalPrivacy)
        {
        url = iPrivacyUrl;
        }
    if (!url || url->Length() == 0)
        {
        CAknInformationNote* note = new (ELeave) CAknInformationNote(ETrue);
        note->ExecuteLD(KNoLegalPage);
        return;
        }
    TRAPD(err, WunderlandBrowser::OpenUrlL(*url));
    if (err != KErrNone)
        {
        iEikonEnv->HandleError(err);
        }
    }

void CWunderlandContainer::OpenAccountRowL(TInt aIndex)
    {
    TInt stuff = 0;
    switch (iAccountPage->RowAt(aIndex, stuff))
        {
        case CWunderlandAccountPage::ERowSignIn:
            if (aIndex == 0)
                {
                OpenSignInL();
                }
            break;
        case CWunderlandAccountPage::ERowStuff:
            if (stuff < iMyStuff->RecentCount())
                {
                const CWunderlandMyStuff::CEntry& entry = iMyStuff->RecentAt(stuff);
                OpenItemL(entry.iId, *entry.iTitle);
                }
            break;
        case CWunderlandAccountPage::ERowStuffStatus:
            if (iStuffLoad == EStuffFailed)
                {
                LoadMyStuff();   // the failure row retries
                }
            break;
        case CWunderlandAccountPage::ERowUpdates:
            OpenMyStuffL(ETrue);
            break;
        case CWunderlandAccountPage::ERowSeeAllStuff:
            OpenMyStuffL(EFalse);
            break;
        case CWunderlandAccountPage::ERowMyRatings:
            OpenMyRatingsL();
            break;
        case CWunderlandAccountPage::ERowMyDevices:
            OpenMyDevicesL();
            break;
        case CWunderlandAccountPage::ERowChangePassword:
            OpenChangePasswordL();
            break;
        case CWunderlandAccountPage::ERowSettings:
            OpenSettingsL();
            break;
        case CWunderlandAccountPage::ERowTerms:
            OpenLegalPageL(ELegalTerms);
            break;
        case CWunderlandAccountPage::ERowPrivacyPolicy:
            OpenLegalPageL(ELegalPrivacy);
            break;
        case CWunderlandAccountPage::ERowCopyright:
            OpenLegalPageL(ELegalCopyright);
            break;
        case CWunderlandAccountPage::ERowSignOut:
            SignOutL();
            break;
        default:
            break;
        }
    }

// ---------------------------------------------------------------------------
// Account
//
// The login, the logout and GET /me share the one client with everything
// else; StartAccountRequest() starts them before any other waiting request.

// A token kept from an earlier run: signed in at once with the kept
// username, then GET /me checks the token (a 401 signs out, see
// HandleApiResponseL) and keeps it alive on the server. Offline the user
// stays signed in.
void CWunderlandContainer::LoadAccount()
    {
    TBuf<KWunderlandMaxToken> token;
    TBuf<KWunderlandMaxAccountName> username;
    RFs& fs = iEikonEnv->FsSession();
    const TInt err = WunderlandAccountStore::Load(fs, token, username);
    if (err == KErrCorrupt)
        {
        WunderlandAccountStore::Forget(fs);
        }
    if (err != KErrNone)
        {
        return;
        }
    TRAPD(setErr, SetSignedInL(token, username));
    token.FillZ();
    if (setErr != KErrNone)
        {
        ForgetAccount();   // out of memory: start signed out, nothing half set
        return;
        }
    iMeWanted = ETrue;
    }

// The client's token, iToken and the Account tab. On a leave the caller
// calls ForgetAccount(), so nothing stays half set.
void CWunderlandContainer::SetSignedInL(const TDesC& aToken, const TDesC& aUsername)
    {
    HBufC* copy = aToken.AllocLC();
    iAccountPage->SetSignedInL(aUsername);
    iApi->SetTokenL(aToken);
    CleanupStack::Pop(copy);
    if (iToken)
        {
        iToken->Des().FillZ();
        delete iToken;
        }
    iToken = copy;
    }

void CWunderlandContainer::StartAccountRequest()
    {
    if (!iApi->IsBusy() && iLoginWanted)
        {
        iLoginWanted = EFalse;
        TRAPD(err, iApi->StartLoginL(*iLoginEmail, *iLoginPassword, iDeviceName->Name()));
        WipeLogin();
        if (err == KErrNone)
            {
            iLoginLoading = ETrue;
            }
        else
            {
            CloseWaitNote();
            TRAP_IGNORE(ShowSignInFailedL(err, 0, KNullDesC));
            }
        }
    if (!iApi->IsBusy() && iRegisterWanted)
        {
        iRegisterWanted = EFalse;
        TRAPD(err, iApi->StartRegisterL(*iRegisterUsername, *iLoginEmail, *iLoginPassword));
        WipeLogin();
        if (err == KErrNone)
            {
            iRegisterLoading = ETrue;
            }
        else
            {
            CloseWaitNote();
            TRAP_IGNORE(ShowSignUpFailedL(err, NULL));
            }
        }
    if (!iApi->IsBusy() && iResetWanted)
        {
        iResetWanted = EFalse;
        TRAPD(err, iApi->StartPasswordResetL(*iLoginEmail));
        WipeLogin();
        if (err == KErrNone)
            {
            iResetLoading = ETrue;
            }
        else
            {
            CloseWaitNote();
            TRAP_IGNORE(ShowResetFailedL(err, NULL));
            }
        }
    if (!iApi->IsBusy() && iRateWanted > 0)
        {
        const TInt stars = iRateWanted;
        iRateWanted = 0;
        TRAPD(err,
            HBufC* text = iReviewsPage->ChangedTextL();
            CleanupStack::PushL(text);
            iApi->StartRateL(ItemId(), stars, text);
            CleanupStack::PopAndDestroy(text);
        );
        if (err == KErrNone)
            {
            iRateLoading = ETrue;
            }
        else
            {
            CloseWaitNote();
            TRAP_IGNORE(ShowRateFailedL(err, NULL));
            }
        }
    if (!iApi->IsBusy() && iDeleteRatingWanted > 0)
        {
        const TInt id = iDeleteRatingWanted;
        iDeleteRatingWanted = 0;
        TRAPD(err, iApi->StartDeleteRatingL(id));
        if (err == KErrNone)
            {
            iDeleteRatingLoading = ETrue;
            }
        else
            {
            CloseWaitNote();
            TRAP_IGNORE(ShowDeleteRatingFailedL(err, NULL));
            }
        }
    if (!iApi->IsBusy() && iChangeWanted)
        {
        iChangeWanted = EFalse;
        TRAPD(err, iApi->StartChangePasswordL(*iChangeCurrent, *iChangeNew));
        WipeChangePassword();
        if (err == KErrNone)
            {
            iChangeLoading = ETrue;
            }
        else
            {
            CloseWaitNote();
            TRAP_IGNORE(ShowChangePasswordFailedL(err, NULL));
            }
        }
    if (!iApi->IsBusy() && iRevokeWanted > 0)
        {
        const TInt id = iRevokeWanted;
        iRevokeWanted = 0;
        TRAPD(err, iApi->StartRevokeTokenL(id));
        if (err == KErrNone)
            {
            iRevokeLoading = ETrue;
            }
        else
            {
            CloseWaitNote();
            TRAP_IGNORE(ShowRevokeFailedL(err, NULL));
            }
        }
    if (!iApi->IsBusy() && iLogoutToken)
        {
        TRAP_IGNORE(iApi->StartLogoutL(*iLogoutToken));   // a failure leaves the token to expire
        iLogoutToken->Des().FillZ();
        delete iLogoutToken;
        iLogoutToken = NULL;
        }
    if (!iApi->IsBusy() && iMeWanted)
        {
        iMeWanted = EFalse;
        if (iToken)
            {
            TRAP_IGNORE(iApi->StartMeL());   // only a check: the next start tries again
            }
        }
    }

// The "Sign in" softkey of the sign-in page. Both fields are needed; the
// server checks the rest. A password over the store's 72 bytes can't be
// anyone's: the server would answer invalid_credentials, so we say so
// without asking. The wait note stays until the answer.
void CWunderlandContainer::SignInL()
    {
    if (iOverlay != EOverlaySignIn || AccountRequestPending() || iToken)
        {
        return;
        }
    TBuf<KWunderlandMaxEmail> email;
    TBuf<KWunderlandMaxPassword> password;
    iSignInPage->GetFieldText(CWunderlandFormPage::ESignInEmail, email);
    iSignInPage->GetFieldText(CWunderlandFormPage::ESignInPassword, password);
    email.Trim();   // the server trims it too
    if (email.Length() == 0 || password.Length() == 0)
        {
        password.FillZ();
        ShowNoteL(KEnterEmailPassword, EFalse);
        return;
        }
    if (Utf8Length(password) > KWunderlandMaxPasswordBytes)
        {
        password.FillZ();
        ShowNoteL(KWrongCredentials, ETrue);
        return;
        }
    // Wiped whether or not the copies could be made
    HBufC* emailCopy = NULL;
    HBufC* passwordCopy = NULL;
    TRAPD(allocErr,
        emailCopy = email.AllocLC();
        passwordCopy = password.AllocL();
        CleanupStack::Pop(emailCopy);
    );
    password.FillZ();
    User::LeaveIfError(allocErr);
    WipeLogin();
    iLoginEmail = emailCopy;
    iLoginPassword = passwordCopy;
    iLoginWanted = ETrue;
    TRAPD(err, ShowWaitNoteL(KSigningIn));
    if (err != KErrNone)
        {
        WipeLogin();
        iLoginWanted = EFalse;
        User::Leave(err);
        }
    StartNextRequest();
    }

// The "Sign up" softkey of the sign-up page. The store's rules for the
// username and the password's length are checked here, so the usual
// mistakes get a note at once; the server checks the e-mail address and
// whether the names are free. The wait note stays until the answer.
void CWunderlandContainer::SignUpL()
    {
    if (iOverlay != EOverlaySignUp || AccountRequestPending() || iToken)
        {
        return;
        }
    TBuf<KWunderlandMaxUsername> username;
    TBuf<KWunderlandMaxEmail> email;
    TBuf<KWunderlandMaxPassword> password;
    iSignUpPage->GetFieldText(CWunderlandFormPage::ESignUpUsername, username);
    iSignUpPage->GetFieldText(CWunderlandFormPage::ESignUpEmail, email);
    iSignUpPage->GetFieldText(CWunderlandFormPage::ESignUpPassword, password);
    username.Trim();
    email.Trim();   // the server trims it too
    const TDesC* problem = NULL;
    if (username.Length() == 0 || email.Length() == 0 || password.Length() == 0)
        {
        problem = &KEnterSignUpFields();
        }
    else if (!IsValidUsername(username))
        {
        problem = &KBadUsername();
        }
    else if (Utf8Length(password) > KWunderlandMaxPasswordBytes)
        {
        problem = &KPasswordTooLong();
        }
    if (problem)
        {
        password.FillZ();
        ShowNoteL(*problem, EFalse);
        return;
        }
    // Wiped whether or not the copies could be made
    HBufC* usernameCopy = NULL;
    HBufC* emailCopy = NULL;
    HBufC* passwordCopy = NULL;
    TRAPD(allocErr,
        usernameCopy = username.AllocLC();
        emailCopy = email.AllocLC();
        passwordCopy = password.AllocL();
        CleanupStack::Pop(2, usernameCopy);
    );
    password.FillZ();
    User::LeaveIfError(allocErr);
    WipeLogin();
    iRegisterUsername = usernameCopy;
    iLoginEmail = emailCopy;
    iLoginPassword = passwordCopy;
    iRegisterWanted = ETrue;
    TRAPD(err, ShowWaitNoteL(KCreatingAccount));
    if (err != KErrNone)
        {
        WipeLogin();
        iRegisterWanted = EFalse;
        User::Leave(err);
        }
    StartNextRequest();
    }

// Created, not signed in: there's no token until the user confirms the
// account from the e-mail. Back to the sign-in page with the address filled
// in; the message saying so waits for OK, so it's shown once this callback
// has returned.
void CWunderlandContainer::RegisterLoadedL(const CWunderlandApiResponse& aResponse)
    {
    User::LeaveIfError(aResponse.Error());
    TBuf<KWunderlandMaxEmail> email;
    iSignUpPage->GetFieldText(CWunderlandFormPage::ESignUpEmail, email);
    email.Trim();
    HBufC* created = email.AllocL();
    delete iCreatedEmail;
    iCreatedEmail = created;
    if (iOverlay == EOverlaySignUp)
        {
        CloseSignUpL();
        }
    TRAP_IGNORE(iSignInPage->SetFieldTextL(CWunderlandFormPage::ESignInEmail, email));
    iAccountCreated->CallBack();
    }

TInt CWunderlandContainer::AccountCreatedCallBack(TAny* aSelf)
    {
    TRAP_IGNORE(static_cast<CWunderlandContainer*>(aSelf)->ShowAccountCreatedL());
    return 0;
    }

void CWunderlandContainer::ShowAccountCreatedL()
    {
    if (!iCreatedEmail)
        {
        return;
        }
    HBufC* text = HBufC::NewLC(KAccountCreated().Length() + iCreatedEmail->Length());
    text->Des().Format(KAccountCreated, iCreatedEmail);
    delete iCreatedEmail;
    iCreatedEmail = NULL;
    CAknMessageQueryDialog* dialog = CAknMessageQueryDialog::NewL(*text);
    dialog->PrepareLC(R_AVKON_MESSAGE_QUERY_DIALOG);
    dialog->ButtonGroupContainer().MakeCommandVisible(EAknSoftkeyCancel, EFalse);
    dialog->QueryHeading()->SetTextL(KAccountCreatedTitle());   // takes a TPtrC
    dialog->RunLD();
    CleanupStack::PopAndDestroy(text);
    if (iOverlay == EOverlaySignIn)
        {
        iSignInPage->SetHighlighted(CWunderlandFormPage::ESignInPassword);
        }
    }

TBool CWunderlandContainer::AccountRequestPending() const
    {
    return iLoginWanted || iLoginLoading || iRegisterWanted || iRegisterLoading
        || iResetWanted || iResetLoading || iRateWanted > 0 || iRateLoading
        || iDeleteRatingWanted > 0 || iDeleteRatingLoading
        || iChangeWanted || iChangeLoading || iRevokeWanted > 0 || iRevokeLoading;
    }

// "Forgot your password?" on the sign-in page: the store mails a reset link
// to the address in the E-mail field (empty: a note, and the field is
// edited). The wait note stays until the answer.
void CWunderlandContainer::ForgotPasswordL()
    {
    if (iOverlay != EOverlaySignIn || AccountRequestPending() || iToken)
        {
        return;
        }
    TBuf<KWunderlandMaxEmail> email;
    iSignInPage->GetFieldText(CWunderlandFormPage::ESignInEmail, email);
    email.Trim();   // the server trims it too
    if (email.Length() == 0)
        {
        iSignInPage->SetHighlighted(CWunderlandFormPage::ESignInEmail);
        ShowNoteL(KEnterEmail, EFalse);
        return;
        }
    HBufC* emailCopy = email.AllocL();
    WipeLogin();
    iLoginEmail = emailCopy;
    iResetWanted = ETrue;
    TRAPD(err, ShowWaitNoteL(KSendingResetLink));
    if (err != KErrNone)
        {
        WipeLogin();
        iResetWanted = EFalse;
        User::Leave(err);
        }
    StartNextRequest();
    }

// The same answer whether or not the address has an account. The message
// waits for OK, so it's shown once this callback has returned. The user
// stays on the sign-in page.
void CWunderlandContainer::PasswordResetLoadedL(const CWunderlandApiResponse& aResponse)
    {
    User::LeaveIfError(aResponse.Error());
    iResetSent->CallBack();
    }

TInt CWunderlandContainer::ResetSentCallBack(TAny* aSelf)
    {
    TRAP_IGNORE(static_cast<CWunderlandContainer*>(aSelf)->ShowResetSentL());
    return 0;
    }

void CWunderlandContainer::ShowResetSentL()
    {
    // A heap copy: the dialog may wrap the text in place, and a _LIT is read-only
    HBufC* text = KResetSent().AllocLC();
    CAknMessageQueryDialog* dialog = CAknMessageQueryDialog::NewL(*text);
    dialog->PrepareLC(R_AVKON_MESSAGE_QUERY_DIALOG);
    dialog->ButtonGroupContainer().MakeCommandVisible(EAknSoftkeyCancel, EFalse);
    dialog->QueryHeading()->SetTextL(KResetSentTitle());   // takes a TPtrC
    dialog->RunLD();
    CleanupStack::PopAndDestroy(text);
    if (iOverlay == EOverlaySignIn)
        {
        iSignInPage->SetHighlighted(CWunderlandFormPage::ESignInPassword);
        }
    }

// The e-mail field stays as it is, for another try. aResponse is NULL when
// the request couldn't be started.
void CWunderlandContainer::ShowResetFailedL(TInt aError, const CWunderlandApiResponse* aResponse)
    {
    if (aError == KErrCancel)
        {
        return;   // the user cancelled the access point prompt
        }
    const TDesC& code = aResponse ? aResponse->ErrorCode() : KNullDesC();
    const TInt status = aResponse ? aResponse->HttpStatus() : 0;
    const TDesC* text = &KResetFailed();
    if (code == KCodeInvalidParameter)
        {
        text = &KCheckEmail();
        }
    else if (status == 0 && aError != KErrNoMemory)
        {
        text = &KSignInNoConnection();   // no answer at all
        }
    ShowNoteL(*text, ETrue);
    }

// The fields stay as they are, for another try. aResponse is NULL when the
// request couldn't be started.
void CWunderlandContainer::ShowSignUpFailedL(TInt aError, const CWunderlandApiResponse* aResponse)
    {
    if (aError == KErrCancel)
        {
        return;   // the user cancelled the access point prompt
        }
    const TDesC& code = aResponse ? aResponse->ErrorCode() : KNullDesC();
    const TInt status = aResponse ? aResponse->HttpStatus() : 0;
    const TDesC* text = &KSignUpFailed();
    if (code == KCodeInvalidParameter)
        {
        const TDesC& parameter = aResponse->ErrorParameter();
        if (parameter == KFieldUsername)
            {
            text = &KCheckUsername();
            }
        else if (parameter == KFieldEmail)
            {
            text = &KCheckEmail();
            }
        else if (parameter == KFieldPassword)
            {
            text = &KCheckPassword();
            }
        else
            {
            text = &KCheckSignUpFields();
            }
        }
    else if (code == KCodeConflict)
        {
        const TDesC& field = aResponse->ErrorField();
        if (field == KFieldUsername)
            {
            text = &KUsernameTaken();
            }
        else if (field == KFieldEmail)
            {
            text = &KEmailTaken();
            }
        }
    else if (code == KCodeMailUnavailable)
        {
        text = &KMailUnavailable();
        }
    else if (status == 0 && aError != KErrNoMemory)
        {
        text = &KSignInNoConnection();   // no answer at all
        }
    ShowNoteL(*text, ETrue);
    }

// Signed in: the client sends the token from now on, the file keeps it for
// the next run (if it can't be written, only this run is signed in), and
// the sign-in page closes onto the Account tab.
void CWunderlandContainer::LoginLoadedL(const CWunderlandApiResponse& aResponse)
    {
    User::LeaveIfError(aResponse.Error());
    const TWunderlandLogin login(aResponse.Data());
    const TDesC& token = login.Token();
    const TDesC& username = login.User().Username();
    if (token.Length() == 0 || token.Length() > KWunderlandMaxToken)
        {
        User::Leave(KErrCorrupt);
        }
    TPtrC shown(username.Left(KWunderlandMaxAccountName));
    TRAPD(err, SetSignedInL(token, shown));
    if (err != KErrNone)
        {
        ForgetAccount();
        User::Leave(err);
        }
    TRAP_IGNORE(WunderlandAccountStore::SaveL(iEikonEnv->FsSession(), token, shown));
    CloseSignUpL();   // not open: the note kept the user on the sign-in page
    CloseSignInL();   // highlights the Account tab's first row
    }

// The fields stay as they are, for another try.
void CWunderlandContainer::ShowSignInFailedL(TInt aError, TInt aHttpStatus, const TDesC& aCode)
    {
    if (aError == KErrCancel)
        {
        return;   // the user cancelled the access point prompt
        }
    const TDesC* text = &KSignInFailed();
    if (aCode == KCodeInvalidCredentials)
        {
        text = &KWrongCredentials();
        }
    else if (aCode == KCodeEmailNotConfirmed)
        {
        text = &KNotConfirmed();
        }
    else if (aCode == KCodeInvalidParameter)
        {
        text = &KCheckFields();
        }
    else if (aHttpStatus == 0 && aError != KErrNoMemory)
        {
        text = &KSignInNoConnection();   // no answer at all
        }
    ShowNoteL(*text, ETrue);
    }

// Keeps the username up to date (it may have changed on the web). A failure
// changes nothing; a refused token was handled in HandleApiResponseL.
void CWunderlandContainer::MeLoadedL(const CWunderlandApiResponse& aResponse)
    {
    if (aResponse.Error() != KErrNone || !iToken)
        {
        return;
        }
    const TWunderlandUser user(aResponse.Data());
    TPtrC username(user.Username().Left(KWunderlandMaxAccountName));
    if (username.Length() == 0 || username == iAccountPage->Username())
        {
        return;   // the usual case: no need to write the file again
        }
    TRAP_IGNORE(WunderlandAccountStore::SaveL(iEikonEnv->FsSession(), *iToken, username));
    iAccountPage->SetSignedInL(username);
    }

// Signed out here at once; the server forgets the token when the client
// gets to it (offline it simply expires there after 90 days).
void CWunderlandContainer::SignOutL()
    {
    if (!iToken)
        {
        return;
        }
    HBufC8* logout = HBufC8::NewL(iToken->Length());
    logout->Des().Copy(*iToken);   // ASCII
    if (iLogoutToken)
        {
        iLogoutToken->Des().FillZ();   // an earlier sign-out's, not sent yet
        delete iLogoutToken;
        }
    iLogoutToken = logout;
    ForgetAccount();
    iAccountPage->SetHighlighted(CWunderlandAccountPage::ERowSignIn);
    StartNextRequest();
    }

void CWunderlandContainer::ForgetAccount()
    {
    TRAP_IGNORE(iApi->SetTokenL(KNullDesC));   // can't fail: no allocation for an empty token
    WunderlandAccountStore::Forget(iEikonEnv->FsSession());
    if (iToken)
        {
        iToken->Des().FillZ();
        delete iToken;
        iToken = NULL;
        }
    iMeWanted = EFalse;
    TRAP_IGNORE(iAccountPage->SetSignedOutL());
    // My ratings is the account's: it closes, back to the Account tab. An
    // item page opened from it returns there too.
    if (iOverlay == EOverlayMyRatings)
        {
        TRAP_IGNORE(CloseMyRatingsL());   // only the softkeys can leave; the page is closed anyway
        }
    else
        {
        if (iItemReturn == EOverlayMyRatings)
            {
            iItemReturn = EOverlayNone;
            iItemReturnRow = CWunderlandAccountPage::ERowSignIn;
            }
        ClearMyRatings();
        }
    // A rating deletion still waiting for the client is dropped (the one on
    // the way answers 401 and says nothing more)
    if (iDeleteRatingWanted > 0)
        {
        iDeleteRatingWanted = 0;
        CloseWaitNote();
        }
    // Change password too; a change still waiting for the client is dropped
    // (the one on the way answers 401 and says nothing more)
    if (iChangeWanted)
        {
        iChangeWanted = EFalse;
        WipeChangePassword();
        CloseWaitNote();
        }
    if (iOverlay == EOverlayChangePassword)
        {
        TRAP_IGNORE(CloseChangePasswordL());   // only the softkeys can leave; the page is closed anyway
        }
    // My devices too; a device sign-out still waiting for the client is
    // dropped (the one on the way answers 401 and says nothing more)
    if (iRevokeWanted > 0)
        {
        iRevokeWanted = 0;
        CloseWaitNote();
        }
    if (iOverlay == EOverlayMyDevices)
        {
        TRAP_IGNORE(CloseMyDevicesL());   // only the softkeys can leave; the page is closed anyway
        }
    }

void CWunderlandContainer::WipeLogin()
    {
    if (iLoginPassword)
        {
        iLoginPassword->Des().FillZ();
        delete iLoginPassword;
        iLoginPassword = NULL;
        }
    delete iLoginEmail;
    iLoginEmail = NULL;
    delete iRegisterUsername;
    iRegisterUsername = NULL;
    }

void CWunderlandContainer::ShowWaitNoteL(const TDesC& aText)
    {
    if (iWaitNote)
        {
        return;
        }
    iWaitNote = new (ELeave) CAknWaitDialog(reinterpret_cast<CEikDialog**>(&iWaitNote), ETrue);
    iWaitNote->PrepareLC(R_WUNDERLAND_WAIT_NOTE);
    iWaitNote->SetTextL(aText);
    iWaitNote->SetCallback(this);
    iWaitNote->RunLD();   // not a waiting dialog: returns at once
    }

// Closes the note at once, without DialogDismissedL acting on it. Not
// ProcessFinishedL(): that keeps the note up a moment longer while
// iWaitNote still points to it, and a sign-in started in that moment would
// find a note "already shown" and run with none (and no Cancel). The
// dialog's self-pointer can't be moved elsewhere, so it's deleted.
void CWunderlandContainer::CloseWaitNote()
    {
    if (iWaitNote)
        {
        iWaitNote->SetCallback(NULL);
        delete iWaitNote;   // NULLs iWaitNote
        }
    }

// Cancel on the wait note: the login, sign-up or password reset is dropped,
// whether it waits for the client or is already on the way.
void CWunderlandContainer::DialogDismissedL(TInt aButtonId)
    {
    if (aButtonId != EAknSoftkeyCancel)
        {
        return;
        }
    if (iLoginWanted)
        {
        iLoginWanted = EFalse;
        WipeLogin();
        }
    if (iLoginLoading)
        {
        iLoginLoading = EFalse;
        iApi->CancelRequest();   // the running request is the login
        StartNextRequest();
        }
    if (iRegisterWanted)
        {
        iRegisterWanted = EFalse;
        WipeLogin();
        }
    if (iRegisterLoading)
        {
        iRegisterLoading = EFalse;
        iApi->CancelRequest();   // the running request is the sign-up
        StartNextRequest();
        }
    if (iResetWanted)
        {
        iResetWanted = EFalse;
        WipeLogin();
        }
    if (iResetLoading)
        {
        iResetLoading = EFalse;
        iApi->CancelRequest();   // the running request is the reset
        StartNextRequest();
        }
    iRateWanted = 0;
    if (iRateLoading)
        {
        // The server may still have taken it; keep the draft for another try
        iRateLoading = EFalse;
        iApi->CancelRequest();   // the running request is the rating
        StartNextRequest();
        }
    iDeleteRatingWanted = 0;
    if (iDeleteRatingLoading)
        {
        // The server may still have taken it; the page shows the rating as before
        iDeleteRatingLoading = EFalse;
        iApi->CancelRequest();   // the running request is the deletion
        StartNextRequest();
        }
    if (iChangeWanted)
        {
        iChangeWanted = EFalse;
        WipeChangePassword();
        }
    if (iChangeLoading)
        {
        // The server may still have changed it; the page stays for another try
        iChangeLoading = EFalse;
        iApi->CancelRequest();   // the running request is the password change
        StartNextRequest();
        }
    iRevokeWanted = 0;
    if (iRevokeLoading)
        {
        // The server may still have signed it out; the list stays as it was
        iRevokeLoading = EFalse;
        iApi->CancelRequest();   // the running request is the device sign-out
        StartNextRequest();
        }
    }

void CWunderlandContainer::ShowNoteL(const TDesC& aText, TBool aError)
    {
    if (aError)
        {
        CAknErrorNote* note = new (ELeave) CAknErrorNote(EFalse);
        note->ExecuteLD(aText);
        }
    else
        {
        CAknInformationNote* note = new (ELeave) CAknInformationNote(EFalse);
        note->ExecuteLD(aText);
        }
    }

// ---------------------------------------------------------------------------
// Item pages

TInt CWunderlandContainer::ItemId() const
    {
    if (iOverlay != EOverlayItem || iItemIds.Count() == 0)
        {
        return 0;
        }
    return iItemIds[iItemIds.Count() - 1];
    }

void CWunderlandContainer::OpenItemL(const CWunderlandAppList& aList, TInt aRow)
    {
    const TInt id = aList.ItemId(aRow);
    if (id > 0)
        {
        OpenItemL(id, aList.ItemName(aRow));
        }
    }

void CWunderlandContainer::OpenLinkL(const TWunderlandLink& aLink)
    {
    iWaitingContent = TWunderlandLink();   // this link replaces it
    switch (aLink.iKind)
        {
        case TWunderlandLink::EItem:
            OpenLinkedItemL(aLink.iId);
            break;
        case TWunderlandLink::EContent:
        case TWunderlandLink::EBrowse:
            OpenLinkedContentL(aLink);
            break;
        default:
            break;
        }
    }

// Every page closes and the Categories tab opens, then the link's page over
// it, so Back goes up as if the user had browsed there. If the content types
// aren't loaded yet, the tab shows "Loading..." (or its retry line) and the
// page opens once they are.
void CWunderlandContainer::OpenLinkedContentL(const TWunderlandLink& aLink)
    {
    const TInt type = (iOverlay == EOverlayContentType) ? iOpenType
                      : (iOverlay == EOverlayContentList) ? iListType : -1;
    if (type >= 0 && type < iContentTypes.Count() && iContentTypes[type]->iId->CompareF(aLink.iType) == 0
        && ((iOverlay == EOverlayContentType) ? aLink.iKind == TWunderlandLink::EBrowse
            : aLink.iKind == TWunderlandLink::EContent && iListCategory == aLink.iId))
        {
        return;   // already shown
        }
    if (iOverlay != EOverlayNone)
        {
        GoHomeL();
        }
    iTabBar->SwitchTabL(CWunderlandTabBar::ETabCategories - iTabBar->Active());
    iTabBar->SetBarFocused(EFalse);
    UpdateTooltipL();   // hides it: the bar isn't focused
    iWaitingContent = aLink;   // after the switch: UpdatePage drops a waiting one
    if (iContentTypes.Count() > 0)
        {
        OpenWaitingContentL();
        }
    else if (iContentTypesFailed)
        {
        LoadContentTypes();
        }
    }

// Dropped if the user has opened something else meanwhile. An unknown type
// leaves the Categories tab.
void CWunderlandContainer::OpenWaitingContentL()
    {
    const TWunderlandLink link(iWaitingContent);
    iWaitingContent = TWunderlandLink();
    if (link.iKind == TWunderlandLink::ENone || iOverlay != EOverlayNone
        || iTabBar->Active() != CWunderlandTabBar::ETabCategories
        || iAvkonAppUi->IsDisplayingMenuOrDialog() || IsWaitNoteOpen())
        {
        return;
        }
    TInt type = iContentTypes.Count() - 1;
    while (type >= 0 && iContentTypes[type]->iId->CompareF(link.iType) != 0)
        {
        --type;
        }
    if (type < 0)
        {
        iCategoryList->SetHighlighted(0);
        return;
        }
    OpenContentTypeL(type);   // a type without categories: its entries
    if (link.iKind == TWunderlandLink::EBrowse || (iOverlay == EOverlayContentList && link.iId == 0))
        {
        return;
        }
    OpenContentListL(type, link.iId, *iContentTypes[type]->iName);
    if (link.iId > 0)
        {
        iListNameWanted = ETrue;
        if (HasFreshCategories(type))
            {
            NameLinkedCategoryL();
            }
        }
    }

// The link has only the category's id. One that isn't in the type's list
// (nothing in it for this platform, or unknown) keeps the type's name.
void CWunderlandContainer::NameLinkedCategoryL()
    {
    if (!iListNameWanted || iListType < 0 || iListType >= iContentTypes.Count()
        || !iContentTypes[iListType]->iCategoryNames)
        {
        return;
        }
    iListNameWanted = EFalse;
    const CContentType& type = *iContentTypes[iListType];
    const TInt index = type.iCategoryIds.Find(iListCategory);
    if (index >= 0 && index < type.iCategoryNames->MdcaCount())
        {
        iContentTypePage->SetHighlighted(index + 1);   // for Back; row 0 is "See all"
        iListPage->SetTitleL(type.iCategoryNames->MdcaPoint(index));
        }
    }

// From a wunderland:// link: over whatever is open, except the pages an item
// page can't return to (OpenItemL), which close.
void CWunderlandContainer::OpenLinkedItemL(TInt aId)
    {
    if (aId <= 0)
        {
        return;
        }
    CloseItemCovers();
    if (aId == ItemId())
        {
        return;   // already shown
        }
    switch (iOverlay)
        {
        case EOverlayNone:
        case EOverlayContentList:
        case EOverlaySearchResults:
        case EOverlayMyStuff:
        case EOverlayMyRatings:
        case EOverlayItem:
            break;
        default:   // a content type page, Settings, My devices or a form
            GoHomeL();
            break;
        }
    OpenItemL(aId, KNullDesC);   // a link has no name: ItemLoadedL sets it
    }

TBool CWunderlandContainer::IsWaitNoteOpen() const
    {
    return iWaitNote != NULL;
    }

void CWunderlandContainer::CloseItemCovers()
    {
    if (iViewerOpen)
        {
        CloseScreenshot();
        }
    if (iDescOpen)
        {
        CloseDescription();
        }
    if (iReviewsOpen)
        {
        CloseReviews();
        }
    }

// The first item page covers the list it was opened from (Home, an entry
// list or the search results), which stays underneath with its row
// highlighted, ready for Back. Items opened from the related items go on
// top of the history.
void CWunderlandContainer::OpenItemL(TInt aId, const TDesC& aTitle)
    {
    if (iOverlay != EOverlayItem)
        {
        iItemIds.Reset();
        iItemTitles->Reset();
        }
    else if (iItemIds.Count() >= KMaxItemHistory)
        {
        iItemIds.Remove(0);   // the oldest can't be returned to any more
        iItemTitles->Delete(0);
        }
    iItemIds.AppendL(aId);
    TRAPD(err, iItemTitles->AppendL(aTitle));
    if (err != KErrNone)
        {
        iItemIds.Remove(iItemIds.Count() - 1);   // keeps the two in step
        User::Leave(err);
        }

    if (iOverlay != EOverlayItem)
        {
        iItemReturn = iOverlay;
        switch (iOverlay)
            {
            case EOverlayContentList:
                iItemReturnRow = iListPage->Highlighted();
                iListPage->MakeVisible(EFalse);
                break;
            case EOverlaySearchResults:
                iItemReturnRow = iResultsPage->Highlighted();
                iResultsPage->SetHighlighted(-1);   // drops the search bar's focus
                iResultsPage->MakeVisible(EFalse);
                break;
            case EOverlayMyStuff:
                iItemReturnRow = iMyStuffPage->Highlighted();
                iMyStuffPage->MakeVisible(EFalse);
                break;
            case EOverlayMyRatings:
                iItemReturnRow = iMyRatingsPage->Highlighted();
                iMyRatingsPage->MakeVisible(EFalse);
                break;
            default:   // a tab: Home, the Account tab's My stuff, or any with a link
                iItemReturn = EOverlayNone;
                iItemReturnRow = Page().Highlighted();
                iSearchPage->SetHighlighted(-1);   // drops the search bar's focus
                SetSoftkeysL(R_AVKON_SOFTKEYS_OPTIONS_BACK);
                HideTooltip();
                break;
            }
        iOverlay = EOverlayItem;
        iItemPage->MakeVisible(ETrue);
        }
    ShowItemL();
    }

// Shows the last item of the history, from its name only, and loads its
// details and related items (anything still loading for the one shown
// before is dropped).
void CWunderlandContainer::ShowItemL()
    {
    const TInt last = iItemIds.Count() - 1;
    if (last < 0)
        {
        return;
        }
    iItemIcons->Reset();   // cancels its request, if one runs
    iShotIcons->Reset();
    iViewer->Reset();
    if (iItemLoading > 0 || iUpdateLoading > 0)
        {
        iApi->CancelRequest();   // the running request is the old item's details or update check
        iItemLoading = 0;
        iUpdateLoading = 0;
        }
    iUpdateWanted = 0;
    iItemPage->ResetL(iItemTitles->MdcaPoint(last));
    iItemWanted = iItemIds[last];
    ResetFeed(iRelatedFeed);   // starts the details first (StartNextRequest)
    DrawDeferred();
    }

void CWunderlandContainer::CloseItemL()
    {
    if (iOverlay != EOverlayItem)
        {
        return;
        }
    if (iItemIds.Count() > 1)
        {
        iItemIds.Remove(iItemIds.Count() - 1);
        iItemTitles->Delete(iItemTitles->Count() - 1);
        ShowItemL();   // loaded again: only the ids are kept
        return;
        }
    // Leaving the item pages: their loads stop
    iItemWanted = 0;
    iUpdateWanted = 0;
    if (iItemLoading > 0 || iUpdateLoading > 0)
        {
        iApi->CancelRequest();
        iItemLoading = 0;
        iUpdateLoading = 0;
        }
    iItemIcons->Reset();
    iShotIcons->Reset();
    iViewer->Reset();
    iItemIds.Reset();
    iItemTitles->Reset();
    iItemPage->SetHighlighted(-1);
    iItemPage->MakeVisible(EFalse);
    iOverlay = iItemReturn;
    switch (iItemReturn)
        {
        case EOverlayContentList:
            iListPage->MakeVisible(ETrue);
            iListPage->SetHighlighted(iItemReturnRow);
            // A link may have come before the first page: no row to return to
            FocusFirstRow(iListFeed);
            break;
        case EOverlaySearchResults:
            iResultsPage->MakeVisible(ETrue);
            iResultsPage->SetHighlighted(iItemReturnRow);
            if (iResultsPage->Count() > 1)   // not while they load: the bar would take the focus
                {
                FocusFirstRow(iResultsFeed);
                }
            break;
        case EOverlayMyStuff:
            iMyStuffPage->MakeVisible(ETrue);
            // Fewer rows if an app was updated or removed meanwhile
            iMyStuffPage->SetHighlighted(Min(iItemReturnRow, iMyStuffPage->Count() - 1));
            break;
        case EOverlayMyRatings:
            iMyRatingsPage->MakeVisible(ETrue);
            if (iMyRatingsStale)
                {
                // A rating changed meanwhile: again from the first page, the
                // highlight back on the same row
                iMyRatingsStale = EFalse;
                iMyRatingsKeepRow = iItemReturnRow;
                iMyRatingsPage->SetHighlighted(-1);
                iMyRatingsPage->List().ScrollToTop();
                ResetFeed(iMyRatingsFeed);
                }
            else
                {
                iMyRatingsPage->SetHighlighted(iItemReturnRow);
                if (iItemReturnRow < 0)
                    {
                    FocusMyRatingsRow(ETrue, EFalse);
                    }
                }
            break;
        default:   // a tab
            SetSoftkeysL(R_AVKON_SOFTKEYS_OPTIONS_EXIT);
            iTabBar->SetBarFocused(EFalse);
            if (iTabBar->Active() == CWunderlandTabBar::ETabAccount && iAccountPage->Highlighted() >= 0)
                {
                break;   // it kept its highlight through any change of its rows
                }
            Page().SetHighlighted(iItemReturnRow);
            FocusFirstRow(iHomeFeed);   // Home, if it had no row yet
            break;
        }
    StartNextRequest();   // the cancelled request may have kept something waiting
    DrawDeferred();
    }

// Starts the open item's details if they wait and the client is idle.
void CWunderlandContainer::LoadItem()
    {
    if (iItemWanted <= 0 || iApi->IsBusy())
        {
        return;
        }
    const TInt id = iItemWanted;
    iItemWanted = 0;
    TRAPD(err, iApi->StartContentL(id));
    if (err == KErrNone)
        {
        iItemLoading = id;
        }
    else
        {
        ShowItemFailed(id);
        }
    }

// GET /content/{id}: the details, then the icon and screenshots to load.
// A response for an item no longer shown is dropped.
void CWunderlandContainer::ItemLoadedL(TInt aId, const CWunderlandApiResponse& aResponse)
    {
    if (aId <= 0 || aId != ItemId())
        {
        return;
        }
    User::LeaveIfError(aResponse.Error());
    const TWunderlandContent item(aResponse.Data());
    if (!item.IsValid())
        {
        User::Leave(KErrCorrupt);
        }
    iItemPage->SetContentL(item);
    const TInt last = iItemTitles->Count() - 1;
    if (iItemTitles->MdcaPoint(last).Length() == 0 && item.Title().Length() > 0)
        {
        // Opened by a link: coming Back to it shows the name at once
        TRAPD(err, iItemTitles->InsertL(last, item.Title()));
        if (err == KErrNone)
            {
            iItemTitles->Delete(last + 1);
            }
        }
    TRAP_IGNORE(KeepDownloadL(item));   // without it, Download says there's no file
    CheckInstalled(item);
    ShowDownload();   // a download of this item that runs on from before
    // Optional: without them the placeholders stay
    TRAP_IGNORE(iItemIcons->AddL(CWunderlandItemPage::KIconRow, item.IconUrl()));
    const TInt shots = iItemPage->ScreenshotCount();
    for (TInt i = 0; i < shots; ++i)
        {
        TRAP_IGNORE(iItemIcons->AddL(CWunderlandItemPage::KFirstScreenshotRow + i, item.ScreenshotUrl(i)));
        TRAP_IGNORE(iShotIcons->AddL(i, item.ScreenshotUrl(i)));   // only fetched while the viewer is open
        }
    iItemIcons->Resume();   // the connection works again
    iShotIcons->Resume();
    }

// The SIS registry by the entry's uid: no uid, not installed (also on any
// registry error), or installed, which queues POST /updates for the item.
void CWunderlandContainer::CheckInstalled(const TWunderlandContent& aItem)
    {
    iItemHasUid = (aItem.UidValue(iItemUid) == KErrNone);
    if (!iItemHasUid)
        {
        iItemUid = 0;
        }
    RefreshInstalled();
    }

void CWunderlandContainer::RefreshInstalled()
    {
    iUpdateWanted = 0;
    iItemCanOpen = EFalse;
    iItemVersion.Zero();
    iInstalledItem = 0;
    if (!iItemHasUid)
        {
        iItemPage->SetInstallState(CWunderlandItemPage::EInstallNoUid, EFalse);
        return;
        }
    if (WunderlandInstalled::Find(iItemUid, iItemVersion) != KErrNone)
        {
        iItemPage->SetInstallState(CWunderlandItemPage::EInstallNotInstalled, EFalse);
        return;
        }
    iInstalledItem = ItemId();
    iItemCanOpen = WunderlandInstalled::CanOpen(iItemUid);
    iItemPage->SetInstallState(CWunderlandItemPage::EInstallInstalled, iItemCanOpen);
    iUpdateWanted = ItemId();   // StartNextRequest() runs after this response
    }

// Starts the open item's update check if it waits and the client is idle.
// A failure leaves the page at Installed.
void CWunderlandContainer::LoadUpdate()
    {
    if (iUpdateWanted <= 0 || iApi->IsBusy())
        {
        return;
        }
    const TInt id = iUpdateWanted;
    iUpdateWanted = 0;
    if (id != ItemId())
        {
        return;
        }
    RArray<TWunderlandInstalledApp> apps;
    TInt err = apps.Append(TWunderlandInstalledApp(iItemUid, iItemVersion));
    if (err == KErrNone)
        {
        TRAP(err, iApi->StartUpdatesL(PlatformId(), apps));   // empty: no filter
        }
    apps.Close();
    if (err == KErrNone)
        {
        iUpdateLoading = id;
        }
    }

// POST /updates for one item: Update when the store has a newer (or, if the
// versions can't be compared, a different) version. A response for an item
// no longer shown, or an error, changes nothing.
void CWunderlandContainer::UpdateLoaded(TInt aId, const CWunderlandApiResponse& aResponse)
    {
    if (aId <= 0 || aId != ItemId() || aResponse.Error() != KErrNone)
        {
        return;
        }
    const CWunderlandJsonValue* json = aResponse.ItemAt(0);
    if (!json)
        {
        return;
        }
    const TWunderlandUpdate update(json);
    if (!update.UpdateAvailable())
        {
        return;
        }
    switch (update.Comparison())
        {
        case TWunderlandUpdate::EComparisonNumeric:
            iItemPage->SetInstallState(CWunderlandItemPage::EInstallUpdate, iItemCanOpen);
            break;
        case TWunderlandUpdate::EComparisonString:
            iItemPage->SetInstallState(CWunderlandItemPage::EInstallDifferent, iItemCanOpen);
            break;
        default:
            break;
        }
    }

void CWunderlandContainer::HandleItemButtonL(CWunderlandItemPage::TButton aButton)
    {
    switch (aButton)
        {
        case CWunderlandItemPage::EButtonOpen:
            {
            TRAPD(err, WunderlandInstalled::OpenL(iItemUid));
            if (err != KErrNone)
                {
                iEikonEnv->HandleError(err);
                }
            break;
            }
        case CWunderlandItemPage::EButtonDownload:
        case CWunderlandItemPage::EButtonUpdate:
            StartInstallL(EFalse);
            break;
        case CWunderlandItemPage::EButtonCancel:
            iInstaller->CancelDownload();   // HandleInstallDoneL() puts the page back
            break;
        default:
            break;
        }
    }

// The open item's download info and web page from GET /content/{id}, kept
// for StartInstallL() and the Options menu: the response is gone by the time
// the button is pressed.
void CWunderlandContainer::KeepDownloadL(const TWunderlandContent& aItem)
    {
    iDownloadItem = 0;
    delete iDownloadUrl;
    iDownloadUrl = NULL;
    delete iDownloadName;
    iDownloadName = NULL;
    iWebItem = 0;
    delete iWebUrl;
    iWebUrl = NULL;

    if (aItem.WebUrl().Length() > 0)
        {
        iWebUrl = aItem.WebUrl().AllocL();
        iWebItem = aItem.Id();
        }

    const TWunderlandDownload download(aItem.Download());
    if (download.Url().Length() == 0)
        {
        return;   // no file
        }
    TBuf<KMaxDownloadName> name;
    FileNameFromUrl(download.DirectUrl(), name);
    if (name.Length() == 0)
        {
        name.Format(KItemFileName, aItem.Id());   // recognised from its content
        }
    iDownloadUrl = download.Url().AllocL();
    iDownloadName = name.AllocL();
    iDownloadSize = download.Size();
    iDownloadExternal = download.IsExternal();
    iDownloadItem = aItem.Id();
    }

// Download or Update: the file of the open item, downloaded in the
// background (its progress on the item page, see ShowDownload()), then
// into the phone's installer; or, aSaveOnly (the Options menu's Download),
// kept in download\ (C:\Data\download\, E:\download\). One at a time.
void CWunderlandContainer::StartInstallL(TBool aSaveOnly)
    {
    const TInt id = ItemId();
    if (id <= 0)
        {
        return;
        }
    if (iInstaller->IsBusy() || iUninstaller->IsBusy())
        {
        CAknInformationNote* note = new (ELeave) CAknInformationNote(ETrue);
        note->ExecuteLD(KDownloadBusy);
        return;
        }
    if (id != iDownloadItem || !iDownloadUrl || !iDownloadName)
        {
        CAknInformationNote* note = new (ELeave) CAknInformationNote(ETrue);
        note->ExecuteLD(KNoDownload);
        return;
        }
    if (iInstaller->StartL(*iDownloadUrl, *iDownloadName, iDownloadExternal, iDownloadSize,
                           aSaveOnly, iItemPage->Title()))
        {
        iInstallItem = id;
        iInstallDownloading = ETrue;
        iInstallAnswered = EFalse;
        iInstallReceived = 0;
        iInstallTotal = iDownloadSize;   // until the server says
        ShowDownload();
        }
    }

TBool CWunderlandContainer::CanSaveItem() const
    {
    const TInt id = ItemId();
    return id > 0 && id == iDownloadItem && iDownloadUrl && iDownloadName && !iInstaller->IsBusy();
    }

TBool CWunderlandContainer::HasItemWebPage() const
    {
    const TInt id = ItemId();
    return id > 0 && id == iWebItem && iWebUrl;
    }

const TDesC& CWunderlandContainer::ItemTitle() const
    {
    return iItemPage->Title();
    }

const TDesC& CWunderlandContainer::ItemWebUrl() const
    {
    return *iWebUrl;
    }

void CWunderlandContainer::SaveItemL()
    {
    StartInstallL(ETrue);
    }

TBool CWunderlandContainer::CanSortList() const
    {
    return iOverlay == EOverlayContentList || iOverlay == EOverlaySearchResults;
    }

// The same order for the entry lists and the search results; Home keeps
// links.latest's. A list query like "Install to", the current order
// highlighted. A new order applies even if saving it fails (for this run).
// The open list loads again from its first page: ResetFeed cancels a page
// still on the way, so no rows of the old order come in.
void CWunderlandContainer::SortListL()
    {
    if (!CanSortList())
        {
        return;
        }
    _LIT(KSortRecentlyUpdated, "Recently updated");
    _LIT(KSortNewest, "Newest");
    _LIT(KSortNameAz, "Name A\x2013Z");
    _LIT(KSortTopRated, "Top rated");
    CDesCArrayFlat* items = new (ELeave) CDesCArrayFlat(WunderlandSettings::KListSortCount);
    CleanupStack::PushL(items);
    // In TListSort's order
    items->AppendL(KSortRecentlyUpdated);
    items->AppendL(KSortNewest);
    items->AppendL(KSortNameAz);
    items->AppendL(KSortTopRated);

    TInt index = 0;
    CAknListQueryDialog* dialog = new (ELeave) CAknListQueryDialog(&index);
    dialog->PrepareLC(R_WUNDERLAND_SORT_QUERY);
    dialog->SetItemTextArray(items);
    dialog->SetOwnershipType(ELbmDoesNotOwnItemArray);
    dialog->ListBox()->SetCurrentItemIndex(iListSort);
    const TInt chosen = dialog->RunLD();
    CleanupStack::PopAndDestroy(items);

    if (!chosen || index < 0 || index >= WunderlandSettings::KListSortCount || index == iListSort)
        {
        return;
        }
    iListSort = index;
    TRAPD(err, WunderlandSettings::SetListSortL(iEikonEnv->FsSession(), index));
    if (err != KErrNone)
        {
        iEikonEnv->HandleError(err);
        }
    if (!CanSortList())
        {
        return;   // the page closed while the query was open
        }
    TFeed& feed = (iOverlay == EOverlayContentList) ? iListFeed : iResultsFeed;
    // No highlight until the first page arrives (FocusFirstRow)
    if (iOverlay == EOverlayContentList)
        {
        iListPage->SetHighlighted(-1);
        }
    else
        {
        iResultsPage->SetHighlighted(-1);
        }
    ResetFeed(feed);   // cancels a page of the old order, scrolls to the top
    DrawDeferred();
    }

// In the standalone browser, as the legal pages; the app stays open behind it.
void CWunderlandContainer::OpenItemWebPageL()
    {
    if (!HasItemWebPage())
        {
        return;
        }
    TRAPD(err, WunderlandBrowser::OpenUrlL(*iWebUrl));
    if (err != KErrNone)
        {
        iEikonEnv->HandleError(err);
        }
    }

void CWunderlandContainer::ShowDownload()
    {
    const TInt id = ItemId();
    if (id <= 0)
        {
        return;   // the item page isn't open
        }
    if (id != iInstallItem || (!iInstallDownloading && !iInstallInstalling))
        {
        iItemPage->SetDownload(CWunderlandItemPage::EDownloadNone, 0, 0);
        return;
        }
    if (iInstallInstalling)
        {
        iItemPage->SetDownload(CWunderlandItemPage::EDownloadInstalling, 0, 0);
        return;
        }
    iItemPage->SetDownload(iInstallAnswered ? CWunderlandItemPage::EDownloadRunning
                                            : CWunderlandItemPage::EDownloadStarting,
                           iInstallReceived, iInstallTotal);
    }

void CWunderlandContainer::HandleInstallProgress(TInt aReceived, TInt aTotal)
    {
    iInstallAnswered = ETrue;
    iInstallReceived = aReceived;
    if (aTotal > 0)
        {
        iInstallTotal = aTotal;   // else the size GET /content/{id} gave
        }
    ShowDownload();
    }

void CWunderlandContainer::HandleInstallDownloaded()
    {
    iInstallDownloading = EFalse;
    iInstallInstalling = ETrue;
    ShowDownload();
    }

// The installer closed (or the download didn't make it): what's installed
// may have changed, so the open item's state is read again.
void CWunderlandContainer::HandleInstallDoneL()
    {
    const TInt id = iInstallItem;
    iInstallItem = 0;
    iInstallDownloading = EFalse;
    iInstallInstalling = EFalse;
    ShowDownload();
    if (iStuffLoad != EStuffNone)
        {
        LoadMyStuff();   // installed, updated or not: the registry tells
        }
    if (id > 0 && id == ItemId() && id == iDownloadItem)   // still open, with its details
        {
        RefreshInstalled();
        StartNextRequest();   // the update check, if it's installed now
        }
    }

// The package the Options menu's "Uninstall" would remove: the open item's,
// if it's installed, or the highlighted My stuff row's. 0: none (or
// Wunderland Store itself, which can't remove itself while it runs).
static TUint32 UninstallUid(TInt aItemId, TInt aInstalledItem, TUint32 aItemUid,
                            TBool aMyStuff, const CWunderlandAppList& aStuffList,
                            const CWunderlandMyStuff& aMyStuffData)
    {
    TUint32 uid = 0;
    if (aItemId > 0)
        {
        if (aInstalledItem == aItemId)
            {
            uid = aItemUid;
            }
        }
    else if (aMyStuff)
        {
        const TInt row = aStuffList.Highlighted();
        if (row >= 0 && row < aMyStuffData.Count())
            {
            const CWunderlandMyStuff::CEntry& entry = aMyStuffData.At(row);
            if (!entry.iSelf)
                {
                uid = entry.iUid;   // 0 in a list kept by an older version
                }
            }
        }
    return uid == static_cast<TUint32>(KUidWunderlandApp.iUid) ? 0 : uid;
    }

TBool CWunderlandContainer::CanUninstall() const
    {
    if (iInstaller->IsBusy() || iUninstaller->IsBusy())
        {
        return EFalse;
        }
    return UninstallUid(ItemId(), iInstalledItem, iItemUid, iOverlay == EOverlayMyStuff,
                        iMyStuffPage->List(), *iMyStuff) != 0;
    }

// The installer asks "Remove ...?" and shows its own progress and errors;
// HandleUninstallDoneL() reads what's installed again.
void CWunderlandContainer::UninstallL()
    {
    if (!CanUninstall())
        {
        return;
        }
    const TUint32 uid = UninstallUid(ItemId(), iInstalledItem, iItemUid,
                                     iOverlay == EOverlayMyStuff, iMyStuffPage->List(), *iMyStuff);
    TRAPD(err, iUninstaller->StartL(uid));
    if (err != KErrNone)
        {
        iEikonEnv->HandleError(err);
        }
    }

// Removed, cancelled or failed: the registry tells. My stuff reloads (its
// old rows stay until then; the highlight keeps its index), and the item
// page, if it's still that package's, shows Download again.
void CWunderlandContainer::HandleUninstallDoneL(TUint32 aUid, TInt /*aError*/)
    {
    if (iStuffLoad != EStuffNone)
        {
        LoadMyStuff();
        }
    if (ItemId() > 0 && iItemHasUid && iItemUid == aUid)
        {
        RefreshInstalled();
        StartNextRequest();   // the update check, if it's still installed
        }
    }

void CWunderlandContainer::ShowItemFailed(TInt aId)
    {
    if (aId > 0 && aId == ItemId())
        {
        TRAP_IGNORE(iItemPage->SetLoadFailedL());
        }
    }

TBool CWunderlandContainer::RetryItemL()
    {
    if (iOverlay != EOverlayItem || !iItemPage->CanRetry() || iItemWanted > 0 || iItemLoading > 0)
        {
        return EFalse;
        }
    iItemPage->ResetL(iItemTitles->MdcaPoint(iItemTitles->Count() - 1));
    iItemWanted = ItemId();
    StartNextRequest();
    return ETrue;
    }

void CWunderlandContainer::HandleItemScreenshotL(TInt aIndex)
    {
    OpenScreenshotL(aIndex);
    }

// Covers the item page; its softkeys ("Options" / "Back") stay. The
// screenshots load at screen size from here on, the shown one first.
void CWunderlandContainer::OpenScreenshotL(TInt aIndex)
    {
    if (iOverlay != EOverlayItem || iViewerOpen || iItemPage->ScreenshotCount() <= 0)
        {
        return;
        }
    iViewer->SetCurrent(aIndex);
    iViewerOpen = ETrue;
    iItemPage->MakeVisible(EFalse);
    iViewer->MakeVisible(ETrue);
    iShotIcons->Resume();   // a lost connection gets another try
    StartNextRequest();
    DrawDeferred();
    }

// The item page again, with the last screenshot shown framed in its row.
void CWunderlandContainer::CloseScreenshot()
    {
    if (!iViewerOpen)
        {
        return;
        }
    iViewerOpen = EFalse;
    iViewer->MakeVisible(EFalse);
    iItemPage->MakeVisible(ETrue);
    iItemPage->SetShotFocus(iViewer->Current());
    DrawDeferred();
    }

void CWunderlandContainer::HandleItemDescriptionL()
    {
    OpenDescriptionL();
    }

// Covers the item page, like the screenshot viewer; its softkeys ("Store
// menu" / "Back") stay.
void CWunderlandContainer::OpenDescriptionL()
    {
    if (iOverlay != EOverlayItem || iViewerOpen || iDescOpen || !iItemPage->DescriptionCut())
        {
        return;
        }
    iDescPage->SetTextL(iItemPage->Title(), iItemPage->FullDescription());
    iDescOpen = ETrue;
    iItemPage->MakeVisible(EFalse);
    iDescPage->MakeVisible(ETrue);
    DrawDeferred();
    }

// The item page again, the description still highlighted.
void CWunderlandContainer::CloseDescription()
    {
    if (!iDescOpen)
        {
        return;
        }
    iDescOpen = EFalse;
    iDescPage->MakeVisible(EFalse);
    iItemPage->MakeVisible(ETrue);
    DrawDeferred();
    }

void CWunderlandContainer::HandleItemReviewsL()
    {
    OpenReviewsL();
    }

void CWunderlandContainer::OpenReviewsL()
    {
    if (ItemId() <= 0 || !iItemPage->IsVisible() || !iItemPage->HasDetails())
        {
        return;
        }
    iReviewsPage->SetItemL();
    iNextReviewsPage = 1;
    iReviewsOpen = ETrue;
    iItemPage->MakeVisible(EFalse);
    iReviewsPage->MakeVisible(ETrue);
    iMineWanted = iToken ? ItemId() : 0;
    QueueReviews(EFalse);
    DrawDeferred();
    }

void CWunderlandContainer::CloseReviews()
    {
    iReviewsOpen = EFalse;
    iReviewsWanted = EFalse;
    iMineWanted = 0;
    iRateWanted = 0;
    iDeleteRatingWanted = 0;
    iMineStars = 0;
    if (iReviewsLoading || iMineLoading || iRateLoading || iDeleteRatingLoading)
        {
        iApi->CancelRequest();
        iReviewsLoading = EFalse;
        iMineLoading = 0;
        iRateLoading = EFalse;
        iDeleteRatingLoading = EFalse;
        CloseWaitNote();
        }
    iReviewsPage->MakeVisible(EFalse);
    iReviewsPage->Reset();
    iItemPage->MakeVisible(ETrue);
    StartNextRequest();
    DrawDeferred();
    }

void CWunderlandContainer::QueueReviews(TBool aRetry)
    {
    if (iReviewsOpen && iReviewsPage->RequestMore(aRetry))
        {
        iReviewsWanted = ETrue;
        StartNextRequest();
        }
    }

void CWunderlandContainer::LoadReviews()
    {
    if (!iReviewsWanted || iApi->IsBusy())
        {
        return;
        }
    iReviewsWanted = EFalse;
    TRAPD(err, iApi->StartReviewsL(ItemId(), iNextReviewsPage));
    if (err == KErrNone)
        {
        iReviewsLoading = ETrue;
        }
    else
        {
        iReviewsPage->SetLoadFailed();
        }
    }

void CWunderlandContainer::ReviewsLoadedL(const CWunderlandApiResponse& aResponse)
    {
    User::LeaveIfError(aResponse.Error());
    if (aResponse.Meta().Page() != iNextReviewsPage)
        {
        User::Leave(KErrCorrupt);
        }
    iReviewsPage->AppendPageL(aResponse);
    ++iNextReviewsPage;
    iReviewsWanted = iReviewsPage->RequestMore(EFalse);
    }

void CWunderlandContainer::RateL()
    {
    if (!iReviewsOpen || AccountRequestPending())
        {
        return;
        }
    const TInt stars = iReviewsPage->Stars();
    if (stars <= 0)
        {
        iReviewsPage->FocusStars();
        ShowNoteL(KChooseStars, EFalse);
        return;
        }
    if (!iToken)
        {
        ShowNoteL(KSignInToRate, EFalse);
        return;
        }
    iRateWanted = stars;
    TRAPD(err, ShowWaitNoteL(KSendingRating));
    if (err != KErrNone)
        {
        iRateWanted = 0;
        User::Leave(err);
        }
    StartNextRequest();
    }

// Load the signed-in user's stars and written review when the client is idle.
void CWunderlandContainer::LoadMine()
    {
    if (iMineWanted <= 0 || iApi->IsBusy())
        {
        return;
        }
    const TInt id = iMineWanted;
    iMineWanted = 0;
    if (!iReviewsOpen || id != ItemId() || !iToken)
        {
        return;
        }
    TRAPD(err, iApi->StartRatingL(id));
    if (err == KErrNone)
        {
        iMineLoading = id;
        }
    }

void CWunderlandContainer::MineLoaded(TInt aId, const CWunderlandApiResponse& aResponse)
    {
    if (!iReviewsOpen || aId != ItemId() || aResponse.Error() != KErrNone || !aResponse.Data())
        {
        return;
        }
    const TWunderlandRating rating(aResponse.Data());
    iItemPage->SetRating(rating);
    iMineStars = rating.Mine();
    TRAP_IGNORE(iReviewsPage->ShowMineL(rating.Mine(), rating.MyReviewText()));
    iReviewsPage->DrawDeferred();
    }

void CWunderlandContainer::RateLoadedL(const CWunderlandApiResponse& aResponse)
    {
    User::LeaveIfError(aResponse.Error());
    if (!aResponse.Data())
        {
        User::Leave(KErrCorrupt);
        }
    const TWunderlandRating rating(aResponse.Data());
    iItemPage->SetRating(rating);
    iMineStars = rating.Mine();
    iMyRatingsStale = ETrue;   // shown again from an item page opened there: reloaded
    TRAP_IGNORE(iReviewsPage->ReviewSavedL(rating.Mine(), rating.MyReviewText()));
    iReviewsPage->ReloadReviews();
    iNextReviewsPage = 1;
    iReviewsWanted = iReviewsPage->RequestMore(EFalse);
    ShowNoteL(KRated, EFalse);
    }

// Keep the draft for another try. aResponse is NULL when the
// request couldn't be started. A refused token has its own note already.
void CWunderlandContainer::ShowRateFailedL(TInt aError, const CWunderlandApiResponse* aResponse)
    {
    if (aError == KErrCancel || (aResponse && aResponse->TokenRejected()))
        {
        return;   // the access point prompt was cancelled, or the user was signed out
        }
    const TDesC& code = aResponse ? aResponse->ErrorCode() : KNullDesC();
    const TInt status = aResponse ? aResponse->HttpStatus() : 0;
    const TDesC* text = &KRateFailed();
    if (code == KCodeUnauthorized || aError == KErrNotReady)
        {
        text = &KSignInToRate();   // no token (any more)
        }
    else if (code == KCodeNotFound)
        {
        text = &KRateGone();
        }
    else if (aResponse && code == KCodeInvalidParameter && aResponse->ErrorParameter() == KReviewTextParameter)
        {
        text = &KInvalidReview();
        }
    else if (status == 0 && aError != KErrNoMemory)
        {
        text = &KSignInNoConnection();   // no answer at all
        }
    ShowNoteL(*text, ETrue);
    }

TBool CWunderlandContainer::CanDeleteRating() const
    {
    if (!iToken || AccountRequestPending())
        {
        return EFalse;
        }
    if (iOverlay == EOverlayMyRatings)
        {
        const CWunderlandAppList& list = iMyRatingsPage->List();
        return list.ItemId(list.Highlighted()) > 0;
        }
    return iReviewsOpen && iMineStars > 0;
    }

TBool CWunderlandContainer::ConfirmL(const TDesC& aText)
    {
    CAknQueryDialog* query = CAknQueryDialog::NewL();
    return query->ExecuteLD(R_WUNDERLAND_CONFIRM_QUERY, aText) != 0;
    }

// Takes the user's stars and review back for the open Reviews page, or for
// My ratings' highlighted row, after a Yes. Sent under a wait note (Cancel
// drops it) when the client is idle.
void CWunderlandContainer::DeleteRatingL()
    {
    if (!CanDeleteRating())
        {
        return;
        }
    const TBool fromList = (iOverlay == EOverlayMyRatings);
    const CWunderlandAppList& list = iMyRatingsPage->List();
    const TInt id = fromList ? list.ItemId(list.Highlighted()) : ItemId();
    if (!ConfirmL(KDeleteRatingQuery) || !CanDeleteRating()
        || (iOverlay == EOverlayMyRatings) != fromList
        || id != (fromList ? list.ItemId(list.Highlighted()) : ItemId()))
        {
        return;   // No, or the page closed / changed while the query was open
        }
    iDeleteRatingFromList = fromList;
    iDeleteRatingWanted = id;
    TRAPD(err, ShowWaitNoteL(KDeletingRating));
    if (err != KErrNone)
        {
        iDeleteRatingWanted = 0;
        User::Leave(err);
        }
    StartNextRequest();
    }

// The answer is the item's rating without the user's: no stars, an empty
// review field, the published reviews again from page 1.
void CWunderlandContainer::DeleteRatingLoadedL(const CWunderlandApiResponse& aResponse)
    {
    User::LeaveIfError(aResponse.Error());
    if (!aResponse.Data())
        {
        User::Leave(KErrCorrupt);
        }
    if (iDeleteRatingFromList)
        {
        // My ratings drops the row: loaded again, the highlight on the same
        // index (or the new last row; none if it's empty now)
        if (iOverlay == EOverlayMyRatings)
            {
            iMyRatingsKeepRow = iMyRatingsPage->Highlighted();
            iMyRatingsPage->SetHighlighted(-1);
            ResetFeed(iMyRatingsFeed);
            DrawDeferred();
            }
        ShowNoteL(KRatingDeleted, EFalse);
        return;
        }
    const TWunderlandRating rating(aResponse.Data());
    iItemPage->SetRating(rating);
    iMineStars = 0;
    iMyRatingsStale = ETrue;
    if (iReviewsOpen)
        {
        TRAP_IGNORE(iReviewsPage->ReviewSavedL(0, KNullDesC));
        iReviewsPage->ReloadReviews();
        iNextReviewsPage = 1;
        iReviewsWanted = iReviewsPage->RequestMore(EFalse);
        }
    ShowNoteL(KRatingDeleted, EFalse);
    }

// Nothing changes on the page. aResponse is NULL when the request couldn't
// be started. A refused token has its own note already.
void CWunderlandContainer::ShowDeleteRatingFailedL(TInt aError, const CWunderlandApiResponse* aResponse)
    {
    if (aError == KErrCancel || (aResponse && aResponse->TokenRejected()))
        {
        return;   // the access point prompt was cancelled, or the user was signed out
        }
    const TDesC& code = aResponse ? aResponse->ErrorCode() : KNullDesC();
    const TInt status = aResponse ? aResponse->HttpStatus() : 0;
    const TDesC* text = &KDeleteRatingFailed();
    if (code == KCodeUnauthorized || aError == KErrNotReady)
        {
        text = &KSignInToRate();   // no token (any more)
        }
    else if (code == KCodeNotFound)
        {
        text = &KRateGone();
        }
    else if (status == 0 && aError != KErrNoMemory)
        {
        text = &KSignInNoConnection();   // no answer at all
        }
    ShowNoteL(*text, ETrue);
    }

// The app's own softkeys: Current() would be a note's while one is shown
// (the sign-in wait note stays up a moment after the login has answered).
void CWunderlandContainer::SetSoftkeysL(TInt aResourceId)
    {
    CAknAppUi* appUi = static_cast<CAknAppUi*>(CEikonEnv::Static()->AppUi());
    CEikButtonGroupContainer* cba = appUi ? appUi->Cba() : NULL;
    if (!cba)
        {
        cba = CEikButtonGroupContainer::Current();
        }
    if (cba)
        {
        cba->SetCommandSetL(aResourceId);
        cba->DrawDeferred();
        }
    }

MWunderlandPage& CWunderlandContainer::Page() const
    {
    switch (iTabBar->Active())
        {
        case CWunderlandTabBar::ETabCategories:
            return *iCategoryList;
        case CWunderlandTabBar::ETabSearch:
            return *iSearchPage;
        case CWunderlandTabBar::ETabAccount:
            return *iAccountPage;
        default:
            return *iAppList;
        }
    }

CCoeControl* CWunderlandContainer::PageControl() const
    {
    switch (iTabBar->Active())
        {
        case CWunderlandTabBar::ETabCategories:
            return iCategoryList;
        case CWunderlandTabBar::ETabSearch:
            return iSearchPage;
        case CWunderlandTabBar::ETabAccount:
            return iAccountPage;
        default:
            return iAppList;
        }
    }

// Only the active page is a component control, so only it is drawn and
// gets pointer events. The others drop their highlight.
void CWunderlandContainer::UpdatePage()
    {
    const TInt active = iTabBar->Active();
    iWaitingContent = TWunderlandLink();   // the user went elsewhere (OpenLinkedContentL sets it after this)
    iAppList->MakeVisible(active == CWunderlandTabBar::ETabHome);
    iCategoryList->MakeVisible(active == CWunderlandTabBar::ETabCategories);
    iSearchPage->MakeVisible(active == CWunderlandTabBar::ETabSearch);
    iAccountPage->MakeVisible(active == CWunderlandTabBar::ETabAccount);
    if (active != CWunderlandTabBar::ETabHome)
        {
        iAppList->SetHighlighted(-1);
        }
    if (active != CWunderlandTabBar::ETabCategories)
        {
        iCategoryList->SetHighlighted(-1);
        }
    if (active != CWunderlandTabBar::ETabSearch)
        {
        iSearchPage->SetHighlighted(-1);
        }
    if (active != CWunderlandTabBar::ETabAccount)
        {
        iAccountPage->SetHighlighted(-1);
        }
    if (active == CWunderlandTabBar::ETabCategories && iContentTypesFailed)
        {
        LoadContentTypes();   // coming back to the tab retries
        }
    if (active == CWunderlandTabBar::ETabAccount
        && (iStuffLoad == EStuffNone || iStuffLoad == EStuffFailed))
        {
        LoadMyStuff();   // not started yet (Home hasn't loaded), or coming back retries
        }
    DrawDeferred();
    }

TRect CWunderlandContainer::ContentRect() const
    {
    const TRect rect(Rect());
    return TRect(rect.iTl.iX, iTabBar->Rect().iBr.iY, rect.iBr.iX, rect.iBr.iY);
    }

void CWunderlandContainer::FocusTabBarL()
    {
    Page().SetHighlighted(-1);
    iTabBar->SetBarFocused(ETrue);
    UpdateTooltipL();
    }

void CWunderlandContainer::FocusListL()
    {
    if (Page().Count() == 0)
        {
        if (iTabBar->Active() == CWunderlandTabBar::ETabCategories && iContentTypesFailed)
            {
            LoadContentTypes();   // Down into the empty tab retries
            }
        return;
        }
    iTabBar->SetBarFocused(EFalse);
    Page().SetHighlighted(0);
    UpdateTooltipL();
    }

// Right under the focused tab and as wide as it, text centred. Wider only if
// the text doesn't fit; then centred on the tab and kept on screen.
void CWunderlandContainer::UpdateTooltipL(TBool aRestart)
    {
    const TBool show = iTabBar->IsBarFocused() && (aRestart || iTooltip->IsVisible());
    if (show)
        {
        iTooltip->SetTextL(iTabBar->FocusedLabel());
        const TRect tab(iTabBar->TabRect(iTabBar->Focused()));
        TSize size(iTooltip->PreferredSize());
        TInt x = tab.iTl.iX;
        if (size.iWidth <= tab.Width())
            {
            size.iWidth = tab.Width();
            }
        else
            {
            x = tab.iTl.iX - (size.iWidth - tab.Width()) / 2;
            if (x + size.iWidth > Rect().iBr.iX)
                {
                x = Rect().iBr.iX - size.iWidth;
                }
            if (x < Rect().iTl.iX)
                {
                x = Rect().iTl.iX;
                }
            }
        iTooltip->SetRect(TRect(TPoint(x, iTabBar->Rect().iBr.iY), size));
        }
    iTooltipTimer->Cancel();
    if (show && aRestart)
        {
        iTooltipTimer->Start(KTooltipTimeout, KTooltipTimeout,
                             TCallBack(CWunderlandContainer::HideTooltipCallBack, this));
        }
    if (show || iTooltip->IsVisible())
        {
        iTooltip->MakeVisible(show);
        DrawDeferred();   // repaints the list where the tooltip was
        }
    }

TInt CWunderlandContainer::HideTooltipCallBack(TAny* aSelf)
    {
    static_cast<CWunderlandContainer*>(aSelf)->HideTooltip();
    return EFalse;
    }

void CWunderlandContainer::HideTooltip()
    {
    iTooltipTimer->Cancel();   // CPeriodic repeats; one tick is enough
    if (iTooltip->IsVisible())
        {
        iTooltip->MakeVisible(EFalse);
        DrawDeferred();
        }
    }

void CWunderlandContainer::SizeChanged()
    {
    if (!iTabBar)
        {
        return;
        }
    WunderlandDraw::UpdateScale();   // the pages' pixel sizes follow the screen
    const TRect rect(Rect());
    iTabBar->SetRect(TRect(rect.iTl, TSize(rect.Width(), iTabBar->PreferredHeight(rect.Size()))));
    iAppList->SetRect(ContentRect());
    iCategoryList->SetRect(ContentRect());
    iSearchPage->SetRect(ContentRect());
    iAccountPage->SetRect(ContentRect());
    iSignInPage->SetRect(rect);
    iSignUpPage->SetRect(rect);
    iChangePasswordPage->SetRect(rect);
    iSettingsPage->SetRect(rect);
    iChoicePage->SetRect(rect);
    iDevicesPage->SetRect(rect);
    iContentTypePage->SetRect(rect);   // no tab bar over them
    iResultsPage->SetRect(rect);
    iListPage->SetRect(rect);
    iMyStuffPage->SetRect(rect);
    iMyRatingsPage->SetRect(rect);
    iItemPage->SetRect(rect);
    iViewer->SetRect(rect);
    iDescPage->SetRect(rect);
    iReviewsPage->SetRect(rect);
    QueueReviews(EFalse);
    TRAP_IGNORE(UpdateTooltipL(EFalse));   // only leaves on OOM; the old tooltip stays
    }

void CWunderlandContainer::HandleResourceChange(TInt aType)
    {
    CCoeControl::HandleResourceChange(aType);   // forwards to the child controls
    if (aType == KEikDynamicLayoutVariantSwitch)
        {
        SizeChanged();   // bar height and fonts depend on the layout
        DrawDeferred();
        }
    }

TInt CWunderlandContainer::CountComponentControls() const
    {
    if (!iTabBar)
        {
        return 0;
        }
    return iOverlay != EOverlayNone ? 1 : 3;   // a full-screen page covers everything
    }

CCoeControl* CWunderlandContainer::ComponentControl(TInt aIndex) const
    {
    if (iOverlay != EOverlayNone)
        {
        if (aIndex != 0)
            {
            return NULL;
            }
        switch (iOverlay)
            {
            case EOverlayContentType:
                return iContentTypePage;
            case EOverlayContentList:
                return iListPage;
            case EOverlayItem:
                if (iViewerOpen)
                    {
                    return iViewer;
                    }
                if (iDescOpen)
                    {
                    return iDescPage;
                    }
                if (iReviewsOpen)
                    {
                    return iReviewsPage;
                    }
                return iItemPage;
            case EOverlaySignIn:
                return iSignInPage;
            case EOverlaySignUp:
                return iSignUpPage;
            case EOverlayChangePassword:
                return iChangePasswordPage;
            case EOverlaySettings:
                return iChoiceOpen ? static_cast<CCoeControl*>(iChoicePage) : iSettingsPage;
            case EOverlayMyStuff:
                return iMyStuffPage;
            case EOverlayMyRatings:
                return iMyRatingsPage;
            case EOverlayMyDevices:
                return iDevicesPage;
            default:
                return iResultsPage;
            }
        }
    switch (aIndex)
        {
        case 0:
            return iTabBar;
        case 1:
            return PageControl();
        case 2:
            return iTooltip;   // last: drawn over the list
        default:
            return NULL;
        }
    }

void CWunderlandContainer::HandleControlEventL(CCoeControl* aControl, TCoeEvent aEventType)
    {
    if (aEventType != EEventStateChanged)
        {
        return;
        }
    if (aControl == iTabBar)
        {
        // Focus moved or a tab was activated (key or tap)
        if (!PageControl()->IsVisible())
            {
            UpdatePage();   // the active tab changed
            }
        if (iTabBar->IsBarFocused())
            {
            Page().SetHighlighted(-1);
            }
        UpdateTooltipL();
        }
    else if (aControl == iAppList || aControl == iCategoryList || aControl == iSearchPage
             || aControl == iAccountPage)
        {
        // A tapped row takes the focus
        iTabBar->SetBarFocused(EFalse);
        UpdateTooltipL();
        if (aControl == iCategoryList)
            {
            OpenContentTypeL(iCategoryList->Highlighted());   // one tap opens, like Ovi Store
            }
        else if (aControl == iAppList)
            {
            OpenItemL(*iAppList, iAppList->Highlighted());   // one tap opens
            }
        else if (aControl == iAccountPage)
            {
            OpenAccountRowL(iAccountPage->Highlighted());   // one tap opens
            }
        }
    else if (aControl == &iMyStuffPage->List())
        {
        OpenItemL(iMyStuffPage->List(), iMyStuffPage->List().Highlighted());
        }
    else if (aControl == &iMyRatingsPage->List())
        {
        OpenItemL(iMyRatingsPage->List(), iMyRatingsPage->List().Highlighted());
        }
    else if (aControl == &iListPage->List())
        {
        OpenItemL(iListPage->List(), iListPage->List().Highlighted());
        }
    else if (aControl == iResultsPage)
        {
        OpenItemL(iResultsPage->List(), iResultsPage->List().Highlighted());
        }
    else if (aControl == iReviewsPage)
        {
        if (iReviewsPage->SubmitHighlighted())
            {
            RateL();
            }
        else
            {
            QueueReviews(ETrue);
            }
        }
    else if (aControl == iItemPage)
        {
        OpenItemL(iItemPage->List(), iItemPage->List().Highlighted());   // a related item
        }
    else if (aControl == iContentTypePage)
        {
        OpenContentTypeRowL(iContentTypePage->Highlighted());   // one tap opens, like Categories
        }
    else if (aControl == iSignInPage)
        {
        // OK on or a tap at its button or link
        if (iSignInPage->Highlighted() == CWunderlandFormPage::ESignInCreate)
            {
            OpenSignUpL();
            }
        else if (iSignInPage->Highlighted() == CWunderlandFormPage::ESignInForgot)
            {
            ForgotPasswordL();
            }
        }
    else if (aControl == iSettingsPage)
        {
        ChangeSettingL(iSettingsPage->Highlighted());   // a tap on a row opens its choices
        }
    else if (aControl == iChoicePage)
        {
        PickChoiceL(iChoicePage->Highlighted());   // a tap on a row picks it
        }
    else if (aControl == iDevicesPage)
        {
        SelectDeviceL(iDevicesPage->Highlighted());   // a tap on a row signs it out (after a Yes)
        }
    else if (aControl == iSignUpPage)
        {
        // OK on or a tap at one of its links
        if (iSignUpPage->Highlighted() == CWunderlandFormPage::ESignUpTerms)
            {
            OpenLegalPageL(ELegalTerms);
            }
        else if (iSignUpPage->Highlighted() == CWunderlandFormPage::ESignUpPrivacy)
            {
            OpenLegalPageL(ELegalPrivacy);
            }
        }
    }

void CWunderlandContainer::Draw(const TRect& /*aRect*/) const
    {
    // The child controls cover everything; this only keeps stale pixels
    // from showing through under the list.
    CWindowGc& gc = SystemGc();
    gc.SetPenStyle(CGraphicsContext::ENullPen);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(WunderlandDraw::PageColor());
    gc.DrawRect(ContentRect());
    }

TKeyResponse CWunderlandContainer::OfferKeyEventL(const TKeyEvent& aKeyEvent, TEventCode aType)
    {
    if (iOverlay == EOverlaySignIn || iOverlay == EOverlaySignUp || iOverlay == EOverlayChangePassword)
        {
        // Their fields take every kind of key event; the rest are softkeys
        CWunderlandFormPage* page = iSignUpPage;
        if (iOverlay == EOverlaySignIn)
            {
            page = iSignInPage;
            }
        else if (iOverlay == EOverlayChangePassword)
            {
            page = iChangePasswordPage;
            }
        return page->OfferKeyEventL(aKeyEvent, aType);
        }
    if (iReviewsOpen)
        {
        return iReviewsPage->OfferKeyEventL(aKeyEvent, aType);
        }
    // A focused search bar gets the keys first (text, cursor, Go); it leaves
    // Up/Down and the keys at its edges to the navigation below.
    CCoeControl* searchPage = NULL;
    if (iOverlay == EOverlaySearchResults)
        {
        searchPage = iResultsPage;
        }
    else if (iOverlay == EOverlayNone && iTabBar->Active() == CWunderlandTabBar::ETabSearch
             && !iTabBar->IsBarFocused())
        {
        searchPage = iSearchPage;
        }
    if (searchPage && searchPage->OfferKeyEventL(aKeyEvent, aType) == EKeyWasConsumed)
        {
        return EKeyWasConsumed;
        }
    if (aType != EEventKey)
        {
        return EKeyWasNotConsumed;
        }
    if (iOverlay == EOverlaySearchResults)
        {
        // Up/down through the bar and the results, OK opens a result; Back
        // is the right softkey.
        switch (aKeyEvent.iCode)
            {
            case EKeyOK:
            case EKeyEnter:
                OpenItemL(iResultsPage->List(), iResultsPage->List().Highlighted());
                return EKeyWasConsumed;
            case EKeyDownArrow:
            case EKeyUpArrow:
                if (iResultsPage->Highlighted() < 0)
                    {
                    iResultsPage->SetHighlighted(0);
                    }
                else
                    {
                    // No wrapping: stays on the bar / the last result
                    iResultsPage->MoveHighlight(aKeyEvent.iCode == EKeyDownArrow ? 1 : -1);
                    }
                return EKeyWasConsumed;
            default:
                return EKeyWasNotConsumed;
            }
        }
    // My stuff, My ratings and an entry list: up/down, OK opens the item;
    // Back is the right softkey.
    CWunderlandContentListPage* listPage = NULL;
    if (iOverlay == EOverlayMyStuff)
        {
        listPage = iMyStuffPage;
        }
    else if (iOverlay == EOverlayMyRatings)
        {
        listPage = iMyRatingsPage;
        }
    else if (iOverlay == EOverlayContentList)
        {
        listPage = iListPage;
        }
    if (listPage)
        {
        switch (aKeyEvent.iCode)
            {
            case EKeyOK:
            case EKeyEnter:
                OpenItemL(listPage->List(), listPage->List().Highlighted());
                return EKeyWasConsumed;
            case EKeyDownArrow:
            case EKeyUpArrow:
                if (listPage->Highlighted() < 0)
                    {
                    listPage->SetHighlighted(0);
                    }
                else
                    {
                    // No wrapping. Down on the last row retries a failed page.
                    listPage->MoveHighlight(aKeyEvent.iCode == EKeyDownArrow ? 1 : -1);
                    }
                return EKeyWasConsumed;
            default:
                return EKeyWasNotConsumed;
            }
        }
    if (iOverlay == EOverlayItem && iViewerOpen)
        {
        // Full-screen screenshot: left/right through them; Back is the right softkey.
        switch (aKeyEvent.iCode)
            {
            case EKeyLeftArrow:
            case EKeyRightArrow:
                iViewer->Move(aKeyEvent.iCode == EKeyLeftArrow ? -1 : 1);   // stays at the ends
                return EKeyWasConsumed;
            case EKeyOK:
            case EKeyEnter:
            case EKeyUpArrow:
            case EKeyDownArrow:
                return EKeyWasConsumed;
            default:
                return EKeyWasNotConsumed;
            }
        }
    if (iOverlay == EOverlayItem && iDescOpen)
        {
        // The whole description: up/down scroll it; Back is the right softkey.
        switch (aKeyEvent.iCode)
            {
            case EKeyUpArrow:
            case EKeyDownArrow:
                iDescPage->Scroll(aKeyEvent.iCode == EKeyDownArrow ? 1 : -1);   // stays at the ends
                return EKeyWasConsumed;
            case EKeyOK:
            case EKeyEnter:
            case EKeyLeftArrow:
            case EKeyRightArrow:
                return EKeyWasConsumed;
            default:
                return EKeyWasNotConsumed;
            }
        }
    if (iOverlay == EOverlayItem)
        {
        // Item page: up/down through the install button, the description
        // (if it's cut), the reviews, the screenshots and the related items;
        // left/right through the screenshots. OK presses the button, opens
        // the whole description, opens the reviews list, opens the framed
        // screenshot full-screen or opens a related item. Back is the right
        // softkey.
        switch (aKeyEvent.iCode)
            {
            case EKeyLeftArrow:
            case EKeyRightArrow:
                if (iItemPage->ShotsHighlighted())
                    {
                    iItemPage->MoveShotFocus(aKeyEvent.iCode == EKeyLeftArrow ? -1 : 1);   // stays at the ends
                    }
                return EKeyWasConsumed;
            case EKeyOK:
            case EKeyEnter:
                if (iItemPage->ButtonHighlighted())
                    {
                    HandleItemButtonL(iItemPage->Button());
                    }
                else if (iItemPage->DescriptionHighlighted())
                    {
                    OpenDescriptionL();
                    }
                else if (iItemPage->ReviewsHighlighted())
                    {
                    OpenReviewsL();
                    }
                else if (iItemPage->ShotsHighlighted())
                    {
                    OpenScreenshotL(iItemPage->ShotFocus());
                    }
                else
                    {
                    OpenItemL(iItemPage->List(), iItemPage->List().Highlighted());
                    }
                return EKeyWasConsumed;
            case EKeyDownArrow:
            case EKeyUpArrow:
                {
                const TBool down = (aKeyEvent.iCode == EKeyDownArrow);
                TBool moved = EFalse;
                if (iItemPage->Highlighted() < 0)
                    {
                    if (iItemPage->Count() > 0)
                        {
                        iItemPage->SetHighlighted(0);
                        moved = ETrue;
                        }
                    }
                else
                    {
                    // No wrapping. Down on the last related item retries a failed page.
                    moved = iItemPage->MoveHighlight(down ? 1 : -1);
                    }
                if (!moved && down)
                    {
                    RetryItemL();   // failed details
                    }
                return EKeyWasConsumed;
                }
            default:
                return EKeyWasNotConsumed;
            }
        }
    if (iOverlay == EOverlayMyDevices)
        {
        // My devices: up/down, OK like Select; Back is the right softkey.
        switch (aKeyEvent.iCode)
            {
            case EKeyOK:
            case EKeyEnter:
                HandleSelectL();
                return EKeyWasConsumed;
            case EKeyDownArrow:
            case EKeyUpArrow:
                if (iDevicesPage->Highlighted() < 0 && iDevicesPage->Count() > 0)
                    {
                    iDevicesPage->SetHighlighted(0);
                    }
                // No wrapping. Down on the last row, or with no rows (a
                // failed load leaves none), retries a failed load.
                else if (!iDevicesPage->MoveHighlight(aKeyEvent.iCode == EKeyDownArrow ? 1 : -1)
                         && aKeyEvent.iCode == EKeyDownArrow && iDevicesPage->CanRetry())
                    {
                    HandleRetryL(*iDevicesPage);
                    }
                return EKeyWasConsumed;
            default:
                return EKeyWasNotConsumed;
            }
        }
    if (iOverlay == EOverlaySettings)
        {
        // Settings page, or the choices of one of its rows: up/down, OK
        // opens / picks the row (like Select); Back is the right softkey.
        MWunderlandPage& page = iChoiceOpen
            ? static_cast<MWunderlandPage&>(*iChoicePage) : static_cast<MWunderlandPage&>(*iSettingsPage);
        switch (aKeyEvent.iCode)
            {
            case EKeyOK:
            case EKeyEnter:
                HandleSelectL();
                return EKeyWasConsumed;
            case EKeyDownArrow:
            case EKeyUpArrow:
                if (page.Highlighted() < 0)
                    {
                    page.SetHighlighted(0);
                    }
                else
                    {
                    page.MoveHighlight(aKeyEvent.iCode == EKeyDownArrow ? 1 : -1);   // no wrapping
                    }
                return EKeyWasConsumed;
            default:
                return EKeyWasNotConsumed;
            }
        }
    if (iOverlay == EOverlayContentType)
        {
        // Content type page: up/down, OK opens the row; Back is the right softkey.
        switch (aKeyEvent.iCode)
            {
            case EKeyOK:
            case EKeyEnter:
                if (iContentTypePage->Highlighted() >= 0)
                    {
                    OpenContentTypeRowL(iContentTypePage->Highlighted());
                    }
                return EKeyWasConsumed;
            case EKeyDownArrow:
            case EKeyUpArrow:
                if (iContentTypePage->Highlighted() < 0)
                    {
                    iContentTypePage->SetHighlighted(0);
                    }
                // No wrapping: stays on the first / last row. Down on the
                // last row retries failed categories.
                else if (!iContentTypePage->MoveHighlight(aKeyEvent.iCode == EKeyDownArrow ? 1 : -1)
                         && aKeyEvent.iCode == EKeyDownArrow)
                    {
                    RetryOpenPageL();
                    }
                return EKeyWasConsumed;
            default:
                return EKeyWasNotConsumed;
            }
        }
    // Focus runs tab bar -> list rows; up/down move it.
    if (iTabBar->IsBarFocused())
        {
        if (aKeyEvent.iCode == EKeyDownArrow)
            {
            FocusListL();
            return EKeyWasConsumed;
            }
        const TKeyResponse response = iTabBar->OfferKeyEventL(aKeyEvent, aType);   // left/right/select
        if (aKeyEvent.iCode == EKeyOK || aKeyEvent.iCode == EKeyEnter)
            {
            // Selecting a tab (even the open one) goes to its first row.
            // An empty page has none, so the bar keeps the focus.
            FocusListL();
            }
        return response;
        }
    // In the page content, left/right switch tabs (S60 tab convention). Controls
    // that need these keys themselves (the search bar above, a future category
    // drop-down) must be offered the key before this point and get to keep it.
    switch (aKeyEvent.iCode)
        {
        case EKeyOK:
        case EKeyEnter:
            if (iTabBar->Active() == CWunderlandTabBar::ETabCategories && Page().Highlighted() >= 0)
                {
                OpenContentTypeL(Page().Highlighted());
                return EKeyWasConsumed;
                }
            if (iTabBar->Active() == CWunderlandTabBar::ETabHome && iAppList->Highlighted() >= 0)
                {
                OpenItemL(*iAppList, iAppList->Highlighted());
                return EKeyWasConsumed;
                }
            if (iTabBar->Active() == CWunderlandTabBar::ETabAccount && iAccountPage->Highlighted() >= 0)
                {
                OpenAccountRowL(iAccountPage->Highlighted());
                return EKeyWasConsumed;
                }
            return EKeyWasNotConsumed;
        case EKeyLeftArrow:
        case EKeyRightArrow:
            if (iTabBar->SwitchTabL(aKeyEvent.iCode == EKeyLeftArrow ? -1 : 1))
                {
                FocusListL();   // focus stays in the content: first row of the new page
                }
            return EKeyWasConsumed;
        case EKeyDownArrow:
            if (Page().Highlighted() < 0)
                {
                FocusListL();
                }
            else
                {
                Page().MoveHighlight(1);   // stays on the last row
                }
            return EKeyWasConsumed;
        case EKeyUpArrow:
            if (Page().Highlighted() < 0 || !Page().MoveHighlight(-1))
                {
                FocusTabBarL();   // first row: up into the tab bar
                }
            return EKeyWasConsumed;
        default:
            return EKeyWasNotConsumed;
        }
    }
