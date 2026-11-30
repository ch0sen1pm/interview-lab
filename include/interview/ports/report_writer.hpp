#pragma once

#include <string>

#include "interview/models.hpp"

namespace interview {

class ReportWriter {
public:
    virtual ~ReportWriter() = default;

    virtual void write(const InterviewReport& report, const std::string& path) = 0;
};

} // namespace interview
