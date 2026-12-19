cmake_minimum_required(VERSION 3.28)
project(PlussMic_tests NONE)

get_filename_component(PLUSSMIC_ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

add_executable(plussmic_table_csv_tests
  ${CMAKE_CURRENT_SOURCE_DIR}/table_csv_parser_tests.cpp
)
add_executable(plussmic_nonfinite_family_tests
  ${CMAKE_CURRENT_SOURCE_DIR}/nonfinite_family_tests.cpp
)
target_link_libraries(plussmic_nonfinite_family_tests PRIVATE PlussMic)
add_executable(plussmic_atlas_view_smoke
  ${CMAKE_CURRENT_SOURCE_DIR}/atlas_view_smoke.cpp
)
add_executable(plussmic_dataframe_summary_view_smoke
  ${CMAKE_CURRENT_SOURCE_DIR}/dataframe_summary_view_smoke.cpp
)
add_executable(plussmic_kindle_catalog_tests
  ${CMAKE_CURRENT_SOURCE_DIR}/kindle_catalog_tests.cpp
)
add_executable(plussmic_bundle_locus_tests
  ${CMAKE_CURRENT_SOURCE_DIR}/bundle_locus_tests.cpp
)
add_executable(plussmic_scribble_model_tests
  ${CMAKE_CURRENT_SOURCE_DIR}/scribble_model_tests.cpp
)
add_executable(plussmic_scribble_registry_tests
  ${CMAKE_CURRENT_SOURCE_DIR}/scribble_registry_tests.cpp
)
add_executable(plussmic_table_dataframe_plot_api_tests
  ${CMAKE_CURRENT_SOURCE_DIR}/table_dataframe_plot_api_tests.cpp
)
add_executable(plussmic_table_ts_accessor_tests
  ${CMAKE_CURRENT_SOURCE_DIR}/table_ts_accessor_tests.cpp
)
add_executable(plussmic_table_ts_unsorted_axis_tests
  ${CMAKE_CURRENT_SOURCE_DIR}/table_ts_unsorted_axis_tests.cpp
)
add_executable(plussmic_table_axis_match_tests
  ${CMAKE_CURRENT_SOURCE_DIR}/table_axis_match_tests.cpp
)
add_executable(plussmic_table_statistics_window_tests
  ${CMAKE_CURRENT_SOURCE_DIR}/table_statistics_window_tests.cpp
)
add_executable(plussmic_table_display_filter_tests
  ${CMAKE_CURRENT_SOURCE_DIR}/table_display_filter_tests.cpp
)
add_executable(plussmic_table_flash_dataset_bridge_tests
  ${CMAKE_CURRENT_SOURCE_DIR}/table_flash_dataset_bridge_tests.cpp
)
add_executable(plussmic_temporal_core_migration_tests
  ${CMAKE_CURRENT_SOURCE_DIR}/temporal_core_migration_tests.cpp
)
add_executable(plussmic_bi_tests
  ${CMAKE_CURRENT_SOURCE_DIR}/pluss_bi_tests.cpp
)
add_executable(plussmic_bi_serve_tests
  ${CMAKE_CURRENT_SOURCE_DIR}/pluss_bi_serve_test.cpp
)
add_executable(plussmic_table_gap_benchmark
  ${CMAKE_CURRENT_SOURCE_DIR}/table_gap_benchmark.cpp
)
add_executable(plussmic_scribble_gap_benchmark
  ${CMAKE_CURRENT_SOURCE_DIR}/scribble_gap_benchmark.cpp
)
add_executable(plussmic_slot_storage_benchmark EXCLUDE_FROM_ALL
  ${CMAKE_CURRENT_SOURCE_DIR}/slot_storage_benchmark.cpp
)
add_executable(plussmic_stack_benchmark EXCLUDE_FROM_ALL
  ${CMAKE_CURRENT_SOURCE_DIR}/stack_benchmark.cpp
)
add_executable(plussmic_stack_contract_tests
  ${CMAKE_CURRENT_SOURCE_DIR}/stack_contract_tests.cpp
)

target_link_libraries(plussmic_table_csv_tests PRIVATE PlussMic)
target_link_libraries(plussmic_atlas_view_smoke PRIVATE PlussMic)
target_link_libraries(plussmic_dataframe_summary_view_smoke PRIVATE PlussMic)
target_link_libraries(plussmic_kindle_catalog_tests PRIVATE PlussMic)
target_link_libraries(plussmic_bundle_locus_tests PRIVATE PlussMic)
target_link_libraries(plussmic_scribble_model_tests PRIVATE PlussMic)
target_link_libraries(plussmic_scribble_registry_tests PRIVATE PlussMic)
target_link_libraries(plussmic_table_dataframe_plot_api_tests PRIVATE PlussMic)
target_link_libraries(plussmic_table_ts_accessor_tests PRIVATE PlussMic)
target_link_libraries(plussmic_table_ts_unsorted_axis_tests PRIVATE PlussMic)
target_link_libraries(plussmic_table_axis_match_tests PRIVATE PlussMic)
target_link_libraries(plussmic_table_statistics_window_tests PRIVATE PlussMic)
target_link_libraries(plussmic_table_display_filter_tests PRIVATE PlussMic)
target_link_libraries(plussmic_table_flash_dataset_bridge_tests PRIVATE PlussMic)
target_link_libraries(plussmic_temporal_core_migration_tests PRIVATE PlussMic)
target_link_libraries(plussmic_bi_tests PRIVATE PlussMic)
target_link_libraries(plussmic_bi_serve_tests PRIVATE PlussMic)
target_link_libraries(plussmic_table_gap_benchmark PRIVATE PlussMic)
target_link_libraries(plussmic_scribble_gap_benchmark PRIVATE PlussMic)
target_link_libraries(plussmic_slot_storage_benchmark PRIVATE PlussMic)
target_link_libraries(plussmic_stack_benchmark PRIVATE PlussMic)
target_link_libraries(plussmic_stack_contract_tests PRIVATE PlussMic)
if (WIN32)
  target_link_libraries(plussmic_slot_storage_benchmark PRIVATE psapi)
endif()
target_compile_definitions(plussmic_table_csv_tests PRIVATE
  PLUSSMIC_SOURCE_DIR=\"${PLUSSMIC_ROOT_DIR}\"
)
target_compile_definitions(plussmic_kindle_catalog_tests PRIVATE
  PLUSSMIC_SOURCE_DIR=\"${PLUSSMIC_ROOT_DIR}\"
)
target_compile_definitions(plussmic_scribble_model_tests PRIVATE
  PLUSSMIC_SOURCE_DIR=\"${PLUSSMIC_ROOT_DIR}\"
)
target_compile_definitions(plussmic_table_ts_accessor_tests PRIVATE
  PLUSSMIC_SOURCE_DIR=\"${PLUSSMIC_ROOT_DIR}\"
)
target_compile_definitions(plussmic_table_axis_match_tests PRIVATE
  PLUSSMIC_SOURCE_DIR=\"${PLUSSMIC_ROOT_DIR}\"
)
target_compile_definitions(plussmic_table_statistics_window_tests PRIVATE
  PLUSSMIC_SOURCE_DIR=\"${PLUSSMIC_ROOT_DIR}\"
)
target_compile_definitions(plussmic_table_flash_dataset_bridge_tests PRIVATE
  PLUSSMIC_SOURCE_DIR=\"${PLUSSMIC_ROOT_DIR}\"
)
target_compile_definitions(plussmic_temporal_core_migration_tests PRIVATE
  PLUSSMIC_SOURCE_DIR="${PLUSSMIC_ROOT_DIR}"
)
target_compile_definitions(plussmic_bi_tests PRIVATE
  PLUSSMIC_SOURCE_DIR=\"${PLUSSMIC_ROOT_DIR}\"
)
target_compile_definitions(plussmic_bi_serve_tests PRIVATE
  PLUSSMIC_SOURCE_DIR=\"${PLUSSMIC_ROOT_DIR}\"
)

add_test(NAME plussmic_table_csv COMMAND plussmic_table_csv_tests)
add_test(NAME plussmic_nonfinite_family COMMAND plussmic_nonfinite_family_tests)
add_test(NAME plussmic_kindle_catalog COMMAND plussmic_kindle_catalog_tests)
add_test(NAME plussmic_bundle_locus COMMAND plussmic_bundle_locus_tests)
add_test(NAME plussmic_scribble_model COMMAND plussmic_scribble_model_tests)
add_test(NAME plussmic_stack_contract COMMAND plussmic_stack_contract_tests)
add_test(NAME plussmic_scribble_registry COMMAND plussmic_scribble_registry_tests)
add_test(NAME plussmic_table_dataframe_plot_api COMMAND plussmic_table_dataframe_plot_api_tests)
add_test(NAME plussmic_table_ts_accessor COMMAND plussmic_table_ts_accessor_tests)
add_test(NAME plussmic_table_ts_unsorted_axis COMMAND plussmic_table_ts_unsorted_axis_tests)
add_test(NAME plussmic_table_axis_match COMMAND plussmic_table_axis_match_tests)
add_test(NAME plussmic_table_statistics_window COMMAND plussmic_table_statistics_window_tests)
add_test(NAME plussmic_table_display_filter COMMAND plussmic_table_display_filter_tests)
add_test(NAME plussmic_table_flash_dataset_bridge COMMAND plussmic_table_flash_dataset_bridge_tests)
add_test(NAME plussmic_temporal_core_migration COMMAND plussmic_temporal_core_migration_tests)
add_test(NAME plussmic_bi COMMAND plussmic_bi_tests)
add_test(NAME plussmic_bi_serve COMMAND plussmic_bi_serve_tests)

# Catch2 tests: errors of Stream and Slot name the type the caller used.
find_package(Catch2 3 QUIET)
if(Catch2_FOUND)
  add_executable(plussmic_stream_slot_error_names_tests
    ${CMAKE_CURRENT_SOURCE_DIR}/stream_slot_error_names_tests.cpp
  )
  target_link_libraries(plussmic_stream_slot_error_names_tests PRIVATE PlussMic Catch2::Catch2WithMain)
  add_test(NAME plussmic_stream_slot_error_names COMMAND plussmic_stream_slot_error_names_tests)
  # The sample spread of a single value is NaN on every path.
  add_executable(plussmic_single_value_spread_tests
    ${CMAKE_CURRENT_SOURCE_DIR}/single_value_spread_tests.cpp
  )
  target_link_libraries(plussmic_single_value_spread_tests PRIVATE PlussMic Catch2::Catch2WithMain)
  add_test(NAME plussmic_single_value_spread COMMAND plussmic_single_value_spread_tests)
  # An all-missing column can become a Shelf; a mixed one is refused by name.
  add_executable(plussmic_slot_missing_tabelize_tests
    ${CMAKE_CURRENT_SOURCE_DIR}/slot_missing_tabelize_tests.cpp
  )
  target_link_libraries(plussmic_slot_missing_tabelize_tests PRIVATE PlussMic Catch2::Catch2WithMain)
  add_test(NAME plussmic_slot_missing_tabelize COMMAND plussmic_slot_missing_tabelize_tests)

  # Errors from catalog row methods name the catalog, never the frame used inside.
  add_executable(plussmic_catalog_error_naming_tests
    ${CMAKE_CURRENT_SOURCE_DIR}/catalog_error_naming_tests.cpp
  )
  target_link_libraries(plussmic_catalog_error_naming_tests PRIVATE PlussMic Catch2::Catch2WithMain)
  add_test(NAME plussmic_catalog_error_naming COMMAND plussmic_catalog_error_naming_tests)

  # Catalog-with-catalog arithmetic under every alignment and padding the pair path supports.
  add_executable(plussmic_catalog_ragged_binary_tests
    ${CMAKE_CURRENT_SOURCE_DIR}/catalog_ragged_binary_tests.cpp
  )
  target_link_libraries(plussmic_catalog_ragged_binary_tests PRIVATE PlussMic Catch2::Catch2WithMain)
  add_test(NAME plussmic_catalog_ragged_binary COMMAND plussmic_catalog_ragged_binary_tests)
endif()
