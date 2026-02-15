#include "fem2d/elements/Quad4Element.h"
#include "fem2d/elements/Tri3Element.h"
#include "fem2d/mech/Constitutive.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <array>
#include <vector>

using Catch::Approx;

namespace {

struct DispField {
  double a;
  double b;
  double c;
  double d;
};

Eigen::Vector2d dispAt(const DispField& f, const Eigen::Vector2d& x)
{
  const double u = f.a * x(0) + f.b * x(1);
  const double v = f.c * x(0) + f.d * x(1);
  return {u, v};
}

} // namespace

TEST_CASE("Patch test: constant strain", "[patch]")
{
  fem2d::Material mat{};
  mat.id = 1;
  mat.E = 200.0;
  mat.nu = 0.3;
  mat.thickness = 1.0;
  mat.model = fem2d::PlaneModel::PlaneStress;

  DispField field{0.01, -0.02, 0.03, 0.04};

  const double ex = field.a;
  const double ey = field.d;
  const double gxy = field.b + field.c;
  const Eigen::Vector3d eps(ex, ey, gxy);
  const Eigen::Matrix3d D = fem2d::constitutiveMatrix(mat.E, mat.nu, mat.model);
  const Eigen::Vector3d sig = D * eps;

  SECTION("Tri3 patch")
  {
    std::vector<Eigen::Vector2d> nodes = {
      {0.0, 0.0},
      {1.0, 0.0},
      {1.0, 1.0},
      {0.0, 1.0}};

    std::array<int, 3> ids1{1, 2, 3};
    std::array<Eigen::Vector2d, 3> X1{nodes[0], nodes[1], nodes[2]};
    fem2d::Tri3Element e1(1, ids1, X1, mat);

    std::array<int, 3> ids2{1, 3, 4};
    std::array<Eigen::Vector2d, 3> X2{nodes[0], nodes[2], nodes[3]};
    fem2d::Tri3Element e2(2, ids2, X2, mat);

    auto check_element = [&](const fem2d::Tri3Element& elem,
                             const std::array<Eigen::Vector2d, 3>& X) {
      Eigen::VectorXd ue(6);
      for (int i = 0; i < 3; ++i) {
        const auto d = dispAt(field, X[static_cast<size_t>(i)]);
        ue(2 * i) = d(0);
        ue(2 * i + 1) = d(1);
      }

      fem2d::Strain eps_e{};
      fem2d::Stress sig_e{};
      elem.strainStress(ue, eps_e, sig_e);

      REQUIRE(eps_e.ex == Approx(ex).epsilon(1e-6));
      REQUIRE(eps_e.ey == Approx(ey).epsilon(1e-6));
      REQUIRE(eps_e.gxy == Approx(gxy).epsilon(1e-6));

      REQUIRE(sig_e.sx == Approx(sig(0)).epsilon(1e-6));
      REQUIRE(sig_e.sy == Approx(sig(1)).epsilon(1e-6));
      REQUIRE(sig_e.txy == Approx(sig(2)).epsilon(1e-6));
    };

    check_element(e1, X1);
    check_element(e2, X2);
  }

  SECTION("Quad4 patch")
  {
    std::array<int, 4> ids{1, 2, 3, 4};
    std::array<Eigen::Vector2d, 4> X{
      Eigen::Vector2d(0.0, 0.0),
      Eigen::Vector2d(1.0, 0.0),
      Eigen::Vector2d(1.0, 1.0),
      Eigen::Vector2d(0.0, 1.0)};

    fem2d::Quad4Element elem(1, ids, X, mat);

    Eigen::VectorXd ue(8);
    for (int i = 0; i < 4; ++i) {
      const auto d = dispAt(field, X[static_cast<size_t>(i)]);
      ue(2 * i) = d(0);
      ue(2 * i + 1) = d(1);
    }

    fem2d::Strain eps_e{};
    fem2d::Stress sig_e{};
    elem.strainStress(ue, eps_e, sig_e);

    REQUIRE(eps_e.ex == Approx(ex).epsilon(1e-6));
    REQUIRE(eps_e.ey == Approx(ey).epsilon(1e-6));
    REQUIRE(eps_e.gxy == Approx(gxy).epsilon(1e-6));

    REQUIRE(sig_e.sx == Approx(sig(0)).epsilon(1e-6));
    REQUIRE(sig_e.sy == Approx(sig(1)).epsilon(1e-6));
    REQUIRE(sig_e.txy == Approx(sig(2)).epsilon(1e-6));
  }
}
