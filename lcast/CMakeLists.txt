cmake_minimum_required(VERSION 3.21)
project(LCast VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
find_package(Qt6 6.5 REQUIRED COMPONENTS Network Quick QuickControls2)
qt_standard_project_setup()

qt_add_executable(lcast main.cpp castcontroller.cpp castcontroller.h castlinkserver.cpp castlinkserver.h castlinkprotocol.h)
set_target_properties(lcast PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES
                                       QT_QML_MODULE_NO_IMPORT_SCAN TRUE)
target_link_libraries(lcast PRIVATE Qt6::Network Qt6::Quick Qt6::QuickControls2)
target_compile_definitions(lcast PRIVATE CASTLINK_APP="lcast" CASTLINK_APP_TITLE="LCast")

add_executable(lcast-native-host castlinkhost.cpp castlinkprotocol.h)
set_target_properties(lcast-native-host PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES)
target_compile_definitions(lcast-native-host PRIVATE CASTLINK_APP="lcast" CASTLINK_APP_TITLE="LCast")
target_link_libraries(lcast-native-host PRIVATE Qt6::Network)

include(CTest)
if(BUILD_TESTING)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_test(NAME castlink-host COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/test_castlink_host.py" "$<TARGET_FILE:lcast-native-host>")
endif()

qt_add_resources(lcast app PREFIX / FILES Main.qml)
set(kcast_ui "${CMAKE_CURRENT_SOURCE_DIR}/../package/contents/ui")
qt_add_resources(lcast parser PREFIX / BASE "${kcast_ui}" FILES "${kcast_ui}/playlistparser.js")
set(kcast_code "${CMAKE_CURRENT_SOURCE_DIR}/../package/contents/code")
qt_add_resources(lcast hls PREFIX / BASE "${kcast_code}" FILES "${kcast_code}/cast_hls.py")
set(icon "${CMAKE_CURRENT_SOURCE_DIR}/../package/contents/icons/kcast_icon_128x128.png")
set_source_files_properties("${icon}" PROPERTIES QT_RESOURCE_ALIAS lcast.png)
qt_add_resources(lcast icon PREFIX / FILES "${icon}")

install(TARGETS lcast lcast-native-host RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(FILES de.agundur.lcast.desktop DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
install(FILES "${icon}" DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/128x128/apps"
        RENAME de.agundur.lcast.png)
