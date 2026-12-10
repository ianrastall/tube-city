find_program(TUBECITY_CARGO cargo REQUIRED)
set(TUBECITY_RUST_TARGET x86_64-pc-windows-msvc)
set(TUBECITY_CARGO_DIR "${PROJECT_BINARY_DIR}/cargo")
set(rust_profile "$<IF:$<CONFIG:Debug>,debug,release>")
set(rust_flags --profile "$<IF:$<CONFIG:Debug>,dev,release>")
set(rust_library "${TUBECITY_CARGO_DIR}/${TUBECITY_RUST_TARGET}/${rust_profile}/tubecity_route.lib")
set(TUBECITY_CARGO_ENV "${CMAKE_COMMAND}" -E env
    "CARGO_TARGET_X86_64_PC_WINDOWS_MSVC_LINKER=${CMAKE_LINKER}"
    "CARGO_TARGET_DIR=${TUBECITY_CARGO_DIR}")

add_custom_command(OUTPUT "${rust_library}"
    COMMAND ${TUBECITY_CARGO_ENV} "${TUBECITY_CARGO}" build --locked
        --target "${TUBECITY_RUST_TARGET}" ${rust_flags}
    DEPENDS route/src/lib.rs route/src/ride.rs route/Cargo.toml
        "${PROJECT_SOURCE_DIR}/Cargo.toml" "${PROJECT_SOURCE_DIR}/Cargo.lock"
        "${PROJECT_SOURCE_DIR}/rust-toolchain.toml"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    COMMAND_EXPAND_LISTS VERBATIM)
add_custom_target(tubecity_rust_build DEPENDS "${rust_library}")
add_library(tubecity_rust STATIC IMPORTED)
set_target_properties(tubecity_rust PROPERTIES
    IMPORTED_LOCATION_DEBUG "${TUBECITY_CARGO_DIR}/${TUBECITY_RUST_TARGET}/debug/tubecity_route.lib"
    IMPORTED_LOCATION "${TUBECITY_CARGO_DIR}/${TUBECITY_RUST_TARGET}/release/tubecity_route.lib"
    INTERFACE_LINK_LIBRARIES "kernel32;ntdll;userenv;ws2_32;advapi32;bcrypt")
add_dependencies(tubecity_rust tubecity_rust_build)

add_library(core STATIC src/core.cpp src/course_pilot.cpp src/version.cpp
    include/tubecity/core.h include/tubecity/core.hpp include/tubecity/version.hpp)
set_target_properties(core PROPERTIES OUTPUT_NAME tubecitycore POSITION_INDEPENDENT_CODE ON)
target_include_directories(core PUBLIC include)
target_include_directories(core PRIVATE src "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(core PRIVATE tubecity_rust)
configure_file(src/version_config.hpp.in version_config.hpp @ONLY)
titania_set_warnings(core WARNINGS_AS_ERRORS)

set(TUBECITY_CARGO_ENV "${TUBECITY_CARGO_ENV}" PARENT_SCOPE)
set(TUBECITY_RUST_TARGET "${TUBECITY_RUST_TARGET}" PARENT_SCOPE)
set(TUBECITY_RUST_FLAGS "${rust_flags}" PARENT_SCOPE)
