#include "ui/exit_dialog.h"
#include "ui/ui_utils.h"

#include <windows.h>
#include <sstream>

namespace parkuchet {

namespace {

constexpr int IDC_EXIT_EDIT_TIME = 201;
constexpr int IDC_EXIT_BTN_RECALC = 202;
constexpr int IDC_EXIT_BTN_CONFIRM = 203;
constexpr int IDC_EXIT_BTN_CANCEL = 204;

} // namespace

ExitDialog::ExitDialog(ParkingService& service, IClock& clock, uint64_t session_id)
    : service_(service), clock_(clock), session_id_(session_id) {}

bool ExitDialog::showModal(void* owner_ptr) {
    HWND owner = static_cast<HWND>(owner_ptr);
    HINSTANCE inst = owner ? reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(owner, GWLP_HINSTANCE))
                           : GetModuleHandleW(nullptr);

    WNDCLASSW wc{};
    wc.lpfnWndProc = reinterpret_cast<WNDPROC>(&ExitDialog::wndProc);
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = L"ParkUchetExitDialog";
    RegisterClassW(&wc);

    HWND modal = CreateWindowExW(
        WS_EX_DLGMODALFRAME, wc.lpszClassName,
        L"Оформление выезда и расчёт оплаты",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        CW_USEDEFAULT, CW_USEDEFAULT, 520, 340,
        owner, nullptr, inst, this);
    if (!modal) return false;

    ui::runModalLoop(owner, modal, done_);
    return confirmed_;
}

