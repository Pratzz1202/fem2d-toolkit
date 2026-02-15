#include "fem2d/assembly/Assembler.h"

#include <Eigen/Dense>
#include <Eigen/Sparse>

#include <algorithm>
#include <cmath>
#include <functional>
#include <stdexcept>

namespace fem2d {

AssemblyResult Assembler::assemble(const Mesh& mesh, const std::vector<NodalForce>& loads)
{
  AssemblyResult result{};
  const int ndofs = mesh.numDofs();
  result.F = Eigen::VectorXd::Zero(ndofs);

  for (const auto& load : loads) {
    const auto& node = mesh.nodeById(load.node_id);
    result.F(node.dof_u) += load.fx;
    result.F(node.dof_v) += load.fy;
  }

  std::vector<Eigen::Triplet<double>> triplets;
  triplets.reserve(mesh.elements().size() * 64);

  for (const auto& elem_ptr : mesh.elements()) {
    Eigen::MatrixXd Ke;
    elem_ptr->stiffness(Ke);
    const auto edofs = mesh.elementDofs(*elem_ptr);

    const int n = static_cast<int>(edofs.size());
    for (int i = 0; i < n; ++i) {
      for (int j = 0; j < n; ++j) {
        triplets.emplace_back(edofs[static_cast<size_t>(i)],
                              edofs[static_cast<size_t>(j)], Ke(i, j));
      }
    }
  }

  result.K.resize(ndofs, ndofs);
  result.K.setFromTriplets(triplets.begin(), triplets.end(), std::plus<double>());

#ifndef NDEBUG
  if (result.K.nonZeros() > 0) {
    const double normK = result.K.norm();
    double max_diff = 0.0;
    for (int k = 0; k < result.K.outerSize(); ++k) {
      for (Eigen::SparseMatrix<double>::InnerIterator it(result.K, k); it; ++it) {
        const double v = it.value();
        const double vt = result.K.coeff(it.col(), it.row());
        const double d = std::abs(v - vt);
        if (d > max_diff) {
          max_diff = d;
        }
      }
    }
    if (normK > 0.0 && max_diff / normK > 1e-12) {
      throw std::runtime_error("Assembled K is not symmetric within tolerance.");
    }
  }

  for (int k = 0; k < result.K.outerSize(); ++k) {
    for (Eigen::SparseMatrix<double>::InnerIterator it(result.K, k); it; ++it) {
      if (it.row() == it.col() && it.value() < -1e-14) {
        throw std::runtime_error("Assembled K has negative diagonal entry.");
      }
    }
  }
#endif

  return result;
}

} // namespace fem2d
