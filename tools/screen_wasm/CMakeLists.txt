# Configure with the extracted screen-preview.lock.json source as SCREEN_SOURCE.
cmake_minimum_required(VERSION 3.16)
project(screen_browser C)
add_subdirectory("${SCREEN_SOURCE}" screen EXCLUDE_FROM_ALL)
add_executable(screen browser.c)
target_link_libraries(screen PRIVATE screen_ui_render)
target_link_options(screen PRIVATE -mexec-model=reactor -Wl,--strip-all
  -Wl,--export=render -Wl,--export=font_buffer -Wl,--export=set_font
  -Wl,--export=wallpaper_buffer -Wl,--export=set_wallpaper -Wl,--export=sample_text)
set_target_properties(screen PROPERTIES SUFFIX ".wasm")
