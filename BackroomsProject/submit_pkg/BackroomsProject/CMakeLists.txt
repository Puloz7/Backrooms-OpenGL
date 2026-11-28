cmake_minimum_required(VERSION 3.15)
project(Backrooms LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(Backrooms
    main.cpp
    third_party/glad/src/glad.c
)

target_include_directories(Backrooms PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/glad/include
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/glfw/include
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/glm
)

# GLFW 配置：只编译库本身
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/glfw)
target_link_libraries(Backrooms PRIVATE glfw ${GLFW_LIBRARIES} ${CMAKE_DL_LIBS})

if (WIN32)
    target_link_libraries(Backrooms PRIVATE opengl32)
else ()
    find_package(OpenGL REQUIRED)
    target_link_libraries(Backrooms PRIVATE OpenGL::GL)
endif ()

# 让程序总能找到 shaders 目录（运行时从磁盘读取 .vert/.frag）
target_compile_definitions(Backrooms PRIVATE
    SHADER_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/shaders/\"
)

# 同时复制一份到可执行文件目录，便于直接双击运行
add_custom_command(TARGET Backrooms POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/shaders
            $<TARGET_FILE_DIR:Backrooms>/shaders
)
