#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "interview/models.hpp"
#include "interview/ports/answer_evaluator.hpp"
#include "interview/ports/question_generator.hpp"
#include "interview/ports/report_writer.hpp"
#include "interview/ports/summary_generator.hpp"
#include "interview/ports/resume_parser.hpp"
#include "interview/session.hpp"
#include "interview/orchestrator.hpp"

namespace {

using interview::Answer;
using interview::Evaluation;
using interview::InterviewReport;
using interview::QAPair;
using interview::Question;
using interview::ReportWriter;

// ---------------------------------------------------------------------------
// 结构映射：内存里的 C++ 结构 -> JSON 对象
//
// 单独拎出来的理由是"两件事别混"：
//   - 映射：字段叫什么、chrono::seconds 怎么表示成整数（会随需求变）
//   - 落盘：建目录、开文件流、查错误（会随目的地变）
// 混在一个函数里，改格式要动写文件的代码，改目的地要动格式代码。
// ---------------------------------------------------------------------------

nlohmann::json to_json(const QAPair& pair) {
    return nlohmann::json{
        {"question",
         {{"id", pair.question.id}, {"text", pair.question.text}, {"topic", pair.question.topic}}},
        {"answer",
         {{"question_id", pair.answer.question_id},
          {"text", pair.answer.text},
          {"duration_seconds", pair.answer.duration.count()}}},
        {"evaluation", {{"score", pair.evaluation.score}, {"feedback", pair.evaluation.feedback}}},
    };
}

nlohmann::json to_json(const InterviewReport& report) {
    // 关键：显式建成数组。json 的默认值是 null，忘了这行空报告会输出 "items": null，
    // 下游当数组用就会崩。
    nlohmann::json items = nlohmann::json::array();
    for (const auto& item : report.items) {
        items.push_back(to_json(item));
    }

    return nlohmann::json{
        {"candidate", report.candidate},
        {"role", report.role},
        {"overall_score", report.overall_score},
        {"summary", report.summary},
        {"items", std::move(items)},
    };
}

bool match_field(const std::string& line, const std::string& key, std::string& out) {
    const std::string full_width = key + "：";
    const std::string half_width = key + ":";

    if (line.rfind(full_width, 0) == 0) {
        out = line.substr(full_width.size());
        return true;
    }
    if (line.rfind(half_width, 0) == 0) {
        out = line.substr(half_width.size());
        return true;
    }

    return false;
}

// ---------------------------------------------------------------------------
// 适配器：唯一知道"报告是 JSON、写到磁盘上"这种细节的地方
// ---------------------------------------------------------------------------

class JsonReportWriter final : public ReportWriter {
public:
    void write(const InterviewReport& report, const std::string& path) override {
        namespace fs = std::filesystem;
        const fs::path target{path};

        if (target.has_parent_path()) {
            // error_code 版：失败不抛，交给我检查。与下面 ofstream 的风格一致，
            // 整个函数只有一种错误传递方式（抛 runtime_error）。
            std::error_code ec;
            fs::create_directories(target.parent_path(), ec);
            if (ec) {
                throw std::runtime_error("建目录失败：" + target.parent_path().string() + "（" +
                                         ec.message() + "）");
            }
        }

        std::ofstream out{target};
        if (!out) {
            throw std::runtime_error("打不开文件：" + path);
        }

        out << to_json(report).dump(2) << '\n';
        if (!out) {
            throw std::runtime_error("写入失败：" + path);
        }
    }
};

class TextResumeParser final : public interview::ResumeParser {
public:
    interview::Resume parse(const std::string& path) override {
        std::ifstream in{path};
        if (!in) {
            throw std::runtime_error("打不开简历：" + path);
        }

        interview::Resume resume;
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            resume.raw_text += line;
            resume.raw_text += '\n';

            std::string value; 
            if (match_field(line, "姓名", value))      { resume.name = value; }
            else if (match_field(line, "学历", value)) { resume.education = value; }
            else if (match_field(line, "技能", value)) { resume.skills += value + '\n'; }
            else if (match_field(line, "项目", value)) { resume.projects += value + '\n'; }

        }

