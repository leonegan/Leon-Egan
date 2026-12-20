add_library(keydrop_core STATIC
    src/Notes.cpp
    src/Pitch.cpp
    src/Chroma.cpp
    src/Harmony.cpp
    src/Analyzer.cpp
    src/Shifter.cpp)
target_include_directories(keydrop_core PUBLIC include PRIVATE src)
target_link_libraries(keydrop_core PRIVATE signalsmith-stretch)
