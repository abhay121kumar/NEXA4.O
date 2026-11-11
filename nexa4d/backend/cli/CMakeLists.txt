# nexa: the headless development and automation interface (roadmap: backend/cli).
# One small executable, no threads, no renderer: prompt in, world file out, and the ways to look at it.
add_executable(nexa nexa_cli.cpp)
target_link_libraries(nexa PRIVATE nexa_interaction nexa_creation nexa_behaviour nexa_runtime nexa_application nexa_revision nexa_dialogue nexa_models)
# This one translation unit includes every header-only module NEXA has, and at -O3 GCC inlines the whole of planning,
# completion, synthesis and the providers into a handful of command functions: after the completion stage was added it
# took over fifteen minutes to compile, against about one for everything else put together. The CLI waits on files, a
# model and a person, so its own optimisation level buys nothing measurable. Every library it links keeps -O3; only
# this driver is compiled at -O1. If that ever becomes untrue, measure before changing it back.
target_compile_options(nexa PRIVATE -O1)
set_target_properties(nexa PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
