find_program(TUBECITY_FXC fxc REQUIRED)
set(shaderHeaders)
foreach(stage IN ITEMS scene_vs scene_ps sky_vs sky_ps hud_ps)
    string(REPLACE "_" ";" parts "${stage}")
    list(GET parts 0 pass)
    list(GET parts 1 type)
    string(TOUPPER "${type}" entrySuffix)
    set(header "${CMAKE_CURRENT_BINARY_DIR}/ride_${stage}.hpp")
    add_custom_command(OUTPUT "${header}"
        COMMAND "${TUBECITY_FXC}" /nologo /WX /O3 /T "${type}_5_0"
            /E "${pass}${entrySuffix}" /Fh "${header}" /Vn "ride_${stage}"
            "${CMAKE_CURRENT_SOURCE_DIR}/ride.hlsl"
        DEPENDS ride.hlsl
        VERBATIM)
    list(APPEND shaderHeaders "${header}")
endforeach()

titania_add_app(app
    OUTPUT_NAME TubeCity
    DISPLAY_NAME "Tube City"
    ICON resources/app.ico
    SOURCES main.cpp main_window.cpp main_window.hpp
        course_theme.cpp course_theme.hpp
        ride_audio.cpp ride_audio.hpp
        ride_hud.cpp ride_hud.hpp
        ride_minimap.cpp ride_minimap.hpp
        ride_page.cpp ride_page.hpp ride_scene.cpp ride_scene.hpp ride_viewport.cpp ride_viewport.hpp
        ${shaderHeaders}
)
target_include_directories(app PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_compile_definitions(app PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(app PRIVATE viewmodels titania::settings d3d11 dxgi ole32 sapi)

set(skyDir "${CMAKE_CURRENT_SOURCE_DIR}/resources/sky")
qt_add_resources(app "district_skies" PREFIX "/sky" BASE "${skyDir}" BIG_RESOURCES
    FILES "${skyDir}/city-center.png" "${skyDir}/harbor-canal.png"
        "${skyDir}/skyline-gardens.png" "${skyDir}/market-towers.png"
    OPTIONS --no-compress)
