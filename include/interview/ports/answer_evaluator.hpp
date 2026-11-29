#pragma once

#include "interview/models.hpp"

namespace interview {

class AnswerEvaluator {
public:
    virtual ~AnswerEvaluator() = default;

    virtual Evaluation evaluate(const Question& question, const Answer& answer) = 0;
};

} // namespace interview