// Dark Sector Recompiled "Black Hole Edition" look for the launcher, after the
// user's own key art (launcher/banner.jpg): gunmetal black, scuffed steel
// panels, and the glaive's electric blue. The F1 menu uses the same palette
// (runtime/src/gpu/xenia_bridge.cpp, ApplyStyle).
//
// Plain Win32 (from Fracture's launcher theme): dark title bar (DWM), colours
// for statics / combo lists through WM_CTLCOLOR*, buttons, checkboxes and
// sliders drawn here through NM_CUSTOMDRAW, combo boxes in Windows' own dark
// style. Nothing from the game.
#pragma once

#include <windows.h>
#include <commctrl.h>
#include <wincodec.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cwchar>
#include <cwctype>
#include <initializer_list>
#include <string>
#include <vector>

namespace wet::theme
{
    constexpr COLORREF kBg = RGB(11, 13, 17);          // gunmetal black
    constexpr COLORREF kPanel = RGB(23, 27, 34);       // a section's steel
    constexpr COLORREF kEdge = RGB(50, 58, 72);        // borders, slider track
    constexpr COLORREF kHover = RGB(34, 40, 51);
    constexpr COLORREF kText = RGB(228, 230, 234);     // bone white
    constexpr COLORREF kDim = RGB(138, 146, 160);
    constexpr COLORREF kDisabled = RGB(84, 90, 102);
    constexpr COLORREF kGlaive = RGB(58, 112, 240);     // the glaive's blue
    constexpr COLORREF kGlaiveHot = RGB(140, 182, 255);
    constexpr COLORREF kGlaiveDeep = RGB(20, 42, 128);
    constexpr COLORREF kOnGlaive = RGB(246, 248, 255);  // text on a blue button
    constexpr COLORREF kWell = RGB(14, 17, 22);         // inside a checkbox

    inline HBRUSH Brush(COLORREF c)
    {
        static std::vector<std::pair<COLORREF, HBRUSH>> cache;
        for (auto& [colour, brush] : cache)
            if (colour == c)
                return brush;
        HBRUSH b = CreateSolidBrush(c);
        cache.emplace_back(c, b);
        return b;
    }
    inline HBRUSH BgBrush() { return Brush(kBg); }

    inline COLORREF Mix(COLORREF a, COLORREF b, double t)
    {
        t = std::clamp(t, 0.0, 1.0);
        return RGB(int(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * t),
                   int(GetGValue(a) + (GetGValue(b) - GetGValue(a)) * t),
                   int(GetBValue(a) + (GetBValue(b) - GetBValue(a)) * t));
    }

    // ---- Sections: steel panels with a blue heading, painted by the window ----
    struct Section
    {
        HWND parent;
        RECT rect;   // client pixels
        std::wstring title;
    };
    inline std::vector<Section>& Sections()
    {
        static std::vector<Section> s;
        return s;
    }

    inline void AddSection(HWND parent, const RECT& r, const wchar_t* title)
    {
        Sections().push_back({ parent, r, title ? title : L"" });
    }

    // The colour behind a control: a section's steel if it sits in one.
    inline COLORREF BackOf(HWND control)
    {
        HWND parent = GetParent(control);
        RECT r;
        GetWindowRect(control, &r);
        MapWindowPoints(nullptr, parent, reinterpret_cast<POINT*>(&r), 2);
        POINT mid{ (r.left + r.right) / 2, (r.top + r.bottom) / 2 };
        for (const Section& s : Sections())
            if (s.parent == parent && PtInRect(&s.rect, mid))
                return kPanel;
        return kBg;
    }

    // Marks a static as secondary text (status lines).
    inline void SetDim(HWND control) { SetPropW(control, L"dsDim", HANDLE(1)); }
    // Marks a static as a title (blue).
    inline void SetAccent(HWND control) { SetPropW(control, L"dsAccent", HANDLE(1)); }
    // Marks a push button as the main action (Play, Install): filled with glaive blue.
    inline void SetPrimary(HWND control) { SetPropW(control, L"dsPrimary", HANDLE(1)); }

