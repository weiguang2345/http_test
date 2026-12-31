cmake_minimum_required(VERSION 3.16)
project(MiniKV VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(MINIKV_STATIC "Link the minikv executable statically (Linux)" OFF)

add_executable(minikv
    src/main.c
    src/parser.c
    src/engine.c
    src/storage.c
    src/http_server.c
    src/api_handler.c
)
target_include_directories(minikv PRIVATE include)

if(MINIKV_STATIC)
    target_link_options(minikv PRIVATE -static)
endif()

include(CTest)
if(BUILD_TESTING)
    find_path(CHECK_INCLUDE_DIR NAMES check.h)
    find_library(CHECK_LIBRARY NAMES check)
    if(CHECK_INCLUDE_DIR AND CHECK_LIBRARY)
        find_library(SUBUNIT_LIBRARY NAMES subunit)

        add_executable(test_storage
            test/test_storage.c
            src/storage.c
        )
        target_include_directories(test_storage PRIVATE include ${CHECK_INCLUDE_DIR})
        target_link_libraries(test_storage PRIVATE ${CHECK_LIBRARY} m pthread)
        if(SUBUNIT_LIBRARY)
            target_link_libraries(test_storage PRIVATE ${SUBUNIT_LIBRARY})
        endif()

        add_test(NAME StorageTest COMMAND test_storage)
    else()
        message(WARNING "libcheck not found; test_storage will not be built (Debian/Ubuntu: sudo apt install check)")
    endif()
endif()
