add_library(fem2d
  src/io/ProblemReader.cpp
  src/model/Mesh.cpp
  src/mech/Constitutive.cpp
  src/elements/Tri3Element.cpp
  src/elements/Quad4Element.cpp
  src/assembly/Assembler.cpp
  src/solver/Dirichlet.cpp
  src/solver/Solver.cpp
  src/post/PostProcessor.cpp
  src/output/CsvWriter.cpp
  src/output/VtkWriter.cpp
)

add_library(fem2d::fem2d ALIAS fem2d)

target_include_directories(fem2d PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(fem2d PUBLIC
  Eigen3::Eigen
  nlohmann_json::nlohmann_json
  fmt::fmt
  common::common
)

target_compile_features(fem2d PUBLIC cxx_std_20)

fem2d_target_warnings(fem2d)
fem2d_target_sanitizers(fem2d)
