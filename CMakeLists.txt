cmake_minimum_required(VERSION 3.22)
project(AIHorizon LANGUAGES CXX)

set(app_manifest "${CMAKE_CURRENT_SOURCE_DIR}/android/AndroidManifest.xml")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${app_manifest}")
file(READ "${app_manifest}" manifest_contents)
if(NOT manifest_contents MATCHES "android:versionName=\"([^\"]+)\"")
    message(FATAL_ERROR "Set android:versionName in android/AndroidManifest.xml.")
endif()
set(app_version "${CMAKE_MATCH_1}")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(ANDROID)
    find_package(Qt6 6.11 REQUIRED COMPONENTS CorePrivate)
elseif(NOT WIN32 OR NOT MSVC OR NOT CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "x64")
    message(FATAL_ERROR "Use a Qt for Android kit or Qt for Windows MSVC x64.")
endif()

find_package(Qt6 6.11 REQUIRED COMPONENTS Core Gui Network OpenGL Qml Quick QuickControls2 Sensors)
qt_standard_project_setup(REQUIRES 6.8)
qt_policy(SET QTP0002 NEW)

qt_add_executable(AIHorizon MANUAL_FINALIZATION
    main.cpp
    HorizonAttitude.cpp
    HorizonAttitude.h
    HorizonRenderer.cpp
    camera.cpp
    vector3d.cpp
    shader.cpp
    matrices.cpp
    openglcontextTest.cpp
    meshData.h
    camera.h
    vector3d.h
    shader.h
    matrices.h
    openglcontextTest.h
    sdk/source/action/Action.cpp
    sdk/source/action/ActionGroup.cpp
    sdk/source/action/Menu.cpp
    sdk/source/maptiles/MapTileEntries.cpp
    sdk/source/maptiles/MapTileEntry.cpp
    sdk/source/maptiles/Flat3DSpere.cpp
    sdk/source/maptiles/FlatSphere.cpp
    sdk/source/maptiles/WorldTileRenderer.cpp
    sdk/source/math/QVRHdgTable.cpp
    sdk/source/math/qhdgtable.cpp
    sdk/source/mesh/AssimpMeshManager.cpp
    sdk/source/mesh/MeshData.cpp
    sdk/source/mesh/MultSphereMeshObjBuilder.cpp
    sdk/source/mesh/MultipleInstanceObjBuilder.cpp
    sdk/source/mesh/ObjLoader.cpp
    sdk/source/mesh/ObjectLites.cpp
    sdk/source/mesh/SceneLoader.cpp
    sdk/source/mesh/SubScene.cpp
    sdk/source/mesh/meshloader.cpp
    sdk/source/opengl/OpenGLFontMeshBuilder.cpp
    sdk/source/opengl/OpenGLFontRenderer.cpp
    sdk/source/opengl/OpenGLFontTexture.cpp
    sdk/source/opengl/OpenGLPipeline.cpp
    sdk/source/opengl/OpenGLRenderer.cpp
    sdk/source/opengl/OpenGLShaderProgram.cpp
    sdk/source/opengl/QtTextureManager.cpp
    sdk/source/opengl/SkyBox.cpp
    sdk/source/opengl/SkyDome.cpp
    sdk/source/utilities/QmlClipboardAdapter.cpp
    sdk/source/utilities/RandomStringGenerator.cpp
    sdk/source/utilities/TextureCacheManager.cpp
    sdk/source/utilities/permissions.cpp
    sdk/source/android/assetpack.cpp
    sdk/include/jibbs/action/Action.h
    sdk/include/jibbs/action/ActionGroup.h
    sdk/include/jibbs/action/ActionValue.h
    sdk/include/jibbs/action/Menu.h
    sdk/include/jibbs/boundary/BoundaryHelperT.h
    sdk/include/jibbs/boundary/BoundingBox.h
    sdk/include/jibbs/boundary/HeightData.h
    sdk/include/jibbs/gps/GPSBoundary.h
    sdk/include/jibbs/gps/GPSLocation.h
    sdk/include/jibbs/gps/GPSModelTransform.h
    sdk/include/jibbs/gps/GPSTileContainer.h
    sdk/include/jibbs/maptiles/MapTileEntries.h
    sdk/include/jibbs/maptiles/MapTileEntry.h
    sdk/include/jibbs/maptiles/Flat3DSpere.h
    sdk/include/jibbs/maptiles/FlatSphere.h
    sdk/include/jibbs/maptiles/TileHelpers.h
    sdk/include/jibbs/maptiles/WorldTileRenderer.h
    sdk/include/jibbs/math/BezierEquation.h
    sdk/include/jibbs/math/Frustum.h
    sdk/include/jibbs/math/MassChannel.h
    sdk/include/jibbs/math/MathSupport.h
    sdk/include/jibbs/math/MeshHelper.h
    sdk/include/jibbs/math/Plane.h
    sdk/include/jibbs/math/QVRHdgTable.h
    sdk/include/jibbs/math/Quarternion.h
    sdk/include/jibbs/math/SinTable.h
    sdk/include/jibbs/math/degreesRadians.h
    sdk/include/jibbs/math/euler.h
    sdk/include/jibbs/math/qhdgtable.h
    sdk/include/jibbs/matrix/Matrix3x3.h
    sdk/include/jibbs/matrix/Matrix4x4.h
    sdk/include/jibbs/matrix/MatrixArrayCoords.h
    sdk/include/jibbs/mesh/AssimpMeshManager.h
    sdk/include/jibbs/mesh/MeshData.h
    sdk/include/jibbs/mesh/MultSphereMeshObjBuilder.h
    sdk/include/jibbs/mesh/MultipleInstanceObjBuilder.h
    sdk/include/jibbs/mesh/ObjLoader.h
    sdk/include/jibbs/mesh/ObjectLites.h
    sdk/include/jibbs/mesh/SceneLoader.h
    sdk/include/jibbs/mesh/SubScene.h
    sdk/include/jibbs/mesh/meshloader.h
    sdk/include/jibbs/mesh/pivotData.h
    sdk/include/jibbs/mesh/vertexData.h
    sdk/include/jibbs/opengl/OpenGLFontMeshBuilder.h
    sdk/include/jibbs/opengl/OpenGLFontRenderer.h
    sdk/include/jibbs/opengl/OpenGLFontTexture.h
    sdk/include/jibbs/opengl/OpenGLPipeline.h
    sdk/include/jibbs/opengl/OpenGLRenderer.h
    sdk/include/jibbs/opengl/OpenGLShaderProgram.h
    sdk/include/jibbs/opengl/QtTextureManager.h
    sdk/include/jibbs/opengl/SkyBox.h
    sdk/include/jibbs/opengl/SkyDome.h
    sdk/include/jibbs/serializable/OGLTexture2D.h
    sdk/include/jibbs/serializable/Serializable.h
    sdk/include/jibbs/serializable/SerializableMacros.h
    sdk/include/jibbs/serializable/SerializableStdStream.h
    sdk/include/jibbs/utilities/QmlClipboardAdapter.h
    sdk/include/jibbs/utilities/RandomStringGenerator.h
    sdk/include/jibbs/utilities/TextureCacheManager.h
    sdk/include/jibbs/utilities/permissions.h
    sdk/include/jibbs/utilities/stdafx.h
    sdk/include/jibbs/vector/vector2.h
    sdk/include/jibbs/vector/vector3.h
    sdk/include/jibbs/vector/vector4.h
    sdk/include/jibbs/win/OGLWtlWndImpl.h
    sdk/include/jibbs/win/Win32JoystickController.h
    sdk/include/jibbs/win/openglhwnd.h
    AndroidAssetsTransfer.inl
    extra.qrc
    release-notes.qrc
)

