add_library(records::records INTERFACE IMPORTED)

set_target_properties(records::records PROPERTIES
  INTERFACE_COMPILE_DEFINITIONS "RECORDS_LEVEL=3;$<$<CONFIG:Debug>:RECORDS_CHECKS>"
  INTERFACE_INCLUDE_DIRECTORIES "$<BUILD_INTERFACE:/where/it/was/built>;${_IMPORT_PREFIX}/include"
)
