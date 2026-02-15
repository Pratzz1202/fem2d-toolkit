#pragma once

#include <Eigen/Sparse>

namespace cg {

struct CGResult {
  int iterations = 0;
  double residual_norm = 0.0;
  bool converged = false;
};

CGResult solve(const Eigen::SparseMatrix<double>& A, const Eigen::VectorXd& b,
               Eigen::VectorXd& x, int max_iters, double tol);

} // namespace cg
