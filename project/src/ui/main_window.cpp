#include "ui/main_window.h"
#include "ui/exit_dialog.h"
#include "ui/history_window.h"
#include "ui/settings_dialog.h"
#include "ui/ui_utils.h"

#include <windows.h>
#include <commctrl.h>
#include <sstream>
#include <string>

namespace parkuchet {

namespace {

constexpr int IDC_EDIT_PLATE = 101;
constexpr int IDC_EDIT_BRAND = 102;
constexpr int IDC_EDIT_ENTRY_TIME = 103;
constexpr int IDC_BTN_ENTRY = 104;
constexpr int IDC_EDIT_FILTER = 105;
constexpr int IDC_BTN_RESET = 106;
constexpr int IDC_LIST_ACTIVE = 107;
constexpr int IDC_BTN_EXIT = 108;
constexpr int IDC_BTN_HISTORY = 109;
constexpr int IDC_BTN_SETTINGS = 110;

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
        CW_USEDEFAULT, CW_USEDEFAULT, 1080, 680,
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
            if (id == IDC_BTN_SETTINGS && code == BN_CLICKED) {
                onShowSettings();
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

    lbl_stats_ = ui::makeControl(hwnd, L"STATIC", L"Вместимость: 50 | Занято: 0 | Свободно: 50", 0, 16, 14, 1020, 22, 0);
    lbl_shift_ = ui::makeControl(hwnd, L"STATIC", L"Смена: выездов 0 | выручка 0,00 BYN", 0, 16, 40, 1020, 22, 0);

    ui::makeControl(hwnd, L"STATIC", L"Госномер:", 0, 16, 74, 70, 22, 0);
    edit_plate_ = ui::makeControl(hwnd, L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 88, 70, 145, 24, IDC_EDIT_PLATE);

    ui::makeControl(hwnd, L"STATIC", L"Марка:", 0, 245, 74, 48, 22, 0);
    edit_brand_ = ui::makeControl(hwnd, L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 296, 70, 195, 24, IDC_EDIT_BRAND);

    ui::makeControl(hwnd, L"STATIC", L"Время въезда:", 0, 504, 74, 92, 22, 0);
    std::wstring init_entry = ui::utf8ToWide(formatIsoMinutes(clock_.nowMinutes()));
    edit_entry_time_ = ui::makeControl(hwnd, L"EDIT", init_entry.c_str(),
                                       WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 600, 70, 140, 24, IDC_EDIT_ENTRY_TIME);

    ui::makeControl(hwnd, L"BUTTON", L"Зарегистрировать въезд", BS_PUSHBUTTON | WS_TABSTOP,
                    754, 68, 200, 28, IDC_BTN_ENTRY);

    ui::makeControl(hwnd, L"STATIC", L"Фильтр номера:", 0, 16, 112, 100, 22, 0);
    edit_filter_ = ui::makeControl(hwnd, L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 120, 108, 200, 24, IDC_EDIT_FILTER);
    ui::makeControl(hwnd, L"BUTTON", L"Сбросить", BS_PUSHBUTTON | WS_TABSTOP, 330, 106, 100, 28, IDC_BTN_RESET);

    HWND lv = CreateWindowExW(
        WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        16, 146, 1030, 420, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LIST_ACTIVE)),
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
    addCol(2, L"Марка", 240);
    addCol(3, L"Время въезда", 170);
    addCol(4, L"Длительность (мин)", 150);
    addCol(5, L"Тариф (дн/ноч/сут)", 230);

