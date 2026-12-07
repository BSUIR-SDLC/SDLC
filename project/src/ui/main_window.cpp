#include "ui/main_window.h"
#include "core/report_exporter.h"

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <sstream>
#include <string>

namespace parkuchet {

namespace {

constexpr int IDC_EDIT_PLATE = 101;
constexpr int IDC_EDIT_BRAND = 102;
constexpr int IDC_BTN_ENTRY = 103;
constexpr int IDC_EDIT_FILTER = 104;
constexpr int IDC_BTN_RESET = 105;
constexpr int IDC_LIST_ACTIVE = 106;
constexpr int IDC_BTN_EXIT = 107;
constexpr int IDC_BTN_HISTORY = 108;

std::wstring utf8ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

std::string wideToUtf8(const std::wstring& w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

std::string getWindowTextUtf8(HWND hwnd) {
    int len = GetWindowTextLengthW(hwnd);
    if (len <= 0) return "";
    std::wstring buf(static_cast<size_t>(len) + 1, L'\0');
    GetWindowTextW(hwnd, buf.data(), len + 1);
    buf.resize(static_cast<size_t>(len));
    return wideToUtf8(buf);
}

} // namespace

MainWindow::MainWindow(ParkingService& service, IClock& clock)
    : service_(service), clock_(clock) {}

int MainWindow::run(void* hinstance, int show_command) {
    HINSTANCE inst = static_cast<HINSTANCE>(hinstance);

    INITCOMMONCONTROLSEX icc{};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    WNDCLASSW wc{};
    wc.lpfnWndProc = reinterpret_cast<WNDPROC>(&MainWindow::wndProc);
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = L"ParkUchetMainWindow";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0, wc.lpszClassName,
        L"ПаркУчёт 1.0 — Система учёта автомобилей на автостоянке",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1024, 680,
        nullptr, nullptr, inst, this);
    if (!hwnd) return 1;

    ShowWindow(hwnd, show_command);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

long long __stdcall MainWindow::wndProc(void* hwnd_ptr, unsigned int msg,
                                        unsigned long long wparam, long long lparam) {
    HWND hwnd = static_cast<HWND>(hwnd_ptr);
    MainWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lparam);
        self = static_cast<MainWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    } else {
        self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    if (self) {
        return self->handleMessage(hwnd, msg, wparam, lparam);
    }
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

long long MainWindow::handleMessage(void* hwnd_ptr, unsigned int msg,
                                    unsigned long long wparam, long long lparam) {
    HWND hwnd = static_cast<HWND>(hwnd_ptr);
    switch (msg) {
        case WM_CREATE:
            hwnd_ = hwnd;
            createControls(hwnd);
            refreshView();
            return 0;
        case WM_COMMAND: {
            const int id = LOWORD(wparam);
            const int code = HIWORD(wparam);
            if (id == IDC_BTN_ENTRY && code == BN_CLICKED) {
                onRegisterEntry();
                return 0;
            }
            if (id == IDC_BTN_EXIT && code == BN_CLICKED) {
                onProcessExit();
                return 0;
            }
            if (id == IDC_BTN_HISTORY && code == BN_CLICKED) {
                onShowHistory();
                return 0;
            }
            if (id == IDC_BTN_RESET && code == BN_CLICKED) {
                onResetFilter();
                return 0;
            }
            if (id == IDC_EDIT_FILTER && code == EN_CHANGE) {
                refreshView();
                return 0;
            }
            break;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            break;
    }
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

void MainWindow::createControls(void* hwnd_ptr) {
    HWND hwnd = static_cast<HWND>(hwnd_ptr);
    HFONT font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));

    auto makeCtrl = [&](const wchar_t* cls, const wchar_t* text, DWORD style,
                        int x, int y, int w, int h, int id) -> HWND {
        HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style,
                                 x, y, w, h, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                 nullptr, nullptr);
        SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        return c;
    };

    lbl_stats_ = makeCtrl(L"STATIC", L"Вместимость: 50 | Занято: 0 | Свободно: 50", 0, 16, 14, 960, 22, 0);
    lbl_shift_ = makeCtrl(L"STATIC", L"Смена: выездов 0 | выручка 0,00 BYN", 0, 16, 40, 960, 22, 0);

    makeCtrl(L"STATIC", L"Госномер:", 0, 16, 74, 72, 22, 0);
    edit_plate_ = makeCtrl(L"EDIT", L"", WS_BORDER | ES_AUTOHSCROLL, 92, 70, 160, 24, IDC_EDIT_PLATE);

    makeCtrl(L"STATIC", L"Марка:", 0, 268, 74, 54, 22, 0);
    edit_brand_ = makeCtrl(L"EDIT", L"", WS_BORDER | ES_AUTOHSCROLL, 326, 70, 220, 24, IDC_EDIT_BRAND);

    makeCtrl(L"BUTTON", L"Зарегистрировать въезд", BS_PUSHBUTTON, 562, 68, 200, 28, IDC_BTN_ENTRY);

    makeCtrl(L"STATIC", L"Фильтр номера:", 0, 16, 112, 100, 22, 0);
    edit_filter_ = makeCtrl(L"EDIT", L"", WS_BORDER | ES_AUTOHSCROLL, 120, 108, 200, 24, IDC_EDIT_FILTER);
    makeCtrl(L"BUTTON", L"Сбросить", BS_PUSHBUTTON, 330, 106, 100, 28, IDC_BTN_RESET);

    HWND lv = CreateWindowExW(
        WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        16, 146, 974, 420, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LIST_ACTIVE)),
        nullptr, nullptr);
    ListView_SetExtendedListViewStyle(lv, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    list_active_ = lv;

    auto addCol = [&](int idx, const wchar_t* title, int width) {
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        col.pszText = const_cast<wchar_t*>(title);
        col.cx = width;
        col.iSubItem = idx;
        ListView_InsertColumn(lv, idx, &col);
    };
    addCol(0, L"ID", 60);
    addCol(1, L"Госномер", 150);
    addCol(2, L"Марка", 220);
    addCol(3, L"Время въезда", 170);
    addCol(4, L"Длительность (мин)", 140);
    addCol(5, L"Тариф (дн/ноч/сут)", 210);

    makeCtrl(L"BUTTON", L"Оформить выезд", BS_PUSHBUTTON, 16, 582, 180, 32, IDC_BTN_EXIT);
    makeCtrl(L"BUTTON", L"История и сменный отчёт", BS_PUSHBUTTON, 212, 582, 220, 32, IDC_BTN_HISTORY);
}

