add_library(cg
  src/CGSolver.cpp
)

add_library(cg::cg ALIAS cg)

target_include_directories(cg PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(cg PUBLIC Eigen3::Eigen)

target_compile_features(cg PUBLIC cxx_std_20)

fem2d_target_warnings(cg)
fem2d_target_sanitizers(cg)