    inline void PaintSections(HWND hwnd, HDC dc, HFONT font, double scale)
    {
        auto S = [&](int v) { return int(v * scale + 0.5); };
        LOGFONTW lf{};
        GetObjectW(font, sizeof(lf), &lf);
        lf.lfWeight = FW_BOLD;
        lf.lfHeight = lf.lfHeight < 0 ? lf.lfHeight : -S(12);
        HFONT bold = CreateFontIndirectW(&lf);
        HGDIOBJ oldFont = SelectObject(dc, bold);
        SetBkMode(dc, TRANSPARENT);
        for (const Section& s : Sections())
        {
            if (s.parent != hwnd)
                continue;
            RECT r = s.rect;
            FillRect(dc, &r, Brush(kPanel));
            // Border, and a blue line along the top that fades out to the right.
            HPEN edge = CreatePen(PS_SOLID, 1, kEdge);
            HGDIOBJ oldPen = SelectObject(dc, edge);
            HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
            Rectangle(dc, r.left, r.top, r.right, r.bottom);
            SelectObject(dc, oldBrush);
            SelectObject(dc, oldPen);
            DeleteObject(edge);
            int width = r.right - r.left;
            for (int x = 0; x < width; x++)
            {
                double t = double(x) / std::max(1, width - 1);
                SetPixelV(dc, r.left + x, r.top, Mix(kGlaive, kEdge, t * 1.4));
                SetPixelV(dc, r.left + x, r.top + 1, Mix(Mix(kGlaive, kPanel, 0.55), kPanel, t * 1.4));
            }
            // Heading: small capitals in blue.
            std::wstring upper = s.title;
            for (auto& c : upper)
                c = wchar_t(towupper(c));
            SetTextColor(dc, kGlaive);
            RECT t{ r.left + S(10), r.top + S(5), r.right - S(8), r.top + S(22) };
            DrawTextW(dc, upper.c_str(), -1, &t, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX);
        }
        SelectObject(dc, oldFont);
        DeleteObject(bold);
    }

    // ---- Window chrome ----
    inline void DarkTitleBar(HWND hwnd)
    {
        using SetAttr = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
        static SetAttr set = [] {
            HMODULE m = LoadLibraryW(L"dwmapi.dll");
            return m ? reinterpret_cast<SetAttr>(reinterpret_cast<void*>(GetProcAddress(m, "DwmSetWindowAttribute")))
                     : nullptr;
        }();
        if (!set)
            return;
        BOOL dark = TRUE;
        set(hwnd, 20, &dark, sizeof(dark));   // DWMWA_USE_IMMERSIVE_DARK_MODE (Windows 10 20H1+)
        set(hwnd, 19, &dark, sizeof(dark));   // the same before 20H1
        COLORREF caption = kBg, border = kGlaive, text = kText;
        set(hwnd, 35, &caption, sizeof(caption));   // Windows 11: caption colour
        set(hwnd, 34, &border, sizeof(border));     // border colour
        set(hwnd, 36, &text, sizeof(text));         // caption text
    }

    inline void SetTheme(HWND control, const wchar_t* app, const wchar_t* ids)
    {
        using Fn = HRESULT(WINAPI*)(HWND, LPCWSTR, LPCWSTR);
        static Fn fn = [] {
            HMODULE m = LoadLibraryW(L"uxtheme.dll");
            return m ? reinterpret_cast<Fn>(reinterpret_cast<void*>(GetProcAddress(m, "SetWindowTheme"))) : nullptr;
        }();
        if (fn)
            fn(control, app, ids);
    }

    // Call on each new control.
    inline void Style(HWND control)
    {
        wchar_t cls[64] = {};
        GetClassNameW(control, cls, 64);
        if (!_wcsicmp(cls, L"ComboBox"))
            SetTheme(control, L"DarkMode_CFD", nullptr);
        else if (!_wcsicmp(cls, WC_LISTVIEWW))
        {
            SetTheme(control, L"DarkMode_Explorer", nullptr);
            ListView_SetBkColor(control, kPanel);
            ListView_SetTextBkColor(control, kPanel);
            ListView_SetTextColor(control, kText);
            if (HWND header = ListView_GetHeader(control))
                SetTheme(header, L"DarkMode_ItemsView", nullptr);
        }
        else if (!_wcsicmp(cls, PROGRESS_CLASSW))
        {
            SetTheme(control, L"", L"");   // the classic bar takes our colours
            SendMessageW(control, PBM_SETBARCOLOR, 0, LPARAM(kGlaive));
            SendMessageW(control, PBM_SETBKCOLOR, 0, LPARAM(kPanel));
        }
        else if (!_wcsicmp(cls, L"Edit") || !_wcsicmp(cls, L"ScrollBar"))
            SetTheme(control, L"DarkMode_Explorer", nullptr);
    }

