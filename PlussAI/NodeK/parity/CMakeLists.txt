# The program run_parity.py and benchmark.py drive to compare NodeK primitives with torch.
add_executable(nodek_parity_runner EXCLUDE_FROM_ALL runner.cpp)
target_link_libraries(nodek_parity_runner PRIVATE pluss)
target_include_directories(nodek_parity_runner PRIVATE ${PROJECT_SOURCE_DIR}/PlussAI)
