cmake_minimum_required(VERSION 3.10)
project(client)

set(CLIENT_LIB client)

file(GLOB CS_CLIENT_SRC "*.cpp")
file(GLOB CS_EV_SRC "events/*.cpp")
file(GLOB CS_WPN_SRC "cs_wpn/*.cpp")
file(GLOB CS_WPNSH_SRC "../dlls/wpn_shared/*.cpp")
file(GLOB CS_HUD_SRC "hud/*.cpp")
file(GLOB CS_STUDIO_SRC "studio/*.cpp")
file(GLOB CS_INPUT_SRC "input/*.cpp")
file(GLOB CS_PM_SRC "../pm_shared/*.cpp")
file(GLOB CS_GAMSH_SRC "../game_shared/*.cpp")
file(GLOB MINIUTL_SRC "../3rdparty/mainui_cpp/miniutl/*.cpp")
file(GLOB CS_PARTICLEMAN_SRC "particleman/*.cpp")

list(REMOVE_ITEM CS_CLIENT_SRC "${CMAKE_CURRENT_SOURCE_DIR}/ev_hldm.cpp")
list(REMOVE_ITEM CS_INPUT_SRC "${CMAKE_CURRENT_SOURCE_DIR}/input/input_sdl.cpp")
list(REMOVE_ITEM CS_CLIENT_SRC "${CMAKE_CURRENT_SOURCE_DIR}/inputw32.cpp")
list(REMOVE_ITEM CS_WPN_SRC "${CMAKE_CURRENT_SOURCE_DIR}/cs_wpn/cs_baseentity.cpp")
list(APPEND CS_CLIENT_SRC ../common/interface.cpp)
list(APPEND CS_CLIENT_SRC ../public/utflib.cpp)

if(HAVE_STRLCPY)
	add_definitions(-DHAVE_STRLCPY)
else()
	list(APPEND CS_CLIENT_SRC ../public/strlcpy.c)
endif()

if(HAVE_STRLCAT)
	add_definitions(-DHAVE_STRLCAT)
else()
	list(APPEND CS_CLIENT_SRC ../public/strlcat.c)
endif()

list(APPEND CS_CLIENT_SRC ${CS_EV_SRC})
list(APPEND CS_CLIENT_SRC ${CS_WPN_SRC})
list(APPEND CS_CLIENT_SRC ${CS_WPNSH_SRC})
list(APPEND CS_CLIENT_SRC ${CS_HUD_SRC})
list(APPEND CS_CLIENT_SRC ${CS_STUDIO_SRC})
list(APPEND CS_CLIENT_SRC ${CS_PM_SRC})
list(APPEND CS_CLIENT_SRC ${CS_INPUT_SRC})
list(APPEND CS_CLIENT_SRC ${CS_GAMSH_SRC})
list(APPEND CS_CLIENT_SRC ${MINIUTL_SRC})
list(APPEND CS_CLIENT_SRC ${CS_PARTICLEMAN_SRC})

include_directories(
	include
	include/hud
	include/studio
	include/math
	../cl_dll
	../common
	../engine
	../pm_shared
	../dlls
	../game_shared
	../public/
	../public/cl_dll
	../3rdparty/mainui_cpp
	../3rdparty/mainui_cpp/controls
	../3rdparty/mainui_cpp/menus
	../3rdparty/mainui_cpp/miniutl
	particleman)

add_definitions(-DCLIENT_WEAPONS -DCLIENT_DLL -DSTDINT_H=<cstdint>)

if(NOT WIN32)
	add_definitions(-DLINUX -D_LINUX)
endif()
if(NOT MSVC)
	if(NOT WIN32)
		add_definitions(-Dstricmp=strcasecmp -D_strnicmp=strncasecmp -Dstrnicmp=strncasecmp)
	endif()
	add_definitions(-fms-extensions)
else()
	add_definitions(-D_CRT_SECURE_NO_WARNINGS -D_CRT_NONSTDC_NO_DEPRECATE)
endif()

option(BUILD_SAKURA "Build Sakura as an internal client module (no injector)." ON)

