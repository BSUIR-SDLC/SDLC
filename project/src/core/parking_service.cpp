#include "core/parking_service.h"
#include <algorithm>

namespace parkuchet {

namespace {

// Декодирование одного UTF-8 codepoint с проверкой корректности
bool nextCodePoint(const std::string& s, size_t& i, uint32_t& cp) {
    unsigned char b0 = static_cast<unsigned char>(s[i]);
    if (b0 < 0x80) {
        cp = b0;
        i += 1;
        return true;
    }
    if ((b0 & 0xE0) == 0xC0 && i + 1 < s.size()) {
        unsigned char b1 = static_cast<unsigned char>(s[i + 1]);
        if ((b1 & 0xC0) != 0x80) return false;
        cp = ((b0 & 0x1Fu) << 6) | (b1 & 0x3Fu);
        i += 2;
        return true;
    }
    if ((b0 & 0xF0) == 0xE0 && i + 2 < s.size()) {
        unsigned char b1 = static_cast<unsigned char>(s[i + 1]);
        unsigned char b2 = static_cast<unsigned char>(s[i + 2]);
        if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80) return false;
        cp = ((b0 & 0x0Fu) << 12) | ((b1 & 0x3Fu) << 6) | (b2 & 0x3Fu);
        i += 3;
        return true;
    }
    if ((b0 & 0xF8) == 0xF0 && i + 3 < s.size()) {
        unsigned char b1 = static_cast<unsigned char>(s[i + 1]);
        unsigned char b2 = static_cast<unsigned char>(s[i + 2]);
        unsigned char b3 = static_cast<unsigned char>(s[i + 3]);
        if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80 || (b3 & 0xC0) != 0x80) return false;
        cp = ((b0 & 0x07u) << 18) | ((b1 & 0x3Fu) << 12) | ((b2 & 0x3Fu) << 6) | (b3 & 0x3Fu);
        i += 4;
        return true;
    }
    return false;
}

void appendCodePoint(std::string& out, uint32_t cp) {
    if (cp < 0x80) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

uint32_t toUpperCp(uint32_t cp) {
    if (cp >= 'a' && cp <= 'z') return cp - ('a' - 'A');
    if (cp >= 0x0430 && cp <= 0x044F) return cp - 0x20; // а..я -> А..Я
    if (cp == 0x0451) return 0x0401;                     // ё -> Ё
    return cp;
}

bool isPlateAllowedCp(uint32_t cp) {
    if (cp >= 'A' && cp <= 'Z') return true;
    if (cp >= '0' && cp <= '9') return true;
    if (cp >= 0x0410 && cp <= 0x042F) return true; // А..Я
    if (cp == 0x0401) return true;                 // Ё
    if (cp == ' ' || cp == '-') return true;
    return false;
}

std::string trimSpaces(const std::string& s) {
    size_t b = 0;
    while (b < s.size() && (s[b] == ' ' || s[b] == '\t')) ++b;
    size_t e = s.size();
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t')) --e;
    return s.substr(b, e - b);
}

size_t utf8Length(const std::string& s) {
    size_t count = 0;
    size_t i = 0;
    uint32_t cp = 0;
    while (i < s.size()) {
        if (!nextCodePoint(s, i, cp)) return 0;
        ++count;
    }
    return count;
}

} // namespace

ParkingService::ParkingService(IStorage& storage, IClock& clock, ITariffCalculator& calculator)
    : storage_(storage), clock_(clock), calculator_(calculator) {}

bool ParkingService::loadInitialState(std::string& out_error) {
    return storage_.load(state_, out_error);
}

std::string ParkingService::normalizePlate(const std::string& raw) {
    std::string trimmed = trimSpaces(raw);
    std::string out;
    out.reserve(trimmed.size());
    size_t i = 0;
    uint32_t cp = 0;
    while (i < trimmed.size()) {
        if (!nextCodePoint(trimmed, i, cp)) return "";
        appendCodePoint(out, toUpperCp(cp));
    }
    return out;
}

bool ParkingService::isValidPlate(const std::string& normalized_plate) {
    size_t len = 0;
    size_t i = 0;
    uint32_t cp = 0;
    while (i < normalized_plate.size()) {
        if (!nextCodePoint(normalized_plate, i, cp)) return false;
        if (!isPlateAllowedCp(cp)) return false;
        ++len;
    }
    return len >= 2 && len <= 12;
}