        if (!resume.skills.empty() && resume.skills.back() == '\n') {
            resume.skills.pop_back();
        }
        if (!resume.projects.empty() && resume.projects.back() == '\n') {
            resume.projects.pop_back();
        }

        return resume;
    }
};

// 契约验证用：这个函数只认识抽象，不出现 JsonReportWriter。
void save_report(ReportWriter& writer, const InterviewReport& report, const std::string& path) {
    writer.write(report, path);
}

// ---------------------------------------------------------------------------
// 其他端口的桩，用来把流程串起来（后面会被真实实现替换）
// ---------------------------------------------------------------------------

class StubEvaluator final : public interview::AnswerEvaluator {
public:
    Evaluation evaluate(const Question&, const Answer&) override {
        Evaluation result;
        result.score = 88;
        result.feedback = "stub 实现";
        return result;
    }
};

class StubQuestionGenerator final : public interview::QuestionGenerator {
public:
    Question generate(const interview::Resume&) override {
        Question result;
        result.id = "q2";
        result.text = "请介绍下 std::move 的用途";
        result.topic = "C++";
        return result;
    }
};

class StubSummaryGenerator final : public interview::SummaryGenerator {
public:
    std::string summarize(const std::vector<QAPair>& items) override {
        return "共 " + std::to_string(items.size()) + " 题";
    }
};

} // namespace

