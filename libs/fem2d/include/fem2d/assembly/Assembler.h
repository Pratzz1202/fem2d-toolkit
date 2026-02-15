#pragma once

#include "fem2d/model/Mesh.h"
#include "fem2d/model/Types.h"

#include <Eigen/Sparse>

namespace fem2d {

struct AssemblyResult {
  Eigen::SparseMatrix<double> K;
  Eigen::VectorXd F;
};

class Assembler {
public:
  static AssemblyResult assemble(const Mesh& mesh, const std::vector<NodalForce>& loads);
};

} // namespace fem2d
