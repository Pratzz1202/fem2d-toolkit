#pragma once

#include "fem2d/model/Types.h"

#include <Eigen/Dense>

#include <vector>

namespace fem2d {

class Element {
public:
  virtual ~Element() = default;

  int id() const { return id_; }
  const Material& material() const { return *material_; }

  virtual ElementType type() const = 0;
  virtual std::vector<int> nodeIds() const = 0;
  virtual void stiffness(Eigen::MatrixXd& Ke) const = 0;
  virtual void strainStress(const Eigen::VectorXd& ue, Strain& eps, Stress& sig) const = 0;

protected:
  Element(int id, const Material& material) : id_(id), material_(&material) {}

private:
  int id_ = -1;
  const Material* material_ = nullptr;
};

} // namespace fem2d
