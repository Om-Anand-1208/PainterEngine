# Include from the root CMakeLists in place of its add_executable line.
# painter_core must already have been created; the existing target_link_libraries
# and painter_shaders dependency statements stay where they are.
if(ANDROID)
    set_target_properties(painter_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
    add_library(painter_engine SHARED src/main.cpp)
    set_target_properties(painter_engine PROPERTIES OUTPUT_NAME main)
    find_library(PAINTER_ANDROID_LOG log REQUIRED)
    target_link_libraries(painter_engine PRIVATE "${PAINTER_ANDROID_LOG}")
    if(BUILD_TESTING)
        message(FATAL_ERROR "Use -DBUILD_TESTING=OFF for the APK; keep desktop tests separate")
    endif()
else()
    add_executable(painter_engine src/main.cpp)
endif()
