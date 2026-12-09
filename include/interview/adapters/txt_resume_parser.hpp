#pragma once

#include "interview/ports/resume_parser.hpp"


namespace interview {

class TxtResumeParser final : public ResumeParser {
public:
    Resume parse(const std::string& path) override;
};

} // namespace interview