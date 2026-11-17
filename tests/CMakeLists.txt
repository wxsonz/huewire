# tests/CMakeLists.txt: finds every test (project/PROJECT.md, "Tests").
# A .c file in tests/<folder>/ is one program linked with hw_<lib>; a .sh
# or .py file is one script. Exit 77 means skipped. Manager's file.
set(HW_GCS "$ENV{HOME}/_dot/ghostty_colour_sync" CACHE PATH "gcs checkout")
set(HW_THEMES "/usr/share/ghostty/themes" CACHE PATH "Ghostty's themes")
find_program(PYTHON3 python3)

set(env
	"HUEWIRE=$<TARGET_FILE:huewire>"
	"HW_TESTLIB=${CMAKE_CURRENT_SOURCE_DIR}/lib"
	"HW_GCS=${HW_GCS}"
	"HW_REF=${CMAKE_BINARY_DIR}/ref"
	"HW_THEMES=${HW_THEMES}"
	"PYTHON3=${PYTHON3}")

# hw_tests(folder lib...): every test in tests/<folder>/, linked with libs
function(hw_tests folder)
	set(lib ${ARGN})
	set(dir ${CMAKE_CURRENT_SOURCE_DIR}/${folder})
	file(GLOB cs CONFIGURE_DEPENDS ${dir}/*.c)
	file(GLOB shs CONFIGURE_DEPENDS ${dir}/*.sh)
	file(GLOB pys CONFIGURE_DEPENDS ${dir}/*.py)
	string(REPLACE "/" "_" tag ${folder})
	foreach(f IN LISTS cs)
		get_filename_component(n ${f} NAME_WE)
		add_executable(t_${tag}_${n} ${f})
		target_include_directories(t_${tag}_${n} PRIVATE
			${CMAKE_CURRENT_SOURCE_DIR}/lib)
		if(lib)
			target_link_libraries(t_${tag}_${n} PRIVATE ${lib})
		endif()
		add_test(NAME ${folder}/${n} COMMAND t_${tag}_${n})
	endforeach()
	foreach(f IN LISTS shs)
		get_filename_component(n ${f} NAME)
		add_test(NAME ${folder}/${n} COMMAND bash ${f})
	endforeach()
	foreach(f IN LISTS pys)
		get_filename_component(n ${f} NAME)
		add_test(NAME ${folder}/${n} COMMAND ${PYTHON3} -I ${f})
	endforeach()
	get_property(all DIRECTORY PROPERTY TESTS)
	foreach(t IN LISTS all)
		if(t MATCHES "^${folder}/")
			set_tests_properties(${t} PROPERTIES SKIP_RETURN_CODE 77
				ENVIRONMENT "${env}" LABELS ${folder} TIMEOUT 600)
		endif()
	endforeach()
endfunction()

hw_tests(core/text hw_text)
hw_tests(core/sha256 hw_sha256)
hw_tests(core/colour hw_colour)
hw_tests(core/theme hw_theme)
hw_tests(core/scheme hw_scheme hw_theme)
hw_tests(sys/paths hw_paths)
hw_tests(sys/library hw_library hw_text)
hw_tests(core/render hw_render)
hw_tests(core/tmux hw_tmux hw_render hw_scheme hw_theme)
hw_tests(core/ghostty hw_ghostty hw_render hw_scheme hw_theme)
hw_tests(core/mako hw_mako hw_render hw_scheme hw_theme)
hw_tests(core/fuzzel hw_fuzzel hw_render hw_scheme hw_theme)
hw_tests(core/yazi hw_yazi hw_render hw_scheme hw_theme)
hw_tests(core/claude hw_claude hw_render hw_scheme hw_theme)
hw_tests(core/toml hw_toml)
hw_tests(core/nvimdata hw_nvimdata)
hw_tests(core/nvim hw_nvim hw_render hw_scheme hw_theme)
hw_tests(core/hermes hw_hermes hw_render hw_scheme hw_theme)
hw_tests(core/spicetify hw_spicetify hw_render hw_scheme hw_theme)
hw_tests(core/config hw_config)
hw_tests(sys/config hw_sysconfig)
hw_tests(sys/files hw_files)
hw_tests(sys/exec hw_exec)
hw_tests(sys/devtools hw_devtools)
hw_tests(sys/apply hw_apply hw_scheme hw_theme hw_library)
hw_tests(cli)
hw_tests(smoke)
