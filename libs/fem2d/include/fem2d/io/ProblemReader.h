#pragma once

#include "fem2d/model/Types.h"

#include <string>

namespace fem2d {

class ProblemReader {
public:
  static Problem read(const std::string& path);
};

} // namespace fem2d
