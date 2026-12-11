#pragma once

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace parkuchet {

struct TariffSnapshot {
    int64_t day_rate_kop = 200;     // 2,00 BYN/ч
    int64_t night_rate_kop = 100;   // 1,00 BYN/ч (22:00..06:00)
    int64_t daily_cap_kop = 1500;   // 15,00 BYN/сутки (0 — откл.)
    int grace_min = 10;             // 10 мин льготного периода
};

struct FeeBreakdown {
    int64_t duration_min = 0;
    int64_t total_hours = 0;
    int64_t day_hours = 0;
    int64_t night_hours = 0;
    bool cap_applied = false;
    int64_t fee_kop = 0;
};

struct Session {
    uint64_t id = 0;
    std::string plate;
    std::string brand;
    int64_t entry_min = 0; // минуты от 1970-01-01 00:00 (локальное время)
    TariffSnapshot tariff;
};

struct HistoryRecord {
    uint64_t id = 0;
    std::string plate;
    std::string brand;
    int64_t entry_min = 0;
    int64_t exit_min = 0;
    int64_t duration_min = 0;
    int64_t day_hours = 0;
    int64_t night_hours = 0;
    TariffSnapshot tariff;
    int64_t fee_kop = 0;
};

struct Settings {
    int capacity = 50;
    TariffSnapshot tariff;
};

struct ParkingState {
    uint64_t next_id = 1;
    Settings settings;
    std::vector<Session> active;
    std::vector<HistoryRecord> history;
};

struct ShiftSummary {
    int capacity = 0;
    int active_count = 0;
    int free_spots = 0;
    int exits_count = 0;
    int64_t revenue_kop = 0;
    int64_t avg_duration_min = 0;
};

struct ExitPreview {
    Session session;
    int64_t exit_min = 0;
    FeeBreakdown fee;
};

enum class ErrorCode {
    Ok = 0,
    InvalidPlate,
    InvalidBrand,
    InvalidTime,
    NoFreeSpots,
    DuplicatePlate,
    SessionNotFound,
    InvalidSettings,
    StorageError
};

template <typename T>
struct Result {
    ErrorCode code = ErrorCode::Ok;
    std::string message;
    T value{};

    bool ok() const { return code == ErrorCode::Ok; }

    static Result<T> success(T val) {
        Result<T> r;
        r.code = ErrorCode::Ok;
        r.value = std::move(val);
        return r;
    }

    static Result<T> failure(ErrorCode c, std::string msg) {
        Result<T> r;
        r.code = c;
        r.message = std::move(msg);
        return r;
    }
};

// Преобразование календарной даты/времени в минуты от 1970-01-01 00:00 (алгоритм civil_from_days / days_from_civil)
inline int64_t makeEpochMinutes(int year, int month, int day, int hour, int minute) {
    int y = year - (month <= 2 ? 1 : 0);
    int era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = static_cast<unsigned>(y - era * 400);
    unsigned doy = (153u * static_cast<unsigned>(month + (month > 2 ? -3 : 9)) + 2u) / 5u + static_cast<unsigned>(day) - 1u;
    unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    int64_t days = static_cast<int64_t>(era) * 146097 + static_cast<int64_t>(doe) - 719468;
    return days * 1440 + static_cast<int64_t>(hour) * 60 + static_cast<int64_t>(minute);
}

inline void splitEpochMinutes(int64_t epoch_min, int& year, int& month, int& day, int& hour, int& minute) {
    int64_t days = epoch_min / 1440;
    int64_t rem = epoch_min % 1440;
    if (rem < 0) {
        rem += 1440;
        --days;
    }
    hour = static_cast<int>(rem / 60);
    minute = static_cast<int>(rem % 60);

    int64_t z = days + 719468;
    int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = static_cast<unsigned>(z - era * 146097);
    unsigned yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
    int y = static_cast<int>(yoe) + static_cast<int>(era) * 400;
    unsigned doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
    unsigned mp = (5u * doy + 2u) / 153u;
    day = static_cast<int>(doy - (153u * mp + 2u) / 5u + 1u);
    month = static_cast<int>(mp) + (mp < 10u ? 3 : -9);
    year = y + (month <= 2 ? 1 : 0);
}

inline int hourOfDay(int64_t epoch_min) {
    int64_t rem = epoch_min % 1440;
    if (rem < 0) rem += 1440;
    return static_cast<int>(rem / 60);
}

inline std::string formatIsoMinutes(int64_t epoch_min) {
    int y = 0, mo = 0, d = 0, h = 0, mi = 0;
    splitEpochMinutes(epoch_min, y, mo, d, h, mi);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02dT%02d:%02d", y, mo, d, h, mi);
    return std::string(buf);
}

inline bool parseIsoMinutes(const std::string& iso, int64_t& out_min) {
    if (iso.size() != 16 || iso[4] != '-' || iso[7] != '-' || iso[10] != 'T' || iso[13] != ':') {
        return false;
    }
    auto digits = [&](size_t pos, size_t len, int& val) -> bool {
        val = 0;
        for (size_t i = 0; i < len; ++i) {
            char c = iso[pos + i];
            if (c < '0' || c > '9') return false;
            val = val * 10 + (c - '0');
        }
        return true;
    };
    int y = 0, mo = 0, d = 0, h = 0, mi = 0;
    if (!digits(0, 4, y) || !digits(5, 2, mo) || !digits(8, 2, d) ||
        !digits(11, 2, h) || !digits(14, 2, mi)) {
        return false;
    }
    if (mo < 1 || mo > 12 || d < 1 || d > 31 || h < 0 || h > 23 || mi < 0 || mi > 59) {
        return false;
    }
    out_min = makeEpochMinutes(y, mo, d, h, mi);
    return true;
}

inline std::string formatKopeksByn(int64_t kop) {
    bool neg = kop < 0;
    int64_t abs_k = neg ? -kop : kop;
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s%lld,%02lld", neg ? "-" : "",
                  static_cast<long long>(abs_k / 100),
                  static_cast<long long>(abs_k % 100));
    return std::string(buf);
}

inline bool parseBynToKopeks(const std::string& raw, int64_t& out_kop) {
    size_t start = 0;
    while (start < raw.size() && (raw[start] == ' ' || raw[start] == '\t')) ++start;
    size_t end = raw.size();
    while (end > start && (raw[end - 1] == ' ' || raw[end - 1] == '\t')) --end;
    if (start >= end) return false;

    const std::string s = raw.substr(start, end - start);
    int64_t rub = 0;
    int64_t kop = 0;
    bool seen_sep = false;
    int frac_digits = 0;
    int int_digits = 0;

    for (char c : s) {
        if (c == ',' || c == '.') {
            if (seen_sep) return false;
            seen_sep = true;
            continue;
        }
        if (c < '0' || c > '9') return false;
        if (!seen_sep) {
            if (int_digits >= 9) return false;
            rub = rub * 10 + (c - '0');
            ++int_digits;
        } else {
            if (frac_digits >= 2) return false;
            kop = kop * 10 + (c - '0');
            ++frac_digits;
        }
    }
    if (int_digits == 0) return false;
    if (frac_digits == 1) kop *= 10;
    out_kop = rub * 100 + kop;
    return true;
}

} // namespace parkuchet
