# Build with emcmake. Maps and audio use the C++ filesystem. The browser
# decodes the original textures and font, without a second copy in Wasm.
function(embed_maps target)
    foreach(path IN LISTS maps)
        get_filename_component(name "${path}" NAME)
        target_link_options(${target} PRIVATE "SHELL:--embed-file \"${path}@/${name}\"")
    endforeach()
    set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS "${maps}")
endfunction()

target_include_directories(presentation PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/web")
target_sources(presentation PRIVATE web/Canvas.cpp)
add_executable(browser web/Browser.cpp)
target_link_libraries(browser PRIVATE presentation)
set_target_properties(browser PROPERTIES OUTPUT_NAME game SUFFIX ".js")
target_link_options(browser PRIVATE
    --no-entry -sMODULARIZE=1 -sEXPORT_NAME=createGame -sENVIRONMENT=web
    -sALLOW_MEMORY_GROWTH=1 -sNO_EXIT_RUNTIME=1 -sEMIT_EMSCRIPTEN_LICENSE=1)
embed_maps(browser)
foreach(path IN LISTS sounds)
    get_filename_component(name "${path}" NAME)
    target_link_options(browser PRIVATE "SHELL:--embed-file \"${path}@/audio/${name}\"")
endforeach()
set_property(TARGET browser APPEND PROPERTY LINK_DEPENDS "${sounds}")
if(BUILD_TESTING)
    embed_maps(checks)
    target_link_options(checks PRIVATE -sENVIRONMENT=node -sEXIT_RUNTIME=1)
endif()

install(FILES "$<TARGET_FILE:browser>" "$<TARGET_FILE_DIR:browser>/game.wasm"
    web/index.html web/style.css web/loader.js web/controls.js
    LICENSE CREDITS.md DESTINATION . COMPONENT playable)
install(DIRECTORY ${src}/graphics ${src}/fonts DESTINATION . COMPONENT playable
        PATTERN "black.png" EXCLUDE)
install(FILES "${sfml_SOURCE_DIR}/license.md" DESTINATION . RENAME SFML-license.md COMPONENT playable)
