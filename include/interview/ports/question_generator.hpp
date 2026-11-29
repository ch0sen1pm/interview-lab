#pragma once

#include "interview/models.hpp"

namespace interview {

class QuestionGenerator {
public:
    virtual ~QuestionGenerator() = default;

    virtual Question generate(const Resume& resume) = 0;
};
    
} // namespace interview