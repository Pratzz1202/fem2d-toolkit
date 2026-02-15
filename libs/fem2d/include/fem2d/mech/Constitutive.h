#pragma once

#include "fem2d/model/Types.h"

#include <Eigen/Dense>

namespace fem2d {

Eigen::Matrix3d constitutiveMatrix(double E, double nu, PlaneModel model);

} // namespace fem2d
