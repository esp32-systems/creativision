#
#       To add a module, add it to include_directories and non bottom tier interface libraries
#       Could 'appify' this with a skeleton ?
#
cmake_minimum_required(VERSION 3.13)
project(runtime)

option(SDL_LOCATION "Use a specific location" OFF)
#
#       This forces RUNTIME compilation, which stops ESP-IDF libraries etc. being
#       used.
#
add_compile_definitions(RUNTIME)
add_compile_definitions(DEBUG)
#
#       BACKSLASH=1 makes file names use \ instead of / (Windows). The makefiles pass it;
#       if not given, it is set from the platform.
#
if (NOT DEFINED BACKSLASH)
    if (WIN32)
        set(BACKSLASH 1)
    else()
        set(BACKSLASH 0)
    endif()
endif()
add_compile_definitions(BACKSLASH=${BACKSLASH})
#
#       Compile options
#
add_compile_options(-Wall -Wno-unused-variable -Wno-unused-function -Werror -Wno-char-subscripts)
#
#       Include directory, one for each module.
#
include_directories(include)
set(LIBDIR ${ROOTDIR}/library)
include_directories(${LIBDIR}/include)
include_directories(${LIBDIR}/common/include)
include_directories(${LIBDIR}/display/include)
include_directories(${LIBDIR}/usb/include)
include_directories(${LIBDIR}/psram/include)
include_directories(${LIBDIR}/keyboard/include)
include_directories(${LIBDIR}/hid/include)
include_directories(${LIBDIR}/v9938/include)
include_directories(${LIBDIR}/cpu65c02/include)
include_directories(${LIBDIR}/pia6821/include)
include_directories(${LIBDIR}/sn76489/include)
include_directories(${LIBDIR}/sound/include)
include_directories(${LIBDIR}/storage/include)
include_directories(${LIBDIR}/control/include)
#
#       Add the SDL3 stuff
#
if(SDL_LOCATION)
    add_subdirectory(somewhere.sdl3.is EXCLUDE_FROM_ALL)
else()
    find_package(SDL3 REQUIRED CONFIG COMPONENTS SDL3)
endif()
#
#       Runtime source.
#
file(GLOB_RECURSE RUNTIME_SOURCES "source/*.c")
#
#       The module/app that one wishes to actually run.
#
file(GLOB APP_TOP_SOURCES "${APPDIR}/*.[csS]")
file(GLOB_RECURSE APP_SOURCES "${APPDIR}/app/*.[csS]")
file(GLOB_RECURSE APP_LIBRARY "${APPDIR}/library/*.[csS]")
include_directories(${APPDIR}/include)
#
#       --help : the runtime's options, then the application's, from help.txt in its directory
#       (if it has one), made into apphelp.h. Changing help.txt runs CMake again.
#
get_filename_component(APP_NAME ${APPDIR} NAME)
set(APP_HELP "")
if (EXISTS ${APPDIR}/help.txt)
    file(READ ${APPDIR}/help.txt APP_HELP)
    string(REPLACE "\\" "\\\\" APP_HELP "${APP_HELP}")
    string(REPLACE "\"" "\\\"" APP_HELP "${APP_HELP}")
    string(REPLACE "\n" "\\n\"\n    \"" APP_HELP "${APP_HELP}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${APPDIR}/help.txt)
endif()
file(WRITE ${CMAKE_BINARY_DIR}/apphelp.h.new "static const char APP_NAME[] = \"${APP_NAME}\";\nstatic const char APP_HELP[] =\n    \"${APP_HELP}\";\n")
configure_file(${CMAKE_BINARY_DIR}/apphelp.h.new ${CMAKE_BINARY_DIR}/generated/apphelp.h COPYONLY)
include_directories(${CMAKE_BINARY_DIR}/generated)

#
#       Libraries out of the bottom interface tier than are required.
#
file(GLOB_RECURSE INPUT_LIB "${LIBDIR}/keyboard/src/*.[csS]" "${LIBDIR}/hid/src/*.[csS]")
file(GLOB_RECURSE VIDEO_LIB "${LIBDIR}/v9938/src/*.[csS]")
file(GLOB_RECURSE CPU_LIB "${LIBDIR}/cpu65c02/src/*.[csS]" "${LIBDIR}/pia6821/src/*.[csS]")
file(GLOB_RECURSE CONTROL_LIB "${LIBDIR}/control/src/*.[csS]")
file(GLOB_RECURSE SOUND_LIB "${LIBDIR}/sound/src/*.[csS]" "${LIBDIR}/sn76489/src/*.[csS]")

add_executable(runtime 
    ${APP_TOP_SOURCES} ${APP_SOURCES} ${APP_LIBRARY} ${RUNTIME_SOURCES}
    ${LIBDIR}/display/src/systemfont.c
    ${LIBDIR}/storage/src/fileio/changedir.c
    ${INPUT_LIB} ${VIDEO_LIB} ${CPU_LIB} ${SOUND_LIB} ${CONTROL_LIB}
)

target_link_libraries(runtime PRIVATE SDL3::SDL3 m)
if (WIN32)
    target_link_libraries(runtime PRIVATE ws2_32)                                   # -control's TCP port
endif()
