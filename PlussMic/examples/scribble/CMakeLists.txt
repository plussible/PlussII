cmake_minimum_required(VERSION 3.28)
project(PlussMic_examples_scribble NONE)

get_filename_component(PLUSSMIC_ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)

add_executable(plussmic_scribble_model_demo
  ${CMAKE_CURRENT_SOURCE_DIR}/scribble_model_demo.cpp
)

target_link_libraries(plussmic_scribble_model_demo PRIVATE PlussMic)

target_compile_definitions(plussmic_scribble_model_demo PRIVATE
  PLUSSMIC_SOURCE_DIR=\"${PLUSSMIC_ROOT_DIR}\"
)

add_executable(plussmic_scribble_accessor_demo
  ${CMAKE_CURRENT_SOURCE_DIR}/scribble_accessor_demo.cpp
)

target_link_libraries(plussmic_scribble_accessor_demo PRIVATE PlussMic)

target_compile_definitions(plussmic_scribble_accessor_demo PRIVATE
  PLUSSMIC_SOURCE_DIR=\"${PLUSSMIC_ROOT_DIR}\"
)

# One program per API reference example; PlussMic/docs/sphinx/render_examples.py builds and runs them.
file(GLOB_RECURSE reference_examples CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/reference/*.cpp)
foreach(source ${reference_examples})
  file(RELATIVE_PATH name ${CMAKE_CURRENT_SOURCE_DIR}/reference ${source})
  string(REGEX REPLACE "\\.cpp$" "" name ${name})
  string(REPLACE "/" "_" name ${name})
  add_executable(plussmic_ref_${name} EXCLUDE_FROM_ALL ${source})
  target_link_libraries(plussmic_ref_${name} PRIVATE PlussMic)
endforeach()
