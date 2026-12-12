cmake_minimum_required(VERSION 3.15)
project(bitangents)

set(CMAKE_CXX_STANDARD 17)

find_package(OpenCV REQUIRED)

include_directories(include ${OpenCV_INCLUDE_DIRS})

# The reference solution is only offered when solution/ is present (teacher's copy).
set(SOLUTION_FILES solution/obstacle.cpp solution/graph.cpp)
set(HAVE_SOLUTION ON)
foreach(f ${SOLUTION_FILES})
  if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${f})
    set(HAVE_SOLUTION OFF)
  endif()
endforeach()

set(IMPL src)
if(HAVE_SOLUTION)
  # cmake -DSOLUTION=ON .. builds the reference solution instead of src/
  option(SOLUTION "Use the reference solution" OFF)
  if(SOLUTION)
    set(IMPL solution)
  endif()
elseif(SOLUTION)
  message(FATAL_ERROR "SOLUTION=ON requested but the solution/ sources are not available")
endif()
message(STATUS "Using sources from ${IMPL}/")

add_library(bitangents_lib src/display.cpp src/graph_node.cpp src/point.cpp
                              ${IMPL}/obstacle.cpp ${IMPL}/graph.cpp)
target_link_libraries(bitangents_lib ${OpenCV_LIBS})

add_executable(tests tests.cpp )
target_link_libraries(tests ${OpenCV_LIBS} bitangents_lib)

add_executable(main main.cpp src/interactive.cpp)
target_link_libraries(main ${OpenCV_LIBS} bitangents_lib)

# lets the programs find scenes/ whatever the directory they are run from
foreach(t tests main)
  target_compile_definitions(${t} PRIVATE SCENES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/scenes")
endforeach()
