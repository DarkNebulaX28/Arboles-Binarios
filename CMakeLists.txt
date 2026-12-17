cmake_minimum_required(VERSION 3.20)
project(Arboris VERSION 2.0.0 LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Tipo de compilacion" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ARBORIS_BUILD_TESTS "Compilar pruebas unitarias de Arboris" ON)
option(ARBORIS_BUILD_GUI "Compilar aplicacion grafica de Arboris" ON)
option(ARBORIS_OFFLINE "Usar dependencias locales sin descargar con FetchContent" OFF)

function(arboris_apply_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(arboris_core STATIC
    src/TreeCore/Nodes/BinaryNode.cpp
    src/TreeCore/Events/AnimationEvents.cpp
    src/TreeCore/Balancing/AvlBalancer.cpp
    src/TreeCore/BinarySearchTree/BinarySearchTree.cpp
    src/TreeCore/Traversals/TreeTraversals.cpp
    src/TreeCore/GraphSearch/GraphSearch.cpp
    src/TreeCore/History/TreeHistory.cpp
    src/InputValidation/InputValidator.cpp
)
target_include_directories(arboris_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
arboris_apply_warnings(arboris_core)

add_library(arboris_layout STATIC
    src/TreeLayout/TreeLayout.cpp
)
target_link_libraries(arboris_layout PUBLIC arboris_core)
arboris_apply_warnings(arboris_layout)

add_library(arboris_persistence STATIC
    src/Persistence/FileTreeRepository.cpp
    src/Persistence/AcademicPresets.cpp
    src/Persistence/SvgExporter.cpp
)
target_link_libraries(arboris_persistence PUBLIC arboris_core arboris_layout)
arboris_apply_warnings(arboris_persistence)

if(ARBORIS_BUILD_GUI AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/App/main.cpp")
    find_package(OpenGL REQUIRED)

    find_package(glfw3 3.4 QUIET)
    if(NOT glfw3_FOUND)
        if(ARBORIS_OFFLINE)
            message(FATAL_ERROR "ARBORIS_OFFLINE=ON pero no se encontro GLFW 3.4 instalado en el sistema.")
        endif()
        include(FetchContent)
        FetchContent_Declare(
            glfw
            GIT_REPOSITORY https://github.com/glfw/glfw.git
            GIT_TAG 3.4
            GIT_SHALLOW TRUE
        )
        set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
        set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
        set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(glfw)
    endif()

    if(ARBORIS_OFFLINE)
        set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")
        if(NOT EXISTS "${IMGUI_DIR}/imgui.cpp")
            message(FATAL_ERROR "ARBORIS_OFFLINE=ON pero falta Dear ImGui en third_party/imgui.")
        endif()
    else()
        include(FetchContent)
        FetchContent_Declare(
            imgui
            GIT_REPOSITORY https://github.com/ocornut/imgui.git
            GIT_TAG v1.92.5
            GIT_SHALLOW TRUE
        )
        FetchContent_MakeAvailable(imgui)
        set(IMGUI_DIR "${imgui_SOURCE_DIR}")
    endif()

    add_library(arboris_imgui STATIC
        "${IMGUI_DIR}/imgui.cpp"
        "${IMGUI_DIR}/imgui_draw.cpp"
        "${IMGUI_DIR}/imgui_tables.cpp"
        "${IMGUI_DIR}/imgui_widgets.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_glfw.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp"
    )
    target_include_directories(arboris_imgui PUBLIC
        "${IMGUI_DIR}"
        "${IMGUI_DIR}/backends"
    )
    target_link_libraries(arboris_imgui PUBLIC glfw OpenGL::GL)

    add_executable(arboris
        src/App/main.cpp
        src/App/CliOptions.cpp
        src/App/CommandParser.cpp
        src/Visualization/ThemePalette.cpp
        src/Visualization/UiIcons.cpp
        src/Visualization/UiComponents.cpp
        src/Visualization/PseudocodeModel.cpp
        src/Visualization/SplashIntro.cpp
        src/Visualization/AnimationController.cpp
        src/Visualization/TreeCanvas.cpp
        src/Visualization/WindowManager.cpp
    )
    target_link_libraries(arboris PRIVATE
        arboris_core
        arboris_layout
        arboris_persistence
        arboris_imgui
        OpenGL::GL
    )
    if(WIN32)
        target_sources(arboris PRIVATE src/App/arboris.rc)
        target_link_libraries(arboris PRIVATE gdi32 user32 shell32)
    endif()
    arboris_apply_warnings(arboris)
endif()

if(ARBORIS_BUILD_TESTS)
    enable_testing()
    include(GoogleTest)

    if(ARBORIS_OFFLINE)
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/googletest/CMakeLists.txt")
            add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/third_party/googletest" EXCLUDE_FROM_ALL)
        else()
            find_package(GTest REQUIRED)
        endif()
    else()
        include(FetchContent)
        FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.18.0
            GIT_SHALLOW TRUE
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(arboris_tests
        src/App/CliOptions.cpp
        src/App/CommandParser.cpp
        tests/TreeCore/StructuresTests.cpp
        tests/TreeCore/BinaryNodeTests.cpp
        tests/TreeCore/BinarySearchTreeTests.cpp
        tests/TreeCore/AvlBalancingTests.cpp
        tests/TreeCore/TraversalsAndSearchTests.cpp
        tests/TreeCore/TreeHistoryTests.cpp
        tests/TreeLayout/TreeLayoutTests.cpp
        tests/InputValidation/InputValidatorTests.cpp
        tests/Persistence/PersistenceTests.cpp
        tests/App/CliOptionsTests.cpp
        tests/App/CommandParserTests.cpp
    )
    target_link_libraries(arboris_tests PRIVATE
        arboris_core
        arboris_layout
        arboris_persistence
        GTest::gtest_main
    )
    arboris_apply_warnings(arboris_tests)

    gtest_discover_tests(arboris_tests
        DISCOVERY_MODE PRE_TEST
    )
endif()