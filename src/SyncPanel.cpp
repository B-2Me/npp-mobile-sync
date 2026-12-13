#include "SyncPanel.h"
#include "Notepad_plus_msgs.h"
#include "resource.h"
#include "sync/Util.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <vector>

namespace fs = std::filesystem;

void SyncPanel::init(HINSTANCE hInst, HWND nppHandle)
{
    _hInst = hInst;
    _hNpp = nppHandle;
}

HWND SyncPanel::create()
{
    _hSelf = ::CreateDialogParamW(_hInst, MAKEINTRESOURCEW(IDD_SYNCPANEL),
        _hNpp, dlgProc, reinterpret_cast<LPARAM>(this));
    return _hSelf;
}

void SyncPanel::destroy()
{
    if (_hSelf) ::DestroyWindow(_hSelf);
    _hSelf = nullptr;
}

void SyncPanel::display(bool show)
{
    if (!_hSelf) return;
    ::SendMessageW(_hNpp, show ? NPPM_DMMSHOW : NPPM_DMMHIDE, 0, (LPARAM)_hSelf);
    if (show) refreshConflicts();
}

void SyncPanel::toggle()
{
    display(!_visible);
}

void SyncPanel::setStatus(const std::wstring& s)
{
    if (_hSelf)
        ::SetDlgItemTextW(_hSelf, IDC_LBL_STATUS, s.c_str());
}

void SyncPanel::addActivity(const std::wstring& ts, const std::wstring& msg)
{
    HWND lb = ::GetDlgItem(_hSelf, IDC_LST_ACTIVITY);
    int i = (int)::SendMessageW(lb, LB_ADDSTRING, 0, (LPARAM)msg.c_str());
    if (i >= 0)
        ::SendMessageW(lb, LB_SETITEMDATA, i, (LPARAM)new std::wstring(ts));
}

void SyncPanel::showReport(const nppis::SyncReport& rep)
{
    if (!_hSelf) return;
    HWND lb = ::GetDlgItem(_hSelf, IDC_LST_ACTIVITY);
    const std::wstring ts = nppis::timestampNow(); // YYYYMMDD-HHMMSS
    const std::wstring stamp = ts.substr(0, 4) + L"-" + ts.substr(4, 2) + L"-" +
        ts.substr(6, 2) + L" " + ts.substr(9, 2) + L":" + ts.substr(11, 2) +
        L":" + ts.substr(13, 2);
    for (const auto& m : rep.messages)
        addActivity(stamp, m);
    int n = (int)::SendMessageW(lb, LB_GETCOUNT, 0, 0);
    while (n > 200) {
        delete (std::wstring*)::SendMessageW(lb, LB_GETITEMDATA, 0, 0);
        ::SendMessageW(lb, LB_DELETESTRING, 0, 0);
        --n;
    }
    ::SendMessageW(lb, LB_SETTOPINDEX, (WPARAM)(n > 0 ? n - 1 : 0), 0);
    _lastSummary = rep.summary();
    setStatus(_lastSummary);
    refreshConflicts();
}

void SyncPanel::refreshConflicts()
{
    if (!_hSelf || _localDir.empty()) return;
    HWND lb = ::GetDlgItem(_hSelf, IDC_LST_CONFLICTS);
    ::SendMessageW(lb, LB_RESETCONTENT, 0, 0);
    fs::path cdir = fs::path(_localDir) / L".conflicts";
    std::error_code ec;
    std::vector<fs::directory_entry> items;
    for (auto& e : fs::directory_iterator(cdir, ec))
        if (e.is_regular_file(ec)) items.push_back(e);
    std::sort(items.begin(), items.end(),
        [](auto& a, auto& b) { return a.last_write_time() > b.last_write_time(); });
    for (auto& e : items)
        ::SendMessageW(lb, LB_ADDSTRING, 0,
            (LPARAM)e.path().filename().wstring().c_str());
    ::SetDlgItemTextW(_hSelf, IDC_LBL_CONFLICTS,
        (L"Conflicts (" + std::to_wstring(items.size()) + L"):").c_str());
}

void SyncPanel::openSelectedConflict()
{
    HWND lb = ::GetDlgItem(_hSelf, IDC_LST_CONFLICTS);
    int sel = (int)::SendMessageW(lb, LB_GETCURSEL, 0, 0);
    if (sel < 0) return;
    wchar_t name[512] = {0};
    ::SendMessageW(lb, LB_GETTEXT, sel, (LPARAM)name);
    if (name[0] && onOpenConflict)
        onOpenConflict((fs::path(_localDir) / L".conflicts" / name).wstring());
}

