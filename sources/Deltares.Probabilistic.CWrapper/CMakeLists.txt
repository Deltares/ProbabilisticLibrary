file(GLOB cwrapper_files
    "*.h"
    "*.cpp"
)

include("${CMAKE_CURRENT_SOURCE_DIR}/../cmake_vn/version_number.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/../cmake_vn/generate_product_version.cmake")
set_version_numbers("../version_number.ini")
generate_product_version(
   VersionFilesOutputVariable
   NAME "Probabilistic Library c-wrapper"
   ICON "${CMAKE_CURRENT_SOURCE_DIR}/../empty.ico"
   COMPANY_NAME "Deltares"
   VERSION_MAJOR ${ver_major}
   VERSION_MINOR ${ver_minor}
   VERSION_PATCH ${ver_patch}
   ORIGINAL_FILENAME ${ver_git_commit_hash}
)

get_property(CODECOV2 GLOBAL PROPERTY WITH_CODECOV2)

if (CODECOV2)
  # this avoids linking errors with clang code coverage build
  add_library(Deltares.Probabilistic.CWrapper
    STATIC
      ${cwrapper_files}
)
else()
  add_library(Deltares.Probabilistic.CWrapper
    SHARED
      ${cwrapper_files}
      ${VersionFilesOutputVariable}
)
endif()

set_target_properties(Deltares.Probabilistic.CWrapper
  PROPERTIES
    CXX_STANDARD 20
    POSITION_INDEPENDENT_CODE 1
    VERSION ${ver_major}.${ver_minor}.${ver_patch}
    SOVERSION ${ver_major}
)

target_link_libraries(Deltares.Probabilistic.CWrapper Deltares.Probabilistic)

if(WIN32)
    target_link_options(Deltares.Probabilistic.CWrapper PRIVATE "$<$<CONFIG:Debug>:/Debug>")
endif()