# The gallery's scenes and catalog, compiled from examples/gallery as they are for the host -
# everything but its main.c, which is a command line - and the manifest they are checked against.
set(gallery ${CMAKE_CURRENT_LIST_DIR}/../../../examples/gallery)
file(GLOB gallery_scenes ${gallery}/scenes*.c)
idf_component_register(
    SRCS main.c ${gallery}/strings.c ${gallery_scenes}
    INCLUDE_DIRS ${gallery}
    REQUIRES inkcell inkwell esp_timer
    EMBED_TXTFILES ${CMAKE_CURRENT_LIST_DIR}/../../golden/manifest.txt)
