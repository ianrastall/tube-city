add_executable(core_tests core/version_test.cpp)
target_link_libraries(core_tests PRIVATE core Catch2::Catch2WithMain)
titania_set_warnings(core_tests)
add_test(NAME core.version COMMAND core_tests)

add_test(NAME core.rust
    COMMAND ${TUBECITY_CARGO_ENV} "TUBECITY_CMAKE_VERSION=${PROJECT_VERSION}"
        "${TUBECITY_CARGO}" test --locked --target "${TUBECITY_RUST_TARGET}" ${TUBECITY_RUST_FLAGS}
    COMMAND_EXPAND_LISTS)
add_test(NAME core.lint
    COMMAND ${TUBECITY_CARGO_ENV} "${TUBECITY_CARGO}" clippy --locked --all-targets
        --target "${TUBECITY_RUST_TARGET}" ${TUBECITY_RUST_FLAGS} -- -D warnings
    COMMAND_EXPAND_LISTS)
add_test(NAME core.format COMMAND "${TUBECITY_CARGO}" fmt --all --check)
set_tests_properties(core.rust core.lint core.format PROPERTIES
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" TIMEOUT 180)

add_executable(core_c_tests core_c/version_test.c)
target_link_libraries(core_c_tests PRIVATE core_c)
titania_set_warnings(core_c_tests)
add_test(NAME c_abi.version COMMAND core_c_tests)

add_test(NAME cli.version COMMAND cli --version)
set_tests_properties(cli.version PROPERTIES PASS_REGULAR_EXPRESSION "^tube-city-cli ${PROJECT_VERSION}")
add_test(NAME cli.route COMMAND cli --route)
set_tests_properties(cli.route PROPERTIES PASS_REGULAR_EXPRESSION "49440 m route, 8 lanes, 24 junctions, 25 pills")
add_test(NAME cli.replay COMMAND cli --replay)
set_tests_properties(cli.replay PROPERTIES PASS_REGULAR_EXPRESSION "Finished at 49365 m, score [1-9][0-9]+, time [1-9].*0 pills")
add_test(NAME cli.junctions COMMAND cli --junction-replay)

if(TITANIA_BUILD_GUI)
    add_executable(viewmodel_tests viewmodels/main_view_model_test.cpp)
    target_link_libraries(viewmodel_tests PRIVATE viewmodels core Catch2::Catch2)
    titania_set_warnings(viewmodel_tests)
    add_test(NAME viewmodels.main COMMAND viewmodel_tests)
    titania_qt_test_environment(viewmodels.main)

    titania_add_smoke_test(app)
    titania_add_style_check("${PROJECT_SOURCE_DIR}/app" "${PROJECT_SOURCE_DIR}/viewmodels")
endif()
