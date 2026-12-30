set(GTA4_GEN_DIR "${CMAKE_SOURCE_DIR}/build/games/gta4/generated" CACHE PATH "Generated GTA IV header/registration directory")
set(PC2NX_GTA4_PREBUILT_SHARDS_OBJ "" CACHE FILEPATH "Optional prebuilt AArch64 .o for GTA IV generated shards (Clang 19 P0-C1-FIX)")
set(PC2NX_GTA4_ORDER_LDS "" CACHE FILEPATH "Optional GNU ld.bfd hot section-ordering script for GTA IV (F1)")
set(PC2NX_GTA4_BINK_DIR "" CACHE PATH "Optional precompiled binkw32_dll directory (gen_binkw32_dll.h/.cpp)")
set(PC2NX_GTA4_BINK_OBJ "" CACHE FILEPATH "Optional prebuilt AArch64 .o for binkw32_dll")
set(PC2NX_GTA4_1911_DIR "" CACHE PATH "Optional precompiled dll_1911 directory (gen_dll_1911.h/.cpp)")
set(PC2NX_GTA4_1911_OBJ "" CACHE FILEPATH "Optional prebuilt AArch64 .o for dll_1911")
if(PC2NX_IS_SWITCH AND PC2NX_GTA4_PREBUILT_SHARDS_OBJ AND EXISTS "${PC2NX_GTA4_PREBUILT_SHARDS_OBJ}")
    set(GTA4_GEN_SOURCES "${PC2NX_GTA4_PREBUILT_SHARDS_OBJ}")
    set_source_files_properties("${PC2NX_GTA4_PREBUILT_SHARDS_OBJ}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
    set(GTA4_USE_PREBUILT_SHARDS TRUE)
else()
    file(GLOB GTA4_GEN_SOURCES CONFIGURE_DEPENDS "${GTA4_GEN_DIR}/gen_gta4.cpp" "${GTA4_GEN_DIR}/gen_gta4_part*.cpp" "${GTA4_GEN_DIR}/gen_gta4_cold*.cpp")
    set(GTA4_USE_PREBUILT_SHARDS FALSE)
endif()

if(PC2NX_BUILD_VULKAN)
    add_executable(pc2nx_gta4
        main.cpp
        ${GTA4_GEN_SOURCES}
    )

    if(PC2NX_IS_SWITCH AND PC2NX_GTA4_BINK_DIR AND PC2NX_GTA4_BINK_OBJ AND EXISTS "${PC2NX_GTA4_BINK_OBJ}")
        target_sources(pc2nx_gta4 PRIVATE
            "${PC2NX_GTA4_BINK_DIR}/gen_binkw32_dll.cpp"
            "${PC2NX_GTA4_BINK_OBJ}"
        )
        set_source_files_properties("${PC2NX_GTA4_BINK_OBJ}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
        target_include_directories(pc2nx_gta4 PRIVATE "${PC2NX_GTA4_BINK_DIR}")
        target_compile_definitions(pc2nx_gta4 PRIVATE PC2NX_GTA4_HAS_PRECOMPILED_BINK=1)
    endif()

    if(PC2NX_IS_SWITCH AND PC2NX_GTA4_1911_DIR AND PC2NX_GTA4_1911_OBJ AND EXISTS "${PC2NX_GTA4_1911_OBJ}")
        target_sources(pc2nx_gta4 PRIVATE
            "${PC2NX_GTA4_1911_DIR}/gen_dll_1911.cpp"
            "${PC2NX_GTA4_1911_OBJ}"
        )
        set_source_files_properties("${PC2NX_GTA4_1911_OBJ}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
        target_include_directories(pc2nx_gta4 PRIVATE "${PC2NX_GTA4_1911_DIR}")
        target_compile_definitions(pc2nx_gta4 PRIVATE PC2NX_GTA4_HAS_PRECOMPILED_1911=1)
    endif()

    target_include_directories(pc2nx_gta4 PRIVATE
        "${GTA4_GEN_DIR}"
    )

    target_link_libraries(pc2nx_gta4 PRIVATE
        pc2nx_d3d9vk
        pc2nx_win32glue_hooks
    )

    if(WIN32)
        target_compile_options(pc2nx_gta4 PRIVATE /W4 /WX)
        target_link_options(pc2nx_gta4 PRIVATE "/MAP:$<TARGET_FILE_DIR:pc2nx_gta4>/pc2nx_gta4.map")
    else()
        target_compile_options(pc2nx_gta4 PRIVATE -Wall -Wextra -Werror)
    endif()

    if(PC2NX_IS_SWITCH)
        if(NOT GTA4_USE_PREBUILT_SHARDS)
            set_source_files_properties(${GTA4_GEN_SOURCES} PROPERTIES
                COMPILE_OPTIONS "-fno-rtti;-fno-exceptions;-fomit-frame-pointer;-fno-math-errno;-fno-semantic-interposition;-falign-functions=16;-O2"
            )
        endif()
        target_link_libraries(pc2nx_gta4 PRIVATE nx stdc++ m)
        if(PC2NX_GTA4_ORDER_LDS AND EXISTS "${PC2NX_GTA4_ORDER_LDS}")
            target_link_libraries(pc2nx_gta4 PRIVATE "-Wl,-T,${PC2NX_GTA4_ORDER_LDS}")
        endif()
        pc2nx_add_switch_nro(pc2nx_gta4 "Grand Theft Auto IV" "pc2nx" "0.1.0")
    endif()
endif()

if(PC2NX_IS_SWITCH AND GTA4_USE_PREBUILT_SHARDS)
    add_executable(pc2nx_gta4_dk
        main.cpp
        ${GTA4_GEN_SOURCES}
    )
    target_include_directories(pc2nx_gta4_dk PRIVATE "${GTA4_GEN_DIR}")
    target_compile_definitions(pc2nx_gta4_dk PRIVATE PC2NX_USE_DEKO3D=1)
    if(PC2NX_GTA4_BINK_DIR AND PC2NX_GTA4_BINK_OBJ AND EXISTS "${PC2NX_GTA4_BINK_OBJ}")
        target_sources(pc2nx_gta4_dk PRIVATE
            "${PC2NX_GTA4_BINK_DIR}/gen_binkw32_dll.cpp"
            "${PC2NX_GTA4_BINK_OBJ}"
        )
        set_source_files_properties("${PC2NX_GTA4_BINK_OBJ}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
        target_include_directories(pc2nx_gta4_dk PRIVATE "${PC2NX_GTA4_BINK_DIR}")
        target_compile_definitions(pc2nx_gta4_dk PRIVATE PC2NX_GTA4_HAS_PRECOMPILED_BINK=1)
    endif()
    if(PC2NX_GTA4_1911_DIR AND PC2NX_GTA4_1911_OBJ AND EXISTS "${PC2NX_GTA4_1911_OBJ}")
        target_sources(pc2nx_gta4_dk PRIVATE
            "${PC2NX_GTA4_1911_DIR}/gen_dll_1911.cpp"
            "${PC2NX_GTA4_1911_OBJ}"
        )
        set_source_files_properties("${PC2NX_GTA4_1911_OBJ}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
        target_include_directories(pc2nx_gta4_dk PRIVATE "${PC2NX_GTA4_1911_DIR}")
        target_compile_definitions(pc2nx_gta4_dk PRIVATE PC2NX_GTA4_HAS_PRECOMPILED_1911=1)
    endif()
    target_link_libraries(pc2nx_gta4_dk PRIVATE pc2nx_d3d9dk pc2nx_win32glue_hooks nx stdc++ m)
    target_link_options(pc2nx_gta4_dk PRIVATE "-Wl,--wrap=nvGpuChannelKickoff")
    if(PC2NX_GTA4_ORDER_LDS AND EXISTS "${PC2NX_GTA4_ORDER_LDS}")
        target_link_libraries(pc2nx_gta4_dk PRIVATE "-Wl,-T,${PC2NX_GTA4_ORDER_LDS}")
    endif()
    target_compile_options(pc2nx_gta4_dk PRIVATE -Wall -Wextra -Werror)
    pc2nx_add_switch_nro(pc2nx_gta4_dk "Grand Theft Auto IV (deko3d)" "pc2nx" "0.1.0")
endif()
