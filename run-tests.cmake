cmake_minimum_required(VERSION 3.16)

set(source_dir "${CMAKE_CURRENT_LIST_DIR}")
set(build_dir "${source_dir}/build")
if(CMAKE_HOST_WIN32 AND NOT DEFINED TEST_GENERATOR)
  set(TEST_GENERATOR "MinGW Makefiles")
endif()
if(TEST_GENERATOR STREQUAL "MinGW Makefiles")
  set(build_dir "${source_dir}/build")
endif()
set(build_stamp "${build_dir}/tree_tests.built")
set(config Release)

function(run_step name working_dir)
  message(STATUS "${name}")
  execute_process(
    COMMAND ${ARGN}
    WORKING_DIRECTORY "${working_dir}"
    RESULT_VARIABLE result
  )
  if(NOT result STREQUAL "0")
    message(FATAL_ERROR "${name} failed (${result}).")
  endif()
endfunction()

file(LOCK "${build_dir}/run-tests.lock" TIMEOUT 0)

if(TEST_GENERATOR STREQUAL "MinGW Makefiles")
  set(mingw_bin "${MINGW_BIN}")
  if(NOT mingw_bin AND EXISTS "${build_dir}/CMakeCache.txt")
    load_cache("${build_dir}" READ_WITH_PREFIX built_ CMAKE_CXX_COMPILER)
    if(EXISTS "${built_CMAKE_CXX_COMPILER}")
      get_filename_component(mingw_bin "${built_CMAKE_CXX_COMPILER}" DIRECTORY)
    endif()
  endif()
  if(mingw_bin)
    set(ENV{PATH} "${mingw_bin};$ENV{PATH}")
  endif()
endif()

if(NOT BUILD_ONLY)
  set(test_path_file "${build_dir}/tree-tests-${config}.txt")
  if(NOT EXISTS "${build_stamp}" OR NOT EXISTS "${test_path_file}")
    message(FATAL_ERROR "Сначала соберите тесты командой cmake -DBUILD_ONLY=ON -P run-tests.cmake")
  endif()
  file(STRINGS "${test_path_file}" test_executable ENCODING UTF-8 LIMIT_COUNT 1)
  if(NOT EXISTS "${test_executable}")
    message(FATAL_ERROR "Исполняемый файл тестов отсутствует. Повторите сборку.")
  endif()
  execute_process(
    COMMAND "${test_executable}"
    WORKING_DIRECTORY "${build_dir}"
    ENCODING UTF-8
    RESULT_VARIABLE result
  )
  if(NOT result STREQUAL "0")
    message(FATAL_ERROR "Запуск тестов завершился с ошибкой. Результат: ${result}.")
  endif()
  return()
endif()

file(REMOVE "${build_stamp}")
set(configure_options "-DCMAKE_BUILD_TYPE:STRING=${config}")
if(DEFINED TEST_GENERATOR)
  list(APPEND configure_options -G "${TEST_GENERATOR}")
endif()
if(TEST_GENERATOR STREQUAL "MinGW Makefiles")
  set(mingw_search_options)
  if(MINGW_BIN)
    list(APPEND mingw_search_options PATHS "${MINGW_BIN}" NO_DEFAULT_PATH)
  endif()
  find_program(mingw_cxx NAMES g++ ${mingw_search_options})
  find_program(mingw_make NAMES mingw32-make ${mingw_search_options})
  if(NOT mingw_cxx OR NOT mingw_make)
    message(FATAL_ERROR
      "MinGW tools g++ and mingw32-make are required. Add the MinGW bin directory to PATH or pass -DMINGW_BIN=<path-to-bin>."
    )
  endif()
  list(APPEND configure_options
    "-DCMAKE_CXX_COMPILER:FILEPATH=${mingw_cxx}"
    "-DCMAKE_MAKE_PROGRAM:FILEPATH=${mingw_make}"
  )
endif()

file(STRINGS "${source_dir}/CMakeLists.txt" gui_option REGEX "^[ \t]*option\\([ \t]*BUILD_GUI[ \t]")
if(gui_option)
  list(APPEND configure_options -DBUILD_GUI:BOOL=OFF)
endif()

run_step("Configuring" "${source_dir}"
  "${CMAKE_COMMAND}" -S "${source_dir}" -B "${build_dir}" ${configure_options}
)
run_step("Building tree_tests" "${source_dir}"
  "${CMAKE_COMMAND}" --build "${build_dir}" --config "${config}" --target tree_tests
)
file(TOUCH "${build_stamp}")
