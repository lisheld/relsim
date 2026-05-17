cmake_minimum_required(VERSION 3.16...3.27)
project(relsim)

find_package(Geant4 REQUIRED ui_all vis_all)

file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB headers ${PROJECT_SOURCE_DIR}/include/*.hh)

add_executable(relsim relsim.cc ${sources} ${headers})
target_include_directories(relsim PRIVATE include)
target_link_libraries(relsim PRIVATE ${Geant4_LIBRARIES})

set(MACRO_FILES
  init_vis.mac
  vis.mac
  gui.mac
  icons.mac
  run_slit.mac
  run_uniform.mac
  run_nonuniform.mac
)

foreach(_script ${MACRO_FILES})
  configure_file(
    ${PROJECT_SOURCE_DIR}/${_script}
    ${PROJECT_BINARY_DIR}/${_script}
    COPYONLY
  )
endforeach()