void MainWindow::refreshView() {
    const ShiftSummary sum = service_.getShiftSummary();
    std::ostringstream s1;
    s1 << "Вместимость: " << sum.capacity
       << "  |  Занято: " << sum.active_count
       << "  |  Свободно: " << sum.free_spots;
    SetWindowTextW(static_cast<HWND>(lbl_stats_), utf8ToWide(s1.str()).c_str());

    std::ostringstream s2;
    s2 << "Текущая смена: выездов — " << sum.exits_count
       << "  |  выручка — " << formatKopeksByn(sum.revenue_kop) << " BYN"
       << "  |  средняя длительность — " << sum.avg_duration_min << " мин";
    SetWindowTextW(static_cast<HWND>(lbl_shift_), utf8ToWide(s2.str()).c_str());

    const std::string query = getWindowTextUtf8(static_cast<HWND>(edit_filter_));
    displayed_ = service_.filterActive(query);

    HWND lv = static_cast<HWND>(list_active_);
    ListView_DeleteAllItems(lv);
    const int64_t now = clock_.nowMinutes();

    for (size_t i = 0; i < displayed_.size(); ++i) {
        const auto& s = displayed_[i];
        std::wstring id_w = std::to_wstring(s.id);
        LVITEMW item{};
        item.mask = LVIF_TEXT;
        item.iItem = static_cast<int>(i);
        item.pszText = id_w.data();
        ListView_InsertItem(lv, &item);

        std::wstring plate_w = utf8ToWide(s.plate);
        std::wstring brand_w = utf8ToWide(s.brand);
        std::wstring entry_w = utf8ToWide(formatIsoMinutes(s.entry_min));
        int64_t dur = now >= s.entry_min ? (now - s.entry_min) : 0;
        std::wstring dur_w = std::to_wstring(dur);
        std::string t_str = formatKopeksByn(s.tariff.day_rate_kop) + "/" +
                            formatKopeksByn(s.tariff.night_rate_kop) + "/" +
                            formatKopeksByn(s.tariff.daily_cap_kop);
        std::wstring tariff_w = utf8ToWide(t_str);

        ListView_SetItemText(lv, static_cast<int>(i), 1, plate_w.data());
        ListView_SetItemText(lv, static_cast<int>(i), 2, brand_w.data());
        ListView_SetItemText(lv, static_cast<int>(i), 3, entry_w.data());
        ListView_SetItemText(lv, static_cast<int>(i), 4, dur_w.data());
        ListView_SetItemText(lv, static_cast<int>(i), 5, tariff_w.data());
    }
}

