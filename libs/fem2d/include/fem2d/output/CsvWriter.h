#pragma once

#include "fem2d/model/Mesh.h"

#include <Eigen/Dense>

#include <string>

namespace fem2d {

class CsvWriter {
public:
  static void write(const std::string& path, const Mesh& mesh, const Eigen::VectorXd& U);
};

} // namespace fem2d
