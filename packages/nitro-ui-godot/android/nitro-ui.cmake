# NitroUI's generated CMake code creates the static NitroUiGodot library, compiles cpp/ and android/src/main/cpp/ into it,
# and then includes this file.

get_filename_component(NITRO_UI_GODOT_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

# android/build.gradle passes the directory it downloads LibGodot to, unless there is a local build in vendor/.
if(NOT NITRO_UI_GODOT_ANDROID_DIR)
  set(NITRO_UI_GODOT_ANDROID_DIR "${NITRO_UI_GODOT_ROOT}/vendor/android")
endif()
if(NOT EXISTS "${NITRO_UI_GODOT_ANDROID_DIR}/include/libgodot_android.h")
  message(FATAL_ERROR
    "LibGodot is missing in ${NITRO_UI_GODOT_ANDROID_DIR}. Run the Gradle task prepareLibGodot of the runtime project, "
    "or build the engine with godot/scripts and run godot/scripts/package.sh --local.")
endif()

target_compile_features(NitroUiGodot PUBLIC cxx_std_20)
target_include_directories(NitroUiGodot PUBLIC
  "${NITRO_UI_GODOT_ROOT}/cpp/include"
  # The headers of the linked engine come first, in case vendor/headers belongs to another build.
  "${NITRO_UI_GODOT_ANDROID_DIR}/include"
  "${NITRO_UI_GODOT_ROOT}/vendor/headers"
)

# Kotlin looks up the JNI functions by name, so no C++ code refers to them and the linker would drop them from the static
# library. Compiling them into the shared library that links NitroUiGodot keeps them.
file(GLOB_RECURSE NITRO_UI_GODOT_JNI_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/src/main/cpp/*.cpp")
target_sources(NitroUiGodot INTERFACE ${NITRO_UI_GODOT_JNI_SOURCES})

# Without a scope keyword, like the calls in the generated code. CMake does not allow mixing both.
target_link_libraries(NitroUiGodot android mediandk log)

set(NITRO_UI_GODOT_LIBRARY "${NITRO_UI_GODOT_ANDROID_DIR}/jniLibs/${ANDROID_ABI}/libgodot_android.so")
if(EXISTS "${NITRO_UI_GODOT_LIBRARY}")
  # The Android Gradle Plugin packages imported libraries itself. Adding jniLibs/ or the AAR would package them twice.
  add_library(NitroUiGodotLibGodot SHARED IMPORTED)
  set_target_properties(NitroUiGodotLibGodot PROPERTIES IMPORTED_LOCATION "${NITRO_UI_GODOT_LIBRARY}")
  target_link_libraries(NitroUiGodot NitroUiGodotLibGodot)
  target_compile_definitions(NitroUiGodot PUBLIC NITRO_UI_GODOT_HAS_LIBGODOT=1)
else()
  # Local builds often have a single ABI. The app still builds for the others, but the engine cannot start there.
  message(WARNING "LibGodot has no ${ANDROID_ABI} library in ${NITRO_UI_GODOT_ANDROID_DIR}/jniLibs. Building without the engine.")
  target_compile_definitions(NitroUiGodot PUBLIC NITRO_UI_GODOT_HAS_LIBGODOT=0)
endif()
