#include "cg/CGSolver.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

using Catch::Approx;

TEST_CASE("CG solver basic", "[cg]")
{
  Eigen::SparseMatrix<double> A(2, 2);
  A.insert(0, 0) = 4.0;
  A.insert(1, 1) = 3.0;
  A.insert(0, 1) = 1.0;
  A.insert(1, 0) = 1.0;

  Eigen::VectorXd b(2);
  b << 1.0, 2.0;

  Eigen::VectorXd x(2);
  x.setZero();

  const auto res = cg::solve(A, b, x, 100, 1e-10);

  REQUIRE(res.converged);
  REQUIRE((A * x - b).norm() == Approx(0.0).epsilon(1e-8));
}