if(BUILD_SAKURA)
	file(GLOB_RECURSE SAKURA_SRC
		"${CMAKE_CURRENT_SOURCE_DIR}/sakura/source/*.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/sakura/source/compat/*.cpp")
	# Injection-only leftovers (safe if already deleted)
	list(FILTER SAKURA_SRC EXCLUDE REGEX ".*/main\\.cpp$")
	list(FILTER SAKURA_SRC EXCLUDE REGEX ".*/sakura_precompiled\\.cpp$")
	list(FILTER SAKURA_SRC EXCLUDE REGEX ".*/offsets/.*")
	list(FILTER SAKURA_SRC EXCLUDE REGEX ".*/opengl\\.cpp$")
		list(FILTER SAKURA_SRC EXCLUDE REGEX ".*/interface\\.cpp$")

	set(SAKURA_IMGUI_SRC
		"${CMAKE_CURRENT_SOURCE_DIR}/sakura/third_party/imgui/imgui.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/sakura/third_party/imgui/imgui_draw.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/sakura/third_party/imgui/imgui_tables.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/sakura/third_party/imgui/imgui_widgets.cpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/sakura/third_party/imgui/backends/imgui_impl_opengl2.cpp")

	file(GLOB SAKURA_SOIL_SRC "${CMAKE_CURRENT_SOURCE_DIR}/sakura/libs/image/*.cpp")
	file(GLOB SAKURA_LUA_SRC "${CMAKE_CURRENT_SOURCE_DIR}/sakura/third_party/lua/*.c")
	list(FILTER SAKURA_LUA_SRC EXCLUDE REGEX ".*/lua\\.c$")
	list(FILTER SAKURA_LUA_SRC EXCLUDE REGEX ".*/luac\\.c$")
	list(FILTER SAKURA_LUA_SRC EXCLUDE REGEX ".*/onelua\\.c$")
	list(FILTER SAKURA_LUA_SRC EXCLUDE REGEX ".*/ltests\\.c$")

	# Host client sources only need the thin API header path.
	include_directories(sakura/source)

	add_definitions(-DSAKURA_INTERNAL -DIMGUI_DEFINE_MATH_OPERATORS -DSAKURA_NO_BASS)

	add_library(sakura_internal STATIC
		${SAKURA_SRC}
		${SAKURA_IMGUI_SRC}
		${SAKURA_SOIL_SRC}
		${SAKURA_LUA_SRC})

	# BEFORE so compat/mathlib.h (Vector as vec3_t) and sakura player.h win
	# over directory-level ../common and ../dlls includes.
	target_include_directories(sakura_internal BEFORE PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/sakura/source/compat
		${CMAKE_CURRENT_SOURCE_DIR}/sakura/source
		${CMAKE_CURRENT_SOURCE_DIR}/sakura/third_party/imgui
		${CMAKE_CURRENT_SOURCE_DIR}/sakura/third_party/imgui/backends
		${CMAKE_CURRENT_SOURCE_DIR}/sakura/third_party
		${CMAKE_CURRENT_SOURCE_DIR}/sakura/third_party/lua
		${CMAKE_CURRENT_SOURCE_DIR}/sakura/libs/xor
		${CMAKE_CURRENT_SOURCE_DIR}/sakura/libs/image)

	target_include_directories(sakura_internal PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/include
		${CMAKE_CURRENT_SOURCE_DIR}/include/hud
		${CMAKE_CURRENT_SOURCE_DIR}/include/studio
		${CMAKE_CURRENT_SOURCE_DIR}/include/math
		${CMAKE_CURRENT_SOURCE_DIR}/../common
		${CMAKE_CURRENT_SOURCE_DIR}/../engine
		${CMAKE_CURRENT_SOURCE_DIR}/../pm_shared
		${CMAKE_CURRENT_SOURCE_DIR}/../dlls
		${CMAKE_CURRENT_SOURCE_DIR}/../game_shared
		${CMAKE_CURRENT_SOURCE_DIR}/../public
		${CMAKE_CURRENT_SOURCE_DIR}/../public/cl_dll)

	target_compile_definitions(sakura_internal PRIVATE
		CLIENT_WEAPONS CLIENT_DLL SAKURA_INTERNAL SAKURA_NO_BASS
		IMGUI_DEFINE_MATH_OPERATORS STDINT_H=<cstdint>)

	if(NOT WIN32)
		target_compile_definitions(sakura_internal PRIVATE LINUX _LINUX)
	endif()
	if(NOT MSVC)
		target_compile_options(sakura_internal PRIVATE
			-fms-extensions
			-fpermissive
			-Wno-c++11-narrowing
			-Wno-write-strings
			-Wno-unused-variable
			-Wno-unused-but-set-variable
			-Wno-invalid-source-encoding)
		if(NOT WIN32)
			target_compile_definitions(sakura_internal PRIVATE
				stricmp=strcasecmp _strnicmp=strncasecmp strnicmp=strncasecmp)
		endif()
	else()
		target_compile_definitions(sakura_internal PRIVATE
			_CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_DEPRECATE)
	endif()

	set_target_properties(sakura_internal PROPERTIES
		POSITION_INDEPENDENT_CODE ON
		CXX_STANDARD 17
		CXX_STANDARD_REQUIRED ON)
