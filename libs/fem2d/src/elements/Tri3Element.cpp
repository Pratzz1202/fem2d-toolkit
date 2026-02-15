#include "fem2d/elements/Tri3Element.h"

#include "common/Logger.h"
#include "fem2d/mech/Constitutive.h"

#include <cmath>
#include <stdexcept>

namespace fem2d {

namespace {

double signedArea(const std::array<Eigen::Vector2d, 3>& X)
{
  const double x1 = X[0](0);
  const double y1 = X[0](1);
  const double x2 = X[1](0);
  const double y2 = X[1](1);
  const double x3 = X[2](0);
  const double y3 = X[2](1);
  return 0.5 * ((x2 - x1) * (y3 - y1) - (x3 - x1) * (y2 - y1));
}

} // namespace

Tri3Element::Tri3Element(int id, std::array<int, 3> node_ids,
                         std::array<Eigen::Vector2d, 3> X, const Material& material)
    : Element(id, material), node_ids_(node_ids), X_(X)
{
  constexpr double eps = 1e-12;
  double area = signedArea(X_);
  if (std::abs(area) <= eps) {
    throw std::runtime_error("Degenerate triangle element id=" + std::to_string(id) +
                             " area ~ 0");
  }

  if (area < 0.0) {
    std::swap(node_ids_[1], node_ids_[2]);
    std::swap(X_[1], X_[2]);
    area = -area;
    common::Logger::logf(common::LogLevel::Warn, "mesh",
                         "Tri3 element id={} had CW ordering; auto-corrected to CCW.", id);
  }

  area_ = area;
  computeB();
}

std::vector<int> Tri3Element::nodeIds() const
{
  return {node_ids_[0], node_ids_[1], node_ids_[2]};
}

void Tri3Element::computeB()
{
  const double x1 = X_[0](0);
  const double y1 = X_[0](1);
  const double x2 = X_[1](0);
  const double y2 = X_[1](1);
  const double x3 = X_[2](0);
  const double y3 = X_[2](1);

  const double b1 = y2 - y3;
  const double b2 = y3 - y1;
  const double b3 = y1 - y2;
  const double c1 = x3 - x2;
  const double c2 = x1 - x3;
  const double c3 = x2 - x1;

  const double inv2A = 1.0 / (2.0 * area_);

  B_.setZero();
  B_(0, 0) = b1;
  B_(0, 2) = b2;
  B_(0, 4) = b3;

  B_(1, 1) = c1;
  B_(1, 3) = c2;
  B_(1, 5) = c3;

  B_(2, 0) = c1;
  B_(2, 1) = b1;
  B_(2, 2) = c2;
  B_(2, 3) = b2;
  B_(2, 4) = c3;
  B_(2, 5) = b3;

  B_ *= inv2A;
}

void Tri3Element::stiffness(Eigen::MatrixXd& Ke) const
{
  Ke = Eigen::MatrixXd::Zero(6, 6);
  const auto& mat = material();
  const Eigen::Matrix3d D = constitutiveMatrix(mat.E, mat.nu, mat.model);
  Ke = mat.thickness * area_ * (B_.transpose() * D * B_);
}

void Tri3Element::strainStress(const Eigen::VectorXd& ue, Strain& eps, Stress& sig) const
{
  const auto& mat = material();
  const Eigen::Matrix3d D = constitutiveMatrix(mat.E, mat.nu, mat.model);
  const Eigen::Vector3d e = B_ * ue;
  const Eigen::Vector3d s = D * e;
  eps.ex = e(0);
  eps.ey = e(1);
  eps.gxy = e(2);
  sig.sx = s(0);
  sig.sy = s(1);
  sig.txy = s(2);
}

} // namespace fem2d
