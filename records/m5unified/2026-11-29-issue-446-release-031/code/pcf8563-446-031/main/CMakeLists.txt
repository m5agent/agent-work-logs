idf_component_register(
  SRCS "main.cpp"
  INCLUDE_DIRS "."
  REQUIRES M5Unified)

if(PROBE_DEFAULT_ONLY)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE PROBE_DEFAULT_ONLY=1)
endif()
