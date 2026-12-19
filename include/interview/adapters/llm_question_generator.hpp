#pragma once

#include <cstddef>

#include "interview/ports/llm_client.hpp"
#include "interview/ports/question_generator.hpp"

namespace interview {

class LlmQuestionGenerator final : public QuestionGenerator {
public:
    explicit LlmQuestionGenerator(LlmClient& client);

    Question generate(const Resume& resume) override;

private:
    LlmClient& client_;
    std::size_t next_ = 1;
};

} // namespace interview