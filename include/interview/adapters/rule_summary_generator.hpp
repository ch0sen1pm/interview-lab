#pragma once

#include <string>
#include <vector>

#include "interview/ports/summary_generator.hpp"

namespace interview {
class RuleSummaryGenerator final : public SummaryGenerator {
public:
    std::string summarize(const std::vector<QAPair>& items) override;
};

} // namespace interview

