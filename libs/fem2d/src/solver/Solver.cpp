#include "fem2d/solver/Solver.h"

#include "common/Logger.h"

#include <Eigen/SparseCholesky>

#include <cmath>
#include <stdexcept>

namespace fem2d {

SolveResult Solver::solve(const Mesh& mesh, const AssemblyResult& assembly,
                          const std::vector<DirichletBC>& bcs)
{
  SolveResult result{};
  const auto& K = assembly.K;
  const auto& F = assembly.F;

  const auto system = applyDirichlet(K, F, bcs, mesh);
  if (system.fixed_dofs.size() < 3) {
    common::Logger::log(common::LogLevel::Warn, "bc",
                        "Few Dirichlet constraints; system may be singular.");
  }
  Eigen::VectorXd u_free;

  if (system.Kff.rows() == 0) {
    u_free = Eigen::VectorXd::Zero(0);
  } else {
    Eigen::SimplicialLDLT<Eigen::SparseMatrix<double>> solver;
    solver.compute(system.Kff);
    if (solver.info() != Eigen::Success) {
      throw std::runtime_error("Factorization failed: likely insufficient BCs or inverted elements.");
    }
    u_free = solver.solve(system.ff);
    if (solver.info() != Eigen::Success) {
      throw std::runtime_error("Solve failed: system may be singular.");
    }
  }

  result.U = expandSolution(system, u_free);
  result.nnz = static_cast<int>(K.nonZeros());

  const Eigen::VectorXd r = K * result.U - F;
  result.residual_norm = r.norm();

  double max_disp = 0.0;
  for (const auto& node : mesh.nodes()) {
    const double ux = result.U(node.dof_u);
    const double uy = result.U(node.dof_v);
    const double mag = std::sqrt(ux * ux + uy * uy);
    if (mag > max_disp) {
      max_disp = mag;
    }
  }
  result.max_disp = max_disp;

  // Validate fixed dofs
  for (int dof : system.fixed_dofs) {
    if (std::abs(result.U(dof) - system.u_fixed(dof)) > 1e-14) {
      common::Logger::logf(common::LogLevel::Warn, "bc",
                           "Prescribed DOF {} not satisfied exactly.", dof);
    }
  }

  return result;
}

} // namespace fem2d
