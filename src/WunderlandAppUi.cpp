// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <avkon.hrh>
#include <eikmenup.h>
#include <eikspane.h>
#include <eikenv.h>
#include <txtrich.h>
#include <sendui.h>
#include <senduiconsts.h>
#include <cmessagedata.h>
#include <ecom/ecom.h>
#include "WunderlandAppUi.h"
#include "WunderlandContainer.h"
#include "WunderlandLink.h"
#include "Wunderland.hrh"
#include "WunderlandLE_0xE4F76EAD.rsg"

namespace
    {
    const TInt KLinkCheckInterval = 500000;   // microseconds
    }

void CWunderlandAppUi::ConstructL()
    {
    BaseConstructL(EAknEnableSkin);
    // Full screen except the softkeys (like Ovi Store): hide the status pane
    // before creating the container so ClientRect() already excludes it.
    CEikStatusPane* statusPane = StatusPane();
    if (statusPane)
        {
        statusPane->MakeVisible(EFalse);
        }
    iLinkTimer = CPeriodic::NewL(CActive::EPriorityStandard);
    iContainer = CWunderlandContainer::NewL(ClientRect());
    AddToStackL(iContainer);   // receive key events
    }

CWunderlandAppUi::~CWunderlandAppUi()
    {
    delete iLinkTimer;   // uses the container
    if (iContainer)
        {
        RemoveFromStack(iContainer);
        delete iContainer;
        }
    delete iSendUi;
    // Once, after everything that may use ECom (the HTTP stack of the store
    // API client, Send UI) is gone.
    REComSession::FinalClose();
    }

void CWunderlandAppUi::HandleCommandL(TInt aCommand)
    {
    switch (aCommand)
        {
        case EEikCmdExit:
        case EAknCmdExit:
        case EAknSoftkeyExit:
            Exit();
            break;
        case EAknSoftkeyBack:     // content type page, entry list, search results, item page
        case EAknSoftkeyCancel:   // sign-in, sign-up and Change password pages
            iContainer->HandleBackL();
            break;
        case EAknSoftkeySelect:   // Settings page
            iContainer->HandleSelectL();
            break;
        case EWunderlandCmdHome:
            iContainer->GoHomeL();
            break;
        case EWunderlandCmdSignIn:
            iContainer->SignInL();
            break;
        case EWunderlandCmdSignUp:
            iContainer->SignUpL();
            break;
        case EWunderlandCmdChangePassword:
            iContainer->ChangePasswordL();
            break;
        case EWunderlandCmdSaveItem:
            iContainer->SaveItemL();
            break;
        case EWunderlandCmdItemWebPage:
            iContainer->OpenItemWebPageL();
            break;
        case EWunderlandCmdSend:
            SendItemL();
            break;
        case EWunderlandCmdUninstall:
            iContainer->UninstallL();
            break;
        case EWunderlandCmdSortBy:
            iContainer->SortListL();
            break;
        case EWunderlandCmdDeleteRating:
            iContainer->DeleteRatingL();
            break;
        default:
            break;
        }
    }

TBool CWunderlandAppUi::ProcessCommandParametersL(TApaCommand aCommand, TFileName& aDocumentName,
                                                  const TDesC8& aTail)
    {
    TRAP_IGNORE(OpenLinkL(aTail));   // the app starts without it
    return CAknAppUi::ProcessCommandParametersL(aCommand, aDocumentName, aTail);
    }

MCoeMessageObserver::TMessageResponse CWunderlandAppUi::HandleMessageL(
    TUint32 aClientHandleOfTargetWindowGroup, TUid aMessageUid, const TDesC8& aMessageParameters)
    {
    if (aMessageUid.iUid == 0)   // the scheme handler's
        {
        OpenLinkL(aMessageParameters);
        return MCoeMessageObserver::EMessageHandled;
        }
    return CAknAppUi::HandleMessageL(aClientHandleOfTargetWindowGroup, aMessageUid, aMessageParameters);
    }

void CWunderlandAppUi::OpenLinkL(const TDesC8& aLink)
    {
    const TInt id = WunderlandLink::ItemId(aLink);
    if (id <= 0)
        {
        return;
        }
    iLinkedItem = id;   // replaces one that still waits
    if (!OpenWaitingLinkL() && !iLinkTimer->IsActive())
        {
        iLinkTimer->Start(KLinkCheckInterval, KLinkCheckInterval,
                          TCallBack(CWunderlandAppUi::LinkTimerCallBack, this));
        }
    }

TBool CWunderlandAppUi::OpenWaitingLinkL()
    {
    // A wait note only counts as displayed once it's visible, so it's asked for too
    if (IsDisplayingMenuOrDialog() || iContainer->IsWaitNoteOpen())
        {
        return EFalse;
        }
    const TInt id = iLinkedItem;
    iLinkedItem = 0;
    iLinkTimer->Cancel();
    iContainer->OpenLinkedItemL(id);
    return ETrue;
    }

