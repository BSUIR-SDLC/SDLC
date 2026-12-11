#include "platform/system_clock.h"
#include <windows.h>

namespace parkuchet {

int64_t SystemClock::nowMinutes() const {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    return makeEpochMinutes(st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
}

} // namespace parkuchet