void SyncPanel::seedFromLog()
{
    if (!_hSelf || _logFile.empty()) return;
    std::error_code ec;
    auto sz = fs::file_size(_logFile, ec);
    if (ec || sz == 0) return;

    std::ifstream f(_logFile, std::ios::binary);
    if (!f) return;
    const std::streamoff tail = 256 * 1024;
    if ((std::streamoff)sz > tail) f.seekg((std::streamoff)sz - tail);
    std::string buf((size_t)std::min<std::streamoff>((std::streamoff)sz, tail), '\0');
    f.read(buf.data(), (std::streamsize)buf.size());
    buf.resize((size_t)f.gcount());

    // log lines are "YYYY-MM-DD HH:MM:SS  <msg>"; sync-report messages are
    // logged indented ("   msg"), each pass headed by "sync (<reason>) ..."
    HWND lb = ::GetDlgItem(_hSelf, IDC_LST_ACTIVITY);
    std::wstring lastSummary;
    int added = 0;
    size_t pos = buf.find('\n');
    if (pos == std::string::npos) pos = 0; else ++pos; // drop partial first line
    for (; pos < buf.size();) {
        size_t end = buf.find('\n', pos);
        std::string line = buf.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
        pos = end == std::string::npos ? buf.size() : end + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.size() <= 21 || line[4] != '-' || line[13] != ':') continue;
        std::string msg = line.substr(21);
        if (msg.rfind("   ", 0) == 0) {
            std::wstring w = nppis::u82w(msg);
            while (!w.empty() && iswspace(w.front())) w.erase(w.begin());
            addActivity(nppis::u82w(line.substr(0, 19)), w);
            ++added;
        } else if (msg.rfind("sync (", 0) == 0) {
            lastSummary = nppis::u82w(msg.substr(5));
            while (!lastSummary.empty() && iswspace(lastSummary.front()))
                lastSummary.erase(lastSummary.begin());
        }
        if (added > 200) break;
    }
    int n = (int)::SendMessageW(lb, LB_GETCOUNT, 0, 0);
    ::SendMessageW(lb, LB_SETTOPINDEX, (WPARAM)(n > 0 ? n - 1 : 0), 0);
    if (!lastSummary.empty()) { _lastSummary = lastSummary; setStatus(lastSummary); }
}

void SyncPanel::showActivitySel()
{
    HWND lb = ::GetDlgItem(_hSelf, IDC_LST_ACTIVITY);
    int sel = (int)::SendMessageW(lb, LB_GETCURSEL, 0, 0);
    if (sel < 0) { if (!_lastSummary.empty()) setStatus(_lastSummary); return; }
    wchar_t text[1024] = {0};
    ::SendMessageW(lb, LB_GETTEXT, sel, (LPARAM)text);
    auto* ts = (std::wstring*)::SendMessageW(lb, LB_GETITEMDATA, sel, 0);
    setStatus(ts ? *ts + L"  " + text : std::wstring(text));
}

void SyncPanel::openSelectedActivity()
{
    HWND lb = ::GetDlgItem(_hSelf, IDC_LST_ACTIVITY);
    int sel = (int)::SendMessageW(lb, LB_GETCURSEL, 0, 0);
    if (sel < 0) return;
    wchar_t text[1024] = {0};
    ::SendMessageW(lb, LB_GETTEXT, sel, (LPARAM)text);
    // activity lines are "<action> : <relpath>" — take after the last ": "
    std::wstring s = text;
    size_t sep = s.rfind(L": ");
    if (sep == std::wstring::npos) return;
    fs::path p = fs::path(_localDir) / s.substr(sep + 2);
    std::error_code ec;
    if (fs::exists(p, ec)) {
        if (onOpenConflict) onOpenConflict(p.wstring());
    } else {
        setStatus(L"not in local_dir: " + s.substr(sep + 2));
    }
}

