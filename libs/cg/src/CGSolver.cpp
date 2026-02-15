#include "cg/CGSolver.h"

#include <cmath>

namespace cg {

CGResult solve(const Eigen::SparseMatrix<double>& A, const Eigen::VectorXd& b,
               Eigen::VectorXd& x, int max_iters, double tol)
{
  CGResult result{};
  const int n = static_cast<int>(b.size());
  if (x.size() != n) {
    x = Eigen::VectorXd::Zero(n);
  }

  Eigen::VectorXd r = b - A * x;
  Eigen::VectorXd p = r;
  double rsold = r.dot(r);
  const double tol2 = tol * tol;

  if (rsold <= tol2) {
    result.converged = true;
    result.residual_norm = std::sqrt(rsold);
    return result;
  }

  for (int i = 0; i < max_iters; ++i) {
    const Eigen::VectorXd Ap = A * p;
    const double alpha = rsold / p.dot(Ap);
    x = x + alpha * p;
    r = r - alpha * Ap;
    const double rsnew = r.dot(r);
    result.iterations = i + 1;

    if (rsnew <= tol2) {
      result.converged = true;
      result.residual_norm = std::sqrt(rsnew);
      return result;
    }

    p = r + (rsnew / rsold) * p;
    rsold = rsnew;
  }

  result.converged = false;
  result.residual_norm = std::sqrt(rsold);
  return result;
}

} // namespace cg