int main() {
    Answer a;
    a.question_id = "q1";
    a.text = "hello";
    a.duration = std::chrono::seconds{42};

    std::printf("%s: %s (%lld s)\n", a.question_id.c_str(), a.text.c_str(),
                static_cast<long long>(a.duration.count()));

    Question q;
    q.id = "q1";
    q.text = "std::move 做了什么";
    q.topic = "C++";

    Evaluation e;
    e.score = 80;
    e.feedback = "方向对，细节不够";

    std::printf("[%s] %s -> %d\n", q.topic.c_str(), q.text.c_str(), e.score);

    QAPair pair{q, a, e};

    InterviewReport report;
    report.candidate = "Xjuner";
    report.role = "C++ 后端";
    report.items.push_back(pair);
    report.overall_score = 80;
    report.summary = "整体不错";

    std::printf("%s / %s：%d 题，总分 %d\n", report.candidate.c_str(), report.role.c_str(),
                static_cast<int>(report.items.size()), report.overall_score);

    StubEvaluator evaluator;
    const auto evaluated = evaluator.evaluate(q, a);
    std::printf("评分 %d: %s\n", evaluated.score, evaluated.feedback.c_str());

    interview::Resume resume;
    resume.name = "Xjuner";
    resume.skills = "C++";

    StubQuestionGenerator generator;
    const auto generated = generator.generate(resume);
    std::printf("题目： %s\n", generated.text.c_str());

    StubSummaryGenerator summary_stub;
    std::printf("总结：%s\n", summary_stub.summarize(report.items).c_str());

    // -----------------------------------------------------------------------
    // 报告导出 + 四条验收
    // -----------------------------------------------------------------------

    JsonReportWriter writer;

    // 验收 1：正常路径。注意调用点只认识 ReportWriter&，看不到具体类型。
    save_report(writer, report, "out/report.json");
    std::printf("报告已写入 out/report.json\n");

    // 验收 2：空报告。items 为空时必须是 []，不是 null。
    InterviewReport empty;
    empty.candidate = "Xjuner";
    empty.role = "C++ 后端";
    save_report(writer, empty, "out/empty.json");
    std::printf("空报告已写入 out/empty.json\n");

    // 验收 3：同一路径连写两次。ofstream 默认截断，第二次必须是覆盖而不是追加。
    save_report(writer, report, "out/report.json");
    std::printf("重复写入 out/report.json（应为覆盖）\n");

    // 验收 4：非法路径。核心层抛异常，由调用方决定怎么处理。
    try {
        save_report(writer, report, "Z:\\nope\\x.json");
        std::printf("非法路径竟然成功了，验收失败\n");
    } catch (const std::exception& ex) {
        std::printf("预期内失败：%s\n", ex.what());
    }

    TextResumeParser parser;
    const auto parsed = parser.parse("data/resume.txt");
    std::printf("原文 %d 字节，前两行：\n%s\n",
                static_cast<int>(parsed.raw_text.size()),
                parsed.raw_text.substr(0, parsed.raw_text.find('\n', parsed.raw_text.find('\n') + 1)).c_str());

    std::printf("姓名：%s\n", parsed.name.c_str());
    std::printf("学历：%s\n", parsed.education.c_str());
    std::printf("技能：%s\n", parsed.skills.c_str());
    std::printf("项目：%s\n", parsed.projects.c_str());

    try {
        parser.parse("data/notexist.txt");
        std::printf("文件不存在竟然没抛，验收失败\n");
    } catch (const std::exception& ex) {
        std::printf("预期内失败：%s\n", ex.what());
    }

    const auto plain = parser.parse("data/plain.txt");
    std::printf("plain: 姓名=[%s] 技能=[%s] 原文 %d 字节\n", plain.name.c_str(),
                plain.skills.c_str(), static_cast<int>(plain.raw_text.size()));

    interview::InterviewSession session(resume, "C++ 后端");

    try {
        session.build_report();
    } catch (const std::exception& ex) {
        std::printf("预期内失败：%s\n", ex.what());
    }

    session.begin_questions();
    session.ask(generated);

    interview::Answer first_answer;
    first_answer.question_id = generated.id;
    first_answer.text = "std::move 只做类型转换，真正的移动发生在移动构造里";
    const auto idx = session.submit(first_answer);
    session.score(idx, evaluated);

    try {
        session.submit(first_answer);
    } catch (const std::exception& ex) {
        std::printf("预期内失败：%s\n", ex.what());
    }

    session.ask(generated);
    try {
        session.finish_questions();
    } catch (const std::exception& ex) {
        std::printf("预期内失败：%s\n", ex.what());
    }

    interview::Answer second_answer;
    second_answer.question_id = generated.id;
    second_answer.text = "扩容时用移动构造把元素搬到新内存，所以移动构造要 noexcept";
    const auto idx2 = session.submit(second_answer);
    session.score(idx2, evaluated);

    session.finish_questions();
    session.finish();

    const auto session_report = session.build_report();

    std::printf("会话报告：%s / %d 题，总分 %d / 阶段 %s\n", session_report.role.c_str(),
                static_cast<int>(session_report.items.size()), session_report.overall_score,
                interview::to_string(session.stage()));
    std::printf("第一条：%s（%d 分）\n", session_report.items[0].question.id.c_str(),
                session_report.items[0].evaluation.score);


    interview::InterviewSession flow_session(resume, "C++ 后端");
    StubEvaluator flow_evaluator;
    StubQuestionGenerator flow_generator;
    StubSummaryGenerator flow_summary;

    interview::InterviewOrChestrator orchestrator(flow_session, flow_generator,
                                                  flow_evaluator, flow_summary, 3);

    try {
        orchestrator.report();
    } catch (const std::exception& ex) {
        std::printf("预期内失败：%s\n", ex.what());
    }

    interview::Action action = orchestrator.start();
    std::printf("提问：%s\n", action.text.c_str());

    int round = 1;

    while (action.type == interview::ActionType::kAskQuestion) {
        action = orchestrator.submit_answer("这是一段示例回答，用来验证流程推进。", std::chrono::seconds{30});
        
        if (action.type == interview::ActionType::kAskQuestion) {
            std::printf("提问：%s\n", action.text.c_str());
        }
        ++ round;
    }
    
    const auto& flow_report = orchestrator.report();
    std::printf("全流程结束：%d 题，总分 %d，总结：%s\n",
                static_cast<int>(flow_report.items.size()), flow_report.overall_score,
                flow_report.summary.c_str());

    return 0;
}