void SyncPanel::layout()
{
    if (!_hSelf) return;
    RECT rc; ::GetClientRect(_hSelf, &rc);
    const int w = rc.right, h = rc.bottom;

    // measure in the control's own font so the layout scales with DPI —
    // hardcoded pixel rows clip the caption above 96 DPI
    HWND lbl = ::GetDlgItem(_hSelf, IDC_LBL_LS);
    HDC dc = ::GetDC(lbl);
    HFONT f = (HFONT)::SendMessageW(lbl, WM_GETFONT, 0, 0);
    HGDIOBJ oldF = f ? ::SelectObject(dc, f) : nullptr;
    SIZE sz{};
    ::GetTextExtentPoint32W(dc, L"Last sync:", 10, &sz);
    if (oldF) ::SelectObject(dc, oldF);
    ::ReleaseDC(lbl, dc);

    const int lineH = sz.cy > 0 ? sz.cy : 12;
    const int m = lineH / 2 + 2;
    if (w < 2 * m + 20 || h < 4 * lineH + 40) return; // degenerate dock size

    // top-down flow: status | activity list | "Conflicts:" | conflict list | buttons
    int y = m;
    const int lblW = sz.cx + 4;
    const int statX = m + lblW + 4;
    // too narrow for caption + status -> drop the caption, full-width status
    const bool narrow = w < statX + 12 * lineH;
    ::ShowWindow(lbl, narrow ? SW_HIDE : SW_SHOW);
    const int sx = narrow ? m : statX;
    if (!narrow) ::MoveWindow(lbl, m, y, lblW, lineH, TRUE);
    ::MoveWindow(::GetDlgItem(_hSelf, IDC_LBL_STATUS),
        sx, y, w - sx - m, lineH, TRUE);
    y += lineH + m / 2 + 2;

    const int btnH = lineH + 6, btnY = h - m - btnH;
    const int lbl2H = lineH + 4;
    int conflH = (btnY - y - m - lbl2H - m) * 2 / 5;   // ~40% of the free space
    if (conflH < 3 * lineH) conflH = 3 * lineH;
    const int conflLblY = btnY - m - conflH - lbl2H;
    const int actH = conflLblY - m - y;                 // activity gets the rest
    if (actH < 2 * lineH) return;                       // too small to lay out sanely

    ::MoveWindow(::GetDlgItem(_hSelf, IDC_LST_ACTIVITY), m, y, w - 2 * m, actH, TRUE);
    ::MoveWindow(::GetDlgItem(_hSelf, IDC_LBL_CONFLICTS), m, conflLblY, w - 2 * m, lineH, TRUE);
    ::MoveWindow(::GetDlgItem(_hSelf, IDC_LST_CONFLICTS), m, conflLblY + lbl2H, w - 2 * m, conflH, TRUE);

    const int bw = (w - 2 * m - 12) / 3;
    ::MoveWindow(::GetDlgItem(_hSelf, IDC_BTN_SYNC), m, btnY, bw, btnH, TRUE);
    ::MoveWindow(::GetDlgItem(_hSelf, IDC_BTN_OPEN), m + bw + 6, btnY, bw, btnH, TRUE);
    ::MoveWindow(::GetDlgItem(_hSelf, IDC_BTN_REFRESH), m + 2 * (bw + 6), btnY, w - m - (m + 2 * (bw + 6)), btnH, TRUE);
}

INT_PTR CALLBACK SyncPanel::dlgProc(HWND hDlg, UINT msg, WPARAM wp, LPARAM lp)
{
    SyncPanel* self = msg == WM_INITDIALOG
        ? reinterpret_cast<SyncPanel*>(lp)
        : reinterpret_cast<SyncPanel*>(::GetWindowLongPtrW(hDlg, GWLP_USERDATA));
    if (!self) return FALSE;
    if (msg == WM_INITDIALOG) ::SetWindowLongPtrW(hDlg, GWLP_USERDATA, lp);

    switch (msg) {
    case WM_INITDIALOG:
        self->_hSelf = hDlg;
        self->seedFromLog();
        return TRUE;
    case WM_SIZE:
        self->layout();
        return TRUE;
    case WM_SHOWWINDOW:
        self->_visible = wp != 0;
        if (self->onVisibilityChange) self->onVisibilityChange(self->_visible);
        if (wp) self->refreshConflicts();
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_BTN_SYNC:
            if (self->onSyncNow) self->onSyncNow();
            return TRUE;
        case IDC_BTN_OPEN:
            self->openSelectedConflict();
            return TRUE;
        case IDC_BTN_REFRESH:
            self->refreshConflicts();
            return TRUE;
        case IDC_LST_CONFLICTS:
            if (HIWORD(wp) == LBN_DBLCLK) { self->openSelectedConflict(); return TRUE; }
            break;
        case IDC_LST_ACTIVITY:
            if (HIWORD(wp) == LBN_DBLCLK) { self->openSelectedActivity(); return TRUE; }
            if (HIWORD(wp) == LBN_SELCHANGE) { self->showActivitySel(); return TRUE; }
            if (HIWORD(wp) == LBN_SELCANCEL) { self->showActivitySel(); return TRUE; }
            break;
        }
        break;
    case WM_DESTROY: {
        HWND lb = ::GetDlgItem(hDlg, IDC_LST_ACTIVITY);
        int n = (int)::SendMessageW(lb, LB_GETCOUNT, 0, 0);
        for (int i = 0; i < n; ++i)
            delete (std::wstring*)::SendMessageW(lb, LB_GETITEMDATA, i, 0);
        return TRUE;
    }
    }
    return FALSE;
}
