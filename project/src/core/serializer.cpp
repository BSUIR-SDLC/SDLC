#include "core/serializer.h"
#include "core/crc32.h"
#include <sstream>
#include <vector>

namespace parkuchet {

namespace {

std::vector<std::string> splitPipe(const std::string& line) {
    std::vector<std::string> parts;
    size_t start = 0;
    while (true) {
        size_t pos = line.find('|', start);
        if (pos == std::string::npos) {
            parts.push_back(line.substr(start));
            break;
        }
        parts.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }
    return parts;
}

bool parseI64(const std::string& s, int64_t& out) {
    try {
        size_t idx = 0;
        long long v = std::stoll(s, &idx, 10);
        if (idx != s.size()) return false;
        out = static_cast<int64_t>(v);
        return true;
    } catch (...) {
        return false;
    }
}

bool parseU64(const std::string& s, uint64_t& out) {
    try {
        size_t idx = 0;
        unsigned long long v = std::stoull(s, &idx, 10);
        if (idx != s.size()) return false;
        out = static_cast<uint64_t>(v);
        return true;
    } catch (...) {
        return false;
    }
}

} // namespace

std::string serializeState(const ParkingState& state) {
    std::ostringstream body;
    body << "PARKUCHET-DB|1\n";
    body << "CONFIG|" << state.settings.capacity
         << "|" << state.settings.tariff.day_rate_kop
         << "|" << state.settings.tariff.night_rate_kop
         << "|" << state.settings.tariff.daily_cap_kop
         << "|" << state.settings.tariff.grace_min << "\n";

    for (const auto& s : state.active) {
        body << "ACTIVE|" << s.id
             << "|" << s.plate
             << "|" << s.brand
             << "|" << formatIsoMinutes(s.entry_min)
             << "|" << s.tariff.day_rate_kop
             << "|" << s.tariff.night_rate_kop
             << "|" << s.tariff.daily_cap_kop
             << "|" << s.tariff.grace_min << "\n";
    }

    for (const auto& h : state.history) {
        body << "HISTORY|" << h.id
             << "|" << h.plate
             << "|" << h.brand
             << "|" << formatIsoMinutes(h.entry_min)
             << "|" << formatIsoMinutes(h.exit_min)
             << "|" << h.duration_min
             << "|" << h.tariff.day_rate_kop
             << "|" << h.tariff.night_rate_kop
             << "|" << h.tariff.daily_cap_kop
             << "|" << h.tariff.grace_min
             << "|" << h.fee_kop << "\n";
    }

    std::string payload = body.str();
    uint32_t crc = computeCrc32(payload);
    payload += "CRC32|" + formatCrc32Hex(crc) + "\n";
    return payload;
}

bool deserializeState(const std::string& content, ParkingState& out_state, std::string& out_error) {
    if (content.empty()) {
        out_error = "Файл хранилища пуст.";
        return false;
    }

    // Нормализация CRLF -> LF при чтении
    std::string normalized;
    normalized.reserve(content.size());
    for (char ch : content) {
        if (ch != '\r') normalized.push_back(ch);
    }

    size_t crc_pos = normalized.rfind("CRC32|");
    if (crc_pos == std::string::npos) {
        out_error = "Отсутствует строка контрольной суммы CRC32.";
        return false;
    }

    std::string payload = normalized.substr(0, crc_pos);
    std::string crc_line = normalized.substr(crc_pos);
    while (!crc_line.empty() && (crc_line.back() == '\n' || crc_line.back() == ' ')) {
        crc_line.pop_back();
    }

    auto crc_parts = splitPipe(crc_line);
    if (crc_parts.size() != 2) {
        out_error = "Некорректный формат строки CRC32.";
        return false;
    }

    std::string expected_crc = formatCrc32Hex(computeCrc32(payload));
    if (crc_parts[1] != expected_crc) {
        out_error = "Контрольная сумма CRC32 не совпадает (файл повреждён).";
        return false;
    }

    ParkingState parsed{};
    uint64_t max_id = 0;
    bool has_header = false;
    bool has_config = false;

    std::istringstream iss(payload);
    std::string line;
    while (std::getline(iss, line)) {
        if (line.empty()) continue;
        auto parts = splitPipe(line);
        if (parts.empty()) continue;

        if (parts[0] == "PARKUCHET-DB") {
            if (parts.size() != 2 || parts[1] != "1") {
                out_error = "Неподдерживаемая версия формата parkuchet.db.";
                return false;
            }
            has_header = true;
        } else if (parts[0] == "CONFIG") {
            if (parts.size() != 6) {
                out_error = "Некорректная запись CONFIG.";
                return false;
            }
            int64_t cap = 0, day_r = 0, night_r = 0, cap_k = 0, grace = 0;
            if (!parseI64(parts[1], cap) || !parseI64(parts[2], day_r) ||
                !parseI64(parts[3], night_r) || !parseI64(parts[4], cap_k) ||
                !parseI64(parts[5], grace)) {
                out_error = "Ошибка разбора числовых параметров CONFIG.";
                return false;
            }
            parsed.settings.capacity = static_cast<int>(cap);
            parsed.settings.tariff.day_rate_kop = day_r;
            parsed.settings.tariff.night_rate_kop = night_r;
            parsed.settings.tariff.daily_cap_kop = cap_k;
            parsed.settings.tariff.grace_min = static_cast<int>(grace);
            has_config = true;
        } else if (parts[0] == "ACTIVE") {
            if (parts.size() != 9) {
                out_error = "Некорректная запись ACTIVE.";
                return false;
            }
            Session s{};
            int64_t day_r = 0, night_r = 0, cap_k = 0, grace = 0;
            if (!parseU64(parts[1], s.id) || !parseIsoMinutes(parts[4], s.entry_min) ||
                !parseI64(parts[5], day_r) || !parseI64(parts[6], night_r) ||
                !parseI64(parts[7], cap_k) || !parseI64(parts[8], grace)) {
                out_error = "Ошибка разбора записи ACTIVE.";
                return false;
            }
            s.plate = parts[2];
            s.brand = parts[3];
            s.tariff.day_rate_kop = day_r;
            s.tariff.night_rate_kop = night_r;
            s.tariff.daily_cap_kop = cap_k;
            s.tariff.grace_min = static_cast<int>(grace);
            if (s.id > max_id) max_id = s.id;
            parsed.active.push_back(std::move(s));
        } else if (parts[0] == "HISTORY") {
            if (parts.size() != 12) {
                out_error = "Некорректная запись HISTORY.";
                return false;
            }
            HistoryRecord h{};
            int64_t day_r = 0, night_r = 0, cap_k = 0, grace = 0;
            if (!parseU64(parts[1], h.id) || !parseIsoMinutes(parts[4], h.entry_min) ||
                !parseIsoMinutes(parts[5], h.exit_min) || !parseI64(parts[6], h.duration_min) ||
                !parseI64(parts[7], day_r) || !parseI64(parts[8], night_r) ||
                !parseI64(parts[9], cap_k) || !parseI64(parts[10], grace) ||
                !parseI64(parts[11], h.fee_kop)) {
                out_error = "Ошибка разбора записи HISTORY.";
                return false;
            }
            h.plate = parts[2];
            h.brand = parts[3];
            h.tariff.day_rate_kop = day_r;
            h.tariff.night_rate_kop = night_r;
            h.tariff.daily_cap_kop = cap_k;
            h.tariff.grace_min = static_cast<int>(grace);
            if (h.id > max_id) max_id = h.id;
            parsed.history.push_back(std::move(h));
        } else {
            out_error = "Неизвестный тип записи в файле хранилища.";
            return false;
        }
    }

    if (!has_header || !has_config) {
        out_error = "В файле хранилища отсутствуют обязательные секции заголовка или CONFIG.";
        return false;
    }

    parsed.next_id = max_id + 1;
    out_state = std::move(parsed);
    return true;
}

} // namespace parkuchet
