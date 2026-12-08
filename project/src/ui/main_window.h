#pragma once

#include "core/parking_service.h"
#include <vector>

namespace parkuchet {

class MainWindow {
public:
    MainWindow(ParkingService& service, IClock& clock);
    int run(void* hinstance, int show_command);

private:
    static long long __stdcall wndProc(void* hwnd, unsigned int msg, unsigned long long wparam, long long lparam);
    long long handleMessage(void* hwnd, unsigned int msg, unsigned long long wparam, long long lparam);

    void createControls(void* hwnd);
    void refreshView();
    void onRegisterEntry();
    void onProcessExit();
    void onShowHistory();
    void onShowSettings();
    void onResetFilter();

    ParkingService& service_;
    IClock& clock_;

    void* hwnd_ = nullptr;
    void* lbl_stats_ = nullptr;
    void* lbl_shift_ = nullptr;
    void* edit_plate_ = nullptr;
    void* edit_brand_ = nullptr;
    void* edit_entry_time_ = nullptr;
    void* edit_filter_ = nullptr;
    void* list_active_ = nullptr;
    std::vector<Session> displayed_;
};

} // namespace parkuchet
