// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDCONTAINER_H__
#define __WUNDERLANDCONTAINER_H__

#include <coecntrl.h>
#include <badesca.h>
#include <aknprogressdialog.h>
#include "WunderlandApiClient.h"
#include "WunderlandAppList.h"
#include "WunderlandIconLoader.h"
#include "WunderlandInstalled.h"
#include "WunderlandInstaller.h"
#include "WunderlandUninstaller.h"
#include "WunderlandItemPage.h"
#include "WunderlandLink.h"
#include "WunderlandPage.h"
#include "WunderlandPlatform.h"
#include "WunderlandSearchBar.h"

class CWunderlandTabBar;
class CWunderlandTooltip;
class CWunderlandCategoryList;
class CWunderlandSearchPage;
class CWunderlandAccountPage;
class CWunderlandFormPage;
class CWunderlandSettingsPage;
class CWunderlandChoicePage;
class CWunderlandContentTypePage;
class CWunderlandContentListPage;
class CWunderlandSearchResultsPage;
class CWunderlandScreenshotViewer;
class CWunderlandDescriptionPage;
class CWunderlandReviewsPage;
class CWunderlandMyStuff;
class CWunderlandDeviceName;
class CAknWaitDialog;
class MWunderlandPage;

// Main view: icon tab bar (Home / Categories / Search / Account) on top, the
// page of the active tab below it: the store's newest entries on Home, the
// content types on Categories, the search bar on Search, a blank page on
// Account (a sign-in panel and a My account list). While the tab bar has the
// d-pad focus, a tooltip under the focused tab shows its name for a moment.
// Full-screen pages cover the whole view (no tab bar), with "Options" /
// "Back" softkeys: a content type selected on Categories, the entries of one
// of its categories (or all of them, "See all") opened from there, and the
// search results after a search. Back returns to where they were opened
// from. A type without categories opens its entries straight from the
// Categories tab.
// An entry of any list (Home, an entry list, the search results, or the
// related items of an item page) opens its item page, also full-screen:
// its details from GET /content/{id}, its related items from
// GET /content/{id}/related. Back goes through the item pages opened from
// each other's related items, then to the list the first one came from.
// Its install state comes from the SIS registry (by the entry's uid) and,
// for an installed entry, from POST /updates; Open launches the app.
// Download and Update fetch the entry's file (GET /content/{id}/download)
// in the background, the progress on the item page, then install it
// silently, or with the phone's installer if that can't be done
// (CWunderlandInstaller); then the install state is read again.
// The Account tab's Settings row opens the Settings page full-screen
// (CWunderlandSettingsPage, "Select" / "Back"): "Install to", the drive
// downloads and installs go to (WunderlandSettings); OK, Select or a tap
// opens its choices full-screen (CWunderlandChoicePage): "Ask every time"
// and the drives with their free space; picking one saves it, Back keeps
// the old one. "Show apps for", the platform the lists are filtered by:
// "This phone" (WunderlandPlatform::Detect), a platform, or all of them.
// Every request that takes it sends the platform (?platform=, and in
// POST /updates); a new choice reloads Home and drops the categories.
// A screenshot opened from the item page (OK on its row, or a tap) shows
// full-screen over it (CWunderlandScreenshotViewer), loaded at screen size;
// Back returns to the item page with that screenshot framed.
// The item page's reviews row opens the reviews page. It shows the user's
// stars and optional review text above the paginated list of published reviews.
// The Account tab's My stuff section lists the store's apps installed on
// the phone (CWunderlandMyStuff: the SIS registry, then POST /updates in
// batches of 100), loaded the first time the tab is shown and again after
// an install or a new platform. It shows the three most recently
// installed; "See all" opens the My stuff page
// full-screen (a CWunderlandContentListPage, "Options" / "Back"): all of
// them, updates first with the update sign. The "Updates (n)" row above the
// section, there only with updates, opens the same page as "Updates", with
// only those. A row opens its item page.
// Signed in, the Account tab's My ratings row opens the My ratings page
// full-screen (a CWunderlandContentListPage, "Options" / "Back"): the
// items the user has rated (GET /me/ratings, page by page) with their own
// stars, loaded again each time it opens and after a rating changes. A row
// opens its item page; the Options menu's "Delete rating" deletes the
// highlighted row's rating. Signing out closes it.
// The Account tab's "Sign in or register" button (OK or a tap) opens the
// sign-in page full-screen (a CWunderlandFormPage) with "Sign in" / "Cancel"
// softkeys; Cancel returns to the button. Its "Create a Wunderland account"
// button (OK or a tap) opens the sign-up page over it, with "Sign up" /
// "Cancel"; Cancel returns to the sign-in page. "Sign up" sends the
// username, e-mail and password to POST /auth/register.
// "Sign in" sends the e-mail and password to POST /auth/token (with the
// phone's name, CWunderlandDeviceName) under a wait note whose Cancel stops
// it. The token and the username are kept (WunderlandAccountStore) and sent
// with every API request from then on; the Account tab shows "Signed in as"
// and a "Sign out" row. At start-up a kept token is checked with GET /me
// before anything else. A token the server refuses (401 invalid_token to a
// request carrying it) signs the user out with a note. Sign out forgets the token at
// once and revokes it on the server (DELETE /auth/token) in the background.
// The Home list, the entry lists and the search results load page by page
// (KPageSize entries) from the store API as the user scrolls, one page
// request at a time: Home from links.latest of GET / (the store's home list,
// read once before the first page), an entry list from
// GET /content?category= or ?type=, the search results from GET /content?q=.
// The content types (Categories tab) and each type's categories come from
// the store API: the types once at start-up, a type's categories when its
// page opens (kept for an hour, as the API allows). A failed load shows a
// retry line: Down or a tap retries.
// The entries' icons (icon_url) load after everything else, one at a time
// (CWunderlandIconLoader): those of the open full-screen list first, then
// Home's.
class CWunderlandContainer : public CCoeControl, public MCoeControlObserver,
                             public MWunderlandSearchObserver,
                             public MWunderlandAppListLoader,
                             public MWunderlandApiObserver,
                             public MWunderlandRetryObserver,
                             public MWunderlandIconLoaderObserver,
                             public MWunderlandItemPageObserver,
                             public MWunderlandInstallerObserver,
                             public MWunderlandUninstallerObserver,
                             public MProgressDialogCallback
    {
public:
    static CWunderlandContainer* NewL(const TRect& aRect);
    ~CWunderlandContainer();

    void HandleBackL();   // closes the full-screen page, if any
    TBool IsPageOpen() const;   // a full-screen page covers the tabs
    // Closes every full-screen page (the item history too) and shows the
    // Home tab with its first row highlighted.
    void GoHomeL();
    // Opens a wunderland:// link's page; nothing if it's already shown. An
    // item opens over the page that is open (Back returns to it) or over
    // Home; a content type's or category's page as if opened from the
    // Categories tab, once the content types are loaded.
    void OpenLinkL(const TWunderlandLink& aLink);
    // A "Signing in" or similar note runs, even if it isn't on screen yet.
    TBool IsWaitNoteOpen() const;
    // The sign-in page's "Sign in" softkey: signs in with its fields.
    void SignInL();
    // The sign-up page's "Sign up" softkey: creates an account with its fields.
    void SignUpL();
    // The Change password page's "Change" softkey: checks its fields, then
    // POST /me/password.
    void ChangePasswordL();
    // The "Select" softkey: changes the highlighted setting (Settings page),
    // signs the highlighted device out or retries a failed load (My devices).
    void HandleSelectL();
    // The Options menu's item commands, for the open item page: its file can
    // be saved (it has one and no download runs), it has a web page.
    TBool CanSaveItem() const;
    TBool HasItemWebPage() const;
    // The open item's name and web page, for "Send"; only if HasItemWebPage().
    const TDesC& ItemTitle() const;
    const TDesC& ItemWebUrl() const;
    // Downloads the open item's file into download\ (C:\Data\download\, E:\download\), not installed.
    void SaveItemL();
    // Opens the open item's web page (links.web) in the browser.
    void OpenItemWebPageL();
    // The Options menu's "Uninstall": over an installed item's page or the My
    // stuff page's highlighted row, not Wunderland Store itself, while no
    // install or uninstall runs.
    TBool CanUninstall() const;
    // Opens the installer's uninstall (it asks the user) for that package.
    void UninstallL();
    // The Options menu's "Sort by": over an entry list or the search results.
    TBool CanSortList() const;
    // Asks for the order of the entry lists and search results; a new one
    // is saved and the open list loads again from its first page.
    void SortListL();
    // The Options menu's "Delete rating": the Reviews page of an item the
    // signed-in user has rated (the server's rating, not stars picked but
    // not submitted), or My ratings with a row highlighted.
    TBool CanDeleteRating() const;
    // Asks, then takes the user's stars and review back (DELETE /content/{id}/rating).
    void DeleteRatingL();
    // A Yes / No query (R_WUNDERLAND_CONFIRM_QUERY); ETrue on Yes.
    static TBool ConfirmL(const TDesC& aText);

public: // from CCoeControl
    TKeyResponse OfferKeyEventL(const TKeyEvent& aKeyEvent, TEventCode aType);
    void HandleResourceChange(TInt aType);
private: // from CCoeControl
    void Draw(const TRect& aRect) const;
    void SizeChanged();
    TInt CountComponentControls() const;
    CCoeControl* ComponentControl(TInt aIndex) const;
private: // from MCoeControlObserver
    void HandleControlEventL(CCoeControl* aControl, TCoeEvent aEventType);
private: // from MWunderlandSearchObserver
    void HandleSearchL(const TDesC& aQuery);
private: // from MWunderlandAppListLoader
    void HandleLoadMoreL(CWunderlandAppList& aList);
private: // from MWunderlandApiObserver
    void HandleApiResponseL(CWunderlandApiResponse& aResponse);
private: // from MWunderlandRetryObserver
    void HandleRetryL(CCoeControl& aPage);
private: // from MWunderlandIconLoaderObserver
    void HandleIconLoaderReady();
private: // from MWunderlandItemPageObserver
    void HandleItemButtonL(CWunderlandItemPage::TButton aButton);
    void HandleItemScreenshotL(TInt aIndex);
    void HandleItemDescriptionL();
    void HandleItemReviewsL();
private: // from MWunderlandInstallerObserver
    void HandleInstallProgress(TInt aReceived, TInt aTotal);
    void HandleInstallDownloaded();
    void HandleInstallDoneL();
private: // from MWunderlandUninstallerObserver
    void HandleUninstallDoneL(TUint32 aUid, TInt aError);
private: // from MProgressDialogCallback (the sign-in wait note)
    void DialogDismissedL(TInt aButtonId);
private:
    CWunderlandContainer();
    void ConstructL(const TRect& aRect);

    // Store API: content types and categories
    void LoadContentTypes();          // GET /content-types; failure shows the retry line
    void LoadContentTypesL();
    void ContentTypesLoadedL(const CWunderlandApiResponse& aResponse);
    void LoadCategories(TInt aType);  // GET /categories?type=; for the open page
    void LoadCategoriesL(TInt aType);
    void CategoriesLoadedL(const CWunderlandApiResponse& aResponse);
    void ShowCategoriesFailedL();     // on the open content type page
    void StartNextRequest();          // if the client is idle and a request waits
    void ApiResponseL(CWunderlandApiResponse& aResponse);
    TBool HasFreshCategories(TInt aType) const;
    TBool RetryOpenPageL();           // EFalse if the open page has nothing to retry

    MWunderlandPage& Page() const;      // of the active tab
    CCoeControl* PageControl() const;   // the same object as a control
    void UpdatePage();                  // after the active tab changed
    void OpenContentTypeL(TInt aType);  // index into iContentTypes
    void CloseContentTypeL();           // back to the Categories tab
    // A row of the open content type page: 0 is "See all", 1.. its categories.
    void OpenContentTypeRowL(TInt aRow);
    // Entries of content type aType, of its category aCategory (an id) or,
    // for 0, all of them, under the title aTitle.
    void OpenContentListL(TInt aType, TInt aCategory, const TDesC& aTitle);
    void CloseContentListL();           // back to where it was opened from
    // Links (OpenLinkL)
    void OpenLinkedItemL(TInt aId);
    void OpenLinkedContentL(const TWunderlandLink& aLink);
    void OpenWaitingContentL();         // iWaitingContent, once the content types are loaded
    void NameLinkedCategoryL();         // the list's title, once the type's categories are loaded
    void OpenSearchResultsL(const TDesC& aQuery);
    void CloseSearchResultsL();         // back to the Search tab
    void OpenSignInL();                 // from the Account tab's sign-in button
    void CloseSignInL();                // back to the Account tab
    void OpenSignUpL();                 // from the sign-in page's "Create" button
    void CloseSignUpL();                // back to the sign-in page
    void OpenSettingsL();               // from the Account tab's Settings row
    void CloseSettingsL();              // back to the Account tab
    // From the Account tab's "See all" row, or its Updates row (aUpdatesOnly)
    void OpenMyStuffL(TBool aUpdatesOnly);
    void CloseMyStuffL();               // back to the Account tab
    void OpenMyRatingsL();              // from the Account tab's My ratings row; loads it again
    void CloseMyRatingsL();             // back to the Account tab; the caller starts what waits
    void ClearMyRatings();              // stops its loads, empties it
    void OpenChangePasswordL();         // from the Account tab's Change password row (signed in)
    void CloseChangePasswordL();        // back to the Account tab; the fields emptied
    void ChangePasswordLoadedL(const CWunderlandApiResponse& aResponse);
    void ShowChangePasswordFailedL(TInt aError, const CWunderlandApiResponse* aResponse);
    void WipeChangePassword();          // frees iChangeCurrent and iChangeNew, wiped
    // My devices (GET /me/tokens), signed in only
    void OpenMyDevicesL();              // from the Account tab's My devices row; loads it
    void CloseMyDevicesL();             // back to the Account tab; the caller starts what waits
    void LoadDevices();                 // GET /me/tokens if it waits and the client is idle
    void DevicesLoadedL(const CWunderlandApiResponse& aResponse);
    void ShowDevicesFailedL();          // the retry status, no rows
    // A row of the page: this phone offers the usual sign-out, another
    // device is signed out after a Yes (DELETE /me/tokens/{id}).
    void SelectDeviceL(TInt aRow);
    void RevokeLoadedL(const CWunderlandApiResponse& aResponse);
    void ShowRevokeFailedL(TInt aError, const CWunderlandApiResponse* aResponse);
    // My stuff: reads the registry and queues the batches (again, if loaded)
    void LoadMyStuff();
    void LoadStuffBatch();              // the next batch, when the client is idle
    void StuffFinished();               // all batches answered
    void StuffFailed();
    void ShowMyStuffL();                // the Account tab's rows and the My stuff page
    void FillMyStuffPageL();            // the page's rows, all or only the updates
    void ShowSettingsL();               // the Settings page's values from the settings file
    void ChangeSettingL(TInt aRow);     // a CWunderlandSettingsPage::TRow: opens its choices
    void OpenChoiceL(TInt aRow);        // a setting's choices, over the Settings page
    void CloseChoiceL();                // back to the Settings page
    void PickChoiceL(TInt aIndex);      // a row of the choice page: saved, then back
    void ShowPlatformValueL();          // "Show apps for"'s value on the Settings page
    void SetPlatformL(TInt aSetting);   // KPlatformAuto or a TPlatform: saved and used
    // The ?platform= value; KNullDesC for all platforms
    const TDesC& PlatformId() const;
    // The web store's legal pages (links of GET /), in the browser
    enum TLegalPage
        {
        ELegalTerms,
        ELegalPrivacy,
        ELegalCopyright
        };
    void OpenLegalPageL(TLegalPage aPage);
    void OpenAccountRowL(TInt aIndex);  // a row of the Account tab, as Highlighted() gives it
    // Account
    void LoadAccount();                 // the kept token, at start-up
    void StartAccountRequest();         // a waiting login, logout or GET /me, if the client is idle
    void SetSignedInL(const TDesC& aToken, const TDesC& aUsername);
    void LoginLoadedL(const CWunderlandApiResponse& aResponse);
    void ShowSignInFailedL(TInt aError, TInt aHttpStatus, const TDesC& aCode);
    void RegisterLoadedL(const CWunderlandApiResponse& aResponse);
    void ShowSignUpFailedL(TInt aError, const CWunderlandApiResponse* aResponse);
    static TInt AccountCreatedCallBack(TAny* aSelf);
    void ShowAccountCreatedL();         // the "check your e-mail" message, once
    void ForgotPasswordL();             // the sign-in page's "Forgot your password?" link
    void PasswordResetLoadedL(const CWunderlandApiResponse& aResponse);
    void ShowResetFailedL(TInt aError, const CWunderlandApiResponse* aResponse);
    static TInt ResetSentCallBack(TAny* aSelf);
    static TInt StuffStartCallBack(TAny* aSelf);   // the load in the background
    static TInt StuffScanCallBack(TAny* aSelf);    // one registry step
    TBool StuffInView() const;          // the Account tab or the My stuff page shows
    void ShowResetSentL();              // the "we've sent a link" message
    // A login, sign-up, reset, rating, rating deletion, password change or
    // device sign-out waits or runs
    TBool AccountRequestPending() const;
    void MeLoadedL(const CWunderlandApiResponse& aResponse);
    void SignOutL();                    // the Account tab's "Sign out" row
    void ForgetAccount();               // signed out here: token, file, Account tab
    void WipeLogin();                   // the fields kept for a waiting login or sign-up
    void ShowWaitNoteL(const TDesC& aText);
    void CloseWaitNote();
    static void ShowNoteL(const TDesC& aText, TBool aError);   // not waiting
    // Item pages. aRow of aList: does nothing for a row without an id.
    void OpenItemL(const CWunderlandAppList& aList, TInt aRow);
    void OpenItemL(TInt aId, const TDesC& aTitle);   // on top of the history
    void CloseItemCovers();             // the screenshot, description or reviews over an item page
    void ShowItemL();                   // the history's last entry; loads it
    void CloseItemL();                  // back one item, or to the list it came from
    TInt ItemId() const;                // of the open item page; 0: none
    void LoadItem();                    // the open item's details, when the client is idle
    void ItemLoadedL(TInt aId, const CWunderlandApiResponse& aResponse);
    void CheckInstalled(const TWunderlandContent& aItem);   // the page's install state; queues the update check
    void RefreshInstalled();            // the same for iItemUid (after an install)
    // The open item's file, for StartInstallL, and its web page
    void KeepDownloadL(const TWunderlandContent& aItem);
    // Downloads the open item's file, then installs it, or with aSaveOnly
    // keeps it in download\ (C:\Data\download\, E:\download\) (the Options menu's Download)
    void StartInstallL(TBool aSaveOnly);
    void ShowDownload();                // iInstallItem's download on the item page, if it's open there
    void LoadUpdate();                  // POST /updates for the open item, when the client is idle
    void UpdateLoaded(TInt aId, const CWunderlandApiResponse& aResponse);
    void ShowItemFailed(TInt aId);      // on its page, if still open
    TBool RetryItemL();                 // EFalse if the details didn't fail
    void OpenScreenshotL(TInt aIndex);  // of the open item page, full-screen
    void CloseScreenshot();             // back to the item page
    void OpenDescriptionL();            // the open item page's whole description
    void CloseDescription();            // back to the item page
    void OpenReviewsL();
    void CloseReviews();
    void QueueReviews(TBool aRetry);
    void LoadReviews();                  // when the shared client is idle
    void ReviewsLoadedL(const CWunderlandApiResponse& aResponse);
    // Rating the open item
    void RateL();                       // submits the stars and any edited review text
    void LoadMine();                    // GET /content/{id}/rating for the reviews page, when the client is idle
    void MineLoaded(TInt aId, const CWunderlandApiResponse& aResponse);
    void RateLoadedL(const CWunderlandApiResponse& aResponse);
    void ShowRateFailedL(TInt aError, const CWunderlandApiResponse* aResponse);
    void DeleteRatingLoadedL(const CWunderlandApiResponse& aResponse);
    void ShowDeleteRatingFailedL(TInt aError, const CWunderlandApiResponse* aResponse);
    static void SetSoftkeysL(TInt aResourceId);

    TRect ContentRect() const;    // below the tab bar
    void FocusTabBarL();          // takes the highlight off the list
    void FocusListL();            // first row; no-op on an empty list
    // Text, position, visibility. aRestart shows the tooltip again (focus
    // moved to a tab); otherwise one that already timed out stays hidden.
    void UpdateTooltipL(TBool aRestart = ETrue);
    static TInt HideTooltipCallBack(TAny* aSelf);
    void HideTooltip();

private:
    // A list filled page by page: what has been loaded and what it wants.
    // A page is iNextPage+1 of links.latest (Home), of GET /content?type=
    // or ?category= (an entry list) or of GET /content?q= (results),
    // KPageSize entries; "more" is meta's HasNextPage(). The related items
    // come in one page.
    class TFeed
        {
    public:
        CWunderlandAppList* iList;   // not owned
        CWunderlandIconLoader* iIcons;   // not owned; the icons of iList
        TInt iNextPage;              // 0-based
        TBool iWanted;               // the list asked for iNextPage; not started yet
        };

    TFeed* FeedFor(const CWunderlandAppList& aList);   // NULL if not ours
    void ResetFeed(TFeed& aFeed);     // empties the list; reloads from the first page
    void StartNextLoad();             // if the client is idle and a list wants a page
    void StartLoadL(TFeed& aFeed);    // requests aFeed's iNextPage (Home: GET / first)
    // Keeps links.latest and the legal pages' links
    void ServerInfoLoadedL(const CWunderlandApiResponse& aResponse);
    void ContentPageLoadedL(TFeed& aFeed, const CWunderlandApiResponse& aResponse);
    void MyRatingsPageLoadedL(TFeed& aFeed, const CWunderlandApiResponse& aResponse);
    // The highlight after a page of My ratings (aFirst: the first page;
    // aMore: another page follows), iMyRatingsKeepRow's row once it's in
    void FocusMyRatingsRow(TBool aFirst, TBool aMore);
    void FocusFirstRow(TFeed& aFeed); // after a list's first page
    TFeed* OpenFeed();                // of the open full-screen list; NULL: none
    void StartNextIconL();            // the open list's icons first

    CWunderlandTabBar* iTabBar;      // owned
    CWunderlandAppList* iAppList;    // owned
    CWunderlandCategoryList* iCategoryList;   // owned
    CWunderlandSearchPage* iSearchPage;       // owned
    CWunderlandAccountPage* iAccountPage;     // owned
    CWunderlandFormPage* iSignInPage;         // owned
    CWunderlandFormPage* iSignUpPage;         // owned
    CWunderlandFormPage* iChangePasswordPage; // owned
    CWunderlandSettingsPage* iSettingsPage;   // owned
    CWunderlandChoicePage* iChoicePage;       // owned; over iSettingsPage while iChoiceOpen
    TBool iChoiceOpen;               // only with EOverlaySettings
    TInt iChoiceRow;                 // the CWunderlandSettingsPage::TRow iChoicePage is for
    // Parallel to iChoicePage's rows: a drive letter or KAskDrive (Install
    // to); KPlatformAuto or a TPlatform (Show apps for)
    RArray<TInt> iChoiceValues;
    // The phone's platform (detected once) and the one the lists show
    WunderlandPlatform::TPlatform iPhonePlatform;
    WunderlandPlatform::TPlatform iPlatform;
    CWunderlandContentTypePage* iContentTypePage;   // owned
    CWunderlandSearchResultsPage* iResultsPage;     // owned
    CWunderlandContentListPage* iListPage;          // owned
    CWunderlandContentListPage* iMyStuffPage;       // owned
    TBool iStuffUpdatesOnly;         // iMyStuffPage is the Updates page: iMyStuff's first UpdateCount() rows
    CWunderlandMyStuff* iMyStuff;    // owned; what iMyStuffPage and the Account tab show
    CWunderlandIconLoader* iStuffIcons;   // owned; icons of iMyStuffPage
    // My ratings (GET /me/ratings, page by page), signed in only
    CWunderlandContentListPage* iMyRatingsPage;     // owned
    CWunderlandIconLoader* iMyRatingsIcons;         // owned; icons of iMyRatingsPage
    TBool iMyRatingsStale;           // a rating changed since it loaded: loads again when shown
    TInt iMyRatingsKeepRow;          // after a reload, the row to highlight once loaded (clamped); -1: the first
    TBool iDeleteRatingFromList;     // the running or waiting deletion came from My ratings
    enum TStuffLoad
        {
        EStuffNone,       // never asked for
        EStuffScanning,   // the registry is read, a step at a time (iStuffScan)
        EStuffWanted,     // a batch waits for the client
        EStuffLoading,    // a batch is on the way
        EStuffDone,
        EStuffFailed
        };
    TStuffLoad iStuffLoad;
    TBool iStuffAgain;               // load again once the running load is over
    WunderlandPlatform::TPlatform iStuffPlatform;   // the running load's: every batch asks for it
    TBool iStuffShown;               // rows to show (a finished load, or the kept list): they stay during a reload
    // Starts My stuff once Home's first page has been drawn
    CAsyncCallBack* iStuffStart;     // owned
    CIdle* iStuffScan;               // owned; the registry steps of a load
    CWunderlandItemPage* iItemPage;                 // owned
    CWunderlandScreenshotViewer* iViewer;           // owned; over iItemPage while iViewerOpen
    TBool iViewerOpen;               // only with EOverlayItem
    CWunderlandDescriptionPage* iDescPage;          // owned; over iItemPage while iDescOpen
    TBool iDescOpen;                 // only with EOverlayItem; never with iViewerOpen
    CWunderlandReviewsPage* iReviewsPage;           // owned; over iItemPage while iReviewsOpen
    TBool iReviewsOpen;
    TBool iReviewsWanted;
    TBool iReviewsLoading;
    TInt iNextReviewsPage;
    TInt iMineWanted;                // id whose rating (the user's own) waits for the client; 0: none
    TInt iMineLoading;               // id whose rating is on the way; 0: none
    TInt iRateWanted;                // stars to send for the open item once the client is idle; 0: none
    TBool iRateLoading;              // the running request is the rating
    TInt iMineStars;                 // the user's saved stars for the open Reviews page (server's); 0: none
    TInt iDeleteRatingWanted;        // id whose rating to delete once the client is idle; 0: none
    TBool iDeleteRatingLoading;      // the running request is the rating's deletion
    // A password change waits for the client with these two (wiped after)
    TBool iChangeWanted;
    TBool iChangeLoading;            // the running request is the password change
    HBufC* iChangeCurrent;           // owned; while iChangeWanted
    HBufC* iChangeNew;               // owned; while iChangeWanted
    // My devices: a choice page in its plain look
    CWunderlandChoicePage* iDevicesPage;   // owned
    RArray<TInt> iDeviceIds;         // parallel to iDevicesPage's rows: token ids
    CDesCArrayFlat* iDeviceNames;    // owned; parallel to iDeviceIds: the names shown
    TInt iCurrentDevice;             // the row of this phone; -1: none
    TInt iDevicesKeepRow;            // the row to highlight once loaded (clamped)
    TBool iDevicesWanted;            // GET /me/tokens waits for the client
    TBool iDevicesLoading;           // the running request is GET /me/tokens
    TInt iRevokeWanted;              // token id to sign out once the client is idle; 0: none
    TBool iRevokeLoading;            // the running request is that sign-out
    HBufC* iRevokeName;              // owned; the device's name, for the note
    enum TOverlay
        {
        EOverlayNone,
        EOverlayContentType,
        EOverlayContentList,
        EOverlaySearchResults,
        EOverlayItem,
        EOverlaySignIn,
        EOverlaySignUp,                  // over the sign-in page
        EOverlaySettings,
        EOverlayMyStuff,
        EOverlayMyRatings,
        EOverlayChangePassword,
        EOverlayMyDevices
        };
    TOverlay iOverlay;               // full-screen page over the tabs, if any
    // Item pages opened, oldest first; the last one is shown. Back drops it.
    RArray<TInt> iItemIds;
    CDesCArrayFlat* iItemTitles;     // owned; parallel to iItemIds: the names to show until loaded
    TOverlay iItemReturn;            // what the first item page was opened from
    TInt iItemReturnRow;             // its highlighted row then (its own numbering)
    TInt iItemWanted;                // id whose details wait for the client; 0: none
    TInt iItemLoading;               // id whose details are on the way; 0: none
    // The open item's package, if installed (from CheckInstalled)
    TUint32 iItemUid;
    TBool iItemCanOpen;              // an app is registered under iItemUid
    TBuf<KMaxVersionText> iItemVersion;
    TBool iItemHasUid;               // iItemUid is the entry's (valid) uid
    TInt iInstalledItem;             // the open item, if RefreshInstalled found it installed; 0: not
    // The open item's file (from KeepDownloadL), for item iDownloadItem
    TInt iDownloadItem;              // 0: none
    HBufC* iDownloadUrl;             // owned; download.url
    HBufC* iDownloadName;            // owned; the name to save it under
    TInt iDownloadSize;              // bytes; KErrNotFound: unknown
    TBool iDownloadExternal;
    TInt iWebItem;                   // item of iWebUrl; 0: none
    HBufC* iWebUrl;                  // owned; links.web
    TInt iInstallItem;               // item whose install runs; 0: none
    // Its download, for the item page (also when it's opened again meanwhile)
    TBool iInstallDownloading;       // the file is still coming
    TBool iInstallInstalling;        // it's being installed
    TBool iInstallAnswered;          // the server answered: "Downloading", not "Starting"
    TInt iInstallReceived;           // bytes
    TInt iInstallTotal;              // bytes; <= 0: unknown
    TInt iUpdateWanted;              // id whose update check waits for the client; 0: none
    TInt iUpdateLoading;             // id whose update check is on the way; 0: none
    TInt iOpenType;                  // content type shown on iContentTypePage; -1: none
    // Of iListFeed: content type (index into iContentTypes) and category id
    // (0: the whole type). iListFromType: opened from iContentTypePage (Back
    // returns there), else straight from the Categories tab.
    TInt iListType;
    TInt iListCategory;
    TBool iListFromType;
    TBool iListNameWanted;           // opened from a link: the title is the type's until its categories load
    TWunderlandLink iWaitingContent; // a link waiting for the content types; ENone: none
    CWunderlandTooltip* iTooltip;    // owned
    CPeriodic* iTooltipTimer;        // owned; hides the tooltip
    TFeed iHomeFeed;
    TFeed iResultsFeed;
    TFeed iListFeed;
    TFeed iRelatedFeed;              // of the open item page
    TFeed iMyRatingsFeed;            // GET /me/ratings
    TFeed* iLoading;                 // the feed whose request is on the way; NULL: none
    TBuf<KWunderlandMaxQuery> iSearchQuery;   // of iResultsFeed
    TInt iListSort;                  // of iListFeed and iResultsFeed: a WunderlandSettings::TListSort
    // links.latest of GET /: Home's list. NULL until read; empty if the
    // server has no such link (Home then asks GET /content?sort=created_at).
    HBufC* iLatestUrl;               // owned
    // links.terms, links.privacy and links.copyright of GET /: web pages for
    // the browser. NULL until read; empty if the server has no such link.
    HBufC* iTermsUrl;                // owned
    HBufC* iPrivacyUrl;              // owned
    HBufC* iCopyrightUrl;            // owned

    // One content type from the API and its categories once loaded
    class CContentType : public CBase
        {
    public:
        static CContentType* NewLC(const TDesC& aId, const TDesC& aName, TBool aShowCategories);
        ~CContentType();
    private:
        void ConstructL(const TDesC& aId, const TDesC& aName);
    public:
        HBufC* iId;                    // owned; "apps"
        HBufC* iName;                  // owned; "Applications"
        TBool iShowCategories;         // EFalse: no content type page; browse the entries directly
        CDesCArrayFlat* iCategoryNames;   // owned; NULL until loaded
        RArray<TInt> iCategoryIds;     // parallel to iCategoryNames
        TTime iLoadedAt;               // universal time of the categories
        };

    CWunderlandApiClient* iApi;      // owned
    CWunderlandInstaller* iInstaller;   // owned
    CWunderlandUninstaller* iUninstaller;   // owned
    CWunderlandDeviceName* iDeviceName;   // owned; device_name of the login
    CAknWaitDialog* iWaitNote;          // owned by itself while shown; "Signing in"
    // The account: the token the client sends (also kept in the file), NULL
    // when signed out; the Account tab holds the username.
    HBufC* iToken;                      // owned
    TBool iLoginWanted;                 // a login waits for the client, with these fields
    TBool iLoginLoading;                // the running request is the login
    HBufC* iLoginEmail;                 // owned; while iLoginWanted
    HBufC* iLoginPassword;              // owned; while iLoginWanted, wiped after
    // A sign-up waits for the client with iLoginEmail, iLoginPassword and this
    TBool iRegisterWanted;
    TBool iRegisterLoading;             // the running request is the sign-up
    HBufC* iRegisterUsername;           // owned; while iRegisterWanted
    // After a sign-up: the message naming the address, shown once the API
    // callback has returned (it waits for OK)
    CAsyncCallBack* iAccountCreated;    // owned
    HBufC* iCreatedEmail;               // owned; the address for that message
    // A password reset waits for the client with iLoginEmail
    TBool iResetWanted;
    TBool iResetLoading;                // the running request is the reset
    // After a reset request: its message, shown once the API callback has returned
    CAsyncCallBack* iResetSent;         // owned
    TBool iMeWanted;                    // GET /me waits for the client
    HBufC8* iLogoutToken;               // owned; a token to revoke once the client is idle
    CWunderlandIconLoader* iHomeIcons;      // owned; icons of the Home list
    CWunderlandIconLoader* iResultsIcons;   // owned; icons of the search results
    CWunderlandIconLoader* iListIcons;      // owned; icons of iListPage
    CWunderlandIconLoader* iItemIcons;      // owned; icon and screenshots of iItemPage
    CWunderlandIconLoader* iRelatedIcons;   // owned; icons of iItemPage's related items
    CWunderlandIconLoader* iShotIcons;      // owned; iItemPage's screenshots at screen size, for iViewer
    RPointerArray<CContentType> iContentTypes;   // owned; in the server's order
    TBool iContentTypesFailed;       // the Categories tab shows the retry line
    TBool iContentTypesWanted;       // to start once the client is idle
    TBool iContentTypesLoading;      // the running request
    TInt iCategoriesWanted;          // type whose categories wait for the client; -1: none
    TInt iCategoriesLoading;         // type whose categories are on the way; -1: none
    };

#endif // __WUNDERLANDCONTAINER_H__
