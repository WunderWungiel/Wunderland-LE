#ifndef __WUNDERLANDBROWSER_H__
#define __WUNDERLANDBROWSER_H__

#include <e32base.h>
#include <f32file.h>
#include <aknserverapp.h>

class CDocumentHandler;

// Opens web pages the API links to (links.terms, links.privacy,
// links.copyright) in the phone's browser, embedded: it covers this app and
// Back returns here. No capabilities needed.
// A URL can't be handed to the browser directly without SwEvent, so a small
// HTML page that redirects to it (meta refresh, and the URL as a link in
// case that's ignored) is written into the private folder and opened
// through CDocumentHandler as text/html, as the installer opens a SIS. The
// page is deleted once the browser closes.
class CWunderlandBrowser : public CBase, public MAknServerAppExitObserver
    {
public:
    static CWunderlandBrowser* NewL();
    ~CWunderlandBrowser();

    // Opens aUrl (absolute, http or https).
    void OpenUrlL(const TDesC& aUrl);

private: // from MAknServerAppExitObserver
    void HandleServerAppExit(TInt aReason);

private:
    CWunderlandBrowser();
    void ConstructL();
    void WritePageL(const TDesC& aUrl);
    void DeletePage();

private:
    CDocumentHandler* iDocHandler;   // owned
    RFs iFs;                         // shared protected: a handle to iFile goes to the browser
    RFile iFile;                     // the page given to the browser
    TBool iFileOpen;
    TFileName iPath;                 // <drive>:\private\E4F76EAD\link.html
    };

#endif // __WUNDERLANDBROWSER_H__
