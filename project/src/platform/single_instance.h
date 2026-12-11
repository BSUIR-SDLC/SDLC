#pragma once

#include <string>

namespace parkuchet {

class SingleInstanceGuard {
public:
    explicit SingleInstanceGuard(const std::wstring& mutex_name = L"Local\\ParkUchetSingleInstance");
    ~SingleInstanceGuard();

    SingleInstanceGuard(const SingleInstanceGuard&) = delete;
    SingleInstanceGuard& operator=(const SingleInstanceGuard&) = delete;

    bool isPrimaryInstance() const { return is_primary_; }

private:
    void* handle_ = nullptr;
    bool is_primary_ = false;
};

} // namespace parkuchet
