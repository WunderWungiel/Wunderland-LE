// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <avkon.hrh>
#include <eikmenup.h>
#include <eikspane.h>
#include <ecom/ecom.h>
#include "WunderlandAppUi.h"
#include "WunderlandContainer.h"
#include "Wunderland.hrh"
#include "WunderlandLE_0xE4F76EAD.rsg"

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
    iContainer = CWunderlandContainer::NewL(ClientRect());
    AddToStackL(iContainer);   // receive key events
    }

CWunderlandAppUi::~CWunderlandAppUi()
    {
    if (iContainer)
        {
        RemoveFromStack(iContainer);
        delete iContainer;
        }
    // Once, after everything that may use ECom (the HTTP stack of the store
    // API client) is gone.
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

// "Home" only over a full-screen page: on the tabs the tab bar does the same.
// "Download" and "Web page" only on an item page that has them (Download
// also not while a download runs). "Sort by" only on an entry list or the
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
