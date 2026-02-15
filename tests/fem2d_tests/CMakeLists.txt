add_executable(fem2d_tests
  test_constitutive.cpp
  test_tri3.cpp
  test_quad4.cpp
  test_quad4_patch_rotated.cpp
  test_assembly.cpp
  test_dirichlet.cpp
  test_patch.cpp
  test_solver.cpp
  test_mms.cpp
  test_cantilever.cpp
)

target_link_libraries(fem2d_tests PRIVATE
  fem2d::fem2d
  Catch2::Catch2WithMain
)

target_compile_features(fem2d_tests PRIVATE cxx_std_20)

fem2d_target_warnings(fem2d_tests)
fem2d_target_sanitizers(fem2d_tests)

add_test(NAME fem2d_tests COMMAND fem2d_tests)
