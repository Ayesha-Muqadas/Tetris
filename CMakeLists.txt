cmake_minimum_required(VERSION 3.15)
project(RetroPulseTetris VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find SFML
find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

# Header files
set(HEADERS
    utils.h
    pieces.h
    functionality.h
)

# Source files
set(SOURCES
    main.cpp
)

# Executable target
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Link SFML libraries
target_link_libraries(${PROJECT_NAME} PRIVATE sfml-graphics sfml-window sfml-system)

# Set runtime output directories
set_target_properties(${PROJECT_NAME} PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

# Post-build copy of img assets to compile folder
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/img"
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/img"
    COMMENT "Copying assets to build output..."
)

# Post-build copy of default highscores to compile folder
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
    "${CMAKE_CURRENT_SOURCE_DIR}/highscores.txt"
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/highscores.txt"
    COMMENT "Copying default highscores board to build output..."
)
