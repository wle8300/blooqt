# Compile one Blood application and expose its generated C interface and archive
# together. All C++ consumers, including the tests, share the generation rule.
function(blooqt_add_blood target)
    get_filename_component(root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/.." ABSOLUTE)
    if(NOT BLOOQT_APP MATCHES "^[a-z][a-z0-9_]*$")
        message(FATAL_ERROR "Invalid Blood application name: ${BLOOQT_APP}")
    endif()
    if(BLOOQT_APP STREQUAL "cabin")
        set(app "${root}/cabin")
    else()
        set(app "${root}/examples/${BLOOQT_APP}")
    endif()
    if(NOT EXISTS "${app}/app.blood")
        message(FATAL_ERROR "Missing Blood application: ${app}/app.blood")
    endif()

    execute_process(COMMAND "${BLOOD_EXECUTABLE}" --version
        RESULT_VARIABLE result OUTPUT_VARIABLE version ERROR_VARIABLE error
        OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT result EQUAL 0 OR NOT version MATCHES "^blood 0[.]0[.]28( |$)")
        message(FATAL_ERROR "Set BLOOD_EXECUTABLE to Blood 0.0.28. Got: ${version} ${error} ${result}")
    endif()
    message(STATUS "${version} (${BLOOQT_BLOOD_TARGET}, ${BLOOQT_APP})")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${BLOOD_EXECUTABLE}")
    file(SHA256 "${BLOOD_EXECUTABLE}" compiler_hash)
    string(SUBSTRING "${compiler_hash}" 0 16 compiler_id)
    set(config "$<IF:$<BOOL:$<CONFIG>>,$<CONFIG>,Release>")
    set(out "${CMAKE_CURRENT_BINARY_DIR}/blood/${BLOOQT_BLOOD_TARGET}/${compiler_id}/${BLOOQT_APP}/${config}")

    # CONFIGURE_DEPENDS discovers file additions/removals. The list itself must
    # invalidate the rule even if all remaining sources are older than app.a.
    file(GLOB inputs CONFIGURE_DEPENDS "${root}/framework/*.blood" "${app}/*.blood")
    file(GENERATE OUTPUT "${out}/sources.txt" CONTENT "${inputs}\n")
    set(driver "${root}/tools/build-blood.py")
    add_custom_command(
        OUTPUT "${out}/app.a" "${out}/app.h"
        COMMAND Python3::Interpreter "${driver}"
            --compiler "${BLOOD_EXECUTABLE}" --target "${BLOOQT_BLOOD_TARGET}"
            --app-dir "${app}" --output "${out}"
            --mode "$<IF:$<CONFIG:Debug>,dev,release>"
        DEPENDS "${driver}" "${BLOOD_EXECUTABLE}" "${out}/sources.txt" ${inputs}
            "${root}/host/entry.blood" "${root}/host/exports.def"
        COMMENT "Compiling ${BLOOQT_APP} with Blood for ${BLOOQT_BLOOD_TARGET}"
        VERBATIM)
    add_custom_target(${target}_generate DEPENDS "${out}/app.a" "${out}/app.h")
    add_library(${target} INTERFACE)
    add_dependencies(${target} ${target}_generate)
    target_include_directories(${target} INTERFACE "${out}")
    target_link_libraries(${target} INTERFACE "${out}/app.a")
endfunction()