bool ParkingService::isValidBrand(const std::string& brand) {
    std::string trimmed = trimSpaces(brand);
    size_t len = utf8Length(trimmed);
    if (len < 1 || len > 30) return false;
    for (char ch : trimmed) {
        if (ch == '|' || ch == '\r' || ch == '\n') return false;
    }
    return true;
}

Result<Session> ParkingService::registerEntry(const std::string& raw_plate,
                                              const std::string& raw_brand,
                                              int64_t entry_min) {
    std::string plate = normalizePlate(raw_plate);
    if (!isValidPlate(plate)) {
        return Result<Session>::failure(
            ErrorCode::InvalidPlate,
            "Поле «Госномер»: должно содержать от 2 до 12 допустимых символов (буквы, цифры, пробел, дефис).");
    }

    std::string brand = trimSpaces(raw_brand);
    if (!isValidBrand(brand)) {
        return Result<Session>::failure(
            ErrorCode::InvalidBrand,
            "Поле «Марка»: должно содержать от 1 до 30 символов без служебных разделителей.");
    }

    const int64_t now = clock_.nowMinutes();
    if (entry_min > now) {
        return Result<Session>::failure(
            ErrorCode::InvalidTime,
            "Поле «Время въезда»: время въезда не может быть позже текущего системного времени.");
    }

    if (static_cast<int>(state_.active.size()) >= state_.settings.capacity) {
        return Result<Session>::failure(
            ErrorCode::NoFreeSpots,
            "Свободных мест нет: достигнута максимальная вместимость автостоянки.");
    }

    for (const auto& s : state_.active) {
        if (s.plate == plate) {
            return Result<Session>::failure(
                ErrorCode::DuplicatePlate,
                "Автомобиль с таким госномером уже находится на стоянке.");
        }
    }

    ParkingState next_state = state_;
    Session created{};
    created.id = next_state.next_id++;
    created.plate = std::move(plate);
    created.brand = std::move(brand);
    created.entry_min = entry_min;
    created.tariff = next_state.settings.tariff; // Фиксация снимка тарифа на момент въезда (ADR-0001)
    next_state.active.push_back(created);

    std::sort(next_state.active.begin(), next_state.active.end(),
              [](const Session& a, const Session& b) {
                  return a.entry_min < b.entry_min || (a.entry_min == b.entry_min && a.id < b.id);
              });

    std::string storage_err;
    if (!storage_.saveAtomic(next_state, storage_err)) {
        return Result<Session>::failure(
            ErrorCode::StorageError,
            "Ошибка атомарного сохранения данных: " + storage_err);
    }

    state_ = std::move(next_state);
    return Result<Session>::success(created);
}

Result<ExitPreview> ParkingService::previewExit(uint64_t session_id, int64_t exit_min) const {
    auto it = std::find_if(state_.active.begin(), state_.active.end(),
                           [session_id](const Session& s) { return s.id == session_id; });
    if (it == state_.active.end()) {
        return Result<ExitPreview>::failure(
            ErrorCode::SessionNotFound,
            "Выбранная активная сессия не найдена на стоянке.");
    }

    const int64_t now = clock_.nowMinutes();
    if (exit_min < it->entry_min || exit_min > now) {
        return Result<ExitPreview>::failure(
            ErrorCode::InvalidTime,
            "Поле «Время выезда»: время выезда не может быть раньше въезда и позже текущего времени.");
    }

    auto fee_res = calculator_.calculate(it->entry_min, exit_min, it->tariff);
    if (!fee_res.ok()) {
        return Result<ExitPreview>::failure(fee_res.code, fee_res.message);
    }

    ExitPreview preview{};
    preview.session = *it;
    preview.exit_min = exit_min;
    preview.fee = fee_res.value;
    return Result<ExitPreview>::success(preview);
}

Result<HistoryRecord> ParkingService::completeExit(uint64_t session_id, int64_t exit_min) {
    auto preview_res = previewExit(session_id, exit_min);
    if (!preview_res.ok()) {
        return Result<HistoryRecord>::failure(preview_res.code, preview_res.message);
    }

    const auto& p = preview_res.value;
    HistoryRecord rec{};
    rec.id = p.session.id;
    rec.plate = p.session.plate;
    rec.brand = p.session.brand;
    rec.entry_min = p.session.entry_min;
    rec.exit_min = p.exit_min;
    rec.duration_min = p.fee.duration_min;
    rec.day_hours = p.fee.day_hours;
    rec.night_hours = p.fee.night_hours;
    rec.tariff = p.session.tariff;
    rec.fee_kop = p.fee.fee_kop;

    ParkingState next_state = state_;
    next_state.active.erase(
        std::remove_if(next_state.active.begin(), next_state.active.end(),
                       [session_id](const Session& s) { return s.id == session_id; }),
        next_state.active.end());
    next_state.history.push_back(rec); // Append-only журнал истории (ADR-0003)

    std::string storage_err;
    if (!storage_.saveAtomic(next_state, storage_err)) {
        return Result<HistoryRecord>::failure(
            ErrorCode::StorageError,
            "Ошибка атомарного сохранения выезда: " + storage_err);
    }

    state_ = std::move(next_state);
    return Result<HistoryRecord>::success(rec);
}

