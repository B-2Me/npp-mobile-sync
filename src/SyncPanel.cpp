#include "SyncPanel.h"
#include "Notepad_plus_msgs.h"
#include "resource.h"
#include <algorithm>
#include <filesystem>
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

void SyncPanel::showReport(const nppis::SyncReport& rep)
{
    if (!_hSelf) return;
    HWND lb = ::GetDlgItem(_hSelf, IDC_LST_ACTIVITY);
    for (const auto& m : rep.messages)
        ::SendMessageW(lb, LB_ADDSTRING, 0, (LPARAM)m.c_str());
    int n = (int)::SendMessageW(lb, LB_GETCOUNT, 0, 0);
    while (n > 200) { ::SendMessageW(lb, LB_DELETESTRING, 0, 0); --n; }
    ::SendMessageW(lb, LB_SETTOPINDEX, (WPARAM)(n > 0 ? n - 1 : 0), 0);
    setStatus(rep.summary());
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
    const int w = rc.right, h = rc.bottom, m = 7;
    if (w < 2 * m + 20 || h < 80) return; // degenerate size during dock transitions

    // top-down flow: status | activity list | "Conflicts:" | conflict list | buttons
    int y = m;
    ::MoveWindow(::GetDlgItem(_hSelf, IDC_LBL_LS), m, y + 1, 56, 10, TRUE);
    ::MoveWindow(::GetDlgItem(_hSelf, IDC_LBL_STATUS), m + 60, y + 1, w - m - 62, 10, TRUE);
    y += 14;

    const int btnH = 16, btnY = h - m - btnH;
    const int lbl2H = 12;
    int conflH = (btnY - y - m - lbl2H - m) * 2 / 5;   // ~40% of the free space
    if (conflH < 40) conflH = 40;
    const int conflLblY = btnY - m - conflH - lbl2H;
    const int actH = conflLblY - m - y;                 // activity gets the rest
    if (actH < 30) return;                              // too small to lay out sanely

    ::MoveWindow(::GetDlgItem(_hSelf, IDC_LST_ACTIVITY), m, y, w - 2 * m, actH, TRUE);
    ::MoveWindow(::GetDlgItem(_hSelf, IDC_LBL_CONFLICTS), m, conflLblY, 120, lbl2H - 2, TRUE);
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
            break;
        }
        break;
    }
    return FALSE;
}
