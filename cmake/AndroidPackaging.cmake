set(assimp_directory "${PROJECT_SOURCE_DIR}/assimp2")
set(assimp_library "${assimp_directory}/libs/libAssimp32_${CMAKE_ANDROID_ARCH_ABI}.so")
target_link_libraries(AIHorizon PRIVATE Qt6::CorePrivate "${assimp_library}")
target_link_options(AIHorizon PRIVATE "LINKER:-z,max-page-size=16384")

set(package_abis "${CMAKE_ANDROID_ARCH_ABI}" ${QT_ANDROID_ABIS})
list(REMOVE_DUPLICATES package_abis)
foreach(abi IN LISTS package_abis)
    list(APPEND android_extra_libs "${assimp_directory}/libs/libAssimp32_${abi}.so")
endforeach()

set(template_files
    AndroidManifest.xml settings.gradle gradle.properties gradlew gradlew.bat
    main/build.gradle patch/build.gradle extra/build.gradle
)
foreach(directory IN ITEMS gradle res src)
    file(GLOB_RECURSE directory_files CONFIGURE_DEPENDS RELATIVE "${PROJECT_SOURCE_DIR}/android"
        "${PROJECT_SOURCE_DIR}/android/${directory}/*")
    list(APPEND template_files ${directory_files})
endforeach()
foreach(file IN LISTS template_files)
    configure_file("${PROJECT_SOURCE_DIR}/android/${file}" "${package_source}/${file}" COPYONLY)
endforeach()

# Qt Creator and androiddeployqt can reuse different Gradle build directories.
string(REPLACE "'" "\\'" AIHORIZON_SOURCE_MANIFEST "${app_manifest}")
configure_file("${PROJECT_SOURCE_DIR}/android/build.gradle" "${package_source}/build.gradle" @ONLY)

set_target_properties(AIHorizon PROPERTIES
    QT_ANDROID_PACKAGE_SOURCE_DIR "${package_source}"
    QT_ANDROID_PACKAGE_NAME "com.enthusiasticcoder.aihorizon"
    QT_ANDROID_MIN_SDK_VERSION 28
    QT_ANDROID_TARGET_SDK_VERSION 36
    QT_ANDROID_COMPILE_SDK_VERSION 36
    QT_ANDROID_SDK_BUILD_TOOLS_REVISION 36.0.0
    QT_ANDROID_EXTRA_LIBS "${android_extra_libs}"
    QT_QML_ROOT_PATH "${PROJECT_SOURCE_DIR}/qml"
)
