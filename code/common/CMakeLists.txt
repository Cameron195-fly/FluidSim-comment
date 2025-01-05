enable_language(C CXX)

# 收集所有源文件和头文件
file(GLOB_RECURSE COMMON_SOURCE_FILES "./src/*.cpp")
file(GLOB_RECURSE COMMON_HEADER_FILES "./include/*.h ./include/*.hpp")

# 将头文件添加到IDE的Header Files组中
source_group("Header Files" FILES ${COMMON_HEADER_FILES})

# 创建common静态库
add_library(common STATIC "${COMMON_SOURCE_FILES}" "${COMMON_HEADER_FILES}")
target_include_directories(common PRIVATE "./include")