    // WM_CTLCOLOR*: light text on the steel behind the control.
    inline bool CtlColor(UINT msg, WPARAM wp, LPARAM lp, LRESULT& out)
    {
        if (msg != WM_CTLCOLORSTATIC && msg != WM_CTLCOLORBTN && msg != WM_CTLCOLOREDIT && msg != WM_CTLCOLORLISTBOX)
            return false;
        HDC dc = HDC(wp);
        HWND control = HWND(lp);
        COLORREF back = msg == WM_CTLCOLORLISTBOX || msg == WM_CTLCOLOREDIT ? kPanel : BackOf(control);
        COLORREF text = !IsWindowEnabled(control)      ? kDisabled
                        : GetPropW(control, L"dsAccent") ? kGlaive
                        : GetPropW(control, L"dsDim")    ? kDim
                                                         : kText;
        SetTextColor(dc, text);
        SetBkColor(dc, back);
        SetBkMode(dc, OPAQUE);
        out = LRESULT(Brush(back));
        return true;
    }

    inline void FillGradient(HDC dc, const RECT& r, COLORREF top, COLORREF bottom)
    {
        int h = std::max<int>(1, r.bottom - r.top);
        for (int y = 0; y < h; y++)
        {
            RECT line{ r.left, r.top + y, r.right, r.top + y + 1 };
            FillRect(dc, &line, Brush(Mix(top, bottom, double(y) / std::max(1, h - 1))));
        }
    }

    inline void Frame(HDC dc, const RECT& r, COLORREF c)
    {
        HBRUSH b = Brush(c);
        FrameRect(dc, &r, b);
    }

    inline HFONT BoldOf(HFONT font)
    {
        static HFONT base = nullptr, bold = nullptr;
        if (font != base)
        {
            if (bold)
                DeleteObject(bold);
            LOGFONTW lf{};
            GetObjectW(font, sizeof(lf), &lf);
            lf.lfWeight = FW_BOLD;
            bold = CreateFontIndirectW(&lf);
            base = font;
        }
        return bold;
    }

    inline void DrawPushButton(const NMCUSTOMDRAW& cd, HWND button)
    {
        HDC dc = cd.hdc;
        RECT r = cd.rc;
        bool hot = cd.uItemState & CDIS_HOT, down = cd.uItemState & CDIS_SELECTED,
             focus = cd.uItemState & CDIS_FOCUS, disabled = cd.uItemState & CDIS_DISABLED;
        bool primary = GetPropW(button, L"dsPrimary") != nullptr;
        FillRect(dc, &r, Brush(BackOf(button)));
        if (primary && !disabled)
        {
            COLORREF top = down ? kGlaiveDeep : hot ? RGB(96, 150, 255) : RGB(70, 124, 250);
            COLORREF bottom = down ? RGB(14, 30, 92) : hot ? RGB(34, 70, 200) : RGB(26, 56, 170);
            FillGradient(dc, r, top, bottom);
            Frame(dc, r, hot ? kGlaiveHot : RGB(12, 26, 80));
        }
        else
        {
            RECT in = r;
            FillRect(dc, &in, Brush(disabled ? kPanel : down ? RGB(22, 38, 84) : hot ? kHover : RGB(29, 34, 43)));
            Frame(dc, r, disabled ? kEdge : (hot || focus) ? kGlaive : kEdge);
        }
        wchar_t text[128] = {};
        GetWindowTextW(button, text, 128);
        HFONT font = HFONT(SendMessageW(button, WM_GETFONT, 0, 0));
        HGDIOBJ old = SelectObject(dc, primary ? BoldOf(font) : font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, disabled ? kDisabled : primary ? kOnGlaive : kText);
        RECT t = r;
        if (down)
            OffsetRect(&t, 0, 1);
        DrawTextW(dc, text, -1, &t, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_HIDEPREFIX);
        SelectObject(dc, old);
    }

