// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <aknutils.h>
#include <gdi.h>
#include <w32std.h>
#include "WunderlandAccountPage.h"
#include "WunderlandMyStuff.h"

using WunderlandDraw::FillGradient;
using WunderlandDraw::Px;

namespace
    {
    // Pixel sizes for a 360 px short screen side; used through Px().
    const TInt KPanelHPad = 16;     // text and button to the panel's left/right edge
    const TInt KPanelVPad = 16;     // above the title, below the button
    const TInt KTitleGap = 4;       // between the title and the subtitle
    const TInt KButtonGap = 14;     // between the subtitle and the button
    const TInt KButtonVPad = 13;    // the button's text to its top/bottom edge
    const TInt KLineGap = 1;        // between wrapped lines (real pixels)
    const TInt KFocusFrame = 2;     // around the focused button (real pixels)
    const TInt KMaxTitleLines = 2;
    const TInt KMaxSubtitleLines = 3;
    const TInt KTitlePercent = 100;     // of the primary font, bold
    const TInt KSubtitlePercent = 85;   // of the secondary font
    const TInt KButtonPercent = 90;     // of the primary font, bold (as the item page's button)
    const TInt KMaxDrawnText = 40;      // of the button text
    const TInt KMaxDrawnName = 64;      // of the username (the container keeps it this short)

    _LIT(KTitle, "You are not signed into Wunderland");
    _LIT(KSubtitle, "Sign in or create an account to unlock more features!");
    _LIT(KButtonText, "Sign in or register");
    _LIT(KStuffTitle, "My stuff");
    _LIT(KSeeAll, "See all");
    _LIT(KUpdates, "Updates (%d)");
    _LIT(KStuffFailed, "Loading failed. Select to retry");
    _LIT(KStuffEmpty, "No store apps installed");
    const TInt KAccountRows = 4;   // Settings to Copyright
    _LIT(KAccountTitle, "My account");
    _LIT(KMyRatings, "My ratings");
    _LIT(KMyDevices, "My devices");
    _LIT(KChangePassword, "Change password");
    _LIT(KSettings, "Settings");
    _LIT(KTerms, "Terms of use");
    _LIT(KPrivacyPolicy, "Privacy policy");
    _LIT(KCopyrightRow, "Copyright");   // KCopyright is a uikon.hrh macro
    _LIT(KSignOut, "Sign out");
    _LIT(KSignedInAs, "Signed in as ");

    const TRgb KPanelTopColor()       { return TRgb(0x5C, 0x5C, 0x5C); }
    const TRgb KPanelBottomColor()    { return TRgb(0x44, 0x44, 0x44); }
    const TRgb KTitleColor()          { return KRgbWhite; }
    const TRgb KSubtitleColor()       { return TRgb(0xDC, 0xDC, 0xDC); }
    // The item page's button: blue; darker with a white frame when focused
    const TRgb KButtonTopColor()      { return TRgb(0x4A, 0x97, 0xF0); }
    const TRgb KButtonBottomColor()   { return TRgb(0x10, 0x56, 0xB4); }
    const TRgb KButtonHiTopColor()    { return TRgb(0x1E, 0x6E, 0xD2); }
    const TRgb KButtonHiBottomColor() { return TRgb(0x08, 0x38, 0x7C); }
    const TRgb KButtonFrameColor()    { return KRgbWhite; }
    const TRgb KButtonTextColor()     { return KRgbWhite; }
    }

