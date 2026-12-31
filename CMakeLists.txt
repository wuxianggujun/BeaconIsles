cmake_minimum_required(VERSION 3.26)
project(BeaconIsles VERSION 1.0.0 LANGUAGES CXX RC)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(TINA_SDK_ROOT "D:/ProgramData/Tina" CACHE PATH "Tina 0.6.0 for Windows x64")
find_package(Tina 0.6.0 EXACT CONFIG REQUIRED COMPONENTS Desktop AudioMiniaudio
    PATHS "${TINA_SDK_ROOT}" NO_DEFAULT_PATH)
message(STATUS "Beacon Isles | Tina ${Tina_VERSION} | ${Tina_BUILD_ID}")
set(BEACON_GAME_DIR "${CMAKE_CURRENT_BINARY_DIR}/game" CACHE PATH "Unpacked desktop output root")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${BEACON_GAME_DIR}/$<CONFIG>")
add_library(BeaconGameplay OBJECT src/Game.cpp src/World.cpp src/Menu.cpp)
target_link_libraries(BeaconGameplay PUBLIC Tina::GameSDK)
target_compile_features(BeaconGameplay PUBLIC cxx_std_23)
target_include_directories(BeaconGameplay PUBLIC src art)
target_compile_definitions(BeaconGameplay PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(BeaconGameplay PUBLIC "$<$<COMPILE_LANGUAGE:CXX>:/utf-8;/Zc:__cplusplus;/permissive-;/W4;/MP2;/constexpr:steps2000000>")

add_executable(BeaconIsles WIN32 src/Desktop.cpp src/Icon.rc)
set_target_properties(BeaconIsles PROPERTIES VS_GLOBAL_VcpkgApplocalDeps false)
target_link_libraries(BeaconIsles PRIVATE BeaconGameplay)
target_link_options(BeaconIsles PRIVATE /STACK:8388608)

# Use the producer's Windows x64 Release DLLs. PATH can contain other builds of libpng.
get_filename_component(sdk "${Tina_DIR}/../../.." ABSOLUTE)
set(bin "$<TARGET_FILE_DIR:BeaconIsles>")
set(runtime_dlls TracyClient glfw3 harfbuzz freetype fribidi-0 msdfgen-core libpng16 z)
foreach(name IN LISTS runtime_dlls)
    add_custom_command(TARGET BeaconIsles POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${sdk}/bin/${name}.dll" "${bin}/" VERBATIM)
endforeach()
add_custom_command(TARGET BeaconIsles POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_directory_if_different "${sdk}/share/licenses/Tina" "${bin}/licenses/Tina" VERBATIM)
foreach(pkg glfw3 msdfgen tracy harfbuzz freetype fribidi libpng zlib miniaudio libogg libvorbis opus opusfile)
    add_custom_command(TARGET BeaconIsles POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${sdk}/dependencies/share/${pkg}/copyright" "${bin}/licenses/${pkg}.txt" VERBATIM)
endforeach()
tina_cook_catalog(BeaconIsles
    TEXTURES "${CMAKE_SOURCE_DIR}/art/Island.png" "${CMAKE_SOURCE_DIR}/art/Horizon.png"
    SOURCE_ROOT "${CMAKE_SOURCE_DIR}/art" DESTINATION content)

# Explicit targets only. No test binaries, save data or extra DLLs in the release folder.
function(beacon_test name check)
    set(target BeaconIsles${name}Tests)
    add_executable(${target} EXCLUDE_FROM_ALL tests/${name}Tests.cpp)
    target_link_libraries(${target} PRIVATE BeaconGameplay)
    set_target_properties(${target} PROPERTIES VS_GLOBAL_VcpkgApplocalDeps false
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/tests/$<CONFIG>")
    add_custom_target(${check}
        COMMAND "${CMAKE_COMMAND}" -E env --modify "PATH=path_list_prepend:${sdk}/bin" -- "$<TARGET_FILE:${target}>"
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
        DEPENDS ${target} VERBATIM)
endfunction()
beacon_test(Save check-saves)
beacon_test(Picking check-picking)
beacon_test(Touch check-touch)
