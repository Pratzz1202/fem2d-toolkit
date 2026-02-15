#pragma once

#include "fem2d/model/Element.h"

#include <Eigen/Dense>

#include <array>

namespace fem2d {

class Tri3Element : public Element {
public:
  Tri3Element(int id, std::array<int, 3> node_ids, std::array<Eigen::Vector2d, 3> X,
              const Material& material);

  ElementType type() const override { return ElementType::Tri3; }
  std::vector<int> nodeIds() const override;

  void stiffness(Eigen::MatrixXd& Ke) const override;
  void strainStress(const Eigen::VectorXd& ue, Strain& eps, Stress& sig) const override;

  double area() const { return area_; }

private:
  void computeB();

  std::array<int, 3> node_ids_;
  std::array<Eigen::Vector2d, 3> X_;
  Eigen::Matrix<double, 3, 6> B_;
  double area_ = 0.0;
};

} // namespace fem2d
