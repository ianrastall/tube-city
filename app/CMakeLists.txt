titania_add_app(app
    OUTPUT_NAME TubeCity
    DISPLAY_NAME "Tube City"
    ICON resources/app.ico
    SOURCES main.cpp main_window.cpp main_window.hpp route_preview.cpp route_preview.hpp
)
target_link_libraries(app PRIVATE viewmodels titania::settings)
