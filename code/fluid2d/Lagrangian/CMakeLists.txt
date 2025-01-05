# 启用C和C++语言支持
enable_language(C CXX)

# 收集所有源文件和头文件
file(GLOB_RECURSE Lagrangian2D_SOURCE_FILES "./src/*.cpp")
file(GLOB_RECURSE Lagrangian2D_HEADER_FILES "./include/*.h ./include/*.hpp")

# 将头文件添加到IDE的Header Files组中
source_group("Header Files" FILES ${Lagrangian2D_HEADER_FILES})

# 创建拉格朗日法流体模拟的静态库
add_library(lagrangian2d STATIC "${Lagrangian2D_SOURCE_FILES}" "${Lagrangian2D_HEADER_FILES}")
target_include_directories(lagrangian2d PRIVATE "./include")

# 链接common库
target_link_libraries(lagrangian2d common)

# 链接GLFW库
target_link_libraries(lagrangian2d "${PROJECT_SOURCE_DIR}/third_party/glfw/lib/glfw3.lib")