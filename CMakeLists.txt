cmake_minimum_required(VERSION 3.16)

project(traitement_images
    VERSION 1.0.0
    DESCRIPTION "Bibliotheque C pedagogique de traitement d'images (cours complet)"
    LANGUAGES C)

# ------------------------------------------------------------------ options
option(TI_EXEMPLES   "Compiler les programmes d'exemple"                 ON)
option(TI_TESTS      "Compiler les tests unitaires"                      ON)
option(TI_WERROR     "Traiter les avertissements comme des erreurs"      OFF)
option(TI_SANITIZERS "Activer AddressSanitizer et UndefinedBehaviorSanitizer (GCC/Clang)" OFF)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Type de compilation" FORCE)
endif()

# ------------------------------------------------------------------ avertissements
if(MSVC)
    set(TI_AVERTISSEMENTS /W3)
    if(TI_WERROR)
        list(APPEND TI_AVERTISSEMENTS /WX)
    endif()
else()
    set(TI_AVERTISSEMENTS -Wall -Wextra -Wpedantic -Wshadow
                          -Wstrict-prototypes -Wmissing-prototypes)
    if(TI_WERROR)
        list(APPEND TI_AVERTISSEMENTS -Werror)
    endif()
endif()

if(TI_SANITIZERS AND NOT MSVC)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -g)
    add_link_options(-fsanitize=address,undefined)
endif()

# ------------------------------------------------------------------ bibliotheque
add_library(traitement_images STATIC
    src/alea.c
    src/image.c
    src/traitement_base.c
    src/convolution.c
    src/fourier.c
    src/contours.c
    src/segmentation.c
    src/couleur.c
    src/binaire.c
    src/texture.c
    src/chaine.c
    src/fichiers.c
    src/stb_impl.c)
add_library(traitement_images::traitement_images ALIAS traitement_images)

target_include_directories(traitement_images PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include/traitement_images>)
target_include_directories(traitement_images PRIVATE third_party/stb)   # stb : usage interne
target_compile_options(traitement_images PRIVATE ${TI_AVERTISSEMENTS})
target_compile_definitions(traitement_images PUBLIC _USE_MATH_DEFINES)
if(MSVC)
    target_compile_definitions(traitement_images PUBLIC _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_definitions(traitement_images PRIVATE _DEFAULT_SOURCE)
    target_link_libraries(traitement_images PUBLIC m)   # bibliotheque mathematique
endif()

# ------------------------------------------------------------------ exemples
if(TI_EXEMPLES)
    foreach(exemple demo traitement premiers_pas photos)
        add_executable(${exemple} exemples/${exemple}.c)
        target_link_libraries(${exemple} PRIVATE traitement_images)
        target_compile_options(${exemple} PRIVATE ${TI_AVERTISSEMENTS})
    endforeach()
endif()

# ------------------------------------------------------------------ tests
if(TI_TESTS)
    enable_testing()
    add_executable(tests tests/tests.c)
    target_link_libraries(tests PRIVATE traitement_images)
    target_compile_options(tests PRIVATE ${TI_AVERTISSEMENTS})
    add_test(NAME tests_unitaires COMMAND tests
             WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    if(TI_EXEMPLES)
        file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/resultats)
        add_test(NAME demonstration COMMAND demo ${CMAKE_CURRENT_BINARY_DIR}/resultats)
        add_test(NAME photos COMMAND photos ${CMAKE_CURRENT_SOURCE_DIR}/images
                 ${CMAKE_CURRENT_BINARY_DIR}/resultats)
    endif()
endif()

# ------------------------------------------------------------------ installation
include(GNUInstallDirs)
install(TARGETS traitement_images EXPORT traitement_imagesTargets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/traitement_images)
install(EXPORT traitement_imagesTargets NAMESPACE traitement_images::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/traitement_images)
