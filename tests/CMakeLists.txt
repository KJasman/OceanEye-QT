# Built from the top-level CMakeLists.txt (OCEANEYE_BUILD_TESTS=ON).
# Run with:  ctest --test-dir build --output-on-failure

set(OCEANEYE_TEST_MODEL "${PROJECT_SOURCE_DIR}/models/large_model.onnx")
set(OCEANEYE_TEST_VIDEO "${CMAKE_CURRENT_SOURCE_DIR}/OceanEyeVid.mov")

function(oceaneye_add_test name source timeout)
    qt_add_executable(${name} ${source} ${OCEANEYE_RESOURCES})
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(${name} PRIVATE oceaneye_core Qt${QT_VERSION_MAJOR}::Test)
    target_compile_definitions(${name} PRIVATE
        OCEANEYE_TEST_MODEL="${OCEANEYE_TEST_MODEL}"
        OCEANEYE_TEST_VIDEO="${OCEANEYE_TEST_VIDEO}"
    )

    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES
        TIMEOUT ${timeout}
        # Run headless so the tests work in CI and don't pop up windows.
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endfunction()

oceaneye_add_test(OceanEyeWelcomeWindowTest test_welcomewindow.cpp 60)
oceaneye_add_test(OceanEyeMainWindowTest test_mainwindow.cpp 300)
