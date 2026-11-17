file(GLOB srcs CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.c)
add_executable(huewire ${srcs})
target_link_libraries(huewire PRIVATE hw_scheme hw_text hw_library hw_apply
	hw_catalog hw_state hw_recolour hw_sysconfig)
