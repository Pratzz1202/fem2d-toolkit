add_library(common
  src/Logger.cpp
)

add_library(common::common ALIAS common)

target_include_directories(common PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(common PUBLIC fmt::fmt)

target_compile_features(common PUBLIC cxx_std_20)

fem2d_target_warnings(common)
fem2d_target_sanitizers(common)
