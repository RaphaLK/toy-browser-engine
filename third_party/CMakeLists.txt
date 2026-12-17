add_library(doctest INTERFACE)
add_library(doctest::doctest ALIAS doctest)
target_include_directories(doctest SYSTEM INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/doctest
)

add_library(stb_image_write INTERFACE)
add_library(stb::image_write ALIAS stb_image_write)
target_include_directories(stb_image_write SYSTEM INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/stb
)

add_library(stb_truetype INTERFACE)
add_library(stb::truetype ALIAS stb_truetype)
target_include_directories(stb_truetype SYSTEM INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/stb
)
