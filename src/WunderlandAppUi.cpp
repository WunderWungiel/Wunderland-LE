#include <avkon.hrh>
#include <eikspane.h>
#include <ecom/ecom.h>
#include "WunderlandAppUi.h"
#include "WunderlandContainer.h"
#include "Wunderland.hrh"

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
        case EAknSoftkeyBack:   // content type page, entry list, search results, item page
            iContainer->HandleBackL();
            break;
        default:
            break;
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
