#include <apmstd.h>
#include <documenthandler.h>
#include "WunderlandBrowser.h"

namespace
    {
    _LIT(KPageName, "link.html");
    _LIT8(KHtmlType, "text/html");
    // The redirect page, around the escaped URL (three times)
    _LIT8(KPageStart, "<html><head><meta http-equiv=\"refresh\" content=\"0;url=");
    _LIT8(KPageMiddle, "\"></head><body><p><a href=\"");
    _LIT8(KPageMiddle2, "\">");
    _LIT8(KPageEnd, "</a></p></body></html>");
    _LIT8(KAmp, "&amp;");
    _LIT8(KLt, "&lt;");
    _LIT8(KGt, "&gt;");
    _LIT8(KQuot, "&quot;");
    const TInt KMaxEscape = 6;    // the longest of them, per character

    // aUrl for an HTML attribute or text: a URL from the API is ASCII
    void AppendEscaped(TDes8& aDes, const TDesC& aUrl)
        {
        const TInt length = aUrl.Length();
        for (TInt i = 0; i < length; ++i)
            {
            const TText c = aUrl[i];
            switch (c)
                {
                case '&':  aDes.Append(KAmp);  break;
                case '<':  aDes.Append(KLt);   break;
                case '>':  aDes.Append(KGt);   break;
                case '"':  aDes.Append(KQuot); break;
                default:   aDes.Append(TChar(c)); break;
                }
            }
        }
    }

CWunderlandBrowser* CWunderlandBrowser::NewL()
    {
    CWunderlandBrowser* self = new (ELeave) CWunderlandBrowser;
    CleanupStack::PushL(self);
    self->ConstructL();
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandBrowser::CWunderlandBrowser()
    {
    }

void CWunderlandBrowser::ConstructL()
    {
    User::LeaveIfError(iFs.Connect());
    // Handles to our private files can only go to the browser's process
    // from a protected file server session.
    User::LeaveIfError(iFs.ShareProtected());

    // The page goes into the private folder on the drive the app is
    // installed on (C: when that's a ROM drive, as on the emulator), as the
    // installer's downloads do
    TFileName exe(RProcess().FileName());
    TChar drive = exe.Length() > 0 ? TChar(exe[0]) : TChar('C');
    drive.UpperCase();
    if (drive == 'Z')
        {
        drive = 'C';
        }
    TFileName privatePath;
    User::LeaveIfError(iFs.PrivatePath(privatePath));   // from the root
    iPath.Append(drive);
    iPath.Append(':');
    iPath.Append(privatePath);
    iPath.Append(KPageName);
    iFs.Delete(iPath);   // a leftover from a run that ended with it open; none is fine

    iDocHandler = CDocumentHandler::NewL();
    iDocHandler->SetExitObserver(this);
    }

CWunderlandBrowser::~CWunderlandBrowser()
    {
    delete iDocHandler;   // closes an open browser
    DeletePage();
    iFs.Close();
    }

// HandleServerAppExit() once the browser closes. A page still open from
// before (it shouldn't be: the browser covers this app) is replaced.
void CWunderlandBrowser::OpenUrlL(const TDesC& aUrl)
    {
    DeletePage();
    WritePageL(aUrl);
    TInt err = iFile.Open(iFs, iPath, EFileRead | EFileShareReadersOnly);
    if (err == KErrNone)
        {
        iFileOpen = ETrue;
        TDataType type(KHtmlType);
        TInt result = KErrNone;
        TRAP(err, result = iDocHandler->OpenFileEmbeddedL(iFile, type));
        if (err == KErrNone)
            {
            err = result;
            }
        }
    if (err != KErrNone)
        {
        DeletePage();   // nothing to wait for
        if (err != KUserCancel)
            {
            User::Leave(err);
            }
        }
    }

void CWunderlandBrowser::WritePageL(const TDesC& aUrl)
    {
    const TInt length = KPageStart().Length() + KPageMiddle().Length() + KPageMiddle2().Length()
                        + KPageEnd().Length() + 3 * KMaxEscape * aUrl.Length();
    HBufC8* page = HBufC8::NewLC(length);
    TPtr8 ptr(page->Des());
    ptr.Copy(KPageStart);
    AppendEscaped(ptr, aUrl);
    ptr.Append(KPageMiddle);
    AppendEscaped(ptr, aUrl);
    ptr.Append(KPageMiddle2);
    AppendEscaped(ptr, aUrl);
    ptr.Append(KPageEnd);

    RFile file;
    User::LeaveIfError(file.Replace(iFs, iPath, EFileWrite));
    CleanupClosePushL(file);
    User::LeaveIfError(file.Write(*page));
    User::LeaveIfError(file.Flush());
    CleanupStack::PopAndDestroy(&file);
    CleanupStack::PopAndDestroy(page);
    }

void CWunderlandBrowser::HandleServerAppExit(TInt aReason)
    {
    DeletePage();
    // Avkon's default: closes this app too if the user chose Exit there
    MAknServerAppExitObserver::HandleServerAppExit(aReason);
    }

void CWunderlandBrowser::DeletePage()
    {
    if (iFileOpen)
        {
        iFile.Close();
        iFileOpen = EFalse;
        }
    iFs.Delete(iPath);   // gone already is fine
    }
