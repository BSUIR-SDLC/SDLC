#pragma once

#include "core/parking_service.h"
#include <cstdint>

namespace parkuchet {

class ExitDialog {
public:
    ExitDialog(ParkingService& service, IClock& clock, uint64_t session_id);
    bool showModal(void* owner_hwnd);

private:
    static long long __stdcall wndProc(void* hwnd, unsigned int msg, unsigned long long wparam, long long lparam);
    long long handleMessage(void* hwnd, unsigned int msg, unsigned long long wparam, long long lparam);

    void createControls(void* hwnd);
    bool recalculatePreview(bool show_errors);
    void onConfirm();

    ParkingService& service_;
    IClock& clock_;
    uint64_t session_id_ = 0;

    void* hwnd_ = nullptr;
    void* edit_exit_time_ = nullptr;
    void* lbl_info_ = nullptr;
    void* lbl_breakdown_ = nullptr;
    void* lbl_total_ = nullptr;

    int64_t last_valid_exit_min_ = 0;
    bool has_valid_preview_ = false;
    bool done_ = false;
    bool confirmed_ = false;
};

} // namespace parkuchet
