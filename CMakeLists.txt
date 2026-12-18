cmake_minimum_required(VERSION 3.21)
project(ShoppingList VERSION 1.1 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
option(SHOPPING_ASAN "Enable AddressSanitizer and leak detection on Linux" OFF)
if(SHOPPING_ASAN)
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang)$")
        message(FATAL_ERROR "SHOPPING_ASAN requires GCC or Clang on Linux")
    endif()
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
endif()

add_executable(calculator src/calculator_main.cpp src/core/calculator.cpp)
find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Sql Network Concurrent)
qt_standard_project_setup()
include_directories(src)
add_library(shopping_ui STATIC src/core/constants.h src/storage/dbmanager.cpp src/windows/mainwindow.cpp src/api/rateclient.cpp src/network/udpsync.cpp src/models/items.cpp src/widgets/summary.cpp src/windows/editor.cpp)
target_link_libraries(shopping_ui PUBLIC Qt6::Widgets Qt6::Sql Qt6::Network Qt6::Concurrent)
qt_add_executable(ShoppingList WIN32 src/main.cpp)
target_link_libraries(ShoppingList PRIVATE shopping_ui)
set_target_properties(ShoppingList PROPERTIES AUTORCC ON)
target_sources(ShoppingList PRIVATE resources/resources.qrc)
install(TARGETS ShoppingList RUNTIME DESTINATION bin)
install(FILES sample.json DESTINATION bin)
if(WIN32)
    get_filename_component(compiler_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
    set(deploy_options --compiler-runtime --no-translations --verbose 0)
    if(Qt6_VERSION VERSION_GREATER_EQUAL 6.7)
        list(APPEND deploy_options --include-plugins qoffscreen)
    endif()
    add_custom_command(TARGET ShoppingList POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E env "PATH=${compiler_dir};$ENV{PATH}"
            "$<TARGET_FILE_DIR:Qt6::qmake>/windeployqt.exe"
            ${deploy_options}
            "$<TARGET_FILE:ShoppingList>"
        COMMENT "Deploying Qt runtime for ShoppingList"
        VERBATIM)
    qt_generate_deploy_app_script(TARGET ShoppingList OUTPUT_SCRIPT deploy NO_UNSUPPORTED_PLATFORM_ERROR)
    install(SCRIPT ${deploy})
endif()
enable_testing()
add_test(NAME smoke COMMAND ShoppingList --test)
set_tests_properties(smoke PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
install(TARGETS calculator RUNTIME DESTINATION bin)


add_executable(test_calculator tests/test_calculator.cpp src/core/calculator.cpp)
add_test(NAME operations COMMAND test_calculator)
add_executable(test_import tests/test_import.cpp src/storage/dbmanager.cpp src/models/items.cpp)
target_link_libraries(test_import PRIVATE Qt6::Widgets Qt6::Sql Qt6::Concurrent)
add_test(NAME bulk_import COMMAND test_import)
add_test(NAME migration COMMAND ShoppingList --test --migration)
set_tests_properties(migration PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_items tests/test_items.cpp)
target_link_libraries(test_items PRIVATE Qt6::Widgets Qt6::Sql)
add_test(NAME item_totals COMMAND test_items)

add_executable(test_demo tests/test_demo.cpp resources/resources.qrc)
set_target_properties(test_demo PROPERTIES AUTORCC ON)
target_link_libraries(test_demo PRIVATE shopping_ui)
add_test(NAME demo_udp COMMAND test_demo --demo --transfer)
set_tests_properties(demo_udp PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 25)

# Keep Qt-generated files alongside the other CMake intermediates.
foreach(target shopping_ui ShoppingList test_calculator test_import test_items test_demo)
    set_target_properties(${target} PROPERTIES
        AUTOGEN_BUILD_DIR "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/${target}.dir/autogen")
endforeach()
