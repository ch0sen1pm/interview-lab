#pragma once

#include "interview/ports/answer_evaluator.hpp"
#include "interview/ports/llm_client.hpp"


namespace interview {

class LlmAnswerEvaluator final : public AnswerEvaluator {
public:
    explicit LlmAnswerEvaluator(LlmClient& client);

    Evaluation evaluate(const Question& question, const Answer& answer) override;

private:
    LlmClient& client_;
};

} // namespace interview 