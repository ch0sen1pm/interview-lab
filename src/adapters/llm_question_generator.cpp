#include "interview/adapters/llm_question_generator.hpp"

#include <nlohmann/json.hpp>

#include <stdexcept>
#include <string>

namespace interview {

namespace {

constexpr const char* kSystemPrompt =
    "你是一名经验丰富的 C++ 面试官。根据候选人的简历生成一道有区分度的技术面试题。"
    "只输出一个 JSON 对象，格式为 {\"text\": \"题目内容\", \"topic\": \"主题\"}，"
    "不要输出任何解释，不要用 markdown 代码块包裹。";

std::string strip_code_fence(const std::string& raw) {
    const auto begin = raw.find('{');
    const auto end = raw.find('}');
    if (begin == std::string::npos || end == std::string::npos || end < begin) {
        throw std::runtime_error("模型回复里没有找到 JSON 对象");
    }
    return raw.substr(begin, end - begin + 1);
} 

} // namespace

LlmQuestionGenerator::LlmQuestionGenerator(LlmClient& client) : client_(client) {}

Question LlmQuestionGenerator::generate(const Resume& resume) {
    const std::string user_prompt = "候选人技能：" + resume.skills + "\n项目经历：" + resume.projects;

    const std::string raw = client_.complete(kSystemPrompt, user_prompt);

    try {
        const auto json = nlohmann::json::parse(strip_code_fence(raw));

        Question question;
        question.id = "q" + std::to_string(next_ ++);
        question.text = json.at("text").get<std::string>();
        question.topic = json.at("topic").get<std::string>();

        if (question.text.empty()) {
            throw std::runtime_error("模型返回的题目文本为空");
        }

        return question;
    } catch (const std::exception& e) {
        throw std::runtime_error(std::string("解析模型出题结果失败：") + e.what() +
                                "；原始回复：" + raw.substr(0, 200));
    }

}


} // namespace interview