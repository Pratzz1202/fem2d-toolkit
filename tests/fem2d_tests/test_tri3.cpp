#include "fem2d/elements/Tri3Element.h"
#include "fem2d/mech/Constitutive.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Tri3 element checks", "[tri3]")
{
  fem2d::Material mat{};
  mat.id = 1;
  mat.E = 100.0;
  mat.nu = 0.25;
  mat.thickness = 1.0;
  mat.model = fem2d::PlaneModel::PlaneStress;

  SECTION("Degenerate triangle throws")
  {
    std::array<int, 3> ids{1, 2, 3};
    std::array<Eigen::Vector2d, 3> X{
      Eigen::Vector2d(0.0, 0.0),
      Eigen::Vector2d(1.0, 0.0),
      Eigen::Vector2d(2.0, 0.0)};

    REQUIRE_THROWS(fem2d::Tri3Element(1, ids, X, mat));
  }

  SECTION("Stiffness matrix symmetry")
  {
    std::array<int, 3> ids{1, 2, 3};
    std::array<Eigen::Vector2d, 3> X{
      Eigen::Vector2d(0.0, 0.0),
      Eigen::Vector2d(1.0, 0.0),
      Eigen::Vector2d(0.0, 1.0)};

    fem2d::Tri3Element elem(1, ids, X, mat);
    Eigen::MatrixXd Ke;
    elem.stiffness(Ke);

    const Eigen::MatrixXd diff = Ke - Ke.transpose();
    REQUIRE(diff.norm() < 1e-12);
  }
}
