#include "ui/settings_dialog.h"
#include "ui/ui_utils.h"

#include <windows.h>
#include <cstdlib>
#include <string>

namespace parkuchet {

namespace {

constexpr int IDC_SET_CAPACITY = 401;
constexpr int IDC_SET_DAY_RATE = 402;
constexpr int IDC_SET_NIGHT_RATE = 403;
constexpr int IDC_SET_DAILY_CAP = 404;
constexpr int IDC_SET_GRACE = 405;
constexpr int IDC_SET_BTN_SAVE = 406;
constexpr int IDC_SET_BTN_CANCEL = 407;

bool parsePositiveInt(const std::string& raw, int& out_val) {
    if (raw.empty()) return false;
    int64_t val = 0;
    for (char c : raw) {
        if (c < '0' || c > '9') return false;
        val = val * 10 + (c - '0');
        if (val > 1000000) return false;
    }
    out_val = static_cast<int>(val);
    return true;
}

} // namespace

SettingsDialog::SettingsDialog(ParkingService& service) : service_(service) {}

bool SettingsDialog::showModal(void* owner_ptr) {
    HWND owner = static_cast<HWND>(owner_ptr);
    HINSTANCE inst = owner ? reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(owner, GWLP_HINSTANCE))
                           : GetModuleHandleW(nullptr);

    WNDCLASSW wc{};
    wc.lpfnWndProc = reinterpret_cast<WNDPROC>(&SettingsDialog::wndProc);
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = L"ParkUchetSettingsDialog";
    RegisterClassW(&wc);

    HWND modal = CreateWindowExW(
        WS_EX_DLGMODALFRAME, wc.lpszClassName,
        L"Настройки тарифа и вместимости стоянки",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        CW_USEDEFAULT, CW_USEDEFAULT, 480, 320,
        owner, nullptr, inst, this);
    if (!modal) return false;

    ui::runModalLoop(owner, modal, done_);
    return saved_;
}

