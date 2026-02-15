#pragma once

#include "fem2d/model/Element.h"

#include <Eigen/Dense>

#include <array>

namespace fem2d {

struct Quad4Kinematics {
  Eigen::Matrix<double, 4, 1> N;
  Eigen::Matrix<double, 4, 1> dN_dxi;
  Eigen::Matrix<double, 4, 1> dN_deta;
  Eigen::Matrix2d J;
  Eigen::Matrix2d invJ;
  double detJ = 0.0;
  Eigen::Matrix<double, 4, 1> dN_dx;
  Eigen::Matrix<double, 4, 1> dN_dy;
  Eigen::Matrix<double, 3, 8> B;
};

Quad4Kinematics quad4_kinematics(double xi, double eta,
                                 const std::array<Eigen::Vector2d, 4>& X);

class Quad4Element : public Element {
public:
  Quad4Element(int id, std::array<int, 4> node_ids, std::array<Eigen::Vector2d, 4> X,
               const Material& material);

  ElementType type() const override { return ElementType::Quad4; }
  std::vector<int> nodeIds() const override;

  void stiffness(Eigen::MatrixXd& Ke) const override;
  void strainStress(const Eigen::VectorXd& ue, Strain& eps, Stress& sig) const override;

private:
  std::array<int, 4> node_ids_;
  std::array<Eigen::Vector2d, 4> X_;
};

} // namespace fem2d
