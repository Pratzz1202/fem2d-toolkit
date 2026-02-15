# Minimal CPM.cmake shim for offline-friendly builds.
# Provides CPMAddPackage via FetchContent and supports local third_party overrides.

include(FetchContent)

function(_cpm_apply_options options_list)
  list(LENGTH options_list optlen)
  if (optlen EQUAL 0)
    return()
  endif()
  math(EXPR rem "${optlen} % 2")
  if (NOT rem EQUAL 0)
    message(FATAL_ERROR "CPMAddPackage OPTIONS must be key/value pairs")
  endif()
  math(EXPR last "${optlen} - 1")
  foreach(idx RANGE 0 ${last} 2)
    list(GET options_list ${idx} key)
    math(EXPR vidx "${idx} + 1")
    list(GET options_list ${vidx} val)
    set(${key} ${val} CACHE INTERNAL "CPM option" FORCE)
  endforeach()
endfunction()

function(CPMAddPackage)
  set(options)
  set(oneValueArgs NAME GIT_REPOSITORY GIT_TAG SOURCE_DIR)
  set(multiValueArgs OPTIONS)
  cmake_parse_arguments(CPM "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

  if (NOT CPM_NAME)
    message(FATAL_ERROR "CPMAddPackage requires NAME")
  endif()

  if (CPM_OPTIONS)
    _cpm_apply_options("${CPM_OPTIONS}")
  endif()

  set(src_dir "")
  if (CPM_SOURCE_DIR)
    set(src_dir "${CPM_SOURCE_DIR}")
  else()
    set(local_dir "${CMAKE_CURRENT_LIST_DIR}/../third_party/${CPM_NAME}")
    if (EXISTS "${local_dir}")
      set(src_dir "${local_dir}")
    endif()
  endif()

  if (src_dir)
    message(STATUS "Using local dependency '${CPM_NAME}' from ${src_dir}")
    FetchContent_Declare(${CPM_NAME} SOURCE_DIR "${src_dir}")
  else()
    if (NOT CPM_GIT_REPOSITORY)
      message(FATAL_ERROR "No SOURCE_DIR or GIT_REPOSITORY for ${CPM_NAME}")
    endif()
    message(STATUS "Fetching dependency '${CPM_NAME}' from ${CPM_GIT_REPOSITORY}")
    FetchContent_Declare(${CPM_NAME}
      GIT_REPOSITORY ${CPM_GIT_REPOSITORY}
      GIT_TAG ${CPM_GIT_TAG}
    )
  endif()

  FetchContent_MakeAvailable(${CPM_NAME})
endfunction()
