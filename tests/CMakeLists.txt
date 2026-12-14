# Registers one test executable. assert() must stay active in every
# build type, so NDEBUG is explicitly undefined.
function(add_neko_test name)
    add_executable(${name} ${ARGN})
    target_include_directories(${name} PRIVATE
        ${PROJECT_SOURCE_DIR}/src
    )
    target_compile_options(${name} PRIVATE -UNDEBUG)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

add_neko_test(test_parser
    test_parser.c
    ${PROJECT_SOURCE_DIR}/src/parser.c
)

add_neko_test(test_geometry
    test_geometry.c
    ${PROJECT_SOURCE_DIR}/src/geometry.c
)

add_neko_test(test_pet
    test_pet.c
    ${PROJECT_SOURCE_DIR}/src/pet.c
    ${PROJECT_SOURCE_DIR}/src/geometry.c
)
target_link_libraries(test_pet PRIVATE m)

add_neko_test(test_sprites
    test_sprites.c
    ${PROJECT_SOURCE_DIR}/src/sprites.c
)
target_include_directories(test_sprites PRIVATE
    ${PROJECT_SOURCE_DIR}/resources
)

add_neko_test(test_settings
    test_settings.c
    ${PROJECT_SOURCE_DIR}/src/settings.c
    ${PROJECT_SOURCE_DIR}/src/parser.c
    ${PROJECT_SOURCE_DIR}/src/coats.c
)

add_neko_test(test_coats
    test_coats.c
    ${PROJECT_SOURCE_DIR}/src/coats.c
)

add_neko_test(test_autostart
    test_autostart.c
    ${PROJECT_SOURCE_DIR}/src/autostart.c
)
