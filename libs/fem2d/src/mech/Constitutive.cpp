#include "fem2d/mech/Constitutive.h"

#include <stdexcept>

namespace fem2d {

Eigen::Matrix3d constitutiveMatrix(double E, double nu, PlaneModel model)
{
  if (model == PlaneModel::PlaneStress) {
    const double factor = E / (1.0 - nu * nu);
    Eigen::Matrix3d D = Eigen::Matrix3d::Zero();
    D(0, 0) = 1.0;
    D(0, 1) = nu;
    D(1, 0) = nu;
    D(1, 1) = 1.0;
    D(2, 2) = (1.0 - nu) / 2.0;
    return factor * D;
  }
  if (model == PlaneModel::PlaneStrain) {
    const double factor = E / ((1.0 + nu) * (1.0 - 2.0 * nu));
    Eigen::Matrix3d D = Eigen::Matrix3d::Zero();
    D(0, 0) = 1.0 - nu;
    D(0, 1) = nu;
    D(1, 0) = nu;
    D(1, 1) = 1.0 - nu;
    D(2, 2) = (1.0 - 2.0 * nu) / 2.0;
    return factor * D;
  }
  throw std::runtime_error("Unsupported plane model");
}

} // namespace fem2d
