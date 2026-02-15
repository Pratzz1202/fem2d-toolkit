#pragma once

#include "fem2d/assembly/Assembler.h"
#include "fem2d/model/Mesh.h"
#include "fem2d/model/Types.h"
#include "fem2d/solver/Dirichlet.h"

#include <Eigen/Sparse>

namespace fem2d {

struct SolveResult {
  Eigen::VectorXd U;
  double residual_norm = 0.0;
  double max_disp = 0.0;
  int nnz = 0;
};

class Solver {
public:
  static SolveResult solve(const Mesh& mesh, const AssemblyResult& assembly,
                           const std::vector<DirichletBC>& bcs);
};

} // namespace fem2d
