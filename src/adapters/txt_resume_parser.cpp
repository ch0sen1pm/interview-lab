#include "interview/adapters/txt_resume_parser.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace interview {
namespace {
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
} // namespace 

Resume TxtResumeParser::parse(const std::string& path) {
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

} // namespace interview