    ui::makeControl(hwnd, L"BUTTON", L"Оформить выезд", BS_PUSHBUTTON | WS_TABSTOP,
                    16, 582, 180, 32, IDC_BTN_EXIT);
    ui::makeControl(hwnd, L"BUTTON", L"История и отчёт", BS_PUSHBUTTON | WS_TABSTOP,
                    212, 582, 190, 32, IDC_BTN_HISTORY);
    ui::makeControl(hwnd, L"BUTTON", L"Настройки тарифа и мест", BS_PUSHBUTTON | WS_TABSTOP,
                    418, 582, 210, 32, IDC_BTN_SETTINGS);
}

void MainWindow::refreshView() {
    const ShiftSummary sum = service_.getShiftSummary();
    std::ostringstream s1;
    s1 << "Вместимость: " << sum.capacity
       << "  |  Занято: " << sum.active_count
       << "  |  Свободно: " << sum.free_spots;
    SetWindowTextW(static_cast<HWND>(lbl_stats_), ui::utf8ToWide(s1.str()).c_str());

    std::ostringstream s2;
    s2 << "Текущая смена: выездов — " << sum.exits_count
       << "  |  выручка — " << formatKopeksByn(sum.revenue_kop) << " BYN"
       << "  |  средняя длительность — " << sum.avg_duration_min << " мин";
    SetWindowTextW(static_cast<HWND>(lbl_shift_), ui::utf8ToWide(s2.str()).c_str());

    const std::string query = ui::getWindowTextUtf8(static_cast<HWND>(edit_filter_));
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

        std::wstring plate_w = ui::utf8ToWide(s.plate);
        std::wstring brand_w = ui::utf8ToWide(s.brand);
        std::wstring entry_w = ui::utf8ToWide(formatIsoMinutes(s.entry_min));
        int64_t dur = now >= s.entry_min ? (now - s.entry_min) : 0;
        std::wstring dur_w = std::to_wstring(dur);
        std::string t_str = formatKopeksByn(s.tariff.day_rate_kop) + "/" +
                            formatKopeksByn(s.tariff.night_rate_kop) + "/" +
                            formatKopeksByn(s.tariff.daily_cap_kop);
        std::wstring tariff_w = ui::utf8ToWide(t_str);

        ListView_SetItemText(lv, static_cast<int>(i), 1, plate_w.data());
        ListView_SetItemText(lv, static_cast<int>(i), 2, brand_w.data());
        ListView_SetItemText(lv, static_cast<int>(i), 3, entry_w.data());
        ListView_SetItemText(lv, static_cast<int>(i), 4, dur_w.data());
        ListView_SetItemText(lv, static_cast<int>(i), 5, tariff_w.data());
    }
}

void MainWindow::onRegisterEntry() {
    const std::string plate = ui::getWindowTextUtf8(static_cast<HWND>(edit_plate_));
    const std::string brand = ui::getWindowTextUtf8(static_cast<HWND>(edit_brand_));
    const std::string entry_raw = ui::getWindowTextUtf8(static_cast<HWND>(edit_entry_time_));

    int64_t entry_min = clock_.nowMinutes();
    if (!entry_raw.empty() && !parseIsoMinutes(entry_raw, entry_min)) {
        MessageBoxW(static_cast<HWND>(hwnd_),
                    L"Поле «Время въезда»: введите дату и время в формате YYYY-MM-DDTHH:MM.",
                    L"Ошибка регистрации въезда", MB_OK | MB_ICONWARNING);
        return;
    }

    auto res = service_.registerEntry(plate, brand, entry_min);
    if (!res.ok()) {
        // REQ-INT-002: сообщение об ошибке без очистки введённых полей
        MessageBoxW(static_cast<HWND>(hwnd_), ui::utf8ToWide(res.message).c_str(),
                    L"Ошибка регистрации въезда", MB_OK | MB_ICONWARNING);
        return;
    }

    SetWindowTextW(static_cast<HWND>(edit_plate_), L"");
    SetWindowTextW(static_cast<HWND>(edit_brand_), L"");
    SetWindowTextW(static_cast<HWND>(edit_entry_time_),
                   ui::utf8ToWide(formatIsoMinutes(clock_.nowMinutes())).c_str());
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
    ExitDialog dlg(service_, clock_, sid);
    if (dlg.showModal(hwnd_)) {
        refreshView();
    }
}

void MainWindow::onShowHistory() {
    HistoryWindow win(service_, clock_);
    win.showModal(hwnd_);
}

void MainWindow::onShowSettings() {
    SettingsDialog dlg(service_);
    if (dlg.showModal(hwnd_)) {
        refreshView();
    }
}

void MainWindow::onResetFilter() {
    SetWindowTextW(static_cast<HWND>(edit_filter_), L"");
    refreshView();
}

} // namespace parkuchet
