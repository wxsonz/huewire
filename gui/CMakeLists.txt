# gui/CMakeLists.txt: the window (g-14), built only with -DWITH_GUI=ON.
# hw_gui: every gui/bridge/*.cpp but main.cpp, plus gui/qml/**.qml as
# resources under qrc:/huewire/; huewire-window: main.cpp on hw_gui.
# Tests link hw_gui too. Manager's file.
# GLOBAL: tests/ links Qt6::Test and hw_gui's Qt targets too
find_package(Qt6 6.5 REQUIRED COMPONENTS Quick Test GLOBAL)
find_package(LayerShellQt QUIET GLOBAL)
set(CMAKE_AUTOMOC ON)

file(GLOB bridge CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/bridge/*.cpp)
list(FILTER bridge EXCLUDE REGEX "/main\\.cpp$")
file(GLOB_RECURSE qml CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/qml/*.qml)

add_library(hw_gui STATIC ${bridge}
	${CMAKE_CURRENT_SOURCE_DIR}/bridge/theme_model.h
	${CMAKE_CURRENT_SOURCE_DIR}/bridge/session_bridge.h)
qt_add_resources(hw_gui huewire_qml PREFIX /huewire
	BASE ${CMAKE_CURRENT_SOURCE_DIR}/qml FILES ${qml})
target_link_libraries(hw_gui PUBLIC Qt6::Quick hw_session)
if(LayerShellQt_FOUND)
	target_link_libraries(hw_gui PUBLIC LayerShellQt::Interface)
	target_compile_definitions(hw_gui PUBLIC HW_LAYER_SHELL)
endif()

add_executable(huewire-window ${CMAKE_CURRENT_SOURCE_DIR}/bridge/main.cpp)
target_link_libraries(huewire-window PRIVATE hw_gui)

# make install (PREFIX ~/.local by default): the window and its launcher
# entry, so a launcher such as fuzzel finds it by name
include(GNUInstallDirs)
install(TARGETS huewire-window RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/huewire-window.desktop
	DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
