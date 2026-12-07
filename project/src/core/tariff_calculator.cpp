#include "core/tariff_calculator.h"

namespace parkuchet {

Result<FeeBreakdown> TariffCalculator::calculate(int64_t entry_min,
                                                 int64_t exit_min,
                                                 const TariffSnapshot& tariff) const {
    if (exit_min < entry_min) {
        return Result<FeeBreakdown>::failure(
            ErrorCode::InvalidTime,
            "Время выезда не может быть раньше времени въезда.");
    }

    FeeBreakdown out{};
    out.duration_min = exit_min - entry_min;

    if (out.duration_min <= static_cast<int64_t>(tariff.grace_min)) {
        out.total_hours = 0;
        out.day_hours = 0;
        out.night_hours = 0;
        out.cap_applied = false;
        out.fee_kop = 0;
        return Result<FeeBreakdown>::success(out);
    }

    const int64_t total_hours = (out.duration_min + 59) / 60;
    out.total_hours = total_hours;

    const int64_t full_days = total_hours / 24;
    const int64_t rem_hours = total_hours % 24;

    int64_t total_kop = 0;

    if (full_days > 0) {
        // Любое непрерывное 24-часовое окно содержит ровно 16 дневных и 8 ночных начатых часов
        int64_t day_block_kop = 16 * tariff.day_rate_kop + 8 * tariff.night_rate_kop;
        if (tariff.daily_cap_kop > 0 && day_block_kop > tariff.daily_cap_kop) {
            day_block_kop = tariff.daily_cap_kop;
            out.cap_applied = true;
        }
        total_kop += full_days * day_block_kop;
        out.day_hours += full_days * 16;
        out.night_hours += full_days * 8;
    }

    if (rem_hours > 0) {
        int64_t rem_kop = 0;
        const int64_t base_min = entry_min + full_days * 24 * 60;
        for (int64_t k = 0; k < rem_hours; ++k) {
            const int h = hourOfDay(base_min + k * 60);
            const bool is_night = (h >= 22 || h < 6);
            if (is_night) {
                rem_kop += tariff.night_rate_kop;
                ++out.night_hours;
            } else {
                rem_kop += tariff.day_rate_kop;
                ++out.day_hours;
            }
        }
        if (tariff.daily_cap_kop > 0 && rem_kop > tariff.daily_cap_kop) {
            rem_kop = tariff.daily_cap_kop;
            out.cap_applied = true;
        }
        total_kop += rem_kop;
    }

    out.fee_kop = total_kop;
    return Result<FeeBreakdown>::success(out);
}

} // namespace parkuchet
