set_target_properties(AIHorizon PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin/$<CONFIG>"
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:AIHorizon>"
)

set(assimp_directory "${PROJECT_SOURCE_DIR}/assimp2/$<IF:$<CONFIG:Debug>,Debug,Release>")
target_link_libraries(AIHorizon PRIVATE "${assimp_directory}/Assimp32.lib")

add_custom_target(aihorizon_windows_assets
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${base_assets_directory}"
        "$<TARGET_FILE_DIR:AIHorizon>"
    DEPENDS aihorizon_asset_packs
    VERBATIM
)
add_dependencies(AIHorizon aihorizon_windows_assets)

add_custom_command(TARGET AIHorizon POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${assimp_directory}/Assimp32.dll"
        "$<TARGET_FILE_DIR:AIHorizon>"
    COMMAND Qt6::windeployqt --qmldir "${PROJECT_SOURCE_DIR}/qml" "$<TARGET_FILE:AIHorizon>"
    VERBATIM
)

install(TARGETS AIHorizon RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(FILES "${assimp_directory}/Assimp32.dll" DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(DIRECTORY "${base_assets_directory}/" DESTINATION "${CMAKE_INSTALL_BINDIR}")
qt_generate_deploy_qml_app_script(TARGET AIHorizon OUTPUT_SCRIPT deploy_script)
install(SCRIPT "${deploy_script}")
