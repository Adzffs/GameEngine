cmake_minimum_required(VERSION 3.20)

project(GameEngine)
find_package(ZLIB REQUIRED)

option(
    GAMEENGINE_BUILD_CLIENT
    "Build the SDL client executable"
    ON
)

option(
    GAMEENGINE_BUILD_CONTENT_TOOLS
    "Build world authoring, validation and economy tools"
    ON
)

option(GAMEENGINE_BUILD_3D "Build the experimental Windows 3D preview" OFF)

set(GAMEENGINE_DEFAULT_BUILD_GRAPHICS_TESTS ${GAMEENGINE_BUILD_CLIENT})
option(
    GAMEENGINE_BUILD_GRAPHICS_TESTS
    "Build tests that require SDL graphics/input"
    ${GAMEENGINE_DEFAULT_BUILD_GRAPHICS_TESTS}
)

if(
    GAMEENGINE_BUILD_CLIENT
    OR GAMEENGINE_BUILD_GRAPHICS_TESTS
    OR GAMEENGINE_BUILD_3D
)
    find_package(SDL3 REQUIRED CONFIG)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GAMEENGINE_CORE_SOURCES
    src/Audio/AudioFeedbackState.cpp
    src/Tutorial/StarterJourney.cpp
    src/Dialogue/DialogueDefinitionDatabase.cpp
    src/Dialogue/DialogueSystem.cpp
    src/Dialogue/DialoguePresentationState.cpp
    src/Shop/ShopPresentationState.cpp
    src/Shop/ShopDefinitionDatabase.cpp
    src/Shop/ShopSystem.cpp
    src/AI/MonsterAISystem.cpp
    src/Command/ServerCommandQueue.cpp
    src/Scheduling/TickScheduler.cpp
    src/Stats/StatBlock.cpp
    src/Stats/HealthPool.cpp
    src/World/World.cpp
    src/World/Position.cpp
    src/Entity/Entity.cpp
    src/Entity/Monster/Monster.cpp
    src/Entity/Manager/EntityManager.cpp
    src/Movement/Movement.cpp
    src/Movement/MovementSystem.cpp
    src/World/Map.cpp
    src/World/Tile/Tile.cpp
    src/World/Object/WorldObject.cpp
    src/World/Object/Resource/ResourceNode.cpp
    src/World/Object/Station/CraftingStation.cpp
    src/World/Object/Manager/ObjectManager.cpp
    src/Action/Action.cpp
    src/Action/ActionManager.cpp
    src/Movement/MovementRequest.cpp
    src/Movement/MovementDestinationRequest.cpp
    src/Pathfinding/Pathfinder.cpp
    src/Player/Player.cpp
    src/Persistence/PlayerSaveValidation.cpp
    src/Persistence/AppearanceProfile.cpp
    src/Persistence/PlayerSaveState.cpp
    src/Persistence/PersistenceTokenCodec.cpp
    src/Persistence/PlayerSaveTextCodec.cpp
    src/Persistence/PlayerSaveFileStore.cpp
    src/Persistence/PlayerSaveSlot.cpp
    src/Persistence/WorldPlayerPersistenceLifecycle.cpp
    src/NPC/NPC.cpp
    src/NPC/NpcDefinitionDatabase.cpp
    src/NPC/NpcSpawnDatabase.cpp
    src/NPC/NpcSpawnManager.cpp
    src/Inventory/Inventory.cpp
    src/Inventory/InventorySlot.cpp
    src/Inventory/InventoryStackOperations.cpp
    src/Skills/Skill.cpp
    src/Skills/SkillSet.cpp
    src/Equipment/Equipment.cpp
    src/StatusEffect/StatusEffectValidation.cpp
    src/StatusEffect/StatusEffectManager.cpp
    src/Combat/CombatFormulas.cpp
    src/Combat/MeleeAttackResolver.cpp
    src/Combat/CombatService.cpp
    src/Combat/MeleeEngagementSystem.cpp
    src/Combat/MeleePresentationState.cpp
    src/Gathering/GatheringSystem.cpp
    src/Gathering/WoodcuttingPresentationState.cpp
    src/Gathering/GatheringPresentationState.cpp
    src/Quest/QuestDefinitionDatabase.cpp
    src/Quest/QuestJournal.cpp
    src/Quest/QuestSystem.cpp
    src/Interaction/InteractionSystem.cpp
    src/Time/Clock.cpp
    src/Core/SeededRandom.cpp
    src/Time/TickPerformance.cpp
    src/Item/ItemDefinition.cpp
    src/Item/ItemDatabase.cpp
    src/Item/ItemTagDatabase.cpp
    src/World/Object/Resource/ResourceDefinition.cpp
    src/World/Object/Resource/ResourceDatabase.cpp
    src/Recipe/RecipeDefinition.cpp
    src/Recipe/RecipeDatabase.cpp
    src/Recipe/RecipeBook.cpp
    src/Recipe/CraftingRecipeMatcher.cpp
    src/Recipe/CraftingSessionSystem.cpp
    src/Recipe/CraftingInteractionModel.cpp
    src/Recipe/RecipeActionSystem.cpp
    src/Recipe/RecipeSystem.cpp
    src/Requirement/RequirementEvaluator.cpp
    src/Content/ContentValidationReport.cpp
    src/Content/ContentValidator.cpp
    src/Core/ContentStartupValidation.cpp
    src/Core/GameLaunchOptions.cpp
    src/Content/Export/StarterWorldSnapshot.cpp
    src/Content/Export/StarterWorldSnapshotInput.cpp
    src/Content/Json/BoundedJson.cpp
    src/Content/Publication/WorldPublication.cpp
    src/Content/Assets/WorldArtResources.cpp
    src/Content/Import/StarterWorldRuntimeInput.cpp
    src/Content/Edit/StarterWorldEdit.cpp
    src/Content/Edit/StarterWorldDraftFile.cpp
    src/Content/Edit/StarterWorldHistory.cpp
    src/Reward/RewardTable.cpp
    src/Reward/RewardTableRoller.cpp
    src/Reward/DevelopmentRewardTables.cpp
    src/Reward/RewardTableRegistry.cpp
    src/World/Development/DevelopmentWorldContent.cpp
)