long long __stdcall SettingsDialog::wndProc(void* hwnd_ptr, unsigned int msg,
                                            unsigned long long wparam, long long lparam) {
    HWND hwnd = static_cast<HWND>(hwnd_ptr);
    SettingsDialog* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lparam);
        self = static_cast<SettingsDialog*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    } else {
        self = reinterpret_cast<SettingsDialog*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    if (self) return self->handleMessage(hwnd, msg, wparam, lparam);
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

long long SettingsDialog::handleMessage(void* hwnd_ptr, unsigned int msg,
                                        unsigned long long wparam, long long lparam) {
    HWND hwnd = static_cast<HWND>(hwnd_ptr);
    switch (msg) {
        case WM_CREATE:
            hwnd_ = hwnd;
            createControls(hwnd);
            return 0;
        case WM_COMMAND: {
            const int id = LOWORD(wparam);
            const int code = HIWORD(wparam);
            if (id == IDC_SET_BTN_SAVE && code == BN_CLICKED) {
                onSave();
                return 0;
            }
            if (id == IDC_SET_BTN_CANCEL && code == BN_CLICKED) {
                saved_ = false;
                done_ = true;
                return 0;
            }
            break;
        }
        case WM_CLOSE:
            saved_ = false;
            done_ = true;
            return 0;
        default:
            break;
    }
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

void SettingsDialog::createControls(void* hwnd_ptr) {
    HWND hwnd = static_cast<HWND>(hwnd_ptr);
    const Settings& cur = service_.getSettings();

    ui::makeControl(hwnd, L"STATIC", L"Вместимость стоянки (1..10 000):", 0, 18, 22, 240, 22, 0);
    edit_capacity_ = ui::makeControl(hwnd, L"EDIT", std::to_wstring(cur.capacity).c_str(),
                                     WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 270, 18, 170, 24, IDC_SET_CAPACITY);

    ui::makeControl(hwnd, L"STATIC", L"Дневная ставка (BYN/ч):", 0, 18, 56, 240, 22, 0);
    edit_day_rate_ = ui::makeControl(hwnd, L"EDIT", ui::utf8ToWide(formatKopeksByn(cur.tariff.day_rate_kop)).c_str(),
                                     WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 270, 52, 170, 24, IDC_SET_DAY_RATE);

    ui::makeControl(hwnd, L"STATIC", L"Ночная ставка 22:00–06:00 (BYN/ч):", 0, 18, 90, 240, 22, 0);
    edit_night_rate_ = ui::makeControl(hwnd, L"EDIT", ui::utf8ToWide(formatKopeksByn(cur.tariff.night_rate_kop)).c_str(),
                                       WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 270, 86, 170, 24, IDC_SET_NIGHT_RATE);

    ui::makeControl(hwnd, L"STATIC", L"Суточный потолок (BYN, 0 — откл.):", 0, 18, 124, 240, 22, 0);
    edit_daily_cap_ = ui::makeControl(hwnd, L"EDIT", ui::utf8ToWide(formatKopeksByn(cur.tariff.daily_cap_kop)).c_str(),
                                      WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 270, 120, 170, 24, IDC_SET_DAILY_CAP);

    ui::makeControl(hwnd, L"STATIC", L"Льготный период (0..60 мин):", 0, 18, 158, 240, 22, 0);
    edit_grace_ = ui::makeControl(hwnd, L"EDIT", std::to_wstring(cur.tariff.grace_min).c_str(),
                                  WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 270, 154, 170, 24, IDC_SET_GRACE);

    ui::makeControl(hwnd, L"STATIC",
                    L"Примечание: новые параметры тарифа действуют только для будущих въездов\r\n"
                    L"(активные автомобили рассчитываются по зафиксированному снимку TariffSnapshot).",
                    0, 18, 192, 424, 34, 0);

    ui::makeControl(hwnd, L"BUTTON", L"Сохранить настройки", BS_DEFPUSHBUTTON | WS_TABSTOP,
                    18, 238, 180, 32, IDC_SET_BTN_SAVE);
    ui::makeControl(hwnd, L"BUTTON", L"Отмена", BS_PUSHBUTTON | WS_TABSTOP,
                    332, 238, 110, 32, IDC_SET_BTN_CANCEL);
}

void SettingsDialog::onSave() {
    Settings next{};
    if (!parsePositiveInt(ui::getWindowTextUtf8(static_cast<HWND>(edit_capacity_)), next.capacity)) {
        MessageBoxW(static_cast<HWND>(hwnd_),
                    L"Поле «Вместимость»: введите целое число от 1 до 10 000.",
                    L"Ошибка ввода настроек", MB_OK | MB_ICONWARNING);
        return;
    }
    if (!parseBynToKopeks(ui::getWindowTextUtf8(static_cast<HWND>(edit_day_rate_)), next.tariff.day_rate_kop)) {
        MessageBoxW(static_cast<HWND>(hwnd_),
                    L"Поле «Дневная ставка»: введите сумму в BYN (например, 2,00).",
                    L"Ошибка ввода настроек", MB_OK | MB_ICONWARNING);
        return;
    }
    if (!parseBynToKopeks(ui::getWindowTextUtf8(static_cast<HWND>(edit_night_rate_)), next.tariff.night_rate_kop)) {
        MessageBoxW(static_cast<HWND>(hwnd_),
                    L"Поле «Ночная ставка»: введите сумму в BYN (например, 1,00).",
                    L"Ошибка ввода настроек", MB_OK | MB_ICONWARNING);
        return;
    }
    if (!parseBynToKopeks(ui::getWindowTextUtf8(static_cast<HWND>(edit_daily_cap_)), next.tariff.daily_cap_kop)) {
        MessageBoxW(static_cast<HWND>(hwnd_),
                    L"Поле «Суточный потолок»: введите сумму в BYN (0,00 — отключить).",
                    L"Ошибка ввода настроек", MB_OK | MB_ICONWARNING);
        return;
    }
    if (!parsePositiveInt(ui::getWindowTextUtf8(static_cast<HWND>(edit_grace_)), next.tariff.grace_min)) {
        MessageBoxW(static_cast<HWND>(hwnd_),
                    L"Поле «Льготный период»: введите целое число минут от 0 до 60.",
                    L"Ошибка ввода настроек", MB_OK | MB_ICONWARNING);
        return;
    }

    auto res = service_.updateSettings(next);
    if (!res.ok()) {
        MessageBoxW(static_cast<HWND>(hwnd_), ui::utf8ToWide(res.message).c_str(),
                    L"Ошибка сохранения настроек", MB_OK | MB_ICONWARNING);
        return;
    }
    saved_ = true;
    done_ = true;
}

} // namespace parkuchet
