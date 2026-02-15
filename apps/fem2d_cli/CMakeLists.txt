add_executable(fem2d_cli
  main.cpp
)

target_link_libraries(fem2d_cli PRIVATE
  fem2d::fem2d
  CLI11::CLI11
  fmt::fmt
  common::common
)

target_compile_features(fem2d_cli PRIVATE cxx_std_20)

fem2d_target_warnings(fem2d_cli)
fem2d_target_sanitizers(fem2d_cli)
