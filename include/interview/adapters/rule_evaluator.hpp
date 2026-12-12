#pragma once

#include "interview/ports/answer_evaluator.hpp"

namespace interview {

class RuleEvaluator final : public AnswerEvaluator {
public:
    Evaluation evaluate(const Question& question, const Answer& answer) override;
};

} // namespace interview