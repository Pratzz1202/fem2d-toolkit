#pragma once

#include "fem2d/model/Mesh.h"
#include "fem2d/model/Types.h"

#include <Eigen/Sparse>

#include <vector>

namespace fem2d {

struct DirichletSystem {
  Eigen::SparseMatrix<double> Kff;
  Eigen::VectorXd ff;
  Eigen::VectorXd u_fixed;
  std::vector<int> free_dofs;
  std::vector<int> fixed_dofs;
  std::vector<int> free_index;
};

DirichletSystem applyDirichlet(const Eigen::SparseMatrix<double>& K,
                               const Eigen::VectorXd& F,
                               const std::vector<DirichletBC>& bcs,
                               const Mesh& mesh);

Eigen::VectorXd expandSolution(const DirichletSystem& system,
                               const Eigen::VectorXd& u_free);

} // namespace fem2d
