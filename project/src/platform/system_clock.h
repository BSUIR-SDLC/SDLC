#pragma once

#include "core/interfaces.h"

namespace parkuchet {

class SystemClock final : public IClock {
public:
    int64_t nowMinutes() const override;
};

} // namespace parkuchet
