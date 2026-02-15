#include "fem2d/mech/Constitutive.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

using Catch::Approx;

TEST_CASE("Constitutive matrix values", "[constitutive]")
{
  const double E = 100.0;
  const double nu = 0.25;

  SECTION("Plane stress")
  {
    const auto D = fem2d::constitutiveMatrix(E, nu, fem2d::PlaneModel::PlaneStress);
    REQUIRE(D.rows() == 3);
    REQUIRE(D.cols() == 3);

    const double factor = E / (1.0 - nu * nu);
    const double d11 = factor * 1.0;
    const double d12 = factor * nu;
    const double d33 = factor * (1.0 - nu) / 2.0;

    REQUIRE(D(0, 0) == Approx(d11).epsilon(1e-12));
    REQUIRE(D(0, 1) == Approx(d12).epsilon(1e-12));
    REQUIRE(D(1, 0) == Approx(d12).epsilon(1e-12));
    REQUIRE(D(1, 1) == Approx(d11).epsilon(1e-12));
    REQUIRE(D(2, 2) == Approx(d33).epsilon(1e-12));
  }

  SECTION("Plane strain")
  {
    const auto D = fem2d::constitutiveMatrix(E, nu, fem2d::PlaneModel::PlaneStrain);
    const double factor = E / ((1.0 + nu) * (1.0 - 2.0 * nu));
    const double d11 = factor * (1.0 - nu);
    const double d12 = factor * nu;
    const double d33 = factor * (1.0 - 2.0 * nu) / 2.0;

    REQUIRE(D(0, 0) == Approx(d11).epsilon(1e-12));
    REQUIRE(D(0, 1) == Approx(d12).epsilon(1e-12));
    REQUIRE(D(1, 0) == Approx(d12).epsilon(1e-12));
    REQUIRE(D(1, 1) == Approx(d11).epsilon(1e-12));
    REQUIRE(D(2, 2) == Approx(d33).epsilon(1e-12));
  }
}
