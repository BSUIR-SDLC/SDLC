#pragma once

#include "core/types.h"
#include <string>
#include <vector>

namespace parkuchet {

class ReportExporter {
public:
    static std::string exportCsvUtf8Bom(const std::vector<HistoryRecord>& records);
    static std::string formatShiftReport(const ShiftSummary& summary,
                                         const std::string& period_label);
};

} // namespace parkuchet
