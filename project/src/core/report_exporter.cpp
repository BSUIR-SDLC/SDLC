#include "core/report_exporter.h"
#include <sstream>

namespace parkuchet {

namespace {

std::string csvEscape(const std::string& v) {
    if (v.find_first_of(";\"\r\n") == std::string::npos) return v;
    std::string out = "\"";
    for (char c : v) {
        if (c == '"') out += "\"\"";
        else out.push_back(c);
    }
    out.push_back('"');
    return out;
}

} // namespace

std::string ReportExporter::exportCsvUtf8Bom(const std::vector<HistoryRecord>& records) {
    std::ostringstream oss;
    oss << "\xEF\xBB\xBF"; // UTF-8 BOM для корректного открытия кириллицы в Microsoft Excel
    oss << "Госномер;Марка;Въезд;Выезд;Длительность (мин);Тариф (дн/ноч/сут);Сумма (BYN)\r\n";
    for (const auto& h : records) {
        std::string tariff_str = formatKopeksByn(h.tariff.day_rate_kop) + "/" +
                                 formatKopeksByn(h.tariff.night_rate_kop) + "/" +
                                 formatKopeksByn(h.tariff.daily_cap_kop);
        oss << csvEscape(h.plate) << ";"
            << csvEscape(h.brand) << ";"
            << formatIsoMinutes(h.entry_min) << ";"
            << formatIsoMinutes(h.exit_min) << ";"
            << h.duration_min << ";"
            << tariff_str << ";"
            << formatKopeksByn(h.fee_kop) << "\r\n";
    }
    return oss.str();
}

std::string ReportExporter::formatShiftReport(const ShiftSummary& summary,
                                              const std::string& period_label) {
    std::ostringstream oss;
    oss << "СМЕННЫЙ ОТЧЁТ — «ПаркУчёт» 1.0\r\n"
        << "Период: " << period_label << "\r\n"
        << "----------------------------------------\r\n"
        << "Вместимость стоянки:      " << summary.capacity << " мест\r\n"
        << "Автомобилей на стоянке:   " << summary.active_count << "\r\n"
        << "Свободных мест:           " << summary.free_spots << "\r\n"
        << "Завершённых выездов:      " << summary.exits_count << "\r\n"
        << "Средняя длительность:     " << summary.avg_duration_min << " мин\r\n"
        << "Итоговая выручка:         " << formatKopeksByn(summary.revenue_kop) << " BYN\r\n";
    return oss.str();
}

} // namespace parkuchet
