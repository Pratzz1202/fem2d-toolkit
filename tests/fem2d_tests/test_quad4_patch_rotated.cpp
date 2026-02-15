#include "fem2d/elements/Quad4Element.h"
#include "fem2d/mech/Constitutive.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>

using Catch::Approx;

namespace {

Eigen::Vector2d rotate(const Eigen::Vector2d& p, double theta)
{
  const double c = std::cos(theta);
  const double s = std::sin(theta);
  return {c * p(0) - s * p(1), s * p(0) + c * p(1)};
}

} // namespace

TEST_CASE("Quad4 rotated patch test", "[quad4][patch]")
{
  fem2d::Material mat{};
  mat.id = 1;
  mat.E = 200.0;
  mat.nu = 0.3;
  mat.thickness = 1.0;
  mat.model = fem2d::PlaneModel::PlaneStress;

  const double theta = M_PI / 6.0; // 30 degrees
  std::array<Eigen::Vector2d, 4> X{
    rotate({0.0, 0.0}, theta),
    rotate({1.0, 0.0}, theta),
    rotate({1.0, 1.0}, theta),
    rotate({0.0, 1.0}, theta)};

  std::array<int, 4> ids{1, 2, 3, 4};
  fem2d::Quad4Element elem(1, ids, X, mat);

  const double a = 0.01;
  const double b = -0.02;
  const double c = 0.03;
  const double d = 0.04;

  Eigen::VectorXd ue(8);
  for (int i = 0; i < 4; ++i) {
    const auto& p = X[static_cast<size_t>(i)];
    const double u = a * p(0) + b * p(1);
    const double v = c * p(0) + d * p(1);
    ue(2 * i) = u;
    ue(2 * i + 1) = v;
  }

  fem2d::Strain eps{};
  fem2d::Stress sig{};
  elem.strainStress(ue, eps, sig);

  const double ex = a;
  const double ey = d;
  const double gxy = b + c;
  const Eigen::Vector3d eps_vec(ex, ey, gxy);
  const Eigen::Matrix3d D = fem2d::constitutiveMatrix(mat.E, mat.nu, mat.model);
  const Eigen::Vector3d sig_vec = D * eps_vec;

  REQUIRE(eps.ex == Approx(ex).epsilon(1e-6));
  REQUIRE(eps.ey == Approx(ey).epsilon(1e-6));
  REQUIRE(eps.gxy == Approx(gxy).epsilon(1e-6));

  REQUIRE(sig.sx == Approx(sig_vec(0)).epsilon(1e-6));
  REQUIRE(sig.sy == Approx(sig_vec(1)).epsilon(1e-6));
  REQUIRE(sig.txy == Approx(sig_vec(2)).epsilon(1e-6));
}
