# The program run_parity.py drives to compare NodeA with torchaudio.
add_executable(audible_parity_runner EXCLUDE_FROM_ALL runner.cpp)
target_link_libraries(audible_parity_runner PRIVATE pluss_audible)
target_include_directories(audible_parity_runner PRIVATE ${PROJECT_SOURCE_DIR}/PlussAI)
