#pragma once

#include "core/parking_service.h"
#include <vector>

namespace parkuchet {

class HistoryWindow {
public:
    HistoryWindow(ParkingService& service, IClock& clock);
    void showModal(void* owner_hwnd);

private:
    static long long __stdcall wndProc(void* hwnd, unsigned int msg, unsigned long long wparam, long long lparam);
    long long handleMessage(void* hwnd, unsigned int msg, unsigned long long wparam, long long lparam);

    void createControls(void* hwnd);
    void applyFilter(bool show_errors);
    void onExportCsv();
    void onPrintShiftReport();

    ParkingService& service_;
    IClock& clock_;

    void* hwnd_ = nullptr;
    void* edit_from_ = nullptr;
    void* edit_to_ = nullptr;
    void* list_history_ = nullptr;
    void* lbl_summary_ = nullptr;

    std::vector<HistoryRecord> filtered_;
    ShiftSummary current_summary_{};
    std::string period_label_;
    bool done_ = false;
};

} // namespace parkuchet
