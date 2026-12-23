// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDSCHEMEHANDLER_H__
#define __WUNDERLANDSCHEMEHANDLER_H__

#include <e32base.h>
#include <ecom.h>

// The scheme handler plug-in (WunderlandScheme_0xE4F76EAE.dll): S60 loads it
// into the app a wunderland: link was opened in, such as the browser, and it
// passes the link on to WunderlandLE.

class MAknServerAppExitObserver;

// S60's interface for scheme handlers (ECom interface 0x101F8534). The 9.1 SDK
// has no header for it: the same members in the same order as schemehandler.h of the
// Symbian^3 SDK, so don't change them.
NONSHARABLE_CLASS(CSchemeHandler) : public CBase
    {
public:
    virtual ~CSchemeHandler()
        {
        delete iParamList;
        REComSession::DestroyedImplementation(iDtor_ID_Key);
        }
    virtual void HandleUrlEmbeddedL() = 0;
    virtual void HandleUrlStandaloneL() = 0;
    virtual void Observer(MAknServerAppExitObserver* aSchemeDoc) = 0;
    virtual TInt Reserved_1(TAny*) { return 0; }
    virtual TInt Reserved_2(TAny*) { return 0; }
private:
    TUid iDtor_ID_Key;   // set by ECom
protected:
    CBase* iParamList;   // owned; a CAiwGenericParamList, set by the caller or NULL
    };

// NONSHARABLE_CLASS: the DLL may export only its table, not the vtable too
NONSHARABLE_CLASS(CWunderlandSchemeHandler) : public CSchemeHandler
    {
public:
    // aUrl: the link, a const TDesC*.
    static CWunderlandSchemeHandler* NewL(TAny* aUrl);
    ~CWunderlandSchemeHandler();
public: // from CSchemeHandler
    void HandleUrlEmbeddedL();
    void HandleUrlStandaloneL();
    void Observer(MAknServerAppExitObserver* aSchemeDoc);
private:
    void ConstructL(const TDesC& aUrl);
    // Sends the link to the running app and brings it forward, or starts it
    // with the link.
    void PassOnL();
    static TInt DoneCallBack(TAny* aSelf);
private:
    HBufC8* iUrl;                          // owned
    CAsyncCallBack* iDone;                 // owned; tells iSchemeDoc
    MAknServerAppExitObserver* iSchemeDoc; // not owned; waits for the embedded handler to end
    };

#endif // __WUNDERLANDSCHEMEHANDLER_H__
