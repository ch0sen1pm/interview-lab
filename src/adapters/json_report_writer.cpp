#include "interview/adapters/json_report_writer.hpp"


#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <system_error>
#include <utility>

#include <nlohmann/json.hpp>

namespace interview {

namespace {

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


} // namespace

void JsonReportWriter::write(const InterviewReport& report, const std::string& path) {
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

} // namespace interview