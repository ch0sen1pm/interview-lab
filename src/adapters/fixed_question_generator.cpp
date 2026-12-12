#include "interview/adapters/fixed_question_generator.hpp"

#include <string>

namespace interview {

namespace {

bool contains(const std::string& text, const std::string& word) {
    return text.find(word) != std::string::npos;
}

} // namespace

FixedQuestionGenerator::FixedQuestionGenerator() {
    cpp_bank_ = {
        {"q1", "std::move 做了什么？什么情况下它不会真的移动？", "C++"},
        {"q2", "shared_ptr 的引用计数为什么是原子的？控制块里还有什么？", "C++"},
        {"q3", "vector 扩容为什么是 1.5 或 2 倍？移动构造为什么要求 noexcept？", "STL"},
        {"q4", "RAII 解决了什么问题？析构函数抛异常会怎样？", "C++"},
    };
    general_bank_ = {
        {"g1", "介绍一下你最近写的一个项目，最难的部分是什么？", "项目"},
        {"g2", "你如何定位一个偶发的线上问题？", "工程"},
    };
}

Question FixedQuestionGenerator::generate(const Resume& resume) {
    const auto& bank = contains(resume.skills, "C++") ? cpp_bank_ : general_bank_;

    const std::size_t index = next_ % bank.size();
    const std::size_t round = next_ / bank.size();
    ++ next_;

    Question question = bank[index];
    if (round > 0) {
        question.id += "-" + std::to_string(round + 1);
    }

    return question;
}

} // namespace interview