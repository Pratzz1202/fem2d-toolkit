#include "fem2d/solver/Dirichlet.h"

#include <cmath>
#include <stdexcept>

namespace fem2d {

DirichletSystem applyDirichlet(const Eigen::SparseMatrix<double>& K,
                               const Eigen::VectorXd& F,
                               const std::vector<DirichletBC>& bcs,
                               const Mesh& mesh)
{
  const int ndofs = static_cast<int>(F.size());
  std::vector<bool> is_fixed(static_cast<size_t>(ndofs), false);
  Eigen::VectorXd u_fixed = Eigen::VectorXd::Zero(ndofs);

  for (const auto& bc : bcs) {
    const auto& node = mesh.nodeById(bc.node_id);
    if (bc.ux.has_value()) {
      const int dof = node.dof_u;
      if (is_fixed[static_cast<size_t>(dof)] &&
          std::abs(u_fixed(dof) - bc.ux.value()) > 1e-14) {
        throw std::runtime_error("Conflicting Dirichlet BC on ux for node " +
                                 std::to_string(bc.node_id));
      }
      is_fixed[static_cast<size_t>(dof)] = true;
      u_fixed(dof) = bc.ux.value();
    }
    if (bc.uy.has_value()) {
      const int dof = node.dof_v;
      if (is_fixed[static_cast<size_t>(dof)] &&
          std::abs(u_fixed(dof) - bc.uy.value()) > 1e-14) {
        throw std::runtime_error("Conflicting Dirichlet BC on uy for node " +
                                 std::to_string(bc.node_id));
      }
      is_fixed[static_cast<size_t>(dof)] = true;
      u_fixed(dof) = bc.uy.value();
    }
  }

  std::vector<int> free_index(static_cast<size_t>(ndofs), -1);
  std::vector<int> free_dofs;
  std::vector<int> fixed_dofs;
  free_dofs.reserve(static_cast<size_t>(ndofs));
  fixed_dofs.reserve(static_cast<size_t>(ndofs));

  int free_counter = 0;
  for (int i = 0; i < ndofs; ++i) {
    if (is_fixed[static_cast<size_t>(i)]) {
      fixed_dofs.push_back(i);
    } else {
      free_index[static_cast<size_t>(i)] = free_counter++;
      free_dofs.push_back(i);
    }
  }

  DirichletSystem system{};
  system.u_fixed = u_fixed;
  system.free_dofs = std::move(free_dofs);
  system.fixed_dofs = std::move(fixed_dofs);
  system.free_index = std::move(free_index);

  const int nfree = free_counter;
  system.ff = Eigen::VectorXd::Zero(nfree);

  for (int i = 0; i < ndofs; ++i) {
    const int fi = system.free_index[static_cast<size_t>(i)];
    if (fi >= 0) {
      system.ff(fi) = F(i);
    }
  }

  std::vector<Eigen::Triplet<double>> triplets;
  triplets.reserve(static_cast<size_t>(K.nonZeros()));

  for (int k = 0; k < K.outerSize(); ++k) {
    for (Eigen::SparseMatrix<double>::InnerIterator it(K, k); it; ++it) {
      const int r = it.row();
      const int c = it.col();
      const double val = it.value();
      const int rf = system.free_index[static_cast<size_t>(r)];
      const int cf = system.free_index[static_cast<size_t>(c)];

      if (rf >= 0 && cf >= 0) {
        triplets.emplace_back(rf, cf, val);
      } else if (rf >= 0 && cf < 0) {
        system.ff(rf) -= val * u_fixed(c);
      }
    }
  }

  system.Kff.resize(nfree, nfree);
  if (nfree > 0) {
    system.Kff.setFromTriplets(triplets.begin(), triplets.end(), std::plus<double>());
  }

  return system;
}

Eigen::VectorXd expandSolution(const DirichletSystem& system,
                               const Eigen::VectorXd& u_free)
{
  Eigen::VectorXd u_full = system.u_fixed;
  for (int dof : system.free_dofs) {
    const int fi = system.free_index[static_cast<size_t>(dof)];
    if (fi >= 0) {
      u_full(dof) = u_free(fi);
    }
  }
  return u_full;
}

} // namespace fem2d
