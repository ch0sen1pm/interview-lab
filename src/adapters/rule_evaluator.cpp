#include "interview/adapters/rule_evaluator.hpp"

#include <string>
#include <vector>

namespace interview {

namespace {

constexpr int kBaseScore = 50;

const std::vector<std::string> kKeyWords = {
    "move", "RAII", "拷贝", "移动", "析构", "生命周期", "线程", "锁",
    "复杂度", "内存", "异常", "指针", "引用", "noexcept",
};

std::size_t utf8_length(const std::string& text) {
    std::size_t count = 0;
    for (unsigned char ch : text) {
        if ((ch & 0xC0) != 0x80) {
            ++count;
        }
    }
    return count;
}

} // namespace 

Evaluation RuleEvaluator::evaluate(const Question&, const Answer& answer) {
    Evaluation result;

    const std::size_t length = utf8_length(answer.text);
    int length_score = 0;
    if (length >= 10)  { length_score = 5; }
    if (length >= 30)  { length_score = 10; }
    if (length >= 80)  { length_score = 15; }

    int keyword_score = 0;
    for (const auto& word : kKeyWords) {
        if (answer.text.find(word) != std::string::npos) {
            keyword_score += 5;
        }
    }
    if (keyword_score > 25) { keyword_score = 25; }

    result.score = kBaseScore + length_score + keyword_score;
    if (result.score > 100) { 
        result.score = 100; 
    }

     if (result.score < 60) {
        result.feedback = "回答太简略，建议补充原理和适用场景。";
    } else if (result.score < 80) {
        result.feedback = "方向对，但缺少关键细节（比如底层实现或边界情况）。";
    } else {
        result.feedback = "内容比较完整，可以再补一句权衡或反例。";
    }

    return result;
}


} // namespace interview