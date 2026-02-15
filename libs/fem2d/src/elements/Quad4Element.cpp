#include "fem2d/elements/Quad4Element.h"

#include "fem2d/mech/Constitutive.h"

#include <cmath>
#include <stdexcept>

namespace fem2d {

Quad4Kinematics quad4_kinematics(double xi, double eta,
                                 const std::array<Eigen::Vector2d, 4>& X)
{
  Quad4Kinematics k{};
  k.N(0) = 0.25 * (1.0 - xi) * (1.0 - eta);
  k.N(1) = 0.25 * (1.0 + xi) * (1.0 - eta);
  k.N(2) = 0.25 * (1.0 + xi) * (1.0 + eta);
  k.N(3) = 0.25 * (1.0 - xi) * (1.0 + eta);

  k.dN_dxi(0) = -0.25 * (1.0 - eta);
  k.dN_dxi(1) = 0.25 * (1.0 - eta);
  k.dN_dxi(2) = 0.25 * (1.0 + eta);
  k.dN_dxi(3) = -0.25 * (1.0 + eta);

  k.dN_deta(0) = -0.25 * (1.0 - xi);
  k.dN_deta(1) = -0.25 * (1.0 + xi);
  k.dN_deta(2) = 0.25 * (1.0 + xi);
  k.dN_deta(3) = 0.25 * (1.0 - xi);

  double dx_dxi = 0.0;
  double dx_deta = 0.0;
  double dy_dxi = 0.0;
  double dy_deta = 0.0;

  for (int i = 0; i < 4; ++i) {
    const auto& Xi = X[static_cast<size_t>(i)];
    dx_dxi += k.dN_dxi(i) * Xi(0);
    dx_deta += k.dN_deta(i) * Xi(0);
    dy_dxi += k.dN_dxi(i) * Xi(1);
    dy_deta += k.dN_deta(i) * Xi(1);
  }

  k.J(0, 0) = dx_dxi;
  k.J(0, 1) = dx_deta;
  k.J(1, 0) = dy_dxi;
  k.J(1, 1) = dy_deta;

  k.detJ = k.J.determinant();
  if (!(k.detJ > 0.0)) {
    throw std::runtime_error(
        "Quad4 element has non-positive detJ (inverted or degenerate). Check node ordering and geometry.");
  }

  k.invJ = k.J.inverse();

  for (int i = 0; i < 4; ++i) {
    const Eigen::Vector2d dN_parent(k.dN_dxi(i), k.dN_deta(i));
    const Eigen::Vector2d dN_phys = k.invJ.transpose() * dN_parent;
    k.dN_dx(i) = dN_phys(0);
    k.dN_dy(i) = dN_phys(1);
  }

  k.B.setZero();
  for (int i = 0; i < 4; ++i) {
    const int cu = 2 * i;
    const int cv = 2 * i + 1;
    k.B(0, cu) = k.dN_dx(i);
    k.B(1, cv) = k.dN_dy(i);
    k.B(2, cu) = k.dN_dy(i);
    k.B(2, cv) = k.dN_dx(i);
  }

  return k;
}

Quad4Element::Quad4Element(int id, std::array<int, 4> node_ids,
                           std::array<Eigen::Vector2d, 4> X, const Material& material)
    : Element(id, material), node_ids_(node_ids), X_(X)
{
  // Validate detJ at Gauss points by calling quad4_kinematics
  const double g = 1.0 / std::sqrt(3.0);
  const double pts[2] = {-g, g};
  for (double xi : pts) {
    for (double eta : pts) {
      (void)quad4_kinematics(xi, eta, X_);
    }
  }
}

std::vector<int> Quad4Element::nodeIds() const
{
  return {node_ids_[0], node_ids_[1], node_ids_[2], node_ids_[3]};
}

void Quad4Element::stiffness(Eigen::MatrixXd& Ke) const
{
  Ke = Eigen::MatrixXd::Zero(8, 8);
  const auto& mat = material();
  const Eigen::Matrix3d D = constitutiveMatrix(mat.E, mat.nu, mat.model);

  const double g = 1.0 / std::sqrt(3.0);
  const double pts[2] = {-g, g};
  for (double xi : pts) {
    for (double eta : pts) {
      const auto k = quad4_kinematics(xi, eta, X_);
      Ke += mat.thickness * (k.B.transpose() * D * k.B) * k.detJ;
    }
  }
}

void Quad4Element::strainStress(const Eigen::VectorXd& ue, Strain& eps, Stress& sig) const
{
  const auto& mat = material();
  const Eigen::Matrix3d D = constitutiveMatrix(mat.E, mat.nu, mat.model);

  const double g = 1.0 / std::sqrt(3.0);
  const double pts[2] = {-g, g};

  Eigen::Vector3d e_acc = Eigen::Vector3d::Zero();
  Eigen::Vector3d s_acc = Eigen::Vector3d::Zero();
  int count = 0;
  for (double xi : pts) {
    for (double eta : pts) {
      const auto k = quad4_kinematics(xi, eta, X_);
      const Eigen::Vector3d e = k.B * ue;
      const Eigen::Vector3d s = D * e;
      e_acc += e;
      s_acc += s;
      ++count;
    }
  }

  e_acc /= static_cast<double>(count);
  s_acc /= static_cast<double>(count);

  eps.ex = e_acc(0);
  eps.ey = e_acc(1);
  eps.gxy = e_acc(2);

  sig.sx = s_acc(0);
  sig.sy = s_acc(1);
  sig.txy = s_acc(2);
}

} // namespace fem2d
