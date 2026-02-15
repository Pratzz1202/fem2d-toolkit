#pragma once

#include "fem2d/model/Mesh.h"
#include "fem2d/model/Types.h"

#include <Eigen/Dense>

#include <vector>

namespace fem2d {

struct ElementResult {
  int id = -1;
  Strain strain;
  Stress stress;
  double von_mises = 0.0;
};

class PostProcessor {
public:
  static std::vector<ElementResult> compute(const Mesh& mesh, const Eigen::VectorXd& U);
};

} // namespace fem2d