add_library(GameEngineCore
    ${GAMEENGINE_CORE_SOURCES}
)

target_include_directories(GameEngineCore PUBLIC src)
target_link_libraries(GameEngineCore PUBLIC ZLIB::ZLIB)

# One recorded resource policy is shared by offline checks and the runtime.
set(world_art_policy "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/world-art-limits.json")
file(READ "${world_art_policy}" world_art_limits_json)
string(JSON world_art_policy_version GET "${world_art_limits_json}" version)
if(NOT world_art_policy_version EQUAL 1)
    message(FATAL_ERROR "Unsupported world-art resource policy version")
endif()
foreach(art_limit IN ITEMS max_images max_frames max_image_edge max_image_pixels
        max_png_bytes max_manifest_bytes max_catalogue_png_bytes max_texture_bytes
        max_alpha_bytes max_staging_bytes)
    string(JSON art_${art_limit} GET "${world_art_limits_json}" ${art_limit})
    if(NOT art_${art_limit} MATCHES "^[1-9][0-9]*$" OR art_${art_limit} GREATER 2147483647)
        message(FATAL_ERROR "Invalid world-art resource policy: ${art_limit}")
    endif()
endforeach()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${world_art_policy}")
configure_file(src/Content/Assets/WorldArtLimits.h.in Generated/WorldArtLimits.h @ONLY)

