# tests/CMakeLists.txt: finds every test (project/PROJECT.md, "Tests").
# A .c file in tests/<folder>/ is one program linked with hw_<lib>; a .sh
# or .py file is one script. Exit 77 means skipped. Manager's file.
set(HW_GCS "$ENV{HOME}/_dot/ghostty_colour_sync" CACHE PATH "gcs checkout")
set(HW_THEMES "/usr/share/ghostty/themes" CACHE PATH "Ghostty's themes")
find_program(PYTHON3 python3)

# gcs's answers depend on gcs, gcs_ref.py and the themes, never on our code:
# one cache for every build folder and every swarm worktree, keyed by those,
# so a new worktree doesn't render 819 themes x 6 accents again. Outside the
# work tree (in git's common folder); gcs_ref.py writes it atomically.
execute_process(COMMAND git rev-parse --path-format=absolute --git-common-dir
	WORKING_DIRECTORY ${CMAKE_SOURCE_DIR} OUTPUT_VARIABLE hw_git
	OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE hw_git_rc ERROR_QUIET)
execute_process(COMMAND git rev-parse HEAD:./ WORKING_DIRECTORY ${HW_GCS}
	OUTPUT_VARIABLE hw_gcs_tree ERROR_QUIET)
execute_process(COMMAND git diff HEAD -- . WORKING_DIRECTORY ${HW_GCS}
	OUTPUT_VARIABLE hw_gcs_diff ERROR_QUIET)
file(SHA256 ${CMAKE_CURRENT_SOURCE_DIR}/lib/gcs_ref.py hw_ref_py)
file(TIMESTAMP ${HW_THEMES} hw_themes_time "%s")
string(SHA256 hw_ref_key
	"${hw_ref_py}${hw_gcs_tree}${hw_gcs_diff}${HW_THEMES}${hw_themes_time}")
string(SUBSTRING ${hw_ref_key} 0 16 hw_ref_key)
if(hw_git_rc EQUAL 0 AND hw_gcs_tree)
	set(HW_REF_DIR ${hw_git}/hw-ref/${hw_ref_key})
else()
	set(HW_REF_DIR ${CMAKE_BINARY_DIR}/ref)
endif()

set(env
	"HUEWIRE=$<TARGET_FILE:huewire>"
	"HW_TESTLIB=${CMAKE_CURRENT_SOURCE_DIR}/lib"
	"HW_GCS=${HW_GCS}"
	"HW_REF=${HW_REF_DIR}"
	"HW_THEMES=${HW_THEMES}"
	"PYTHON3=${PYTHON3}"
	"QT_QPA_PLATFORM=offscreen")
if(WITH_GUI)
	list(APPEND env "HUEWIRE_WINDOW=$<TARGET_FILE:huewire-window>")
endif()

# hw_tests(folder lib...): every test in tests/<folder>/, linked with libs
# (a .cpp test: gui folders only, built with WITH_GUI)
function(hw_tests folder)
	set(lib ${ARGN})
	set(dir ${CMAKE_CURRENT_SOURCE_DIR}/${folder})
	file(GLOB cs CONFIGURE_DEPENDS ${dir}/*.c ${dir}/*.cpp)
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
				ENVIRONMENT "${env}" LABELS ${folder} TIMEOUT 1800)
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
hw_tests(core/kde hw_kde hw_render hw_scheme hw_theme)
hw_tests(core/vesktop hw_vesktop hw_render hw_scheme hw_theme)
hw_tests(core/sway hw_sway hw_render hw_scheme hw_theme)
hw_tests(core/panelsvg hw_panelsvg)
hw_tests(core/catalog hw_catalog hw_scheme hw_theme)
hw_tests(core/config hw_config)
hw_tests(sys/config hw_sysconfig)
hw_tests(sys/files hw_files)
hw_tests(sys/exec hw_exec)
hw_tests(sys/devtools hw_devtools)
hw_tests(sys/de_kde hw_de_kde)
hw_tests(sys/apply hw_apply hw_scheme hw_theme hw_library)
hw_tests(sys/state hw_state)
hw_tests(sys/recolour hw_recolour hw_scheme hw_theme hw_library)
hw_tests(sys/browse hw_browse hw_scheme hw_theme hw_library)
hw_tests(core/includes hw_includes)
hw_tests(core/settings hw_settings)
hw_tests(sys/record hw_record)
hw_tests(sys/install hw_install)
hw_tests(sys/session hw_session)
hw_tests(sys/marks hw_marks)
if(WITH_GUI)
	# a QtTest class (Q_OBJECT) in a .cpp test needs moc
	set(CMAKE_AUTOMOC ON)
	hw_tests(gui/bridge hw_gui Qt6::Test)
	hw_tests(gui/qml hw_gui Qt6::Test)
	set(CMAKE_AUTOMOC OFF)
endif()
hw_tests(cli)
hw_tests(smoke)
