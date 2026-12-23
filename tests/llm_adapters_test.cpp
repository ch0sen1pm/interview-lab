#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <utility>


#include "interview/adapters/llm_answer_evaluator.hpp"
#include "interview/adapters/llm_question_generator.hpp"
#include "interview/adapters/llm_summary_generator.hpp"

namespace {

class FakeLlmClient final : public interview::LlmClient {
public:
    explicit FakeLlmClient(std::string reply) : reply_(std::move(reply)) {};

    std::string complete(const std::string&, const std::string&) override {
        ++ calls;
        return reply_;
    }

    int calls = 0;

private:
    std::string reply_;
};

TEST(LlmQuestionGeneratorTest, ParsesJsonAndNumbersIds) {
    FakeLlmClient client(R"({"text": "std::move 做了什么？", "topic": "C++"})");
    interview::LlmQuestionGenerator generator(client);

    interview::Resume resume;
    const auto first = generator.generate(resume);
    const auto second = generator.generate(resume);

    EXPECT_EQ(first.text, "std::move 做了什么？");
    EXPECT_EQ(first.topic, "C++");
    EXPECT_EQ(first.id, "q1");      
    EXPECT_EQ(second.id, "q2");    
    EXPECT_EQ(client.calls, 2);     
}

TEST(LlmQuestionGeneratorTest, StripsMarkdownCodeFence) {
    FakeLlmClient client("```json\n{\"text\": \"题目\", \"topic\": \"STL\"}\n```");
    interview::LlmQuestionGenerator generator(client);

    const auto question = generator.generate(interview::Resume{});
    EXPECT_EQ(question.text, "题目");
    EXPECT_EQ(question.topic, "STL");
}

TEST(LlmAnswerEvaluatorTest, ClampsScoreToRange) {
    interview::Question question;
    interview::Answer answer;
    
    {
        FakeLlmClient client(R"({"score": 120, "feedback": "很好"})");
        interview::LlmAnswerEvaluator evaluator(client);
        EXPECT_EQ(evaluator.evaluate(question, answer).score, 100);
    }

    {
        FakeLlmClient client(R"({"score": -5, "feedback": "很差"})");
        interview::LlmAnswerEvaluator evaluator(client);
        EXPECT_EQ(evaluator.evaluate(question, answer).score, 0);
    }
}

TEST(LlmAnswerEvaluatorTest, ThrowOnInvalidJson) {
    FakeLlmClient client("not a json");
    interview::LlmAnswerEvaluator evaluator(client);
    EXPECT_THROW(evaluator.evaluate(interview::Question{}, interview::Answer{}),
                 std::runtime_error);
}

TEST(LlmSummaryGeneratorTest, SkipsClientWhenNoItems) {
    FakeLlmClient client("不应该被调用");
    interview::LlmSummaryGenerator summary(client);

    const std::string result = summary.summarize({});
    EXPECT_FALSE(result.empty());
    EXPECT_EQ(client.calls, 0);
}


} // namespace 