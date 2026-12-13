#include "interview/adapters/rule_summary_generator.hpp"

#include <algorithm>
#include <string>
#include <cmath>

namespace interview {

std::string RuleSummaryGenerator::summarize(const std::vector<QAPair>& items) {
    if (items.empty()) {
        return "本次面试没有完成任何题目。";
    }

    int sum = 0;

    std::string weakest_topic;
    int weakest_score = 101;

    for (const auto& item : items) {
        sum += item.evaluation.score;
        if (item.evaluation.score < weakest_score) {
            weakest_score = item.evaluation.score;
            weakest_topic = item.question.topic;
        }
    }

    const int average = static_cast<int>(
        std::lround(static_cast<double>(sum) / static_cast<double>(items.size())));
    std::string summary = "共 " + std::to_string(items.size()) + " 题，平均 " +
                          std::to_string(average) + " 分。";

    if (!weakest_topic.empty() && weakest_score < 70) {
        summary += "最需要加强的是「" + weakest_topic + "」方向。";
    }

    return summary;
}


} // namespace interview