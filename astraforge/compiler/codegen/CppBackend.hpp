#pragma once

#include "../ast/AST.hpp"
#include <string>

namespace astra {

class CppBackend {
public:
    std::string generate(const Program& program) const;
};

}  // namespace astra
