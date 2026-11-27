foreach(directory IN ITEMS aiHorizon shaders)
    file(GLOB_RECURSE directory_assets CONFIGURE_DEPENDS RELATIVE "${PROJECT_SOURCE_DIR}"
        "${PROJECT_SOURCE_DIR}/${directory}/*")
    list(APPEND runtime_assets ${directory_assets})
endforeach()

if(ANDROID)
    set(package_source "${PROJECT_BINARY_DIR}/android-package")
    set(base_assets_directory "${package_source}/assets")
else()
    set(base_assets_directory "${PROJECT_BINARY_DIR}/runtime-assets")
endif()

foreach(file IN LISTS runtime_assets)
    configure_file("${PROJECT_SOURCE_DIR}/${file}" "${base_assets_directory}/${file}" COPYONLY)
endforeach()

foreach(pack IN ITEMS main patch extra)
    if(ANDROID)
        set(pack_directory "${package_source}/${pack}/src/main/assets")
    else()
        set(pack_directory "${base_assets_directory}/scripts")
    endif()

    set(resource "${PROJECT_SOURCE_DIR}/${pack}.qrc")
    set(output "${pack_directory}/${pack}.obb")
    set(depfile "${PROJECT_BINARY_DIR}/CMakeFiles/${pack}.obb.d")
    add_custom_command(
        OUTPUT "${output}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${pack_directory}"
        COMMAND Qt6::rcc --binary --depfile "${depfile}" -o "${output}" "${resource}"
        DEPENDS "${resource}" Qt6::rcc
        DEPFILE "${depfile}"
        VERBATIM
    )
    list(APPEND asset_pack_outputs "${output}")
endforeach()

add_custom_target(aihorizon_asset_packs DEPENDS ${asset_pack_outputs})
add_dependencies(AIHorizon aihorizon_asset_packs)
