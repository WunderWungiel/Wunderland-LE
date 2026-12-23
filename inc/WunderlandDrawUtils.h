// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDDRAWUTILS_H__
#define __WUNDERLANDDRAWUTILS_H__

#include <gdi.h>

class CFbsBitmap;
class CFont;
class CWindowGc;

// A screen font derived from an S60 layout font (EAknLogicalFont...): its
// height scaled by a percentage, optionally made bold. Layout fonts change
// with the screen layout, so call Update() again after a layout switch (it
// only re-creates the font when the layout font changed). Close() before
// destruction releases the font.
class RWunderlandFont
    {
public:
    RWunderlandFont();
    // aBaseFontId: EAknLogicalFont...; aPercent: 100 = the layout font's height.
    // On failure the old font (or the plain layout font) stays in use.
    TInt Update(TInt aBaseFontId, TInt aPercent, TBool aBold);
    void Close();
    // Never NULL: the plain layout font until Update() succeeds.
    const CFont* Font() const;

private:
    CFont* iFont;            // owned by the screen device until Close()
    TFontSpec iBaseSpec;     // of the layout font iFont was made from
    TInt iBaseFontId;
    TInt iPercent;
    TBool iBold;
    };

// Small drawing helpers shared by the custom controls.
// TRgb(TUint32) is 0x00BBGGRR, so always build colours with the (r, g, b) form.
namespace WunderlandDraw
    {
    // Background of every page (Home, Categories, item, search, sign-in):
    // light grey, so white boxes and rows stand out on it.
    TRgb PageColor();
    // Outline of the white boxes (entry lists, item page, description, reviews)
    TRgb BorderColor();
    // Highlighted row of an entry list or the item page: dark grey gradient
    TRgb ListHighlightTop();
    TRgb ListHighlightBottom();
    // Highlighted row of the Categories-style lists and forms: blue-grey gradient
    TRgb MenuHighlightTop();
    TRgb MenuHighlightBottom();

    // The Categories-style row (Categories, content type page, Settings,
    // the forms' buttons): a 1px border round a white gradient, or round the
    // blue-grey highlight; corners rounded to aRadius pixels (0: square).
    void DrawMenuRow(CWindowGc& aGc, const TRect& aRect, TBool aHighlighted, TInt aRadius);
    // Text on such a row: dark grey, white on the highlight.
    TRgb MenuRowTextColor(TBool aHighlighted);
    // The store's accent blue for details, badges and the "»" / ">>" marks;
    // the lighter one is for the dark highlighted rows.
    TRgb AccentColor();
    TRgb HiAccentColor();
    // The update sign: a square frame with a thick arrow running from its top
    // right corner (joined to it) down-left into it, in the accent blue. aRect is square; the
    // drawing scales with it. Leaves the pen solid, brush null.
    void DrawUpdateBadge(CWindowGc& aGc, const TRect& aRect, TBool aHighlighted);
    _LIT(KChevron, "\x00BB");   // » on the right of a row that opens a page

    // Status rows and texts shared by the pages
    _LIT(KLoadingText, "Loading...");
    _LIT(KLoadFailedText, "Loading failed. Press down or tap to retry");
    _LIT(KReviewsCount, "Reviews (%d)");

    // Linear blend: aNum/aDen of the way from aFrom to aTo.
    TRgb Blend(const TRgb& aFrom, const TRgb& aTo, TInt aNum, TInt aDen);

    // Pixel sizes are designed for a 360 px short screen side (nHD: Omnia HD,
    // N8/808). Px() scales such a size to the current screen, e.g. 2/3 on
    // QVGA (N95, E52); never returns 0 for a non-zero size. The screen size
    // is cached: call UpdateScale() after a layout switch, before laying out.
    void UpdateScale();
    TInt Px(TInt aRefPixels);

    // Font of the "Categories" / "Recommended" headings: the large title font
    // on nHD and bigger, the small bold primary font on smaller screens
    // (the title font is too big there).
    const CFont* HeadingFont();

    // Fills aRect row by row with a vertical gradient. Leaves the pen solid, brush null.
    void FillGradient(CWindowGc& aGc, const TRect& aRect, const TRgb& aTop, const TRgb& aBottom);

    // Like FillGradient, with corners rounded to aRadius pixels (no anti-aliasing).
    void FillRoundGradient(CWindowGc& aGc, const TRect& aRect, const TRgb& aTop, const TRgb& aBottom,
                           TInt aRadius);

    // Title bar of a full-screen page (content type, search results): light
    // grey gradient, a darker bottom line, the title left-aligned in the
    // primary font. Height follows the font, so it changes with the layout.
    TInt PageHeaderHeight();
    void DrawPageHeader(CWindowGc& aGc, const TRect& aRect, const TDesC& aTitle);

    // Baseline, from the top of a box aHeight high, that centres aFont's
    // capitals in it: what the eye takes for the middle of a one-line label.
    // Descenders hang below, as on any button label. S60 fonts keep room for
    // accents above the capitals, so centring ascent + descent puts the text
    // low. A font without a capital height falls back to that.
    TInt CentredBaseline(const CFont& aFont, TInt aHeight);

    // Grey status text ("Loading...", "Loading failed...") centred in aRect
    // in the secondary font, clipped with "..." when it doesn't fit.
    void DrawStatusText(CWindowGc& aGc, const TRect& aRect, const TDesC& aText);

    // aImage fitted into aBox keeping its aspect ratio; never 0 wide or high.
    TSize FitSize(const TSize& aImage, const TSize& aBox);

    // aBitmap (with its alpha mask, if any) into aRect: copied when the
    // sizes match, else stretched (an image made before a layout switch).
    void DrawImage(CWindowGc& aGc, const CFbsBitmap* aBitmap, const CFbsBitmap* aMask,
                   const TRect& aRect);
    }

#endif // __WUNDERLANDDRAWUTILS_H__
