#pragma once

#include "core/types.h"
#include <string>

namespace parkuchet {

class IClock {
public:
    virtual ~IClock() = default;
    virtual int64_t nowMinutes() const = 0;
};

class IStorage {
public:
    virtual ~IStorage() = default;
    virtual bool load(ParkingState& out_state, std::string& out_error) = 0;
    virtual bool saveAtomic(const ParkingState& state, std::string& out_error) = 0;
};

class ITariffCalculator {
public:
    virtual ~ITariffCalculator() = default;
    virtual Result<FeeBreakdown> calculate(int64_t entry_min,
                                           int64_t exit_min,
                                           const TariffSnapshot& tariff) const = 0;
};

} // namespace parkuchet