# Receipts bind the exact validation implementation inputs. Old published
# versions remain loadable only after current-profile runtime revalidation.
file(GLOB_RECURSE world_validation_headers CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h")
set(world_validation_inputs ${GAMEENGINE_CORE_SOURCES} ${world_validation_headers}
    "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Content/Publication/WorldValidatorRevision.h.in")
list(APPEND world_validation_inputs "${world_art_policy}"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Content/Assets/WorldArtLimits.h.in")
list(SORT world_validation_inputs)
set(world_validation_signature "${CMAKE_SYSTEM_NAME}|${CMAKE_CXX_COMPILER_ID}|${CMAKE_CXX_COMPILER_VERSION}|C++20")
foreach(validation_input IN LISTS world_validation_inputs)
    get_filename_component(validation_absolute "${validation_input}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    file(RELATIVE_PATH validation_relative "${CMAKE_CURRENT_SOURCE_DIR}" "${validation_absolute}")
    file(SHA256 "${validation_absolute}" validation_sha)
    string(APPEND world_validation_signature "\n${validation_relative}:${validation_sha}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${validation_absolute}")
endforeach()
string(SHA256 world_validator_revision "${world_validation_signature}")
configure_file(src/Content/Publication/WorldValidatorRevision.h.in Generated/WorldValidatorRevision.h @ONLY)
target_include_directories(GameEngineCore PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")

if(GAMEENGINE_BUILD_CLIENT OR GAMEENGINE_BUILD_GRAPHICS_TESTS OR GAMEENGINE_BUILD_3D)
    add_library(GameEngineAudio src/Audio/SdlAudioPlayer.cpp)
    target_link_libraries(GameEngineAudio PUBLIC GameEngineCore SDL3::SDL3)
endif()

# Compatibility target: runtime input is SDL-free core functionality, so it is
# available even when the standalone content tools are omitted.
add_library(EmbervaleWorldSnapshot INTERFACE)
target_link_libraries(EmbervaleWorldSnapshot INTERFACE GameEngineCore)

if(GAMEENGINE_BUILD_CONTENT_TOOLS)

    add_executable(EmbervaleWorldExport
        src/Tools/WorldExportMain.cpp
        src/Tools/RiverCrossingBlockout.cpp
    )
    target_link_libraries(EmbervaleWorldExport PRIVATE EmbervaleWorldSnapshot)

    add_executable(EmbervaleWorldValidate src/Tools/WorldValidateMain.cpp)
    target_link_libraries(EmbervaleWorldValidate PRIVATE GameEngineCore)
    add_executable(EmbervaleWorldPublish src/Tools/WorldPublishMain.cpp)
    target_link_libraries(EmbervaleWorldPublish PRIVATE GameEngineCore)

    add_executable(EmbervaleEconomyReport
        src/Tools/EconomyReportMain.cpp
        src/Tools/StarterJourneyReplay.cpp)
    target_link_libraries(EmbervaleEconomyReport PRIVATE GameEngineCore)

    add_executable(EmbervaleWorldMove
        src/Tools/WorldMoveMain.cpp
        src/Tools/WorldEditSession.cpp
    )
    target_link_libraries(EmbervaleWorldMove PRIVATE GameEngineCore)
endif()

find_package(Python3 COMPONENTS Interpreter QUIET)

function(configure_gameengine_world_art target)
    target_link_libraries(${target} PRIVATE GameEngineAudio)
    target_sources(${target} PRIVATE src/Graphics/ForestSprites.cpp src/Graphics/WorldArtVariation.cpp)
    set(forest_images
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/forest-pilot/textures/terrain.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/forest-pilot/textures/oak.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/forest-pilot/textures/stump.png"
    )
    set(cast_images
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/cast-pilot/textures/player.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/cast-pilot/textures/mara.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/cast-pilot/textures/furnace.png"
    )
    set(environment_images
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/environment-pilot/textures/terrain.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/environment-pilot/textures/copper.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/environment-pilot/textures/tin.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/environment-pilot/textures/rubble.png"
    )
    set(service_images
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/service-pilot/textures/bank.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/service-pilot/textures/crafting-table.png"
    )
    set(building_images
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/building-pilot/textures/walls.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/building-pilot/textures/roof.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/building-pilot/textures/floors.png"
    )
    set(variation_images)
    set(woodcutting_images
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/woodcutting-pilot/textures/player.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/woodcutting-pilot/textures/axes.png"
    )
    set(mining_images
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/mining-pilot/textures/player.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/mining-pilot/textures/pickaxes.png"
    )
    foreach(name grass paths water stone flora walls roof floors trees stumps rocks)
        list(APPEND variation_images "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/variation-pilot/textures/${name}.png")
    endforeach()
    set(melee_images
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/melee-pilot/textures/player.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/melee-pilot/textures/equipment.png"
    )
    set(audio_files)
    foreach(name wood-1 wood-2 stone-1 stone-2 swing-1 heavy-swing-1
            hit-1 hit-2 block-1 miss-1 gather-1 craft-1 equip-1 inventory-1 eat-1)
        list(APPEND audio_files "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/audio-pilot/${name}.wav")
    endforeach()
    # All SDL executables share their runtime output directory. One owner avoids
    # concurrent writes, and checks the package even when no executable relinks.
    # TARGET_FILE_DIR does not add an executable dependency under CMP0112 NEW.
    if(NOT TARGET GameEngineWorldArt)
        if(Python3_Interpreter_FOUND)
            add_custom_target(GameEngineWorldArtCheck
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/art/check_world_art.py" --check --summary
                VERBATIM)
        endif()
        add_custom_target(GameEngineWorldArt
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/forest-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${forest_images}
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/forest-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/cast-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${cast_images}
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/cast-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/environment-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${environment_images}
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/environment-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/service-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${service_images}
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/service-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/building-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${building_images}
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/building-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/variation-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${variation_images}
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/variation-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/woodcutting-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${woodcutting_images}
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/woodcutting-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/mining-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${mining_images}
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/mining-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/melee-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${melee_images}
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/melee-pilot/textures"
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/audio-pilot"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${audio_files}
                "$<TARGET_FILE_DIR:${target}>/assets/embervale/audio-pilot"
            DEPENDS ${forest_images} ${cast_images} ${environment_images}
                ${service_images} ${building_images} ${variation_images}
                ${woodcutting_images} ${mining_images} ${melee_images} ${audio_files}
            VERBATIM
        )
        if(TARGET GameEngineWorldArtCheck)
            add_dependencies(GameEngineWorldArt GameEngineWorldArtCheck)
        endif()
    endif()
    add_dependencies(${target} GameEngineWorldArt)
endfunction()

if(GAMEENGINE_BUILD_CLIENT)
    add_executable(GameEngine
        src/main.cpp
        src/Core/Engine.cpp
        src/Input/InputManager.cpp
        src/Graphics/Graphics.cpp
    )

    target_link_libraries(GameEngine PRIVATE GameEngineCore SDL3::SDL3)
    configure_gameengine_world_art(GameEngine)
    if(SDL3_VERSION VERSION_GREATER_EQUAL 3.4.0)
        include(src/Tools/CharacterFitPreview.cmake)
        configure_character_fit(GameEngine)
        target_sources(GameEngine PRIVATE src/Tools/RiverCrossingLauncher.cpp src/Tools/RiverCrossingScene.cpp)
        add_dependencies(GameEngine GameEngineCharacterLayers)
    endif()

    if(GAMEENGINE_BUILD_CONTENT_TOOLS AND SDL3_VERSION VERSION_GREATER_EQUAL 3.4.0)
        add_executable(EmbervaleRenderPreview
            src/Tools/RenderPreviewMain.cpp
            src/Graphics/Graphics.cpp
        )
        target_link_libraries(EmbervaleRenderPreview PRIVATE GameEngineCore SDL3::SDL3)
        configure_character_fit(EmbervaleRenderPreview)
        target_compile_definitions(EmbervaleRenderPreview PRIVATE EMBERVALE_CHARACTER_FIT_PREVIEW)
        configure_gameengine_world_art(EmbervaleRenderPreview)
    endif()
endif()

include(CTest)

if(GAMEENGINE_BUILD_3D)
    add_subdirectory(src/Preview3D)
endif()

function(add_gameengine_headless_test target source)
    add_executable(${target}
        ${source}
    )

    target_link_libraries(${target} PRIVATE GameEngineCore)

    add_test(
        NAME ${target}
        COMMAND ${target}
    )

    set_tests_properties(
        ${target}
        PROPERTIES LABELS "headless"
    )
endfunction()

function(add_gameengine_graphics_test target source)
    add_executable(${target}
        ${source}
        src/Graphics/Graphics.cpp
    )

    target_link_libraries(${target} PRIVATE GameEngineCore SDL3::SDL3)
    configure_gameengine_world_art(${target})

    add_test(
        NAME ${target}
        COMMAND ${target}
    )

    set_tests_properties(
        ${target}
        PROPERTIES LABELS "graphics"
    )
endfunction()

if(BUILD_TESTING)
    if(GAMEENGINE_BUILD_GRAPHICS_TESTS AND TARGET GameEngineCharacterLayers)
        add_gameengine_graphics_test(RiverCrossingLauncherTests tests/RiverCrossingLauncherTests.cpp)
        target_sources(RiverCrossingLauncherTests PRIVATE src/Tools/RiverCrossingLauncher.cpp src/Tools/RiverCrossingScene.cpp)
        configure_character_fit(RiverCrossingLauncherTests)
        add_dependencies(RiverCrossingLauncherTests GameEngineCharacterLayers)
        set_tests_properties(RiverCrossingLauncherTests PROPERTIES TIMEOUT 30
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

        add_gameengine_graphics_test(AppearancePanelTests tests/AppearancePanelTests.cpp)
        configure_character_fit(AppearancePanelTests)
        add_dependencies(AppearancePanelTests GameEngineCharacterLayers)
        set_tests_properties(AppearancePanelTests PROPERTIES LABELS "graphics;art")
        add_executable(CharacterHeldItemTests tests/CharacterHeldItemTests.cpp)
        target_link_libraries(CharacterHeldItemTests PRIVATE GameEngineCore SDL3::SDL3)
        configure_character_fit(CharacterHeldItemTests)
        add_test(NAME CharacterHeldItemTests COMMAND CharacterHeldItemTests
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/custom-character-pilot")
        set_tests_properties(CharacterHeldItemTests PROPERTIES LABELS "graphics;art")
    endif()
    if(TARGET EmbervaleRenderPreview AND Python3_Interpreter_FOUND)
        add_test(NAME CharacterFitPreviewTests COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/CharacterFitPreviewTests.py"
            "$<TARGET_FILE:EmbervaleRenderPreview>" "${CMAKE_CURRENT_SOURCE_DIR}")
        # Full SDL scene capture writes over 900 frames. Isolate it from
        # competing builds and keep the per-process 30-second guard in Python.
        set_tests_properties(CharacterFitPreviewTests PROPERTIES LABELS "graphics;art" RUN_SERIAL TRUE TIMEOUT 150)
    endif()
    if(GAMEENGINE_BUILD_CLIENT)
        add_test(
            NAME GameEngineStartupCliTests
            COMMAND ${CMAKE_COMMAND}
                "-DCLIENT=$<TARGET_FILE:GameEngine>"
                "-DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/content/development-starter.snapshot.json"
                "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/game-startup-cli-test"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/GameEngineStartupCliTests.cmake"
        )
        set_tests_properties(GameEngineStartupCliTests PROPERTIES LABELS "client;content")
    endif()
    add_gameengine_headless_test(AppearanceProfileTests tests/AppearanceProfileTests.cpp)
    add_gameengine_headless_test(GameLaunchOptionsTests tests/GameLaunchOptionsTests.cpp)
    add_gameengine_headless_test(StarterWorldRuntimeInputTests tests/StarterWorldRuntimeInputTests.cpp)
    add_gameengine_headless_test(StarterWorldEditTests tests/StarterWorldEditTests.cpp)
    add_gameengine_headless_test(StarterWorldDraftFileTests tests/StarterWorldDraftFileTests.cpp)
    add_gameengine_headless_test(WorldPublicationTests tests/WorldPublicationTests.cpp)
    add_gameengine_headless_test(WorldArtResourcesTests tests/WorldArtResourcesTests.cpp)
    add_gameengine_headless_test(StarterWorldHistoryTests tests/StarterWorldHistoryTests.cpp)
    add_gameengine_headless_test(StarterWorldPlacementTests tests/StarterWorldPlacementTests.cpp)
    add_gameengine_headless_test(StarterWorldRuntimeTests tests/StarterWorldRuntimeTests.cpp)
    if(GAMEENGINE_BUILD_CONTENT_TOOLS)
        add_gameengine_headless_test(StarterWorldSnapshotTests tests/StarterWorldSnapshotTests.cpp)
        target_link_libraries(StarterWorldSnapshotTests PRIVATE EmbervaleWorldSnapshot)

        add_gameengine_headless_test(StarterWorldSnapshotInputTests tests/StarterWorldSnapshotInputTests.cpp)
        target_link_libraries(StarterWorldSnapshotInputTests PRIVATE EmbervaleWorldSnapshot)

        add_test(
            NAME StarterWorldExportCliTests
            COMMAND ${CMAKE_COMMAND}
                "-DEXPORTER=$<TARGET_FILE:EmbervaleWorldExport>"
                "-DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/content/development-starter.snapshot.json"
                "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/starter-world-export-cli-test"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/StarterWorldExportCliTests.cmake"
        )
        set_tests_properties(StarterWorldExportCliTests PROPERTIES LABELS "headless;content")

        add_test(
            NAME StarterWorldValidateCliTests
            COMMAND ${CMAKE_COMMAND}
                "-DVALIDATOR=$<TARGET_FILE:EmbervaleWorldValidate>"
                "-DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/content/development-starter.snapshot.json"
                "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/starter-world-validate-cli-test"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/StarterWorldValidateCliTests.cmake"
        )
        set_tests_properties(StarterWorldValidateCliTests PROPERTIES LABELS "headless;content")

        add_test(
            NAME StarterWorldMoveCliTests
            COMMAND ${CMAKE_COMMAND}
                "-DMOVER=$<TARGET_FILE:EmbervaleWorldMove>"
                "-DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/content/development-starter.snapshot.json"
                "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/starter-world-move-cli-test"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/StarterWorldMoveCliTests.cmake"
        )
        set_tests_properties(StarterWorldMoveCliTests PROPERTIES LABELS "headless;content")
        add_test(
            NAME StarterWorldPaintCliTests
            COMMAND ${CMAKE_COMMAND}
                "-DMOVER=$<TARGET_FILE:EmbervaleWorldMove>"
                "-DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/content/development-starter.snapshot.json"
                "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/starter-world-paint-cli-test"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/StarterWorldPaintCliTests.cmake"
        )
        set_tests_properties(StarterWorldPaintCliTests PROPERTIES LABELS "headless;content")
        add_test(
            NAME StarterWorldInteractiveSessionTests
            COMMAND ${CMAKE_COMMAND}
                "-DMOVER=$<TARGET_FILE:EmbervaleWorldMove>"
                "-DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/content/development-starter.snapshot.json"
                "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/starter-world-session-test"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/StarterWorldInteractiveSessionTests.cmake"
        )
        set_tests_properties(StarterWorldInteractiveSessionTests PROPERTIES LABELS "headless;content")

        # Exercise the full story without requiring the Python test driver.
        add_test(NAME RiverStoryReplayTests
            COMMAND EmbervaleEconomyReport --replay-river-story --world
                    "${CMAKE_CURRENT_SOURCE_DIR}/content/worlds/river-crossing.blockout.json")
        add_test(NAME RiverDistrictStoryTests
            COMMAND EmbervaleEconomyReport --replay-river-story --world
                    "${CMAKE_CURRENT_SOURCE_DIR}/content/worlds/river-crossing.districts.json")
        set_tests_properties(RiverStoryReplayTests RiverDistrictStoryTests PROPERTIES
            LABELS "headless;content;story" TIMEOUT 240 RUN_SERIAL TRUE)
        # Python is optional for the remaining integration tests.
        find_package(Python3 COMPONENTS Interpreter QUIET)
        if(Python3_Interpreter_FOUND)
            add_test(NAME StarterJourneyReplayCliTests
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/StarterJourneyReplayCliTests.py"
                    --tool "$<TARGET_FILE:EmbervaleEconomyReport>"
                    --world "${CMAKE_CURRENT_SOURCE_DIR}/content/worlds/river-crossing.blockout.json")
            set_tests_properties(StarterJourneyReplayCliTests PROPERTIES
                LABELS "headless;content" TIMEOUT 90)
            add_test(NAME AudioAssetChecks
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/audio/build_audio_pilot.py" --check)
            set_tests_properties(AudioAssetChecks PROPERTIES LABELS "headless;audio")
            add_test(NAME WorldArtAssetChecks
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/art/check_world_art.py" --check)
            set_tests_properties(WorldArtAssetChecks PROPERTIES LABELS "headless;content;art" TIMEOUT 30)
            add_test(
                NAME StarterWorldVisualBridgeIntegration
                COMMAND "${Python3_EXECUTABLE}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/StarterWorldVisualBridgeIntegration.py"
                    --tool "$<TARGET_FILE:EmbervaleWorldMove>"
                    --fixture "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/content/development-starter.snapshot.json"
            )
            set_tests_properties(StarterWorldVisualBridgeIntegration
                PROPERTIES LABELS "headless;content;studio")
            # Compile fault boundaries only into this standalone test probe,
            # never into GameEngineCore or the editing/runtime executables.
            add_executable(StarterWorldDraftCrashProbe tests/StarterWorldDraftCrashProbe.cpp
                src/Content/Edit/StarterWorldDraftFile.cpp)
            target_compile_definitions(StarterWorldDraftCrashProbe PRIVATE GAMEENGINE_DRAFT_CRASH_TEST)
            add_test(NAME StudioRecoveryIntegration
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/StudioRecoveryIntegration.py"
                    --tool "$<TARGET_FILE:EmbervaleWorldMove>"
                    --probe "$<TARGET_FILE:StarterWorldDraftCrashProbe>"
                    --fixture "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/content/development-starter.snapshot.json")
            set_tests_properties(StudioRecoveryIntegration PROPERTIES LABELS "headless;content;studio" TIMEOUT 90)
            add_executable(WorldPublicationCrashProbe tests/WorldPublicationCrashProbe.cpp
                src/Content/Publication/WorldPublication.cpp)
            target_compile_definitions(WorldPublicationCrashProbe PRIVATE GAMEENGINE_PUBLICATION_CRASH_TEST)
            target_include_directories(WorldPublicationCrashProbe PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
            target_link_libraries(WorldPublicationCrashProbe PRIVATE GameEngineCore)
            add_test(NAME WorldPublicationIntegration COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/WorldPublicationIntegration.py"
                --publisher "$<TARGET_FILE:EmbervaleWorldPublish>"
                --editor "$<TARGET_FILE:EmbervaleWorldMove>"
                --probe "$<TARGET_FILE:WorldPublicationCrashProbe>"
                --fixture "${CMAKE_CURRENT_SOURCE_DIR}/content/worlds/river-crossing.blockout.json")
            set_tests_properties(WorldPublicationIntegration PROPERTIES LABELS "headless;content;studio" TIMEOUT 90)
            if(GAMEENGINE_BUILD_CLIENT)
                add_test(NAME PublishedWorldClientLaunchTests COMMAND "${Python3_EXECUTABLE}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/PublishedWorldClientLaunchTests.py"
                    --client "$<TARGET_FILE:GameEngine>" --publisher "$<TARGET_FILE:EmbervaleWorldPublish>"
                    --fixture "${CMAKE_CURRENT_SOURCE_DIR}/content/worlds/river-crossing.blockout.json")
                set_tests_properties(PublishedWorldClientLaunchTests PROPERTIES LABELS "client;content;studio" TIMEOUT 90)
                if(CMAKE_GENERATOR MATCHES "^Ninja")
                    add_test(NAME WorldArtPackagingIntegration COMMAND "${Python3_EXECUTABLE}"
                        "${CMAKE_CURRENT_SOURCE_DIR}/tests/WorldArtPackagingIntegration.py"
                        --source "${CMAKE_CURRENT_SOURCE_DIR}" --cmake "${CMAKE_COMMAND}"
                        --make-program "${CMAKE_MAKE_PROGRAM}" --sdl-dir "${SDL3_DIR}"
                        --python "${Python3_EXECUTABLE}"
                        --compiler "${CMAKE_CXX_COMPILER}"
                        --prefix-path "${CMAKE_PREFIX_PATH}")
                    set_tests_properties(WorldArtPackagingIntegration PROPERTIES LABELS "client;content;art" TIMEOUT 180)
                endif()
            endif()
        endif()
    endif()

    add_gameengine_headless_test(ActionFrameworkTests tests/ActionFrameworkTests.cpp)
    add_gameengine_headless_test(AudioFeedbackTests tests/AudioFeedbackTests.cpp)
    if(GAMEENGINE_BUILD_CLIENT OR GAMEENGINE_BUILD_GRAPHICS_TESTS)
        add_executable(AudioPlaybackTests tests/AudioPlaybackTests.cpp)
        target_link_libraries(AudioPlaybackTests PRIVATE GameEngineAudio)
        add_test(NAME AudioPlaybackTests COMMAND AudioPlaybackTests
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/embervale/audio-pilot")
        set_tests_properties(AudioPlaybackTests PROPERTIES LABELS "client;audio"
            ENVIRONMENT "SDL_AUDIODRIVER=dummy")
        add_test(NAME AudioUnavailableTests COMMAND AudioPlaybackTests --unavailable)
        set_tests_properties(AudioUnavailableTests PROPERTIES LABELS "client;audio"
            ENVIRONMENT "SDL_AUDIODRIVER=nonexistent-test-driver")
        if(GAMEENGINE_BUILD_GRAPHICS_TESTS)
            add_gameengine_graphics_test(AudioGraphicsTests tests/AudioGraphicsTests.cpp)
            add_gameengine_graphics_test(PlayerSaveGraphicsTests tests/PlayerSaveGraphicsTests.cpp)
        endif()
    endif()
    add_gameengine_headless_test(GameplayActionIntegrationTests tests/GameplayActionIntegrationTests.cpp)
    add_gameengine_headless_test(EquipmentStatsTests tests/EquipmentStatsTests.cpp)
    add_gameengine_headless_test(PlayerHealthTests tests/PlayerHealthTests.cpp)
    add_gameengine_headless_test(ProgressionIntegerLimitsTests tests/ProgressionIntegerLimitsTests.cpp)
    add_gameengine_headless_test(StatIntegerLimitsTests tests/StatIntegerLimitsTests.cpp)
    # Link only these production units: the test supplies a synthetic item catalogue.
    add_executable(EquipmentIntegerLimitsTests
        tests/EquipmentIntegerLimitsTests.cpp
        src/Equipment/Equipment.cpp
        src/Item/ItemDefinition.cpp
        src/Stats/StatBlock.cpp
    )
    target_include_directories(EquipmentIntegerLimitsTests PRIVATE src)
    add_test(NAME EquipmentIntegerLimitsTests COMMAND EquipmentIntegerLimitsTests)
    set_tests_properties(EquipmentIntegerLimitsTests PROPERTIES LABELS "headless")
    add_gameengine_headless_test(CombatStyleIntegerLimitsTests tests/CombatStyleIntegerLimitsTests.cpp)
    add_gameengine_headless_test(PlayerStatTotalTests tests/PlayerStatTotalTests.cpp)
    add_gameengine_headless_test(CombatFormulaTests tests/CombatFormulaTests.cpp)
    add_gameengine_headless_test(MeleeAttackResolverTests tests/MeleeAttackResolverTests.cpp)
    add_gameengine_headless_test(CombatServiceTests tests/CombatServiceTests.cpp)
    add_gameengine_headless_test(MeleeCombatActionTests tests/MeleeCombatActionTests.cpp)
    add_gameengine_headless_test(PendingMeleeInteractionTests tests/PendingMeleeInteractionTests.cpp)
    add_gameengine_headless_test(MeleeEngagementTests tests/MeleeEngagementTests.cpp)
    add_gameengine_headless_test(MeleeEngagementSystemTests tests/MeleeEngagementSystemTests.cpp)
    add_gameengine_headless_test(InteractionSystemTests tests/InteractionSystemTests.cpp)
    add_gameengine_headless_test(CombatantMonsterTests tests/CombatantMonsterTests.cpp)
    add_gameengine_headless_test(EntityDeathEventTests tests/EntityDeathEventTests.cpp)
    add_gameengine_headless_test(RewardTableTests tests/RewardTableTests.cpp)
    add_gameengine_headless_test(InventoryTransactionTests tests/InventoryTransactionTests.cpp)
    add_gameengine_headless_test(InventoryStackOperationsTests tests/InventoryStackOperationsTests.cpp)
    add_gameengine_headless_test(PlayerSaveStateTests tests/PlayerSaveStateTests.cpp)
    add_gameengine_headless_test(PlayerSaveTextCodecTests tests/PlayerSaveTextCodecTests.cpp)
    add_gameengine_headless_test(PlayerSaveFileStoreTests tests/PlayerSaveFileStoreTests.cpp)
    add_gameengine_headless_test(WorldPlayerPersistenceTests tests/WorldPlayerPersistenceTests.cpp)
    add_gameengine_headless_test(WorldPlayerPersistenceLifecycleTests tests/WorldPlayerPersistenceLifecycleTests.cpp)
    add_gameengine_headless_test(PlayerAutosaveTests tests/PlayerAutosaveTests.cpp)
    add_gameengine_headless_test(PlayerSaveSafetyTests tests/PlayerSaveSafetyTests.cpp)
    if(Python3_Interpreter_FOUND)
        add_executable(PlayerSaveCrashProbe tests/PlayerSaveCrashProbe.cpp src/Persistence/PlayerSaveFileStore.cpp)
        target_compile_definitions(PlayerSaveCrashProbe PRIVATE GAMEENGINE_PLAYER_SAVE_CRASH_TEST)
        target_link_libraries(PlayerSaveCrashProbe PRIVATE GameEngineCore)
        add_test(NAME PlayerSaveCrashTests COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/PlayerSaveCrashTests.py"
            "$<TARGET_FILE:PlayerSaveCrashProbe>")
        set_tests_properties(PlayerSaveCrashTests PROPERTIES LABELS "headless" TIMEOUT 60)
        add_test(NAME PlayerSaveOwnershipTests COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/PlayerSaveOwnershipTests.py"
            "$<TARGET_FILE:PlayerSaveSafetyTests>")
        set_tests_properties(PlayerSaveOwnershipTests PROPERTIES LABELS "headless" TIMEOUT 45)
        if(GAMEENGINE_BUILD_CLIENT)
            add_test(NAME PlayerSaveRecoveryCliTests COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/PlayerSaveRecoveryCliTests.py"
                "$<TARGET_FILE:GameEngine>" "$<TARGET_FILE:PlayerSaveSafetyTests>")
            set_tests_properties(PlayerSaveRecoveryCliTests PROPERTIES LABELS "client" TIMEOUT 45)
        endif()
        add_test(NAME PlayerAutosaveInterruptionTests COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/PlayerAutosaveInterruptionTests.py"
            "$<TARGET_FILE:PlayerAutosaveTests>")
        set_tests_properties(PlayerAutosaveInterruptionTests PROPERTIES LABELS "headless" TIMEOUT 30)
    endif()

    if(GAMEENGINE_BUILD_CLIENT OR GAMEENGINE_BUILD_GRAPHICS_TESTS)
        add_executable(EnginePlayerPersistenceLifecycleTests
            tests/EnginePlayerPersistenceLifecycleTests.cpp
            src/Core/Engine.cpp
            src/Input/InputManager.cpp
            src/Graphics/Graphics.cpp
        )
        target_link_libraries(EnginePlayerPersistenceLifecycleTests PRIVATE GameEngineCore SDL3::SDL3)
        configure_gameengine_world_art(EnginePlayerPersistenceLifecycleTests)
        add_test(NAME EnginePlayerPersistenceLifecycleTests COMMAND EnginePlayerPersistenceLifecycleTests)
        set_tests_properties(EnginePlayerPersistenceLifecycleTests PROPERTIES LABELS "client")
    endif()
    add_gameengine_headless_test(MonsterLootIntegrationTests tests/MonsterLootIntegrationTests.cpp)
    add_gameengine_headless_test(MonsterRespawnTests tests/MonsterRespawnTests.cpp)
    add_gameengine_headless_test(EquipmentUnequipTests tests/EquipmentUnequipTests.cpp)
    add_gameengine_headless_test(RequirementSystemTests tests/RequirementSystemTests.cpp)
    add_gameengine_headless_test(ActionLifecycleEventTests tests/ActionLifecycleEventTests.cpp)
    add_gameengine_headless_test(ContentValidationTests tests/ContentValidationTests.cpp)
    add_gameengine_headless_test(StatusEffectTests tests/StatusEffectTests.cpp)
    add_gameengine_headless_test(FoodHealingTests tests/FoodHealingTests.cpp)
    add_gameengine_headless_test(AggressiveMonsterTests tests/AggressiveMonsterTests.cpp)
    add_gameengine_headless_test(MonsterAISystemTests tests/MonsterAISystemTests.cpp)
    add_gameengine_headless_test(WorldTickAuthorityTests tests/WorldTickAuthorityTests.cpp)
    add_gameengine_headless_test(ClockPacingTests tests/ClockPacingTests.cpp)
    add_gameengine_headless_test(GatheringRandomTests tests/GatheringRandomTests.cpp)
    add_gameengine_headless_test(GatheringSystemTests tests/GatheringSystemTests.cpp)
    add_gameengine_headless_test(WoodcuttingPresentationTests tests/WoodcuttingPresentationTests.cpp)
    add_gameengine_headless_test(MiningPresentationTests tests/MiningPresentationTests.cpp)
    add_gameengine_headless_test(MeleePresentationTests tests/MeleePresentationTests.cpp)
    add_gameengine_headless_test(QuestSystemTests tests/QuestSystemTests.cpp)
    add_gameengine_headless_test(QuestDefinitionTests tests/QuestDefinitionTests.cpp)
    add_gameengine_headless_test(QuestWorldIntegrationTests tests/QuestWorldIntegrationTests.cpp)
    add_gameengine_headless_test(QuestDialogueIntegrationTests tests/QuestDialogueIntegrationTests.cpp)
    add_gameengine_headless_test(QuestPersistenceTests tests/QuestPersistenceTests.cpp)
    add_gameengine_headless_test(QuestPresentationStateTests tests/QuestPresentationStateTests.cpp)
    add_gameengine_headless_test(ProgressionPresentationStateTests tests/ProgressionPresentationStateTests.cpp)
    add_gameengine_headless_test(StarterRegionTests tests/StarterRegionTests.cpp)
    add_gameengine_headless_test(MiningBasicsQuestTests tests/MiningBasicsQuestTests.cpp)
    add_gameengine_headless_test(RecipeActionSystemTests tests/RecipeActionSystemTests.cpp)
    add_gameengine_headless_test(RecipeBookTests tests/RecipeBookTests.cpp)
    add_gameengine_headless_test(RecipeDiscoveryIntegrationTests tests/RecipeDiscoveryIntegrationTests.cpp)
    add_gameengine_headless_test(CraftingRecipeTests tests/CraftingRecipeTests.cpp)
    add_gameengine_headless_test(CraftingTableWorldTests tests/CraftingTableWorldTests.cpp)
    add_gameengine_headless_test(CraftingSessionTests tests/CraftingSessionTests.cpp)
    add_gameengine_headless_test(MovementPathSafetyTests tests/MovementPathSafetyTests.cpp)
    add_gameengine_headless_test(MovementSystemTests tests/MovementSystemTests.cpp)
    add_gameengine_headless_test(EntityManagerLookupTests tests/EntityManagerLookupTests.cpp)
    add_gameengine_headless_test(ServerCommandQueueTests tests/ServerCommandQueueTests.cpp)
    add_gameengine_headless_test(StarterTutorialCheckpointTests tests/StarterTutorialCheckpointTests.cpp)
    add_gameengine_headless_test(StarterLessonSafetyTests tests/StarterLessonSafetyTests.cpp)
    add_gameengine_headless_test(TickSchedulerTests tests/TickSchedulerTests.cpp)
    add_gameengine_headless_test(NpcDefinitionTests tests/NpcDefinitionTests.cpp)
    add_gameengine_headless_test(NpcSpawnManagerTests tests/NpcSpawnManagerTests.cpp)
    add_gameengine_headless_test(MonsterWanderingTests tests/MonsterWanderingTests.cpp)
    add_gameengine_headless_test(FriendlyNpcTests tests/FriendlyNpcTests.cpp)
    add_gameengine_headless_test(NpcInteractionTests tests/NpcInteractionTests.cpp)
    add_gameengine_headless_test(DialogueDefinitionTests tests/DialogueDefinitionTests.cpp)
    add_gameengine_headless_test(DialogueSystemTests tests/DialogueSystemTests.cpp)
    add_gameengine_headless_test(DialogueChoiceTests tests/DialogueChoiceTests.cpp)
    add_gameengine_headless_test(DialoguePresentationStateTests tests/DialoguePresentationStateTests.cpp)
    add_gameengine_headless_test(EngineWorldClickDecisionTests tests/EngineWorldClickDecisionTests.cpp)
    add_gameengine_headless_test(ShopPresentationStateTests tests/ShopPresentationStateTests.cpp)
    add_gameengine_headless_test(ShopDefinitionTests tests/ShopDefinitionTests.cpp)
    add_gameengine_headless_test(ShopSystemTests tests/ShopSystemTests.cpp)
    add_gameengine_headless_test(ShopInteractionTests tests/ShopInteractionTests.cpp)

    if(GAMEENGINE_BUILD_GRAPHICS_TESTS)
        add_gameengine_graphics_test(UsabilityGraphicsTests tests/UsabilityGraphicsTests.cpp)
        add_gameengine_graphics_test(PlayerAnimationTests tests/PlayerAnimationTests.cpp)
        if(TARGET GameEngineCharacterLayers)
            configure_character_fit(PlayerAnimationTests)
            add_dependencies(PlayerAnimationTests GameEngineCharacterLayers)
        endif()
        add_gameengine_graphics_test(WoodcuttingGraphicsTests tests/WoodcuttingGraphicsTests.cpp)
        add_gameengine_graphics_test(MiningGraphicsTests tests/MiningGraphicsTests.cpp)
        add_gameengine_graphics_test(WorldArtResourceGraphicsTests tests/WorldArtResourceGraphicsTests.cpp)
        add_gameengine_graphics_test(MeleeGraphicsTests tests/MeleeGraphicsTests.cpp)
        add_gameengine_graphics_test(MonsterGraphicsTests tests/MonsterGraphicsTests.cpp)
        add_gameengine_graphics_test(MeleeClickIntegrationTests tests/MeleeClickIntegrationTests.cpp)
        add_gameengine_graphics_test(CombatFeedbackTests tests/CombatFeedbackTests.cpp)
        add_gameengine_graphics_test(DistrictLifeTests tests/DistrictLifeTests.cpp)
        add_gameengine_graphics_test(CameraPresentationTests tests/CameraPresentationTests.cpp)
        add_gameengine_graphics_test(MonsterRetaliationTests tests/MonsterRetaliationTests.cpp)
        add_gameengine_graphics_test(QuestGraphicsTests tests/QuestGraphicsTests.cpp)
        add_gameengine_graphics_test(CraftingTableGraphicsTests tests/CraftingTableGraphicsTests.cpp)

        add_executable(ClientDialogueIntegrationTests
            tests/ClientDialogueIntegrationTests.cpp
            src/Core/Engine.cpp
            src/Input/InputManager.cpp
            src/Graphics/Graphics.cpp
        )
        target_link_libraries(ClientDialogueIntegrationTests PRIVATE GameEngineCore SDL3::SDL3)
        configure_gameengine_world_art(ClientDialogueIntegrationTests)
        add_test(NAME ClientDialogueIntegrationTests COMMAND ClientDialogueIntegrationTests)
        set_tests_properties(ClientDialogueIntegrationTests PROPERTIES LABELS "client")
        add_executable(ClientShopIntegrationTests
            tests/ClientShopIntegrationTests.cpp
            src/Core/Engine.cpp
            src/Input/InputManager.cpp
            src/Graphics/Graphics.cpp)
        target_link_libraries(ClientShopIntegrationTests PRIVATE GameEngineCore SDL3::SDL3)
        configure_gameengine_world_art(ClientShopIntegrationTests)
        add_test(NAME ClientShopIntegrationTests COMMAND ClientShopIntegrationTests)
        set_tests_properties(ClientShopIntegrationTests PROPERTIES LABELS "client")

        add_executable(ClientCraftingIntegrationTests
            tests/ClientCraftingIntegrationTests.cpp
            src/Core/Engine.cpp
            src/Input/InputManager.cpp
            src/Graphics/Graphics.cpp)
        target_link_libraries(ClientCraftingIntegrationTests PRIVATE GameEngineCore SDL3::SDL3)
        configure_gameengine_world_art(ClientCraftingIntegrationTests)
        add_test(NAME ClientCraftingIntegrationTests COMMAND ClientCraftingIntegrationTests)
        set_tests_properties(ClientCraftingIntegrationTests PROPERTIES LABELS "client")

        add_executable(ClientBankIntegrationTests
            tests/ClientBankIntegrationTests.cpp
            src/Core/Engine.cpp
            src/Input/InputManager.cpp
            src/Graphics/Graphics.cpp)
        target_link_libraries(ClientBankIntegrationTests PRIVATE GameEngineCore SDL3::SDL3)
        configure_gameengine_world_art(ClientBankIntegrationTests)
        add_test(NAME ClientBankIntegrationTests COMMAND ClientBankIntegrationTests)
        add_test(NAME DistrictBankIntegrationTests COMMAND ClientBankIntegrationTests
            "${CMAKE_CURRENT_SOURCE_DIR}/content/worlds/river-crossing.districts.json")
        set_tests_properties(DistrictBankIntegrationTests PROPERTIES LABELS "client;content")
        set_tests_properties(ClientBankIntegrationTests PROPERTIES LABELS "client")
    endif()
endif()
