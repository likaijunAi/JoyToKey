cmake_minimum_required(VERSION 3.16)

project(JoyToKey
    VERSION 0.1.0
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Qt 6.2+：qt_add_executable 会自动完成 finalize（低版本需手动 qt_finalize_executable）
find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

set(SOURCES
    src/main.cpp
    src/core/InputTypes.cpp
    src/core/InputTypes.h
    src/core/Profile.cpp
    src/core/Profile.h
    src/core/XInputSource.cpp
    src/core/XInputSource.h
    src/core/MappingEngine.cpp
    src/core/MappingEngine.h
    src/core/OutputSimulator.cpp
    src/core/OutputSimulator.h
    src/core/MappingWorker.cpp
    src/core/MappingWorker.h
    src/core/ProfileStore.cpp
    src/core/ProfileStore.h
    src/core/JoyToKeyImporter.cpp
    src/core/JoyToKeyImporter.h
    src/ui/BindingOptionsDialog.cpp
    src/ui/BindingOptionsDialog.h
    src/ui/VkHelper.cpp
    src/ui/VkHelper.h
    src/ui/CaptureDialog.cpp
    src/ui/CaptureDialog.h
    src/ui/MainWindow.cpp
    src/ui/MainWindow.h
    resources/icons.qrc
    app.rc
)

# qt_add_executable：由 Qt 提供 Win32 入口点包装（qt6main），
# 否则 MSVC 下 WIN32 子系统找不到 WinMain 会链接失败（LNK2019）。
# WIN32 关键字：生成 GUI 子系统程序，不弹控制台窗口。
qt_add_executable(${PROJECT_NAME} WIN32 ${SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Widgets
    xinput.lib
    user32.lib
)

if(MSVC)
    # 源码含中文字符串且为 UTF-8 无 BOM，强制 MSVC 按 UTF-8 解读源文件，
    # 避免 C4819 警告与字符串乱码。
    target_compile_options(${PROJECT_NAME} PRIVATE /utf-8 /W3)
    # manifest 已由 app.rc 以资源 ID=1 嵌入（app.manifest，含 requireAdministrator）。
    # 关闭链接器默认 manifest，否则两者都写 RT_MANIFEST ID=1，
    # CVTRES 会报 CVT1100 duplicate resource 并连带 LNK1123。
    target_link_options(${PROJECT_NAME} PRIVATE /MANIFEST:NO)
    # Debug 配置显式生成完整调试符号（/Zi 编译 + /DEBUG 链接）。
    # 不依赖 CMAKE_CXX_FLAGS_DEBUG：VS 多配置下该变量被某次无 MSVC 环境的
    # configure 污染为空，导致 vcxproj 的 GenerateDebugInformation=false、无 PDB。
    target_compile_options(${PROJECT_NAME} PRIVATE "$<$<CONFIG:Debug>:/Zi>")
    target_link_options(${PROJECT_NAME} PRIVATE "$<$<CONFIG:Debug>:/DEBUG>")
endif()

# 构建后自动拷贝 Qt 运行库到 exe 目录，使产物可直接双击运行，
# 不依赖 PATH 注入（避免 CMakePresets environment.PATH 的宏展开兼容问题）。
if(WIN32)
    # 从 Qt6Widgets.dll 位置推导 Qt bin 目录（Widgets 已链接，路径必存在）
    get_target_property(_qt_widgets_dll Qt6::Widgets IMPORTED_LOCATION_RELEASE)
    if(NOT _qt_widgets_dll)
        get_target_property(_qt_widgets_dll Qt6::Widgets IMPORTED_LOCATION)
    endif()
    get_filename_component(_qt_bin_dir "${_qt_widgets_dll}" DIRECTORY)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt
        HINTS "${_qt_bin_dir}"
        NO_DEFAULT_PATH)
    if(WINDEPLOYQT_EXECUTABLE)
        # 按构建配置显式指定 debug/release：windeployqt 靠 exe 头部猜测，
        # MSVC 多配置生成器下 Debug exe 常被误判为 release，导致拷错 DLL
        # （Debug exe 导入 Qt6Cored/Guid/Widgetsd.dll，必须部署 d 版）。
        set(_deploy_mode "$<$<CONFIG:Debug>:--debug>$<$<NOT:$<CONFIG:Debug>>:--release>")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND "${WINDEPLOYQT_EXECUTABLE}"
                    "$<TARGET_FILE:${PROJECT_NAME}>"
                    ${_deploy_mode}
                    --no-translations
            COMMENT "Deploying Qt runtime libraries..."
            VERBATIM)
    else()
        message(WARNING "windeployqt not found; run it manually on the built exe.")
    endif()
endif()
