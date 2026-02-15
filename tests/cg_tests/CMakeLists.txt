add_executable(cg_tests
  test_cg.cpp
)

target_link_libraries(cg_tests PRIVATE
  cg::cg
  Catch2::Catch2WithMain
)

target_compile_features(cg_tests PRIVATE cxx_std_20)

fem2d_target_warnings(cg_tests)
fem2d_target_sanitizers(cg_tests)

add_test(NAME cg_tests COMMAND cg_tests)
