#pragma once

#include <string>

#include "interview/ports/report_writer.hpp"

namespace interview {

class JsonReportWriter final : public ReportWriter {
public:
    void write(const InterviewReport& report, const std::string& path) override;
};


} // namespace interview