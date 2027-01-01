cmake_minimum_required(VERSION 3.24)
project(CanYouSurvive LANGUAGES CXX)
include(FetchContent)
include(CTest)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SFML_USE_STATIC_STD_LIBS ON CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
# Only the SFML vector header is needed on the web. Skip its desktop targets.
if(EMSCRIPTEN)
    set(headers_only SOURCE_SUBDIR include)
    add_compile_options(-fexceptions)
    add_link_options(-fexceptions)
endif()
FetchContent_Declare(sfml
    ${headers_only}
    URL https://codeload.github.com/SFML/SFML/zip/refs/tags/2.6.2
    URL_HASH SHA256=19d6dbd9c901c74441d9888c13cb1399f614fe8993d59062a72cfbceb00fed04)
FetchContent_MakeAvailable(sfml)

set(src can-you-survive)
add_library(game STATIC
    ${src}/Run.cpp
    ${src}/PolarBear.cpp ${src}/Player.cpp ${src}/Enemy.cpp
    ${src}/Tile.cpp ${src}/Tilemap.cpp ${src}/Fish.cpp)
target_include_directories(game PUBLIC ${src})
target_include_directories(game SYSTEM PUBLIC "${sfml_SOURCE_DIR}/include")
file(GLOB maps CONFIGURE_DEPENDS "${src}/map*.txt" "${src}/objects.txt")
file(GLOB sounds CONFIGURE_DEPENDS "${src}/audio/*.wav")
if(BUILD_TESTING)
    add_executable(checks tests/checks.cpp)
    target_link_libraries(checks PRIVATE game)
    add_test(NAME regression COMMAND checks WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${src}")
endif()
add_library(presentation STATIC
    ${src}/Engine.cpp ${src}/Epilogue.cpp ${src}/Input.cpp ${src}/SetupUI.cpp ${src}/draw.cpp ${src}/Sound.cpp)
target_link_libraries(presentation PUBLIC game)
if(EMSCRIPTEN)
    include(web/Browser.cmake)
    return()
endif()
target_link_libraries(presentation PUBLIC sfml-graphics)
if(WIN32)
    target_link_libraries(presentation PRIVATE xaudio2 ole32)
endif()
add_executable(can-you-survive WIN32 ${src}/main.cpp)
target_link_libraries(can-you-survive PRIVATE presentation)
if(WIN32)
    target_link_libraries(can-you-survive PRIVATE sfml-main)
endif()
set_target_properties(can-you-survive PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
add_custom_target(assets ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:can-you-survive>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${maps} "$<TARGET_FILE_DIR:can-you-survive>"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/${src}/audio" "$<TARGET_FILE_DIR:can-you-survive>/audio"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/${src}/graphics" "$<TARGET_FILE_DIR:can-you-survive>/graphics"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/${src}/fonts" "$<TARGET_FILE_DIR:can-you-survive>/fonts")
add_dependencies(can-you-survive assets)
install(TARGETS can-you-survive RUNTIME DESTINATION . COMPONENT playable)
install(DIRECTORY ${src}/graphics ${src}/fonts ${src}/audio DESTINATION . COMPONENT playable
    PATTERN "black.png" EXCLUDE)
install(FILES ${maps} LICENSE CREDITS.md docs/FTL.txt DESTINATION . COMPONENT playable)
install(FILES "${sfml_SOURCE_DIR}/license.md" DESTINATION . RENAME SFML-license.md COMPONENT playable)

if(BUILD_TESTING)
    add_executable(screens EXCLUDE_FROM_ALL tests/screens.cpp)
    target_link_libraries(screens PRIVATE presentation)
    add_dependencies(screens assets)
endif()
