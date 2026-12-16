if(NOT WIN32)
    message(FATAL_ERROR "The experimental preview currently targets native Windows / Direct3D 12. Use -DGAMEENGINE_BUILD_3D=OFF for the SDL client or headless build.")
endif()

# Compile the shaders once. No shader sources or external compiler at launch.
add_executable(EmbervaleShaderBake ShaderBake.cpp)
if(MINGW)
    target_link_libraries(EmbervaleShaderBake PRIVATE d3dcompiler_47)
else()
    target_link_libraries(EmbervaleShaderBake PRIVATE d3dcompiler)
endif()
set(shaders "${CMAKE_CURRENT_BINARY_DIR}/Shaders.generated.h")
add_custom_command(OUTPUT "${shaders}"
    COMMAND EmbervaleShaderBake "${CMAKE_CURRENT_SOURCE_DIR}/Scene.hlsl" "${shaders}"
    DEPENDS EmbervaleShaderBake Scene.hlsl VERBATIM)

set(district "${PROJECT_SOURCE_DIR}/content/worlds/river-crossing.districts.json")
configure_file("${district}" river-crossing.districts.json COPYONLY)
add_library(EmbervaleScene Camera.cpp Scene.cpp Models.cpp)
target_link_libraries(EmbervaleScene PUBLIC GameEngineCore)
add_executable(Embervale3DPreview Main.cpp Renderer.cpp "${shaders}")
target_include_directories(Embervale3DPreview PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(Embervale3DPreview PRIVATE EmbervaleScene SDL3::SDL3)
if(SDL3_VERSION VERSION_LESS 3.4.0)
    message(FATAL_ERROR "The 3D game uses SDL 3.4 GPU renderer integration")
endif()

# Same Engine, input, HUD, audio, simulation and tick scheduler as GameEngine.
add_library(Embervale3DClient STATIC GameView.cpp Renderer.cpp "${shaders}"
    ../Core/Engine.cpp ../Input/InputManager.cpp ../Graphics/Graphics.cpp
    ../Graphics/ForestSprites.cpp ../Graphics/WorldArtVariation.cpp)
target_include_directories(Embervale3DClient PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(Embervale3DClient PUBLIC EmbervaleScene GameEngineAudio SDL3::SDL3)
add_executable(Embervale3D GameMain.cpp)
target_link_libraries(Embervale3D PRIVATE Embervale3DClient)
add_custom_command(TARGET Embervale3D POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${PROJECT_SOURCE_DIR}/assets/embervale/audio-pilot"
        "$<TARGET_FILE_DIR:Embervale3D>/assets/embervale/audio-pilot" VERBATIM)
if(CMAKE_CONFIGURATION_TYPES)
    add_custom_command(TARGET Embervale3D POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${district}" "$<TARGET_FILE_DIR:Embervale3D>" VERBATIM)
    add_custom_command(TARGET Embervale3DPreview POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${district}" "$<TARGET_FILE_DIR:Embervale3DPreview>" VERBATIM)
endif()

if(BUILD_TESTING)
    # Runs on a native GPU. Keep it separate from the dummy video CTest suite.
    add_executable(Embervale3DRouteTests RouteTests.cpp)
    target_link_libraries(Embervale3DRouteTests PRIVATE Embervale3DClient)
    add_executable(EmbervaleCameraTests CameraTests.cpp)
    target_link_libraries(EmbervaleCameraTests PRIVATE EmbervaleScene)
    add_test(NAME EmbervaleCameraTests COMMAND EmbervaleCameraTests "${district}")
endif()
