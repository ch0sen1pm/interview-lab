#pragma once

#include "interview/models.hpp"

#include <string>

namespace interview {

class ResumeParser {
public:
    virtual ~ResumeParser() = default;

    virtual Resume parse(const std::string& path) = 0;

};


} // namespace interview