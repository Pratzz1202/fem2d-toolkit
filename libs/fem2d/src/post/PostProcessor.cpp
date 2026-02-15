#include "fem2d/post/PostProcessor.h"

#include <cmath>

namespace fem2d {

std::vector<ElementResult> PostProcessor::compute(const Mesh& mesh, const Eigen::VectorXd& U)
{
  std::vector<ElementResult> results;
  results.reserve(mesh.elements().size());

  for (const auto& elem_ptr : mesh.elements()) {
    const auto edofs = mesh.elementDofs(*elem_ptr);
    Eigen::VectorXd ue(static_cast<int>(edofs.size()));
    for (size_t i = 0; i < edofs.size(); ++i) {
      ue(static_cast<int>(i)) = U(edofs[i]);
    }

    Strain eps{};
    Stress sig{};
    elem_ptr->strainStress(ue, eps, sig);

    const auto& mat = elem_ptr->material();
    double vm = 0.0;
    if (mat.model == PlaneModel::PlaneStrain) {
      const double sz = mat.nu * (sig.sx + sig.sy);
      const double t1 = sig.sx - sig.sy;
      const double t2 = sig.sy - sz;
      const double t3 = sz - sig.sx;
      vm = std::sqrt(0.5 * (t1 * t1 + t2 * t2 + t3 * t3) + 3.0 * sig.txy * sig.txy);
    } else {
      vm = std::sqrt(sig.sx * sig.sx - sig.sx * sig.sy + sig.sy * sig.sy +
                     3.0 * sig.txy * sig.txy);
    }

    ElementResult er{};
    er.id = elem_ptr->id();
    er.strain = eps;
    er.stress = sig;
    er.von_mises = vm;
    results.push_back(er);
  }

  return results;
}

} // namespace fem2d
