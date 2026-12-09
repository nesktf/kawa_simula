include(CMakeParseArguments)

# create target to generate a kawa package
function(kawa_gen_package)
  set(oneValueArgs NAME SRC_DIR OUT_DIR)
  cmake_parse_arguments(PARSE_ARGV 0 arg
    ""
    "${oneValueArgs}"
    ""
  )
  set(PACKAGE_ARCHIVE "${arg_OUT_DIR}/${arg_NAME}.kawa")
  file(GLOB_RECURSE PACKAGE_FILES CONFIGURE_DEPENDS "${arg_SRC_DIR}/*")

  find_program(ZIP_EXECUTABLE zip REQUIRED NO_CMAKE_FIND_ROOT_PATH)
  add_custom_command(
    OUTPUT "${PACKAGE_ARCHIVE}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${arg_OUT_DIR}"
    COMMAND ${CMAKE_COMMAND} -E rm -f "${PACKAGE_ARCHIVE}"
    COMMAND ${ZIP_EXECUTABLE} -r -q "${PACKAGE_ARCHIVE}" .
    WORKING_DIRECTORY "${arg_SRC_DIR}"
    DEPENDS ${PACKAGE_FILES}
    COMMENT "Packaging ${arg_NAME} into ${PACKAGE_ARCHIVE}"
  )
  add_custom_target(${arg_NAME} ALL DEPENDS "${PACKAGE_ARCHIVE}")
endfunction(kawa_gen_package)
