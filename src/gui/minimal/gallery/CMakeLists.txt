# The widget gallery of the minimal interface. It is a development tool and is not installed.
# See gallery.h for how to run it and how to add a page.
add_executable(storrent_gallery
    gallery.h
    gallery.cpp
    kitpages.cpp
    main.cpp
    page_details.cpp
    page_dialogs.cpp
)

target_link_libraries(storrent_gallery PRIVATE qbt_base qbt_gui)
# The options dialog of the classic interface, which is a part of qbt_gui, needs the WebUI library.
if (WEBUI)
    target_link_libraries(storrent_gallery PRIVATE qbt_webui)
endif()

set_target_properties(storrent_gallery PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)
