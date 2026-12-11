#include "ui/history_window.h"
#include "core/report_exporter.h"
#include "ui/ui_utils.h"

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <sstream>
#include <string>

namespace parkuchet {

namespace {

constexpr int IDC_HIST_EDIT_FROM = 301;
constexpr int IDC_HIST_EDIT_TO = 302;
constexpr int IDC_HIST_BTN_APPLY = 303;
constexpr int IDC_HIST_LIST = 304;
constexpr int IDC_HIST_BTN_EXPORT = 305;
constexpr int IDC_HIST_BTN_PRINT = 306;
constexpr int IDC_HIST_BTN_CLOSE = 307;

std::wstring formatCellValue(const HistoryRecord& r, int col) {
    switch (col) {
        case 0: return std::to_wstring(r.id);
        case 1: return ui::utf8ToWide(r.plate);
        case 2: return ui::utf8ToWide(r.brand);
        case 3: return ui::utf8ToWide(formatIsoMinutes(r.entry_min));
        case 4: return ui::utf8ToWide(formatIsoMinutes(r.exit_min));
        case 5: return std::to_wstring(r.duration_min);
        case 6: return ui::utf8ToWide(formatKopeksByn(r.fee_kop));
        default: return L"";
    }
}

bool writeAllBytes(const std::wstring& path, const std::string& data) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    BOOL ok = WriteFile(h, data.data(), static_cast<DWORD>(data.size()), &written, nullptr);
    FlushFileBuffers(h);
    CloseHandle(h);
    return ok != FALSE && written == data.size();
}

} // namespace

HistoryWindow::HistoryWindow(ParkingService& service, IClock& clock)
    : service_(service), clock_(clock) {}

void HistoryWindow::showModal(void* owner_ptr) {
    HWND owner = static_cast<HWND>(owner_ptr);
    HINSTANCE inst = owner ? reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(owner, GWLP_HINSTANCE))
                           : GetModuleHandleW(nullptr);

    WNDCLASSW wc{};
    wc.lpfnWndProc = reinterpret_cast<WNDPROC>(&HistoryWindow::wndProc);
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = L"ParkUchetHistoryWindow";
    RegisterClassW(&wc);

    HWND modal = CreateWindowExW(
        WS_EX_DLGMODALFRAME, wc.lpszClassName,
        L"История завершённых стоянок (только чтение, append-only)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        CW_USEDEFAULT, CW_USEDEFAULT, 960, 560,
        owner, nullptr, inst, this);
    if (!modal) return;

    ui::runModalLoop(owner, modal, done_);
}

