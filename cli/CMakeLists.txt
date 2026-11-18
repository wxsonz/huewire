# the command: cli/ (the entry, shared helpers, dump, apply) and its
# command folders cli/choose/, cli/list/, cli/install/ and cli/marks/, one
# executable
file(GLOB srcs CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.c
	${CMAKE_CURRENT_SOURCE_DIR}/choose/*.c ${CMAKE_CURRENT_SOURCE_DIR}/list/*.c
	${CMAKE_CURRENT_SOURCE_DIR}/install/*.c ${CMAKE_CURRENT_SOURCE_DIR}/marks/*.c)
add_executable(huewire ${srcs})
target_link_libraries(huewire PRIVATE hw_scheme hw_text hw_library hw_apply
	hw_catalog hw_state hw_recolour hw_sysconfig hw_browse hw_install hw_marks)

# make install: the command
include(GNUInstallDirs)
install(TARGETS huewire RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
