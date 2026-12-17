# Shared primitive types (Color, Rect, Point, EdgeSizes)
add_library(toy_core INTERFACE)
target_include_directories(toy_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(toy_core INTERFACE toy_compile_options)

# Milestone 1+: Canvas, DisplayList, Rasterizer, PNG output
add_library(toy_paint STATIC
    paint/canvas.cpp
)
target_include_directories(toy_paint PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(toy_paint
    PUBLIC
        toy_core
    PRIVATE
        toy_compile_options
        stb::image_write
)

# CLI executable
add_executable(toybrowser
    main.cpp
)
target_link_libraries(toybrowser
    PRIVATE
        toy_compile_options
        toy_paint
)