CWunderlandAccountPage* CWunderlandAccountPage::NewL(const CCoeControl& aParent)
    {
    CWunderlandAccountPage* self = new (ELeave) CWunderlandAccountPage;
    CleanupStack::PushL(self);
    self->ConstructL(aParent);
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandAccountPage::CWunderlandAccountPage()
    : iButtonHighlighted(EFalse), iStuffStatus(EStuffLoading)
    {
    }

void CWunderlandAccountPage::ConstructL(const CCoeControl& aParent)
    {
    SetContainerWindowL(aParent);
    iTitle = KTitle().AllocL();
    iTitleLines = new (ELeave) CArrayFixFlat<TPtrC>(KMaxTitleLines);
    iSubtitle = KSubtitle().AllocL();
    iSubtitleLines = new (ELeave) CArrayFixFlat<TPtrC>(KMaxSubtitleLines);
    iStuffNames = new (ELeave) CDesCArrayFlat(KStuffPreviewRows);
    UpdateFonts();
    iList = CWunderlandCategoryList::NewL(*this);
    iList->SetObserver(this);
    iList->SetHeader(this);
    iList->SetTitleL(KNullDesC);   // the sections have theirs; the Updates row is above them
    SetRowsL();
    }

// In the order RowAt() expects
void CWunderlandAccountPage::SetRowsL()
    {
    iList->Reset();
    if (iStuffUpdates > 0)
        {
        TBuf<32> updates;
        updates.Format(KUpdates, iStuffUpdates);
        iList->AppendL(updates, KNullDesC, CWunderlandCategoryList::ERowUpdateIcon);
        }
    iList->AppendHeadingL(KStuffTitle);
    const TInt apps = iStuffNames->Count();
    if (apps > 0)
        {
        for (TInt i = 0; i < apps; ++i)
            {
            iList->AppendL(iStuffNames->MdcaPoint(i), KNullDesC, iStuffFlags[i]);
            }
        iList->AppendL(KSeeAll);
        }
    else
        {
        const TDesC* status = &WunderlandDraw::KLoadingText();
        if (iStuffStatus == EStuffFailed)
            {
            status = &KStuffFailed();
            }
        else if (iStuffStatus == EStuffEmpty)
            {
            status = &KStuffEmpty();
            }
        iList->AppendL(*status, KNullDesC, CWunderlandCategoryList::ERowNoChevron);
        }
    iList->AppendHeadingL(KAccountTitle);
    if (iUsername)
        {
        iList->AppendL(KMyRatings);
        iList->AppendL(KMyDevices);
        iList->AppendL(KChangePassword);
        }
    iList->AppendL(KSettings);
    iList->AppendL(KTerms);
    iList->AppendL(KPrivacyPolicy);
    iList->AppendL(KCopyrightRow);
    if (iUsername)
        {
        iList->AppendL(KSignOut);
        }
    }

void CWunderlandAccountPage::SetSignedInL(const TDesC& aUsername)
    {
    HBufC* username = aUsername.AllocL();
    const TBool wasSignedIn = (iUsername != NULL);
    delete iUsername;
    iUsername = username;
    if (!wasSignedIn)
        {
        iButtonHighlighted = EFalse;
        SetRowsL();             // removes the highlight and the scroll
        iList->SetRect(Rect()); // the panel's height changed
        }
    iList->DrawDeferred();
    }

void CWunderlandAccountPage::SetSignedOutL()
    {
    delete iUsername;
    iUsername = NULL;
    iButtonHighlighted = EFalse;
    SetRowsL();
    iList->SetRect(Rect());
    iList->DrawDeferred();
    }

// The same kind of row keeps the highlight (the same app, or the first);
// a kind that's gone gives it to the first row. No highlight stays none.
void CWunderlandAccountPage::SetRowsKeepingHighlightL(TRow aKind, TInt aStuff)
    {
    const TInt old = Highlighted();
    SetRowsL();
    if (old < 0 || iButtonHighlighted)
        {
        iList->DrawDeferred();
        return;
        }
    TInt index = IndexOf(aKind);
    if (index < 0)
        {
        index = 1;   // the first list row
        }
    else if (aKind == ERowStuff && aStuff < iStuffNames->Count())
        {
        index += aStuff;
        }
    SetHighlighted(index);
    iList->DrawDeferred();
    }

void CWunderlandAccountPage::SetStuffStatusL(TStuffStatus aStatus)
    {
    TInt stuff = 0;
    const TRow kind = RowAt(Highlighted(), stuff);
    iStuffNames->Reset();
    iStuffUpdates = 0;
    iStuffStatus = aStatus;
    SetRowsKeepingHighlightL(kind, stuff);
    }

CWunderlandAccountPage::TStuffStatus CWunderlandAccountPage::StuffStatus() const
    {
    return iStuffStatus;
    }

// Copies first: a failure keeps what was shown
void CWunderlandAccountPage::SetStuffL(const CWunderlandMyStuff& aStuff)
    {
    const TInt updates = aStuff.UpdateCount();
    const TInt count = Min(TInt(KStuffPreviewRows), aStuff.RecentCount());
    CDesCArrayFlat* names = new (ELeave) CDesCArrayFlat(KStuffPreviewRows);
    CleanupStack::PushL(names);
    TUint flags[KStuffPreviewRows];
    for (TInt i = 0; i < count; ++i)
        {
        const CWunderlandMyStuff::CEntry& entry = aStuff.RecentAt(i);
        names->AppendL(*entry.iTitle);
        flags[i] = CWunderlandCategoryList::ERowNoChevron;
        if (entry.iUpdate != CWunderlandMyStuff::EUpdateNone)
            {
            flags[i] |= CWunderlandCategoryList::ERowUpdateBadge;
            }
        }
    CleanupStack::Pop(names);
    TInt stuff = 0;
    const TRow kind = RowAt(Highlighted(), stuff);
    delete iStuffNames;
    iStuffNames = names;
    for (TInt i = 0; i < count; ++i)
        {
        iStuffFlags[i] = flags[i];
        }
    iStuffUpdates = updates;
    SetRowsKeepingHighlightL(kind, stuff);
    }

TInt CWunderlandAccountPage::StuffRows() const
    {
    return iStuffNames->Count() > 0 ? iStuffNames->Count() : 1;
    }

CWunderlandAccountPage::TRow CWunderlandAccountPage::RowAt(TInt aIndex, TInt& aStuff) const
    {
    aStuff = 0;
    TInt row = aIndex - 1;   // in the list
    if (row < 0 || row >= iList->Count())
        {
        return ERowSignIn;
        }
    if (iStuffUpdates > 0)
        {
        if (row == 0)
            {
            return ERowUpdates;
            }
        --row;
        }
    if (row < StuffRows())
        {
        aStuff = row;
        return iStuffNames->Count() > 0 ? ERowStuff : ERowStuffStatus;
        }
    row -= StuffRows();
    if (iStuffNames->Count() > 0)
        {
        if (row == 0)
            {
            return ERowSeeAllStuff;
            }
        --row;
        }
    if (iUsername)
        {
        if (row == 0)
            {
            return ERowMyRatings;
            }
        if (row == 1)
            {
            return ERowMyDevices;
            }
        if (row == 2)
            {
            return ERowChangePassword;
            }
        row -= 3;
        }
    if (row < KAccountRows)
        {
        return static_cast<TRow>(ERowSettings + row);   // then Terms, Privacy, Copyright
        }
    return ERowSignOut;   // the list's last row, signed in only
    }

TInt CWunderlandAccountPage::IndexOf(TRow aRow) const
    {
    const TBool apps = iStuffNames->Count() > 0;
    const TInt first = 1 + (iStuffUpdates > 0 ? 1 : 0);     // My stuff's first row
    const TInt account = first + StuffRows() + (apps ? 1 : 0);   // My account's first row
    const TInt settings = account + (iUsername ? 3 : 0);    // after My ratings, My devices and Change password
    switch (aRow)
        {
        case ERowSignIn:
            return iUsername ? KErrNotFound : 0;
        case ERowUpdates:
            return iStuffUpdates > 0 ? 1 : KErrNotFound;
        case ERowStuff:
            return apps ? first : KErrNotFound;
        case ERowStuffStatus:
            return apps ? KErrNotFound : first;
        case ERowSeeAllStuff:
            return apps ? first + StuffRows() : KErrNotFound;
        case ERowMyRatings:
            return iUsername ? account : KErrNotFound;
        case ERowMyDevices:
            return iUsername ? account + 1 : KErrNotFound;
        case ERowChangePassword:
            return iUsername ? account + 2 : KErrNotFound;
        case ERowSignOut:
            return iUsername ? settings + KAccountRows : KErrNotFound;
        default:
            return settings + (aRow - ERowSettings);
        }
    }

TBool CWunderlandAccountPage::IsSignedIn() const
    {
    return iUsername != NULL;
    }

const TDesC& CWunderlandAccountPage::Username() const
    {
    return iUsername ? static_cast<const TDesC&>(*iUsername) : KNullDesC();
    }

TInt CWunderlandAccountPage::FirstRow() const
    {
    return iUsername ? 1 : 0;   // the first list row, or the button
    }

CWunderlandAccountPage::~CWunderlandAccountPage()
    {
    delete iList;
    delete iSubtitleLines;
    delete iSubtitle;
    delete iTitleLines;
    delete iTitle;
    delete iUsername;
    delete iStuffNames;
    iTitleFont.Close();
    iSubtitleFont.Close();
    iButtonFont.Close();
    iUsernameFont.Close();
    }

TInt CWunderlandAccountPage::Count() const
    {
    return 1 + iList->Count();   // the button, then the list
    }

TInt CWunderlandAccountPage::Highlighted() const
    {
    if (iButtonHighlighted)
        {
        return ERowSignIn;
        }
    const TInt row = iList->Highlighted();
    return row >= 0 ? row + 1 : -1;
    }

void CWunderlandAccountPage::SetHighlighted(TInt aIndex)
    {
    if (aIndex >= 0 && aIndex < FirstRow())
        {
        aIndex = FirstRow();   // no button when signed in
        }
    const TBool button = (aIndex == ERowSignIn);
    iList->SetHighlighted(aIndex >= 1 ? aIndex - 1 : -1);
    if (button)
        {
        iList->ScrollToTop();   // the button is at the top of the panel
        }
    if (button != iButtonHighlighted)
        {
        iButtonHighlighted = button;
        iList->DrawDeferred();   // the panel is drawn by the list
        }
    }

TBool CWunderlandAccountPage::MoveHighlight(TInt aDelta)
    {
    const TInt current = Highlighted();
    const TInt target = current + aDelta;
    if (current < 0 || target < FirstRow() || target >= Count())
        {
        return EFalse;
        }
    SetHighlighted(target);
    return ETrue;
    }

// The fonts follow the layout, which always comes with a SetRect(). The
// panel is measured first: the list's scroll limits depend on its height.
// If wrapping fails, the texts are simply not shown.
void CWunderlandAccountPage::SizeChanged()
    {
    UpdateFonts();
    TRAPD(err, WrapTextL());
    if (err != KErrNone)
        {
        iTitleLines->Reset();
        iSubtitleLines->Reset();
        }
    if (iList)
        {
        iList->SetRect(Rect());
        }
    }

TInt CWunderlandAccountPage::CountComponentControls() const
    {
    return iList ? 1 : 0;
    }

CCoeControl* CWunderlandAccountPage::ComponentControl(TInt aIndex) const
    {
    return aIndex == 0 ? iList : NULL;
    }

// A tapped list row: it has the highlight now, so the button loses it.
void CWunderlandAccountPage::HandleControlEventL(CCoeControl* aControl, TCoeEvent aEventType)
    {
    if (aControl == iList && aEventType == EEventStateChanged)
        {
        if (iButtonHighlighted)
            {
            iButtonHighlighted = EFalse;
            iList->DrawDeferred();
            }
        ReportEventL(EEventStateChanged);   // takes the focus from the tab bar
        }
    }

void CWunderlandAccountPage::HandleListHeaderTapL(const TPoint& aPos, const TRect& aRect)
    {
    if (!iUsername && ButtonRect(aRect.iTl).Contains(aPos))
        {
        SetHighlighted(ERowSignIn);
        ReportEventL(EEventStateChanged);   // takes the focus from the tab bar
        }
    }

void CWunderlandAccountPage::UpdateFonts()
    {
    iTitleFont.Update(EAknLogicalFontPrimaryFont, KTitlePercent, ETrue);
    iSubtitleFont.Update(EAknLogicalFontSecondaryFont, KSubtitlePercent, EFalse);
    iButtonFont.Update(EAknLogicalFontPrimaryFont, KButtonPercent, ETrue);
    iUsernameFont.Update(EAknLogicalFontSecondaryFont, KSubtitlePercent, ETrue);
    }

TInt CWunderlandAccountPage::TextWidth() const
    {
    return Rect().Width() - 2 * Px(KPanelHPad);
    }

void CWunderlandAccountPage::WrapTextL()
    {
    WrapL(*iTitle, KTitle, *iTitleFont.Font(), *iTitleLines);
    if (iTitleLines->Count() > KMaxTitleLines)
        {
        iTitleLines->Delete(KMaxTitleLines, iTitleLines->Count() - KMaxTitleLines);
        }
    WrapL(*iSubtitle, KSubtitle, *iSubtitleFont.Font(), *iSubtitleLines);
    if (iSubtitleLines->Count() > KMaxSubtitleLines)
        {
        iSubtitleLines->Delete(KMaxSubtitleLines, iSubtitleLines->Count() - KMaxSubtitleLines);
        }
    }

// WrapToArrayL() writes into the text it wraps (a _LIT panics KERN-EXEC 3),
// so it gets aBuf, a heap copy of aText refreshed each time. The lines
// point into aBuf.
void CWunderlandAccountPage::WrapL(HBufC& aBuf, const TDesC& aText, const CFont& aFont,
                                   CArrayFixFlat<TPtrC>& aLines)
    {
    aLines.Reset();
    const TInt width = TextWidth();
    if (width <= 0)
        {
        return;
        }
    TPtr text(aBuf.Des());
    text.Copy(aText);
    AknTextUtils::WrapToArrayL(text, width, aFont, aLines);
    }

TInt CWunderlandAccountPage::TitleLineHeight() const
    {
    return iTitleFont.Font()->HeightInPixels() + KLineGap;
    }

TInt CWunderlandAccountPage::SubtitleLineHeight() const
    {
    return iSubtitleFont.Font()->HeightInPixels() + KLineGap;
    }

TRect CWunderlandAccountPage::ButtonRect(const TPoint& aOrigin) const
    {
    TInt top = aOrigin.iY + Px(KPanelVPad) + iTitleLines->Count() * TitleLineHeight() + Px(KTitleGap);
    top += iSubtitleLines->Count() * SubtitleLineHeight() + Px(KButtonGap);
    const TInt h = iButtonFont.Font()->HeightInPixels() + 2 * Px(KButtonVPad);
    return TRect(aOrigin.iX + Px(KPanelHPad), top, aOrigin.iX + Rect().Width() - Px(KPanelHPad), top + h);
    }

TInt CWunderlandAccountPage::ListHeaderHeight() const
    {
    if (iUsername)
        {
        const TInt bold = iUsernameFont.Font()->HeightInPixels();
        const TInt plain = iSubtitleFont.Font()->HeightInPixels();
        return 2 * Px(KPanelVPad) + (bold > plain ? bold : plain);
        }
    return ButtonRect(TPoint(0, 0)).iBr.iY + Px(KPanelVPad);
    }

void CWunderlandAccountPage::DrawListHeader(CWindowGc& aGc, const TRect& aRect) const
    {
    FillGradient(aGc, aRect, KPanelTopColor(), KPanelBottomColor());
    if (iUsername)
        {
        DrawSignedIn(aGc, aRect);
        return;
        }
    const TInt left = aRect.iTl.iX + Px(KPanelHPad);
    TInt top = aRect.iTl.iY + Px(KPanelVPad);
    DrawLines(aGc, *iTitleLines, *iTitleFont.Font(), KTitleColor(), left, TitleLineHeight(), top);
    top += Px(KTitleGap);
    DrawLines(aGc, *iSubtitleLines, *iSubtitleFont.Font(), KSubtitleColor(), left, SubtitleLineHeight(), top);
    DrawButton(aGc, ButtonRect(aRect.iTl));
    }

// aLines from aTop down, from aLeft; aTop ends below the last.
void CWunderlandAccountPage::DrawLines(CWindowGc& aGc, const CArrayFixFlat<TPtrC>& aLines,
                                       const CFont& aFont, const TRgb& aColor, TInt aLeft,
                                       TInt aLineHeight, TInt& aTop) const
    {
    aGc.UseFont(&aFont);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(aColor);
    const TInt count = aLines.Count();
    for (TInt i = 0; i < count; ++i)
        {
        aGc.DrawText(aLines[i], TPoint(aLeft, aTop + aFont.AscentInPixels()));
        aTop += aLineHeight;
        }
    aGc.DiscardFont();
    }

// "Signed in as " then the username in bold, on one line; a username too
// long for the rest of it ends in an ellipsis. Both share one baseline.
void CWunderlandAccountPage::DrawSignedIn(CWindowGc& aGc, const TRect& aRect) const
    {
    const CFont* plain = iSubtitleFont.Font();
    const CFont* bold = iUsernameFont.Font();
    const TInt ascent = Max(plain->AscentInPixels(), bold->AscentInPixels());
    const TInt baseline = aRect.iTl.iY + Px(KPanelVPad) + ascent;
    TInt x = aRect.iTl.iX + Px(KPanelHPad);
    const TInt right = aRect.iTl.iX + Rect().Width() - Px(KPanelHPad);

    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(KSubtitleColor());
    aGc.UseFont(plain);
    aGc.DrawText(KSignedInAs, TPoint(x, baseline));
    aGc.DiscardFont();
    x += plain->TextWidthInPixels(KSignedInAs);

    if (x >= right)
        {
        return;   // no room left for the name
        }
    TBuf<KMaxDrawnName> name(iUsername->Left(KMaxDrawnName));
    AknTextUtils::ClipToFit(name, *bold, right - x);   // ends in "..." if cut
    aGc.UseFont(bold);
    aGc.DrawText(name, TPoint(x, baseline));
    aGc.DiscardFont();
    }

void CWunderlandAccountPage::DrawButton(CWindowGc& aGc, const TRect& aButton) const
    {
    if (iButtonHighlighted)
        {
        aGc.SetPenStyle(CGraphicsContext::ENullPen);
        aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        aGc.SetBrushColor(KButtonFrameColor());
        aGc.DrawRect(aButton);
        TRect inner(aButton);
        inner.Shrink(KFocusFrame, KFocusFrame);
        FillGradient(aGc, inner, KButtonHiTopColor(), KButtonHiBottomColor());
        }
    else
        {
        FillGradient(aGc, aButton, KButtonTopColor(), KButtonBottomColor());
        }
    const CFont* font = iButtonFont.Font();
    TBuf<KMaxDrawnText> text(KButtonText);
    AknTextUtils::ClipToFit(text, *font, aButton.Width() - 2 * Px(KPanelHPad));
    aGc.UseFont(font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(KButtonTextColor());
    aGc.DrawText(text, aButton, WunderlandDraw::CentredBaseline(*font, aButton.Height()),
                 CGraphicsContext::ECenter);
    aGc.DiscardFont();
    }