set_source_files_properties(qml/Main.qml PROPERTIES QT_RESOURCE_ALIAS Main.qml)
set_source_files_properties(qml/CompassTape.qml PROPERTIES QT_RESOURCE_ALIAS CompassTape.qml)
qt_add_qml_module(AIHorizon
    URI AIHorizon
    QML_FILES qml/Main.qml qml/CompassTape.qml
    SOURCES HorizonView.cpp HorizonView.h
)

set_target_properties(AIHorizon PROPERTIES AUTORCC ON)
qt_add_resources(AIHorizon more_apps_icons
    PREFIX "/"
    FILES icons/adsb-lite.png icons/adsb-full.png icons/tfl-tracker.png
)
set_property(SOURCE main.cpp APPEND PROPERTY COMPILE_DEFINITIONS AIHORIZON_VERSION="${app_version}")
target_include_directories(AIHorizon PRIVATE
    "${PROJECT_SOURCE_DIR}"
    "${PROJECT_SOURCE_DIR}/sdk/include"
    "${PROJECT_SOURCE_DIR}/glm"
    "${PROJECT_SOURCE_DIR}/assimp2/include"
)
target_link_libraries(AIHorizon PRIVATE
    Qt6::Core Qt6::Gui Qt6::Network Qt6::OpenGL Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Sensors
)

include(cmake/RuntimeAssets.cmake)
if(ANDROID)
    include(cmake/AndroidPackaging.cmake)
else()
    include(cmake/WindowsDeployment.cmake)
endif()

qt_finalize_target(AIHorizon)

if(NOT ANDROID)
    include(CTest)
    if(BUILD_TESTING)
        add_executable(HorizonAttitudeTest tests/HorizonAttitudeTest.cpp HorizonAttitude.cpp)
        target_include_directories(HorizonAttitudeTest PRIVATE "${PROJECT_SOURCE_DIR}")
        add_test(NAME HorizonAttitude COMMAND HorizonAttitudeTest)
    endif()
endif()
