// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDSWINST_H__
#define __WUNDERLANDSWINST_H__

#include <e32std.h>
#include <apmstd.h>
#include <aknserverapp.h>

class RFile;

// The part of the SW Installer Launcher API (swinstcli.dll) that we call: a
// silent install from a file handle, and an uninstall with the installer's
// usual questions.
//
// The S60 3rd Edition (9.1) SDK ships neither its header (SWInstApi.h,
// SWInstDefs.h) nor an import library. The 9.1 emulator's swinstcli.dll has
// both RSWInstLauncher and RSWInstSilentLauncher (the API is "@since 3.0").
// We declare only what we use, with the exact namespace, classes and
// signatures of the Symbian^3 SDK's epoc32\include\platform\mw\SWInstApi.h,
// so the mangled names match lib\swinstcli.dso. That dso is made by
// elf2e32 from lib\swinstcliu.def, the frozen EABI def from the Symbian
// Foundation sources (appinstall\appinstaller\AppinstUi\EABI\SWInstCliU.DEF);
// build.bat puts it into the 9.1 SDK. Ordinals (frozen-and-appended, so the
// same on 9.1-9.4):
//   2   RSWInstLauncher::SilentInstall(TRequestStatus&, RFile&, const TDesC8&)
//   12  RSWInstLauncher::CancelAsyncRequest(TInt)
//   13  RSWInstLauncher::Close()
//   14  RSWInstLauncher::Connect()
//   23  RSWInstLauncher::Uninstall(TRequestStatus&, const TUid&, const TDesC8&)
//   25  RSWInstLauncher::RSWInstLauncher()
//   31  RSWInstSilentLauncher::Connect()
//   32  RSWInstSilentLauncher::RSWInstSilentLauncher()
//
// A silent install needs the TrustedUI capability; the plain uninstall
// needs none.
namespace SwiUI
    {
    // Request codes (TServerRequest): the ones to cancel
    const TInt ERequestSilentInstallHandle = RApaAppServiceBase::KServiceCmdBase + 5;
    const TInt ERequestUninstall = RApaAppServiceBase::KServiceCmdBase + 8;

    // The MIME type an uninstall names: a native (SIS) package
    _LIT8(KSisxMimeType, "x-epoc/x-sisx-app");

    enum TPolicy
        {
        EPolicyAllowed,
        EPolicyNotAllowed,
        EPolicyUserConfirm      // not supported in 3.0: taken as EPolicyNotAllowed
        };

    const TInt KSWInstMaxUserNameLength = 32;
    const TInt KSWInstMaxPasswordLength = 32;

    // The answers to the installer's questions. Same layout as the SDK's,
    // sent to the installer's server as a package (TPckgBuf).
    class TInstallOptions
        {
    public:
        inline TInstallOptions()
            : iUpgrade(EPolicyAllowed), iOptionalItems(EPolicyAllowed), iOCSP(EPolicyAllowed),
              iIgnoreOCSPWarnings(EPolicyAllowed), iUntrusted(EPolicyNotAllowed),
              iPackageInfo(EPolicyAllowed), iCapabilities(EPolicyAllowed),
              iKillApp(EPolicyAllowed), iOverwrite(EPolicyAllowed), iDownload(EPolicyAllowed),
              iDrive('C'), iLang(ELangNone), iUsePhoneLang(ETrue), iUpgradeData(EPolicyAllowed)
            {
            }

    public:
        TPolicy iUpgrade;            // upgrading an installed package is OK
        TPolicy iOptionalItems;      // install the package's optional items
        TPolicy iOCSP;               // check the certificate online
        TPolicy iIgnoreOCSPWarnings;
        TPolicy iUntrusted;          // an unsigned / untrusted package is OK
        TPolicy iPackageInfo;        // skip the package's info texts
        TPolicy iCapabilities;       // grant the user capabilities it asks for
        TPolicy iKillApp;            // close a running app if needed
        TPolicy iOverwrite;          // overwrite files
        TPolicy iDownload;
        TBuf<KSWInstMaxUserNameLength> iLogin;
        TBuf<KSWInstMaxPasswordLength> iPassword;
        TChar iDrive;                // target drive
        TLanguage iLang;
        TBool iUsePhoneLang;
        // Not documented "@since 3.0": possibly newer than 9.1, so it's left
        // out of the package we send (the server keeps its default)
        TPolicy iUpgradeData;
        };

    typedef TPckgBuf<TInstallOptions> TInstallOptionsPckg;

    class RSWInstLauncher : public RAknAppServiceBase
        {
    public:
        IMPORT_C RSWInstLauncher();
        // Starts the installer's server with its UI, chained to our app,
        // and connects to it.
        IMPORT_C TInt Connect();
        // Asynchronous: the installer asks the user, then removes the
        // package aUid. aMIME: KSisxMimeType.
        IMPORT_C void Uninstall(TRequestStatus& aReqStatus, const TUid& aUid, const TDesC8& aMIME);
        // Asynchronous; aOptions: a TInstallOptionsPckg. The file handle
        // must be from a protected file server session.
        IMPORT_C void SilentInstall(TRequestStatus& aReqStatus, RFile& aFile, const TDesC8& aOptions);
        // aReqToCancel: the request code, e.g. ERequestSilentInstallHandle
        IMPORT_C TInt CancelAsyncRequest(TInt aReqToCancel);
        IMPORT_C void Close();

    private:
        virtual TUid ServiceUid() const;   // in the DLL

    protected:
        TBool iConnected;

    private:
        TAny* reserved1;
        TAny* reserved2;
        };

    class RSWInstSilentLauncher : public RSWInstLauncher
        {
    public:
        IMPORT_C RSWInstSilentLauncher();
        // Starts the installer's server in the background (no status pane,
        // not in the task list) and connects to it.
        IMPORT_C TInt Connect();

    private:
        virtual TUid ServiceUid() const;   // in the DLL

    private:
        TAny* reserved;
        // Room in case 9.1's class is bigger than this declaration: its
        // constructor and Connect() write only what they know of
        TAny* iSpare[8];
        };
    }

#endif // __WUNDERLANDSWINST_H__
