#include "fem2d/elements/Quad4Element.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <cmath>

using Catch::Approx;

TEST_CASE("Quad4 element checks", "[quad4]")
{
  fem2d::Material mat{};
  mat.id = 1;
  mat.E = 100.0;
  mat.nu = 0.25;
  mat.thickness = 1.0;
  mat.model = fem2d::PlaneModel::PlaneStress;

  SECTION("Inverted element throws")
  {
    std::array<int, 4> ids{1, 2, 3, 4};
    std::array<Eigen::Vector2d, 4> X{
      Eigen::Vector2d(0.0, 0.0),
      Eigen::Vector2d(1.0, 0.0),
      Eigen::Vector2d(0.0, 1.0),
      Eigen::Vector2d(1.0, 1.0)}; // twisted ordering

    REQUIRE_THROWS(fem2d::Quad4Element(1, ids, X, mat));
  }

  SECTION("Stiffness matrix symmetry")
  {
    std::array<int, 4> ids{1, 2, 3, 4};
    std::array<Eigen::Vector2d, 4> X{
      Eigen::Vector2d(0.0, 0.0),
      Eigen::Vector2d(2.0, 0.0),
      Eigen::Vector2d(2.0, 1.0),
      Eigen::Vector2d(0.0, 1.0)};

    fem2d::Quad4Element elem(1, ids, X, mat);
    Eigen::MatrixXd Ke;
    elem.stiffness(Ke);

    const Eigen::MatrixXd diff = Ke - Ke.transpose();
    REQUIRE(diff.norm() < 1e-12);
  }

  SECTION("Rectangle detJ constant")
  {
    std::array<Eigen::Vector2d, 4> X{
      Eigen::Vector2d(0.0, 0.0),
      Eigen::Vector2d(2.0, 0.0),
      Eigen::Vector2d(2.0, 1.0),
      Eigen::Vector2d(0.0, 1.0)};

    const double g = 1.0 / std::sqrt(3.0);
    const double pts[2] = {-g, g};
    double detJ_ref = 0.0;
    bool first = true;

    for (double xi : pts) {
      for (double eta : pts) {
        const auto k = fem2d::quad4_kinematics(xi, eta, X);
        if (first) {
          detJ_ref = k.detJ;
          first = false;
        } else {
          REQUIRE(k.detJ == Approx(detJ_ref).epsilon(1e-12));
        }
      }
    }
  }
}
