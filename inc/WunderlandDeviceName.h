// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDDEVICENAME_H__
#define __WUNDERLANDDEVICENAME_H__

#include <e32base.h>
#include <etel3rdparty.h>

const TInt KWunderlandMaxDeviceName = 64;   // the API's device_name limit

// The phone's name for POST /auth/token's device_name ("Nokia N95"), shown
// in the account's list of signed-in devices.
// At once: the model from Z:\resource\versions\model.txt (no capability),
// if the phone has it. Then CTelephony::GetPhoneId() (needs ReadDeviceData)
// replaces it with "<manufacturer> <model>" when it succeeds. Name() is
// empty if neither worked: the server then uses the User-Agent.
class CWunderlandDeviceName : public CActive
    {
public:
    static CWunderlandDeviceName* NewL();
    ~CWunderlandDeviceName();

    const TDesC& Name() const;

private: // from CActive
    void RunL();
    void DoCancel();

private:
    CWunderlandDeviceName();
    void ConstructL();
    void ReadModelFile();
    void ReadModelFileL();

private:
    CTelephony* iTelephony;                    // owned; NULL once done
    CTelephony::TPhoneIdV1 iPhoneId;
    CTelephony::TPhoneIdV1Pckg iPhoneIdPckg;   // over iPhoneId
    TBuf<KWunderlandMaxDeviceName> iName;
    };

#endif // __WUNDERLANDDEVICENAME_H__
