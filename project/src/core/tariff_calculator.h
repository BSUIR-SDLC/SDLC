#pragma once

#include "core/interfaces.h"

namespace parkuchet {

class TariffCalculator final : public ITariffCalculator {
public:
    Result<FeeBreakdown> calculate(int64_t entry_min,
                                   int64_t exit_min,
                                   const TariffSnapshot& tariff) const override;
};

} // namespace parkuchet
