#include "platform/single_instance.h"
#include <windows.h>

namespace parkuchet {

SingleInstanceGuard::SingleInstanceGuard(const std::wstring& mutex_name) {
    HANDLE h = CreateMutexW(nullptr, FALSE, mutex_name.c_str());
    handle_ = h;
    if (h != nullptr && GetLastError() != ERROR_ALREADY_EXISTS) {
        is_primary_ = true;
    } else {
        is_primary_ = false;
    }
}

SingleInstanceGuard::~SingleInstanceGuard() {
    if (handle_ != nullptr) {
        CloseHandle(static_cast<HANDLE>(handle_));
        handle_ = nullptr;
    }
}

} // namespace parkuchet
