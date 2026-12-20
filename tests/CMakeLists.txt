FetchContent_Declare(doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG v2.4.11
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(doctest)

add_executable(keydrop_tests
    test_main.cpp test_notes.cpp test_pitch.cpp test_harmony.cpp
    test_analyzer.cpp test_shifter.cpp)
target_link_libraries(keydrop_tests PRIVATE keydrop_core doctest::doctest)
add_test(NAME keydrop_tests COMMAND keydrop_tests)
