cmake_minimum_required(VERSION 3.26)
project(BeaconIslesWeb VERSION 1.0.0 LANGUAGES C CXX)
if(NOT EMSCRIPTEN)
    message(FATAL_ERROR "Use the Emscripten toolchain via tools/web.py")
endif()
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(TINA_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../../CMakeProjects/Tina" CACHE PATH "Tina source checkout")
set(TINA_SDK_ROOT "D:/ProgramData/Tina" CACHE PATH "Native SDK with shaderc and tina_assetc")
set(TINA_BGFX_SHADERC_EXECUTABLE "${TINA_SDK_ROOT}/bin/shaderc.exe" CACHE FILEPATH "Host shader compiler")
set(TINA_ASSETC_EXECUTABLE "${TINA_SDK_ROOT}/bin/tina_assetc.exe" CACHE FILEPATH "Host texture cooker")
foreach(option IN ITEMS TESTING EXAMPLES TOOLS BENCHMARKS DOCS EDITOR PLATFORM_GLFW SHADERS)
    set(TINA_BUILD_${option} OFF CACHE BOOL "" FORCE)
endforeach()
set(TINA_BUILD_RENDER_BGFX ON CACHE BOOL "" FORCE)
set(TINA_RENDER_BGFX_MOBILE_SHADERS ON CACHE BOOL "" FORCE)
set(TINA_BUILD_AUDIO_MINIAUDIO ON CACHE BOOL "" FORCE)
# Import the shared content root in this scope, before the subproject's global include guard.
include("${TINA_SOURCE}/cmake/TinaGameProject.cmake")
add_subdirectory("${TINA_SOURCE}" tina EXCLUDE_FROM_ALL)
tina_require_sdk_feature(RenderBgfx)
tina_require_sdk_feature(ShaderESSL)
tina_require_sdk_feature(AudioMiniaudio)
if(NOT TARGET tina_audio)
    message(FATAL_ERROR "Tina audio sources are required for Web Audio")
endif()

# Route only the Web build's ScriptProcessor backend through the session's
# asynchronous audio lifecycle. Never edit the vcpkg installation or host SDK.
find_package(Git REQUIRED)
set(audio_patch "${CMAKE_CURRENT_SOURCE_DIR}/miniaudio-0.11.25.patch")
set(audio_dir "${CMAKE_CURRENT_BINARY_DIR}/webaudio")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${audio_patch}")
configure_file("${TINA_MINIAUDIO_INCLUDE_DIR}/miniaudio.h" "${audio_dir}/stage/miniaudio.h" COPYONLY)
execute_process(COMMAND "${GIT_EXECUTABLE}" -c core.autocrlf=false apply "${audio_patch}"
    WORKING_DIRECTORY "${audio_dir}/stage" COMMAND_ERROR_IS_FATAL ANY)
configure_file("${audio_dir}/stage/miniaudio.h" "${audio_dir}/miniaudio.h" COPYONLY)
target_include_directories(tina_audio BEFORE PRIVATE "${audio_dir}")
message(STATUS "Beacon Isles Web | Tina ${TINA_SDK_BUILD_ID} | ${TINA_SDK_FEATURES}")

get_filename_component(game "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
set(art "${game}/art")
set(shell "${CMAKE_CURRENT_BINARY_DIR}/islands.html")
set(catalog "${CMAKE_CURRENT_BINARY_DIR}/content/catalog.pck")
find_package(Python3 REQUIRED COMPONENTS Interpreter)
# Ninja may create the output's parent before running the rule. Use Tina's
# fresh sibling stage and rollback so recooks never overwrite a live catalog.
set(cook "${TINA_SOURCE}/cmake/TinaCookCatalog.cmake")
set(imports --texture "${art}/Island.png" --texture "${art}/Horizon.png" --source-root "${art}")
add_custom_command(OUTPUT "${catalog}"
    COMMAND "${CMAKE_COMMAND}" "-DTINA_CATALOG_PARENT=${CMAKE_CURRENT_BINARY_DIR}"
            -DTINA_CATALOG_RELATIVE=content "-DTINA_CATALOG_COOKER=${TINA_ASSETC_EXECUTABLE}"
            "-DTINA_CATALOG_ARGS=${imports}" -P "${cook}"
    DEPENDS "${cook}" "${TINA_ASSETC_EXECUTABLE}" "${art}/Island.png" "${art}/Horizon.png" VERBATIM)
set(notices "${game}/LICENSE" "${TINA_SOURCE}/LICENSE" "${TINA_SOURCE}/thirdparty/bgfx/LICENSE"
    "${TINA_SOURCE}/thirdparty/bx/LICENSE" "${TINA_SOURCE}/thirdparty/bimg/LICENSE"
    "${TINA_SOURCE}/thirdparty/bimg/3rdparty/astc-encoder/LICENSE.txt"
    "${TINA_SOURCE}/thirdparty/bimg/3rdparty/tinyexr/deps/miniz/LICENSE"
    "${TINA_SOURCE}/thirdparty/nlohmann/LICENSE" "${TINA_SOURCE}/thirdparty/nlohmann/NOTICE.json"
    "${TINA_SOURCE}/thirdparty/miniaudio_decoders/LICENSE" "${TINA_SOURCE}/thirdparty/miniaudio_decoders/NOTICE.json"
    "$ENV{EMSCRIPTEN_ROOT}/LICENSE")
foreach(package IN ITEMS miniaudio libogg libvorbis opus opusfile)
    list(APPEND notices "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share/${package}/copyright")
endforeach()
add_custom_command(OUTPUT "${shell}"
    COMMAND "${Python3_EXECUTABLE}" -B "${game}/tools/web.py" --shell "${shell}" "${catalog}"
        "${TINA_WEB_CONTENT_ROOT}" ${notices}
    DEPENDS "${catalog}" shell.html "${game}/tools/web.py" "${game}/BeaconIsles.jpg" "${art}/Beacon.png" ${notices}
    VERBATIM)

tina_add_game_content(BeaconWebContent SOURCES ../src/Game.cpp ../src/World.cpp ../src/Menu.cpp
    INCLUDE ../src ../art)
target_compile_options(BeaconWebContent PUBLIC -msimd128 -fconstexpr-steps=2000000)
# Only the composition root needs the private render factory, as in Tina's web sample.
tina_add_web_frontend(BeaconIslesWeb SOURCES WebMain.cpp "${shell}" CONTENT BeaconWebContent
    SHELL "${shell}" INCLUDE "${TINA_SOURCE}/src")
set_target_properties(BeaconIslesWeb PROPERTIES OUTPUT_NAME BeaconIsles
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/site")
target_link_options(BeaconIslesWeb PRIVATE -msimd128
    -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sENVIRONMENT=web
    -sSINGLE_FILE=1 -sSINGLE_FILE_BINARY_ENCODE=0 -sMINIFY_HTML=0
    -sINITIAL_MEMORY=134217728 -sFORCE_FILESYSTEM=1
    -sINVOKE_RUN=0 -sEXPORTED_RUNTIME_METHODS=FS,callMain)
