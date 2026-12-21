#pragma once

#include "interview/ports/llm_client.hpp"
#include "interview/ports/summary_generator.hpp"

namespace interview {

class LlmSummaryGenerator final : public SummaryGenerator {
public:
    explicit LlmSummaryGenerator(LlmClient& client);

    std::string summarize(const std::vector<QAPair>& items) override;

private:
    LlmClient& client_;
};


} // namespace interview