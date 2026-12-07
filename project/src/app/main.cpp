#include "core/parking_service.h"
#include "core/tariff_calculator.h"
#include "platform/file_storage.h"
#include "platform/single_instance.h"
#include "platform/system_clock.h"
#include "ui/main_window.h"

#include <windows.h>
#include <shlobj.h>
#include <string>

namespace {

std::wstring getDatabasePath() {
    PWSTR local_app_data = nullptr;
    std::wstring base = L".";
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local_app_data))) {
        base = local_app_data;
        CoTaskMemFree(local_app_data);
    }
    return base + L"\\ParkUchet\\parkuchet.db";
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show_command) {
    parkuchet::SingleInstanceGuard guard;
    if (!guard.isPrimaryInstance()) {
        HWND existing = FindWindowW(L"ParkUchetMainWindow", nullptr);
        if (existing) {
            ShowWindow(existing, SW_RESTORE);
            SetForegroundWindow(existing);
        }
        return 0;
    }

    parkuchet::SystemClock clock;
    parkuchet::FileStorage storage(getDatabasePath());
    parkuchet::TariffCalculator calculator;
    parkuchet::ParkingService service(storage, clock, calculator);

    std::string err;
    if (!service.loadInitialState(err)) {
        MessageBoxA(nullptr, err.c_str(), "ParkUchet — Ошибка загрузки хранилища", MB_OK | MB_ICONERROR);
        return 1;
    }

    if (storage.recoveredFromBackup()) {
        MessageBoxW(nullptr,
                    L"Обнаружено повреждение основного файла parkuchet.db.\n"
                    L"Состояние автоматически восстановлено из резервной копии parkuchet.db.bak.",
                    L"ПаркУчёт — Восстановление данных", MB_OK | MB_ICONWARNING);
    }

    parkuchet::MainWindow window(service, clock);
    return window.run(instance, show_command);
}
