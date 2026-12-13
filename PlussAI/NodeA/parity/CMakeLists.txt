# The program run_parity.py drives to compare NodeA with torchaudio.
add_executable(sonic_parity_runner EXCLUDE_FROM_ALL runner.cpp)
target_link_libraries(sonic_parity_runner PRIVATE pluss_sonic)
target_include_directories(sonic_parity_runner PRIVATE ${PROJECT_SOURCE_DIR}/PlussAI)
