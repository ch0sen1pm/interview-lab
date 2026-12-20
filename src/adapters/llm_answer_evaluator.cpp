#include "interview/adapters/llm_answer_evaluator.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <stdexcept>
#include <string>

namespace interview {

namespace {

constexpr const char* kSystemPrompt =
    "你是一名严格的 C++ 面试官。给候选人的回答打分（0-100 的整数）并给出简短反馈。"
    "只输出一个 JSON 对象，格式为 {\"score\": 整数, \"feedback\": \"反馈\"}，"
    "不要输出任何解释，不要用 markdown 代码块包裹。";

std::string extract_json(const std::string& raw) {
    const auto begin = raw.find('{');
    const auto end = raw.find('}');

    if (begin == std::string::npos || end == std::string::npos || end < begin) {
        throw std::runtime_error("模型回复里没有找到 JSON 对象");
    }

    return raw.substr(begin, end - begin + 1);
}

} // namespace 


LlmAnswerEvaluator::LlmAnswerEvaluator(LlmClient& client) : client_(client) {}

Evaluation LlmAnswerEvaluator::evaluate(const Question& question, const Answer& answer) {
    const std::string user_prompt =
        "面试题：" + question.text + "\n候选人的回答：" + answer.text;

    const std::string raw= client_.complete(kSystemPrompt, user_prompt);

    try {
        const auto json = nlohmann::json::parse(extract_json(raw));

        Evaluation evaluation;
        evaluation.score = json.at("score").get<int>();
        evaluation.feedback = json.at("feedback").get<std::string>();

        evaluation.score = std::clamp(evaluation.score, 0, 100);

        return evaluation;
    } catch (const std::exception& e) {
        throw std::runtime_error(std::string("解析模型评分失败：") + e.what() +
                                "；原始回复：" + raw.substr(0, 200));
    }
}

} // namespace interview