add_executable(cg_bench
  main.cpp
)

target_link_libraries(cg_bench PRIVATE cg::cg fmt::fmt)

target_compile_features(cg_bench PRIVATE cxx_std_20)

fem2d_target_warnings(cg_bench)
fem2d_target_sanitizers(cg_bench)
