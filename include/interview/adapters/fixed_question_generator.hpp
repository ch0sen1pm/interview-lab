#pragma once

#include <cstddef>
#include <vector>

#include "interview/ports/question_generator.hpp"

namespace interview {

class FixedQuestionGenerator final : public QuestionGenerator {
public:
    FixedQuestionGenerator();

    Question generate(const Resume& resume) override;

private:
    std::vector<Question> cpp_bank_;
    std::vector<Question> general_bank_;
    std::size_t next_ = 0;
};

} // namespace interview