#pragma once

#include "interview/models.hpp"
#include <string>
#include <vector>

namespace interview {

class SummaryGenerator {
public:
    virtual ~SummaryGenerator() = default;

    virtual std::string summarize(const std::vector<QAPair>& items) = 0;
};

} // namespace interview