void MainWindow::onRegisterEntry() {
    const std::string plate = getWindowTextUtf8(static_cast<HWND>(edit_plate_));
    const std::string brand = getWindowTextUtf8(static_cast<HWND>(edit_brand_));
    const int64_t now = clock_.nowMinutes();

    auto res = service_.registerEntry(plate, brand, now);
    if (!res.ok()) {
        // REQ-INT-002: понятное сообщение без очистки введённых полей
        MessageBoxW(static_cast<HWND>(hwnd_), utf8ToWide(res.message).c_str(),
                    L"Ошибка регистрации въезда", MB_OK | MB_ICONWARNING);
        return;
    }

    SetWindowTextW(static_cast<HWND>(edit_plate_), L"");
    SetWindowTextW(static_cast<HWND>(edit_brand_), L"");
    refreshView();
}

void MainWindow::onProcessExit() {
    HWND lv = static_cast<HWND>(list_active_);
    int idx = ListView_GetNextItem(lv, -1, LVNI_SELECTED);
    if (idx < 0 || static_cast<size_t>(idx) >= displayed_.size()) {
        MessageBoxW(static_cast<HWND>(hwnd_), L"Выберите автомобиль в списке активных сессий.",
                    L"Оформление выезда", MB_OK | MB_ICONINFORMATION);
        return;
    }

    const uint64_t sid = displayed_[static_cast<size_t>(idx)].id;
    const int64_t now = clock_.nowMinutes();
    auto preview = service_.previewExit(sid, now);
    if (!preview.ok()) {
        MessageBoxW(static_cast<HWND>(hwnd_), utf8ToWide(preview.message).c_str(),
                    L"Ошибка расчёта", MB_OK | MB_ICONWARNING);
        return;
    }

    std::ostringstream oss;
    oss << "Госномер: " << preview.value.session.plate << "\n"
        << "Марка: " << preview.value.session.brand << "\n"
        << "Въезд: " << formatIsoMinutes(preview.value.session.entry_min) << "\n"
        << "Выезд: " << formatIsoMinutes(preview.value.exit_min) << "\n"
        << "Длительность: " << preview.value.fee.duration_min << " мин "
        << "(дн. ч: " << preview.value.fee.day_hours
        << ", ноч. ч: " << preview.value.fee.night_hours << ")\n"
        << "Итого к оплате: " << formatKopeksByn(preview.value.fee.fee_kop) << " BYN\n\n"
        << "Подтвердить оплату и завершить сессию?";

    int ans = MessageBoxW(static_cast<HWND>(hwnd_), utf8ToWide(oss.str()).c_str(),
                          L"Подтверждение оплаты и выезда", MB_YESNO | MB_ICONQUESTION);
    if (ans != IDYES) return;

    auto done = service_.completeExit(sid, now);
    if (!done.ok()) {
        MessageBoxW(static_cast<HWND>(hwnd_), utf8ToWide(done.message).c_str(),
                    L"Ошибка сохранения выезда", MB_OK | MB_ICONERROR);
        return;
    }
    refreshView();
}

void MainWindow::onShowHistory() {
    const ShiftSummary sum = service_.getShiftSummary();
    std::string report = ReportExporter::formatShiftReport(sum, "Текущие сутки");
    MessageBoxW(static_cast<HWND>(hwnd_), utf8ToWide(report).c_str(),
                L"Сменный отчёт и итоги истории", MB_OK | MB_ICONINFORMATION);
}

void MainWindow::onResetFilter() {
    SetWindowTextW(static_cast<HWND>(edit_filter_), L"");
    refreshView();
}

} // namespace parkuchet
