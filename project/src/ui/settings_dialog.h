#pragma once

#include "core/parking_service.h"

namespace parkuchet {

class SettingsDialog {
public:
    explicit SettingsDialog(ParkingService& service);
    bool showModal(void* owner_hwnd);

private:
    static long long __stdcall wndProc(void* hwnd, unsigned int msg, unsigned long long wparam, long long lparam);
    long long handleMessage(void* hwnd, unsigned int msg, unsigned long long wparam, long long lparam);

    void createControls(void* hwnd);
    void onSave();

    ParkingService& service_;

    void* hwnd_ = nullptr;
    void* edit_capacity_ = nullptr;
    void* edit_day_rate_ = nullptr;
    void* edit_night_rate_ = nullptr;
    void* edit_daily_cap_ = nullptr;
    void* edit_grace_ = nullptr;

    bool done_ = false;
    bool saved_ = false;
};

} // namespace parkuchet