endif()

add_library(${CLIENT_LIB} SHARED ${CS_CLIENT_SRC})

if(BUILD_SAKURA)
	target_link_libraries(${CLIENT_LIB} PRIVATE sakura_internal)
	if(ANDROID OR CMAKE_SYSTEM_NAME STREQUAL "Android")
		target_compile_definitions(sakura_internal PUBLIC SAKURA_GLES SAKURA_NO_SDL ANDROID)
		target_compile_definitions(${CLIENT_LIB} PRIVATE SAKURA_GLES SAKURA_NO_SDL ANDROID)
		# NDK enables -Werror=format-security; XorStr format args are non-literals.
		target_compile_options(sakura_internal PRIVATE -Wno-error=format-security -Wno-format-security)
		target_compile_options(${CLIENT_LIB} PRIVATE -Wno-error=format-security -Wno-format-security)
		# Engine APK owns SDL2 + GL4ES/GLES. Do NOT link libGLESv1_CM — ImGui
		# would mutate a different GL than the active renderer and tile the frame.
		# GL entry points are loaded via gRenderAPI.GL_GetProcAddress at runtime.
		find_library(SAKURA_LOG_LIB log)
		if(SAKURA_LOG_LIB)
			target_link_libraries(${CLIENT_LIB} PRIVATE ${SAKURA_LOG_LIB})
			target_link_libraries(sakura_internal PUBLIC ${SAKURA_LOG_LIB})
		endif()
		find_library(SAKURA_DL_LIB dl)
		if(SAKURA_DL_LIB)
			target_link_libraries(sakura_internal PUBLIC ${SAKURA_DL_LIB})
			target_link_libraries(${CLIENT_LIB} PRIVATE ${SAKURA_DL_LIB})
		endif()
	else()
		find_package(OpenGL)
		if(OpenGL_FOUND)
			target_link_libraries(${CLIENT_LIB} PRIVATE OpenGL::GL)
			target_link_libraries(sakura_internal PUBLIC OpenGL::GL)
		elseif(WIN32)
			target_link_libraries(${CLIENT_LIB} PRIVATE opengl32)
			target_link_libraries(sakura_internal PUBLIC opengl32)
		else()
			target_link_libraries(${CLIENT_LIB} PRIVATE GL)
			target_link_libraries(sakura_internal PUBLIC GL)
		endif()
		# Absolute mouse / grab control while the Sakura menu is open (Xash uses SDL).
		find_package(SDL2)
		if(SDL2_FOUND)
			target_include_directories(sakura_internal PRIVATE ${SDL2_INCLUDE_DIRS})
			if(TARGET SDL2::SDL2)
				target_link_libraries(sakura_internal PUBLIC SDL2::SDL2)
				target_link_libraries(${CLIENT_LIB} PRIVATE SDL2::SDL2)
			else()
				target_link_libraries(sakura_internal PUBLIC ${SDL2_LIBRARIES})
				target_link_libraries(${CLIENT_LIB} PRIVATE ${SDL2_LIBRARIES})
			endif()
		elseif(WIN32)
			# Windows Xash also uses SDL2; require it when available.
			message(STATUS "Sakura: SDL2 not found via CMake; link SDL2 manually if needed")
		elseif(NOT WIN32)
			target_link_libraries(sakura_internal PUBLIC SDL2)
			target_link_libraries(${CLIENT_LIB} PRIVATE SDL2)
		endif()
		if(UNIX AND NOT APPLE AND NOT VITA)
			target_link_libraries(${CLIENT_LIB} PRIVATE dl m)
		endif()
	endif()
endif()

set_target_postfix(${CLIENT_LIB})

install(TARGETS ${CLIENT_LIB}
	DESTINATION "${GAME_DIR}/${CLIENT_INSTALL_DIR}/"
	PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE
	    GROUP_READ GROUP_EXECUTE
		WORLD_READ WORLD_EXECUTE)

# Install PDB file on Windows
if(MSVC)
	install(FILES $<TARGET_PDB_FILE:${CLIENT_LIB}>
		DESTINATION "${GAME_DIR}/${CLIENT_INSTALL_DIR}/" OPTIONAL)
endif()