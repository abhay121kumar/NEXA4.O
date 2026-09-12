# nexa: the headless development and automation interface (roadmap: apps/cli).
# One small executable, no threads, no renderer: prompt in, world file out, and the ways to look at it.
add_executable(nexa nexa_cli.cpp)
target_link_libraries(nexa PRIVATE nexa_interaction nexa_creation nexa_behaviour nexa_application nexa_models)
set_target_properties(nexa PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