long long __stdcall ExitDialog::wndProc(void* hwnd_ptr, unsigned int msg,
                                        unsigned long long wparam, long long lparam) {
    HWND hwnd = static_cast<HWND>(hwnd_ptr);
    ExitDialog* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lparam);
        self = static_cast<ExitDialog*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    } else {
        self = reinterpret_cast<ExitDialog*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    if (self) return self->handleMessage(hwnd, msg, wparam, lparam);
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

long long ExitDialog::handleMessage(void* hwnd_ptr, unsigned int msg,
                                    unsigned long long wparam, long long lparam) {
    HWND hwnd = static_cast<HWND>(hwnd_ptr);
    switch (msg) {
        case WM_CREATE:
            hwnd_ = hwnd;
            createControls(hwnd);
            recalculatePreview(false);
            return 0;
        case WM_COMMAND: {
            const int id = LOWORD(wparam);
            const int code = HIWORD(wparam);
            if (id == IDC_EXIT_BTN_RECALC && code == BN_CLICKED) {
                recalculatePreview(true);
                return 0;
            }
            if (id == IDC_EXIT_BTN_CONFIRM && code == BN_CLICKED) {
                onConfirm();
                return 0;
            }
            if (id == IDC_EXIT_BTN_CANCEL && code == BN_CLICKED) {
                confirmed_ = false;
                done_ = true;
                return 0;
            }
            break;
        }
        case WM_CLOSE:
            confirmed_ = false;
            done_ = true;
            return 0;
        default:
            break;
    }
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

void ExitDialog::createControls(void* hwnd_ptr) {
    HWND hwnd = static_cast<HWND>(hwnd_ptr);
    lbl_info_ = ui::makeControl(hwnd, L"STATIC", L"", 0, 18, 16, 468, 58, 0);

    ui::makeControl(hwnd, L"STATIC", L"Время выезда (YYYY-MM-DDTHH:MM):", 0, 18, 86, 220, 22, 0);
    std::wstring init_time = ui::utf8ToWide(formatIsoMinutes(clock_.nowMinutes()));
    edit_exit_time_ = ui::makeControl(hwnd, L"EDIT", init_time.c_str(),
                                      WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL,
                                      240, 82, 145, 24, IDC_EXIT_EDIT_TIME);
    ui::makeControl(hwnd, L"BUTTON", L"Пересчитать", BS_PUSHBUTTON | WS_TABSTOP,
                    395, 80, 92, 28, IDC_EXIT_BTN_RECALC);

    lbl_breakdown_ = ui::makeControl(hwnd, L"STATIC", L"", 0, 18, 122, 468, 84, 0);
    lbl_total_ = ui::makeControl(hwnd, L"STATIC", L"", 0, 18, 214, 468, 28, 0);

    ui::makeControl(hwnd, L"BUTTON", L"Подтвердить оплату и выезд",
                    BS_DEFPUSHBUTTON | WS_TABSTOP, 18, 256, 230, 32, IDC_EXIT_BTN_CONFIRM);
    ui::makeControl(hwnd, L"BUTTON", L"Отмена",
                    BS_PUSHBUTTON | WS_TABSTOP, 376, 256, 110, 32, IDC_EXIT_BTN_CANCEL);
}

bool ExitDialog::recalculatePreview(bool show_errors) {
    const std::string raw_time = ui::getWindowTextUtf8(static_cast<HWND>(edit_exit_time_));
    int64_t exit_min = 0;
    if (!parseIsoMinutes(raw_time, exit_min)) {
        has_valid_preview_ = false;
        if (show_errors) {
            MessageBoxW(static_cast<HWND>(hwnd_),
                        L"Поле «Время выезда»: введите дату и время в формате YYYY-MM-DDTHH:MM.",
                        L"Ошибка формата времени", MB_OK | MB_ICONWARNING);
        }
        return false;
    }

    auto res = service_.previewExit(session_id_, exit_min);
    if (!res.ok()) {
        has_valid_preview_ = false;
        if (show_errors) {
            MessageBoxW(static_cast<HWND>(hwnd_), ui::utf8ToWide(res.message).c_str(),
                        L"Ошибка расчёта выезда", MB_OK | MB_ICONWARNING);
        }
        return false;
    }

    last_valid_exit_min_ = exit_min;
    has_valid_preview_ = true;

    const auto& p = res.value;
    std::ostringstream info;
    info << "Госномер: " << p.session.plate
         << "   |   Марка: " << p.session.brand << "\r\n"
         << "Время въезда: " << formatIsoMinutes(p.session.entry_min) << "\r\n"
         << "Зафиксированный тариф: дн. " << formatKopeksByn(p.session.tariff.day_rate_kop)
         << " / ноч. " << formatKopeksByn(p.session.tariff.night_rate_kop)
         << " BYN/ч, потолок " << formatKopeksByn(p.session.tariff.daily_cap_kop)
         << " BYN, льгота " << p.session.tariff.grace_min << " мин";
    SetWindowTextW(static_cast<HWND>(lbl_info_), ui::utf8ToWide(info.str()).c_str());

    std::ostringstream brk;
    brk << "Длительность стоянки: " << p.fee.duration_min << " мин "
        << "(оплачиваемых часов: " << p.fee.total_hours << ")\r\n"
        << "Разбивка часов: дневных — " << p.fee.day_hours
        << ", ночных [22:00; 06:00) — " << p.fee.night_hours << "\r\n"
        << "Суточный потолок применён: " << (p.fee.cap_applied ? "да" : "нет");
    SetWindowTextW(static_cast<HWND>(lbl_breakdown_), ui::utf8ToWide(brk.str()).c_str());

    std::ostringstream tot;
    tot << "ИТОГО К ОПЛАТЕ: " << formatKopeksByn(p.fee.fee_kop) << " BYN";
    SetWindowTextW(static_cast<HWND>(lbl_total_), ui::utf8ToWide(tot.str()).c_str());
    return true;
}

void ExitDialog::onConfirm() {
    if (!recalculatePreview(true) || !has_valid_preview_) {
        return;
    }
    auto res = service_.completeExit(session_id_, last_valid_exit_min_);
    if (!res.ok()) {
        MessageBoxW(static_cast<HWND>(hwnd_), ui::utf8ToWide(res.message).c_str(),
                    L"Ошибка сохранения выезда", MB_OK | MB_ICONERROR);
        return;
    }
    confirmed_ = true;
    done_ = true;
}

} // namespace parkuchet
