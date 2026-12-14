// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <f32file.h>
#include "WunderlandDeviceName.h"

namespace
    {
    _LIT(KModelFile, "z:\\resource\\versions\\model.txt");
    _LIT(KSpace, " ");
    const TInt KMaxModelFile = 256;   // bytes read; the file holds one short line

    // Trims aName and keeps its first line only.
    void FirstLine(TDes& aName)
        {
        for (TInt i = 0; i < aName.Length(); ++i)
            {
            if (aName[i] == '\r' || aName[i] == '\n')
                {
                aName.SetLength(i);
                break;
                }
            }
        aName.Trim();
        }
    }

CWunderlandDeviceName* CWunderlandDeviceName::NewL()
    {
    CWunderlandDeviceName* self = new (ELeave) CWunderlandDeviceName;
    CleanupStack::PushL(self);
    self->ConstructL();
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandDeviceName::CWunderlandDeviceName()
    : CActive(EPriorityStandard), iPhoneIdPckg(iPhoneId)
    {
    CActiveScheduler::Add(this);
    }

// Neither source is required: a failure just leaves the name as it is.
void CWunderlandDeviceName::ConstructL()
    {
    ReadModelFile();
    TRAPD(err, iTelephony = CTelephony::NewL());
    if (err == KErrNone)
        {
        iTelephony->GetPhoneId(iStatus, iPhoneIdPckg);
        SetActive();
        }
    }

CWunderlandDeviceName::~CWunderlandDeviceName()
    {
    Cancel();
    delete iTelephony;
    }

const TDesC& CWunderlandDeviceName::Name() const
    {
    return iName;
    }

void CWunderlandDeviceName::ReadModelFile()
    {
    TRAP_IGNORE(ReadModelFileL());
    }

// UTF-16 with a byte order mark on the phones seen so far ("S60" on the
// emulator); plain ASCII is accepted too.
void CWunderlandDeviceName::ReadModelFileL()
    {
    RFs fs;
    User::LeaveIfError(fs.Connect());
    CleanupClosePushL(fs);
    RFile file;
    User::LeaveIfError(file.Open(fs, KModelFile, EFileRead | EFileShareReadersOnly));
    CleanupClosePushL(file);
    TBuf8<KMaxModelFile> data;
    User::LeaveIfError(file.Read(data));
    CleanupStack::PopAndDestroy(&file);
    CleanupStack::PopAndDestroy(&fs);

    TBuf<KMaxModelFile> text;
    if (data.Length() >= 2 && data[0] == 0xFF && data[1] == 0xFE)
        {
        for (TInt i = 2; i + 1 < data.Length(); i += 2)
            {
            text.Append(data[i] | (data[i + 1] << 8));
            }
        }
    else
        {
        text.Copy(data);
        }
    FirstLine(text);
    iName = text.Left(iName.MaxLength());
    }

// "<manufacturer> <model>", without repeating a manufacturer the model
// already starts with. Without ReadDeviceData this fails with
// KErrPermissionDenied and the model file's name stays.
void CWunderlandDeviceName::RunL()
    {
    // GetPhoneId() also gives the IMEI, which isn't ours to keep
    iPhoneId.iSerialNumber.FillZ();
    iPhoneId.iSerialNumber.Zero();
    if (iStatus.Int() == KErrNone)
        {
        TBuf<CTelephony::KPhoneManufacturerIdSize> manufacturer(iPhoneId.iManufacturer);
        TBuf<CTelephony::KPhoneModelIdSize> model(iPhoneId.iModel);
        FirstLine(manufacturer);
        FirstLine(model);
        if (model.Length() > 0)
            {
            TBuf<KWunderlandMaxDeviceName> name;
            if (manufacturer.Length() > 0 && model.FindF(manufacturer) != 0)
                {
                name.Append(manufacturer.Left(name.MaxLength()));
                if (name.Length() < name.MaxLength())
                    {
                    name.Append(KSpace);
                    }
                }
            name.Append(model.Left(name.MaxLength() - name.Length()));
            iName = name;
            }
        }
    delete iTelephony;   // not needed any more
    iTelephony = NULL;
    }

void CWunderlandDeviceName::DoCancel()
    {
    iTelephony->CancelAsync(CTelephony::EGetPhoneIdCancel);
    }