TInt CWunderlandAppUi::LinkTimerCallBack(TAny* aSelf)
    {
    CWunderlandAppUi* self = static_cast<CWunderlandAppUi*>(aSelf);
    TRAPD(err, self->OpenWaitingLinkL());
    if (err != KErrNone)
        {
        CEikonEnv::Static()->HandleError(err);
        }
    return KErrNone;   // the timer is cancelled once the link has opened
    }

void CWunderlandAppUi::AddSendItemL(CEikMenuPane& aMenuPane)
    {
    if (!iSendUi)
        {
        iSendUi = CSendUi::NewL();   // slow, so not at start-up
        }
    TInt pos = 0;
    if (aMenuPane.MenuItemExists(EWunderlandCmdItemWebPage, pos))
        {
        iSendUi->AddSendMenuItemL(aMenuPane, pos + 1, EWunderlandCmdSend);
        }
    }

// Messages and e-mail; the services for files are left out by their UIDs, not
// with ESupportsBodyText: since FP2 SMS and MMS are one "Message" service that
// doesn't report it (its text parts are attachments), so the list would be
// empty and not open at all. Send UI makes the text an attachment where needed.
void CWunderlandAppUi::SendItemL()
    {
    if (!iSendUi || !iContainer->HasItemWebPage())
        {
        return;
        }
    const TDesC& title = iContainer->ItemTitle();
    CMessageData* message = CMessageData::NewLC();
    message->SetSubjectL(&title);
    CRichText* body = CRichText::NewL(iEikonEnv->SystemParaFormatLayerL(),
                                      iEikonEnv->SystemCharFormatLayerL());
    CleanupStack::PushL(body);
    body->InsertL(0, iContainer->ItemWebUrl());
    body->InsertL(0, TChar(CEditableText::EParagraphDelimiter));
    body->InsertL(0, title);
    message->SetBodyTextL(body);   // copies it
    CArrayFixFlat<TUid>* without = new (ELeave) CArrayFixFlat<TUid>(8);
    CleanupStack::PushL(without);
    without->AppendL(KSenduiMtmBtUid);
    without->AppendL(KSenduiMtmIrUid);
    without->AppendL(KSenduiMtmPostcardUid);
    without->AppendL(KSenduiMtmAudioMessageUid);
    without->AppendL(KMmsDirectUpload);     // picture uploads
    without->AppendL(KMmsIndirectUpload);
    iSendUi->ShowQueryAndSendL(message, KCapabilitiesForAllServices, without);
    CleanupStack::PopAndDestroy(without);
    CleanupStack::PopAndDestroy(body);
    CleanupStack::PopAndDestroy(message);
    }

// "Home" only over a full-screen page: on the tabs the tab bar does the same.
// "Download" and "Web page" only on an item page that has them (Download
// also not while a download runs), "Send" with "Web page". "Sort by" only on an entry list or the
// search results. "Delete rating" only on the Reviews page of an item the
// user has rated (signed in).
// A dimmed item isn't shown in an Avkon options menu.
void CWunderlandAppUi::DynInitMenuPaneL(TInt aResourceId, CEikMenuPane* aMenuPane)
    {
    if (aResourceId == R_WUNDERLAND_MENU && aMenuPane)
        {
        aMenuPane->SetItemDimmed(EWunderlandCmdHome, !(iContainer && iContainer->IsPageOpen()));
        aMenuPane->SetItemDimmed(EWunderlandCmdSaveItem, !(iContainer && iContainer->CanSaveItem()));
        aMenuPane->SetItemDimmed(EWunderlandCmdItemWebPage,
                                 !(iContainer && iContainer->HasItemWebPage()));
        aMenuPane->SetItemDimmed(EWunderlandCmdUninstall, !(iContainer && iContainer->CanUninstall()));
        aMenuPane->SetItemDimmed(EWunderlandCmdSortBy, !(iContainer && iContainer->CanSortList()));
        aMenuPane->SetItemDimmed(EWunderlandCmdDeleteRating,
                                 !(iContainer && iContainer->CanDeleteRating()));
        if (iContainer && iContainer->HasItemWebPage())
            {
            TRAP_IGNORE(AddSendItemL(*aMenuPane));   // the menu opens without it
            }
        }
    }

void CWunderlandAppUi::HandleResourceChangeL(TInt aType)
    {
    CAknAppUi::HandleResourceChangeL(aType);
    if (aType == KEikDynamicLayoutVariantSwitch && iContainer)   // rotation / resolution change
        {
        iContainer->SetRect(ClientRect());
        }
    }
