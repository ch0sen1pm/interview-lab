#include "interview/adapters/llm_summary_generator.hpp"

#include <stdexcept>
#include <string>

namespace interview {

namespace {

std::string format_items(const std::vector<QAPair>& items) {
    std::string text;

    for (const auto& item : items) {
        text += "题目：" + item.question.text + "\n";
        text += "回答：" + item.answer.text + "\n";
        text += "得分：" + std::to_string(item.evaluation.score) + "\n";
        text += "评语：" + item.evaluation.feedback + "\n\n";
    }

    return text;
}

} // namespace 

LlmSummaryGenerator::LlmSummaryGenerator(LlmClient& client) : client_(client) {}

std::string LlmSummaryGenerator::summarize(const std::vector<QAPair>& items) {
    constexpr const char* kSystemPrompt =
        "你是一名 C++ 面试官。根据下面这场面试的问答记录，写一段简短的中文总结："
        "先给总体评价，再指出最需要加强的 1-2 个方面。"
        "只输出总结正文，不要 markdown，不要标题。";

    if (items.empty()) {
        return "本次面试没有完成任何题目。";
    }

    const std::string raw = client_.complete(kSystemPrompt, format_items(items));
    if (raw.empty()) {
        throw std::runtime_error("模型返回了空的总结");
    }

    return raw;
}

} // namespace interview