    inline void DrawCheckBox(const NMCUSTOMDRAW& cd, HWND button, bool radio = false)
    {
        HDC dc = cd.hdc;
        RECT r = cd.rc;
        bool hot = cd.uItemState & CDIS_HOT, focus = cd.uItemState & CDIS_FOCUS,
             disabled = cd.uItemState & CDIS_DISABLED;
        bool checked = SendMessageW(button, BM_GETCHECK, 0, 0) == BST_CHECKED;
        COLORREF back = BackOf(button);
        FillRect(dc, &r, Brush(back));
        int h = r.bottom - r.top;
        int box = std::max(12, std::min(h - 4, int(h * 0.7)));
        RECT b{ r.left + 1, r.top + (h - box) / 2, r.left + 1 + box, r.top + (h - box) / 2 + box };
        if (radio)
        {
            HPEN ring = CreatePen(PS_SOLID, 1, disabled ? kEdge : (hot || focus || checked) ? kGlaive : kEdge);
            HGDIOBJ oldPen = SelectObject(dc, ring), oldBrush = SelectObject(dc, Brush(kWell));
            Ellipse(dc, b.left, b.top, b.right, b.bottom);
            if (checked)
            {
                int in = std::max(3, box / 4);
                SelectObject(dc, Brush(disabled ? kDisabled : kGlaive));
                SelectObject(dc, GetStockObject(NULL_PEN));
                Ellipse(dc, b.left + in, b.top + in, b.right - in + 1, b.bottom - in + 1);
            }
            SelectObject(dc, oldBrush);
            SelectObject(dc, oldPen);
            DeleteObject(ring);
        }
        else if (checked && !disabled)
            FillGradient(dc, b, RGB(96, 150, 255), kGlaive);
        else
            FillRect(dc, &b, Brush(kWell));
        if (!radio)
            Frame(dc, b, disabled ? kEdge : (hot || focus || checked) ? kGlaive : kEdge);
        if (checked && !radio)
        {
            HPEN pen = CreatePen(PS_SOLID, std::max(2, box / 7), disabled ? kDisabled : kOnGlaive);
            HGDIOBJ oldPen = SelectObject(dc, pen);
            POINT tick[3] = { { b.left + box * 22 / 100, b.top + box * 52 / 100 },
                              { b.left + box * 42 / 100, b.top + box * 72 / 100 },
                              { b.left + box * 78 / 100, b.top + box * 30 / 100 } };
            Polyline(dc, tick, 3);
            SelectObject(dc, oldPen);
            DeleteObject(pen);
        }
        wchar_t text[256] = {};
        GetWindowTextW(button, text, 256);
        HFONT font = HFONT(SendMessageW(button, WM_GETFONT, 0, 0));
        HGDIOBJ old = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, disabled ? kDisabled : hot ? RGB(255, 255, 255) : kText);
        RECT t{ b.right + box / 2, r.top, r.right, r.bottom };
        DrawTextW(dc, text, -1, &t, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_HIDEPREFIX);
        SelectObject(dc, old);
    }

    inline LRESULT DrawSlider(NMCUSTOMDRAW& cd)
    {
        HWND slider = cd.hdr.hwndFrom;
        if (cd.dwDrawStage == CDDS_PREPAINT)
            return CDRF_NOTIFYITEMDRAW;
        if (cd.dwDrawStage != CDDS_ITEMPREPAINT)
            return CDRF_DODEFAULT;
        HDC dc = cd.hdc;
        bool disabled = !IsWindowEnabled(slider);
        RECT thumb{};
        SendMessageW(slider, TBM_GETTHUMBRECT, 0, LPARAM(&thumb));
        if (cd.dwItemSpec == TBCD_CHANNEL)
        {
            RECT c = cd.rc;
            int mid = (c.top + c.bottom) / 2;
            RECT track{ c.left, mid - 2, c.right, mid + 2 };
            FillRect(dc, &track, Brush(kEdge));
            RECT done{ c.left, mid - 2, (thumb.left + thumb.right) / 2, mid + 2 };
            if (!disabled && done.right > done.left)
                FillGradient(dc, done, kGlaiveDeep, kGlaive);
            return CDRF_SKIPDEFAULT;
        }
        if (cd.dwItemSpec == TBCD_THUMB)
        {
            RECT t = cd.rc;
            bool hot = cd.uItemState & (CDIS_HOT | CDIS_SELECTED);
            int w = t.right - t.left, h = t.bottom - t.top;
            int size = std::min(w, h) - 2;
            int cx = (t.left + t.right) / 2, cy = (t.top + t.bottom) / 2;
            RECT k{ cx - size / 2, cy - size / 2, cx - size / 2 + size, cy - size / 2 + size };
            HBRUSH fill = Brush(disabled ? kEdge : hot ? kGlaiveHot : kGlaive);
            HPEN pen = CreatePen(PS_SOLID, 1, disabled ? kEdge : RGB(200, 220, 255));
            HGDIOBJ oldBrush = SelectObject(dc, fill), oldPen = SelectObject(dc, pen);
            Ellipse(dc, k.left, k.top, k.right, k.bottom);
            SelectObject(dc, oldBrush);
            SelectObject(dc, oldPen);
            DeleteObject(pen);
            return CDRF_SKIPDEFAULT;
        }
        return CDRF_SKIPDEFAULT;   // no tick marks
    }

    // WM_NOTIFY: buttons, checkboxes and sliders drawn in the theme.
    inline bool Notify(LPARAM lp, LRESULT& out)
    {
        auto* hdr = reinterpret_cast<NMHDR*>(lp);
        if (!hdr || hdr->code != NM_CUSTOMDRAW)
            return false;
        wchar_t cls[64] = {};
        GetClassNameW(hdr->hwndFrom, cls, 64);
        auto& cd = *reinterpret_cast<NMCUSTOMDRAW*>(lp);
        if (!_wcsicmp(cls, TRACKBAR_CLASSW))
        {
            out = DrawSlider(cd);
            return true;
        }
        if (_wcsicmp(cls, L"Button"))
            return false;
        if (cd.dwDrawStage != CDDS_PREPAINT)
        {
            out = CDRF_DODEFAULT;
            return true;
        }
        LONG type = GetWindowLongW(hdr->hwndFrom, GWL_STYLE) & BS_TYPEMASK;
        if (type == BS_PUSHBUTTON || type == BS_DEFPUSHBUTTON)
            DrawPushButton(cd, hdr->hwndFrom);
        else if (type == BS_CHECKBOX || type == BS_AUTOCHECKBOX)
            DrawCheckBox(cd, hdr->hwndFrom);
        else if (type == BS_RADIOBUTTON || type == BS_AUTORADIOBUTTON)
            DrawCheckBox(cd, hdr->hwndFrom, true);
        else
            return false;
        out = CDRF_SKIPDEFAULT;
        return true;
    }


    // ---- Banner: the key art, with the title and a glaive-blue edge ----
    // Draws over a banner bitmap (w x h device pixels): a soft dark fade at the
    // top right, "DARK SECTOR" / "RECOMPILED  vX.Y.Z" there, and a blue rule
    // along the bottom that is brightest under the glaive.
    inline void DecorateBanner(HBITMAP banner, int w, int h, const wchar_t* version)
    {
        HDC screen = GetDC(nullptr);
        HDC dc = CreateCompatibleDC(screen);
        ReleaseDC(nullptr, screen);
        HGDIOBJ oldBmp = SelectObject(dc, banner);
        DIBSECTION ds{};
        if (GetObjectW(banner, sizeof(ds), &ds) == sizeof(ds) && ds.dsBm.bmBits && ds.dsBm.bmBitsPixel == 32)
        {
            // Darken toward the top right, so the title reads on any art.
            auto* px = static_cast<uint8_t*>(ds.dsBm.bmBits);
            int stride = ds.dsBm.bmWidthBytes;
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++)
                {
                    double dx = double(x - w) / (w * 0.55), dy = double(y) / (h * 0.62);
                    double d = dx * dx + dy * dy;
                    double k = d >= 1 ? 1.0 : 0.38 + 0.62 * d;
                    uint8_t* p = px + size_t(y) * stride + size_t(x) * 4;
                    p[0] = uint8_t(p[0] * k);
                    p[1] = uint8_t(p[1] * k);
                    p[2] = uint8_t(p[2] * k);
                }
        }
        SetBkMode(dc, TRANSPARENT);
        auto font = [&](int px, int weight, const wchar_t* face) {
            return CreateFontW(-px, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                               CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, face);
        };
        // Title, right-aligned at the top: bold condensed capitals with a shadow.
        int pad = h / 12;
        HFONT titleFont = font(h * 17 / 100, FW_BOLD, L"Bahnschrift SemiBold Condensed");
        HFONT subFont = font(h * 8 / 100, FW_SEMIBOLD, L"Bahnschrift");
        HGDIOBJ oldFont = SelectObject(dc, titleFont);
        RECT t{ 0, pad, w - pad, pad + h * 2 / 10 };
        auto text = [&](const wchar_t* s, RECT r, COLORREF c) {
            RECT sh = r;
            OffsetRect(&sh, 0, std::max(1, h / 110));
            SetTextColor(dc, RGB(0, 0, 0));
            DrawTextW(dc, s, -1, &sh, DT_RIGHT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
            SetTextColor(dc, c);
            DrawTextW(dc, s, -1, &r, DT_RIGHT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
        };
        text(L"DARK SECTOR", t, kText);
        SelectObject(dc, subFont);
        RECT s{ 0, t.bottom, w - pad, t.bottom + h / 8 };
        std::wstring sub = std::wstring(L"R E C O M P I L E D") + (version && *version ? L"   \u00B7   v" + std::wstring(version) : L"");
        text(sub.c_str(), s, kGlaiveHot);
        SelectObject(dc, oldFont);
        DeleteObject(titleFont);
        DeleteObject(subFont);
        // The rule along the bottom: deep blue at the ends, bright under the glaive.
        int rule = std::max(2, h / 75);
        for (int x = 0; x < w; x++)
        {
            double u = (double(x) / w - 0.62) / 0.45;
            double glow = std::exp(-u * u * 2.2);
            COLORREF c = Mix(kGlaiveDeep, kGlaiveHot, glow);
            for (int y = 0; y < rule; y++)
                SetPixelV(dc, x, h - rule + y, y == 0 ? Mix(c, RGB(255, 255, 255), glow * 0.35) : c);
        }
        SelectObject(dc, oldBmp);
        DeleteDC(dc);
    }

    // The window's client area as a PNG (PrintWindow, then WIC).
    inline bool SaveSnapshot(HWND hwnd, const wchar_t* file)
    {
        RECT rc;
        GetClientRect(hwnd, &rc);
        int w = rc.right, h = rc.bottom;
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
        bi.bmiHeader.biWidth = w;
        bi.bmiHeader.biHeight = -h;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        void* bits = nullptr;
        HDC screen = GetDC(hwnd);
        HDC mem = CreateCompatibleDC(screen);
        HBITMAP bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        HGDIOBJ old = SelectObject(mem, bmp);
        bool ok = PrintWindow(hwnd, mem, 1 | 2);   // PW_CLIENTONLY | PW_RENDERFULLCONTENT
        GdiFlush();
        SelectObject(mem, old);
        DeleteDC(mem);
        ReleaseDC(hwnd, screen);
        if (ok && bits)
            for (int i = 0; i < w * h; i++)
                static_cast<uint8_t*>(bits)[i * 4 + 3] = 255;
        IWICImagingFactory* wic = nullptr;
        IWICStream* stream = nullptr;
        IWICBitmapEncoder* encoder = nullptr;
        IWICBitmapFrameEncode* frame = nullptr;
        WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
        ok = ok && SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic))) &&
             SUCCEEDED(wic->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromFilename(file, GENERIC_WRITE)) &&
             SUCCEEDED(wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) &&
             SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache)) &&
             SUCCEEDED(encoder->CreateNewFrame(&frame, nullptr)) && SUCCEEDED(frame->Initialize(nullptr)) &&
             SUCCEEDED(frame->SetSize(w, h)) && SUCCEEDED(frame->SetPixelFormat(&format)) &&
             SUCCEEDED(frame->WritePixels(h, w * 4, w * h * 4, static_cast<BYTE*>(bits))) && SUCCEEDED(frame->Commit()) &&
             SUCCEEDED(encoder->Commit());
        for (IUnknown* u : std::initializer_list<IUnknown*>{ frame, encoder, stream, wic })
            if (u)
                u->Release();
        DeleteObject(bmp);
        return ok;
    }

}

