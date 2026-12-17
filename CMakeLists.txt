# CMakeList.txt: CTFCustomUtil 的 CMake 项目，在此处包括源代码并定义
# 项目特定的逻辑。
#
cmake_minimum_required (VERSION 3.20)
project(CTFCustomUtil VERSION 0.1.0 LANGUAGES CXX)

message(STATUS "CMAKE_CURRENT_SOURCE_DIR = ${CMAKE_CURRENT_SOURCE_DIR}")

add_library(CTFCustomUtil STATIC
	"include/BitMath.h"
	"src/BitMath.cpp"
	"include/TemplateUtil.h")

# 显式要求使用c++20，PUBLIC 关键字可以让依赖该库的程序也获知所需的版本
target_compile_features(CTFCustomUtil PUBLIC cxx_std_20)

set_target_properties(CTFCustomUtil PROPERTIES CXX_EXTENSIONS OFF)

# 将include和src路径写入内部，可以直接导入文件，而不用加文件夹前缀
target_include_directories(CTFCustomUtil
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
		$<INSTALL_INTERFACE:include>
	PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/src
)

if(MSVC)
    target_compile_options(CTFCustomUtil PRIVATE /W4 /permissive-)
endif()

# 如果支持，请为 MSVC 编译器启用热重载。
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

# 将源代码添加到此项目的可执行文件。
# add_executable (CTFCustomUtil "CTFCustomUtil.cpp" "CTFCustomUtil.h")

add_executable(TestCustomUtil "Test/TestBitMath.cpp" "include/TemplateUtil.h")

# 链接库到指定exe中
target_link_libraries(TestCustomUtil PRIVATE CTFCustomUtil)

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET CTFCustomUtil PROPERTY CXX_STANDARD 20)
endif()

# TODO: 如有需要，请添加测试并安装目标。