long long __stdcall HistoryWindow::wndProc(void* hwnd_ptr, unsigned int msg,
                                           unsigned long long wparam, long long lparam) {
    HWND hwnd = static_cast<HWND>(hwnd_ptr);
    HistoryWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lparam);
        self = static_cast<HistoryWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    } else {
        self = reinterpret_cast<HistoryWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    if (self) return self->handleMessage(hwnd, msg, wparam, lparam);
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

long long HistoryWindow::handleMessage(void* hwnd_ptr, unsigned int msg,
                                       unsigned long long wparam, long long lparam) {
    HWND hwnd = static_cast<HWND>(hwnd_ptr);
    switch (msg) {
        case WM_CREATE:
            hwnd_ = hwnd;
            createControls(hwnd);
            applyFilter(false);
            return 0;
        case WM_NOTIFY: {
            auto* hdr = reinterpret_cast<NMHDR*>(lparam);
            if (hdr && hdr->idFrom == IDC_HIST_LIST && hdr->code == LVN_GETDISPINFOW) {
                auto* di = reinterpret_cast<NMLVDISPINFOW*>(lparam);
                if (di->item.mask & LVIF_TEXT) {
                    const size_t row = static_cast<size_t>(di->item.iItem);
                    if (row < filtered_.size()) {
                        std::wstring val = formatCellValue(filtered_[row], di->item.iSubItem);
                        wcsncpy_s(di->item.pszText, static_cast<size_t>(di->item.cchTextMax),
                                  val.c_str(), _TRUNCATE);
                    }
                }
                return 0;
            }
            break;
        }
        case WM_COMMAND: {
            const int id = LOWORD(wparam);
            const int code = HIWORD(wparam);
            if (id == IDC_HIST_BTN_APPLY && code == BN_CLICKED) {
                applyFilter(true);
                return 0;
            }
            if (id == IDC_HIST_BTN_EXPORT && code == BN_CLICKED) {
                onExportCsv();
                return 0;
            }
            if (id == IDC_HIST_BTN_PRINT && code == BN_CLICKED) {
                onPrintShiftReport();
                return 0;
            }
            if (id == IDC_HIST_BTN_CLOSE && code == BN_CLICKED) {
                done_ = true;
                return 0;
            }
            break;
        }
        case WM_CLOSE:
            done_ = true;
            return 0;
        default:
            break;
    }
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

void HistoryWindow::createControls(void* hwnd_ptr) {
    HWND hwnd = static_cast<HWND>(hwnd_ptr);

    int y = 0, mo = 0, d = 0, h = 0, mi = 0;
    splitEpochMinutes(clock_.nowMinutes(), y, mo, d, h, mi);
    std::wstring from_def = ui::utf8ToWide(formatIsoMinutes(makeEpochMinutes(y, mo, d, 0, 0)));
    std::wstring to_def = ui::utf8ToWide(formatIsoMinutes(makeEpochMinutes(y, mo, d, 23, 59)));

    ui::makeControl(hwnd, L"STATIC", L"Период с:", 0, 16, 18, 66, 22, 0);
    edit_from_ = ui::makeControl(hwnd, L"EDIT", from_def.c_str(),
                                 WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 86, 14, 145, 24, IDC_HIST_EDIT_FROM);
    ui::makeControl(hwnd, L"STATIC", L"по:", 0, 244, 18, 24, 22, 0);
    edit_to_ = ui::makeControl(hwnd, L"EDIT", to_def.c_str(),
                               WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 272, 14, 145, 24, IDC_HIST_EDIT_TO);
    ui::makeControl(hwnd, L"BUTTON", L"Применить фильтр", BS_PUSHBUTTON | WS_TABSTOP,
                    430, 12, 145, 28, IDC_HIST_BTN_APPLY);

    // Виртуальный SysListView32 (LVS_OWNERDATA) для мгновенной работы при 10 000 записях (ADR-0004)
    HWND lv = CreateWindowExW(
        WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_OWNERDATA | LVS_SINGLESEL,
        16, 52, 912, 390, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_HIST_LIST)), nullptr, nullptr);
    ListView_SetExtendedListViewStyle(lv, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    list_history_ = lv;

    auto addCol = [&](int idx, const wchar_t* title, int width) {
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        col.pszText = const_cast<wchar_t*>(title);
        col.cx = width;
        col.iSubItem = idx;
        ListView_InsertColumn(lv, idx, &col);
    };
    addCol(0, L"ID", 56);
    addCol(1, L"Госномер", 125);
    addCol(2, L"Марка", 190);
    addCol(3, L"Въезд", 145);
    addCol(4, L"Выезд", 145);
    addCol(5, L"Длит. (мин)", 95);
    addCol(6, L"Сумма (BYN)", 125);

    lbl_summary_ = ui::makeControl(hwnd, L"STATIC", L"", 0, 16, 452, 912, 22, 0);

    ui::makeControl(hwnd, L"BUTTON", L"Экспорт CSV (UTF-8 BOM)", BS_PUSHBUTTON | WS_TABSTOP,
                    16, 480, 200, 30, IDC_HIST_BTN_EXPORT);
    ui::makeControl(hwnd, L"BUTTON", L"Печать сменного отчёта", BS_PUSHBUTTON | WS_TABSTOP,
                    228, 480, 200, 30, IDC_HIST_BTN_PRINT);
    ui::makeControl(hwnd, L"BUTTON", L"Закрыть", BS_PUSHBUTTON | WS_TABSTOP,
                    818, 480, 110, 30, IDC_HIST_BTN_CLOSE);
}

void HistoryWindow::applyFilter(bool show_errors) {
    const std::string from_s = ui::getWindowTextUtf8(static_cast<HWND>(edit_from_));
    const std::string to_s = ui::getWindowTextUtf8(static_cast<HWND>(edit_to_));
    int64_t from_min = 0;
    int64_t to_min = 0;
    if (!parseIsoMinutes(from_s, from_min) || !parseIsoMinutes(to_s, to_min) || from_min > to_min) {
        if (show_errors) {
            MessageBoxW(static_cast<HWND>(hwnd_),
                        L"Укажите корректный период в формате YYYY-MM-DDTHH:MM (начало не позже конца).",
                        L"Ошибка фильтра периода", MB_OK | MB_ICONWARNING);
        }
        return;
    }

    filtered_ = service_.getHistoryByRange(from_min, to_min);
    current_summary_ = service_.getSummaryForRange(from_min, to_min);
    period_label_ = from_s + " .. " + to_s;

    ListView_SetItemCountEx(static_cast<HWND>(list_history_),
                            static_cast<int>(filtered_.size()), LVSICF_NOINVALIDATEALL);
    InvalidateRect(static_cast<HWND>(list_history_), nullptr, TRUE);

    std::ostringstream oss;
    oss << "Записей за период: " << current_summary_.exits_count
        << "  |  Итоговая выручка: " << formatKopeksByn(current_summary_.revenue_kop) << " BYN"
        << "  |  Средняя длительность: " << current_summary_.avg_duration_min << " мин";
    SetWindowTextW(static_cast<HWND>(lbl_summary_), ui::utf8ToWide(oss.str()).c_str());
}

void HistoryWindow::onExportCsv() {
    wchar_t file_buf[MAX_PATH] = L"parkuchet_history.csv";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = static_cast<HWND>(hwnd_);
    ofn.lpstrFilter = L"Файлы CSV (*.csv)\0*.csv\0Все файлы (*.*)\0*.*\0";
    ofn.lpstrFile = file_buf;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = L"csv";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;

    if (!GetSaveFileNameW(&ofn)) return;

    const std::string csv = ReportExporter::exportCsvUtf8Bom(filtered_);
    if (!writeAllBytes(file_buf, csv)) {
        MessageBoxW(static_cast<HWND>(hwnd_),
                    L"Не удалось записать CSV-файл по выбранному пути.",
                    L"Ошибка экспорта CSV", MB_OK | MB_ICONERROR);
        return;
    }

    MessageBoxW(static_cast<HWND>(hwnd_),
                L"История успешно экспортирована в CSV (UTF-8 с BOM, разделитель «;»).",
                L"Экспорт CSV завершён", MB_OK | MB_ICONINFORMATION);
}

void HistoryWindow::onPrintShiftReport() {
    const std::string report = ReportExporter::formatShiftReport(current_summary_, period_label_);

    PRINTDLGW pd{};
    pd.lStructSize = sizeof(pd);
    pd.hwndOwner = static_cast<HWND>(hwnd_);
    pd.Flags = PD_RETURNDC | PD_NOPAGENUMS | PD_NOSELECTION;
    if (!PrintDlgW(&pd) || !pd.hDC) return;

    DOCINFOW di{};
    di.cbSize = sizeof(di);
    di.lpszDocName = L"ПаркУчёт — Сменный отчёт";

    if (StartDocW(pd.hDC, &di) > 0) {
        if (StartPage(pd.hDC) > 0) {
            std::istringstream iss(report);
            std::string line;
            int y = 120;
            while (std::getline(iss, line)) {
                if (!line.empty() && line.back() == '\r') line.pop_back();
                std::wstring wline = ui::utf8ToWide(line);
                TextOutW(pd.hDC, 120, y, wline.c_str(), static_cast<int>(wline.size()));
                y += 90;
            }
            EndPage(pd.hDC);
        }
        EndDoc(pd.hDC);
    }
    DeleteDC(pd.hDC);
}

} // namespace parkuchet
