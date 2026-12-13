# The program run_parity.py and benchmark.py drive to compare NodeV with torchvision.
add_executable(insight_parity_runner EXCLUDE_FROM_ALL runner.cpp)
target_link_libraries(insight_parity_runner PRIVATE pluss_insight)
target_include_directories(insight_parity_runner PRIVATE ${PROJECT_SOURCE_DIR}/PlussAI)