std::vector<Session> ParkingService::filterActive(const std::string& query) const {
    std::string norm = normalizePlate(query);
    if (norm.empty()) {
        return state_.active;
    }
    std::vector<Session> result;
    for (const auto& s : state_.active) {
        if (s.plate.find(norm) != std::string::npos) {
            result.push_back(s);
        }
    }
    return result;
}

std::vector<HistoryRecord> ParkingService::getHistoryByRange(int64_t from_min, int64_t to_min) const {
    std::vector<HistoryRecord> out;
    for (const auto& h : state_.history) {
        if (h.exit_min >= from_min && h.exit_min <= to_min) {
            out.push_back(h);
        }
    }
    return out;
}

Result<Settings> ParkingService::updateSettings(const Settings& next_settings) {
    if (next_settings.capacity < 1 || next_settings.capacity > 10000) {
        return Result<Settings>::failure(
            ErrorCode::InvalidSettings,
            "Поле «Вместимость»: допускается значение от 1 до 10 000 мест.");
    }
    if (next_settings.capacity < static_cast<int>(state_.active.size())) {
        return Result<Settings>::failure(
            ErrorCode::InvalidSettings,
            "Поле «Вместимость»: не может быть меньше текущего количества автомобилей на стоянке.");
    }
    const auto& t = next_settings.tariff;
    if (t.day_rate_kop < 1 || t.day_rate_kop > 100000 ||
        t.night_rate_kop < 1 || t.night_rate_kop > 100000) {
        return Result<Settings>::failure(
            ErrorCode::InvalidSettings,
            "Ставки за час должны находиться в диапазоне от 0,01 до 1000,00 BYN.");
    }
    if (t.daily_cap_kop < 0 || t.daily_cap_kop > 1000000) {
        return Result<Settings>::failure(
            ErrorCode::InvalidSettings,
            "Суточный потолок должен находиться в диапазоне от 0,00 до 10 000,00 BYN.");
    }
    if (t.grace_min < 0 || t.grace_min > 60) {
        return Result<Settings>::failure(
            ErrorCode::InvalidSettings,
            "Льготный период должен находиться в диапазоне от 0 до 60 мин.");
    }

    ParkingState next_state = state_;
    next_state.settings = next_settings;

    std::string storage_err;
    if (!storage_.saveAtomic(next_state, storage_err)) {
        return Result<Settings>::failure(
            ErrorCode::StorageError,
            "Ошибка атомарного сохранения настроек: " + storage_err);
    }

    state_ = std::move(next_state);
    return Result<Settings>::success(state_.settings);
}

ShiftSummary ParkingService::getShiftSummary() const {
    int y = 0, mo = 0, d = 0, h = 0, mi = 0;
    splitEpochMinutes(clock_.nowMinutes(), y, mo, d, h, mi);
    int64_t day_start = makeEpochMinutes(y, mo, d, 0, 0);
    int64_t day_end = makeEpochMinutes(y, mo, d, 23, 59);
    return getSummaryForRange(day_start, day_end);
}

ShiftSummary ParkingService::getSummaryForRange(int64_t from_min, int64_t to_min) const {
    ShiftSummary sum{};
    sum.capacity = state_.settings.capacity;
    sum.active_count = static_cast<int>(state_.active.size());
    sum.free_spots = sum.capacity - sum.active_count;
    int64_t total_dur = 0;
    for (const auto& h : state_.history) {
        if (h.exit_min >= from_min && h.exit_min <= to_min) {
            ++sum.exits_count;
            sum.revenue_kop += h.fee_kop;
            total_dur += h.duration_min;
        }
    }
    if (sum.exits_count > 0) {
        sum.avg_duration_min = total_dur / sum.exits_count;
    }
    return sum;
}

} // namespace parkuchet
