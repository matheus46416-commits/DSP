cmake_minimum_required(VERSION 3.21)

project(DemonSummoningProgram VERSION 0.5.0 LANGUAGES CXX)

set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Widgets OpenGL OpenGLWidgets Network)
find_package(assimp REQUIRED)
find_package(glm REQUIRED)

if (WIN32 AND NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Jack Frost Shimeji for Windows requires a 64-bit build.")
endif()

qt_standard_project_setup()

if (WIN32)
    link_libraries(gdi32 user32)
endif()

qt_add_executable(jack-frost-shimeji
    resources.qrc
    src/main.cpp
    src/OverlayWidget.cpp src/OverlayInput.cpp src/OverlayRendering.cpp
    src/OverlayWidget.h
    src/Service.cpp src/ServiceCombat.cpp src/ServiceSimulation.cpp src/ServiceItems.cpp src/ServiceMovement.cpp src/ServicePersistence.cpp src/ServiceBattlePresentation.cpp
    src/EffectDispatcher.cpp
    src/InteractionManager.cpp
    src/AnimationLibrary.cpp
)

target_link_libraries(jack-frost-shimeji PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::OpenGL
    Qt6::OpenGLWidgets
    assimp::assimp
    glm::glm
    Qt6::Network
    dsp-core
)

# The application also searches from its current directory.  This fallback makes
# running a build-tree executable convenient while keeping assets external.
target_compile_definitions(jack-frost-shimeji PRIVATE
    JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)

# The portable Windows build closes from the right-click menu.
set_target_properties(jack-frost-shimeji PROPERTIES OUTPUT_NAME DSP)
if (WIN32)
    target_link_libraries(jack-frost-shimeji PRIVATE winmm ole32)
    set_target_properties(jack-frost-shimeji PROPERTIES WIN32_EXECUTABLE TRUE)
    enable_language(RC)
    target_sources(jack-frost-shimeji PRIVATE icons/dsp.rc)
endif()
target_compile_definitions(jack-frost-shimeji PRIVATE GLM_ENABLE_EXPERIMENTAL)

option(DSP_MANUAL_WINDOWS_DEPLOY "Stage assets and executable; deploy Windows runtime separately" OFF)
if(WIN32 AND DSP_MANUAL_WINDOWS_DEPLOY)
    install(TARGETS jack-frost-shimeji RUNTIME DESTINATION bin)
else()
    install(TARGETS jack-frost-shimeji
        RUNTIME_DEPENDENCY_SET jack_frost_runtime_dependencies
        RUNTIME DESTINATION bin)
endif()
install(FILES
    model.DAE
    0_p_jackf_00.png
    1_p_jackf_01.png
    2_p_jackf_02.png
    3_p_jackf_03.png
    4_p_jackf_04.png
    5_p_jackf_05.png
    6_p_jackf_06.png
    DESTINATION bin
)

# Qt's deploy helper copies the required Qt runtime DLLs and platform plugin
# when `cmake --install` is used from a Windows build tree.
if (WIN32 AND NOT DSP_MANUAL_WINDOWS_DEPLOY)
    # Assimp and its transitive DLLs are copied beside the executable. System
    # DLLs are deliberately excluded and remain supplied by Windows 11.
    install(RUNTIME_DEPENDENCY_SET jack_frost_runtime_dependencies
        DESTINATION bin
        PRE_EXCLUDE_REGEXES "^api-ms-win-.*" "^ext-ms-win-.*"
        POST_EXCLUDE_REGEXES ".*[\\\\/]Windows[\\\\/]System32[\\\\/].*"
    )

    if (COMMAND qt_generate_deploy_app_script)
        qt_generate_deploy_app_script(
            TARGET jack-frost-shimeji
            OUTPUT_SCRIPT jack_frost_deploy_script
            NO_TRANSLATIONS
        )
        install(SCRIPT ${jack_frost_deploy_script})
    endif()
endif()

add_library(dsp-core src/Core.cpp src/SimulationPolicies.cpp)
target_include_directories(dsp-core PUBLIC src)
target_link_libraries(dsp-core PUBLIC Qt6::Core assimp::assimp)
enable_testing()
add_executable(dsp-core-tests tests/core_tests.cpp)
target_link_libraries(dsp-core-tests PRIVATE dsp-core)
target_compile_definitions(dsp-core-tests PRIVATE JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME core COMMAND dsp-core-tests)

install(DIRECTORY catalog animations models DESTINATION bin PATTERN "*.blend" EXCLUDE
    PATTERN "*-test-fixture.json" EXCLUDE)
install(DIRECTORY licenses DESTINATION .)
if (UNIX AND NOT APPLE)
    install(FILES portable/dsp.desktop DESTINATION share/applications)
    install(FILES icons/dsp.png DESTINATION share/icons/hicolor/16x16/apps)
endif()
add_executable(dsp-animation-tests tests/animation_tests.cpp src/AnimationLibrary.cpp)
target_link_libraries(dsp-animation-tests PRIVATE Qt6::Core assimp::assimp glm::glm)
target_include_directories(dsp-animation-tests PRIVATE src)
target_compile_definitions(dsp-animation-tests PRIVATE JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME animation-sampling COMMAND dsp-animation-tests)
option(DSP_BUILD_TOOLS "Build the original model converter for Blender" OFF)
if(DSP_BUILD_TOOLS)
    add_executable(dsp-convert-model tools/convert_model.cpp)
    target_link_libraries(dsp-convert-model PRIVATE assimp::assimp)
endif()

add_executable(dsp-desktop-tests tests/desktop_tests.cpp src/OverlayWidget.cpp src/OverlayInput.cpp src/OverlayRendering.cpp src/AnimationLibrary.cpp src/Service.cpp src/ServiceCombat.cpp src/ServiceSimulation.cpp src/ServiceItems.cpp src/ServiceMovement.cpp src/ServicePersistence.cpp src/ServiceBattlePresentation.cpp src/EffectDispatcher.cpp src/InteractionManager.cpp resources.qrc)
target_include_directories(dsp-desktop-tests PRIVATE src)
target_link_libraries(dsp-desktop-tests PRIVATE dsp-core Qt6::Widgets Qt6::Gui Qt6::Network Qt6::OpenGL Qt6::OpenGLWidgets assimp::assimp glm::glm)
if(WIN32)
    target_link_libraries(dsp-desktop-tests PRIVATE winmm ole32)
endif()
target_compile_definitions(dsp-desktop-tests PRIVATE GLM_ENABLE_EXPERIMENTAL JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
# Desktop tests require a real windowing backend (X11 or Windows); run explicitly.
if(WIN32)
    add_test(NAME windows-quit-with-arena COMMAND dsp-desktop-tests --quit-with-arena)
    set_tests_properties(windows-quit-with-arena PROPERTIES TIMEOUT 15)
    add_test(NAME windows-controlled-start COMMAND dsp-desktop-tests --controlled-start)
    set_tests_properties(windows-controlled-start PROPERTIES TIMEOUT 90)
else()
    add_test(NAME controlled-start COMMAND dsp-desktop-tests --controlled-start)
    set_tests_properties(controlled-start PROPERTIES TIMEOUT 90)
endif()

add_test(NAME herobrine-audio-lifecycle COMMAND dsp-desktop-tests --herobrine-audio-lifecycle)
set_tests_properties(herobrine-audio-lifecycle PROPERTIES TIMEOUT 30 RUN_SERIAL TRUE)

# Verify the real encounter startup without waiting for a human to finish a battle.
# The same executable without --verify-start is an interactive visual test.
foreach(scenario RANGE 1 4)
    add_test(NAME herobrine-scenario-${scenario}
        COMMAND dsp-desktop-tests --herobrine-scenario ${scenario} --verify-start)
    set_tests_properties(herobrine-scenario-${scenario} PROPERTIES
        TIMEOUT 180 RUN_SERIAL TRUE SKIP_RETURN_CODE 77)
endforeach()

add_executable(dsp-visual-animation-tests tests/visual_animation_tests.cpp src/OverlayWidget.cpp src/OverlayInput.cpp src/OverlayRendering.cpp src/AnimationLibrary.cpp resources.qrc)
target_include_directories(dsp-visual-animation-tests PRIVATE src)
target_link_libraries(dsp-visual-animation-tests PRIVATE Qt6::Widgets Qt6::Gui Qt6::OpenGL Qt6::OpenGLWidgets assimp::assimp glm::glm)
target_compile_definitions(dsp-visual-animation-tests PRIVATE GLM_ENABLE_EXPERIMENTAL JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(dsp-interaction-tests tests/interaction_tests.cpp src/InteractionManager.cpp)
target_include_directories(dsp-interaction-tests PRIVATE src)
target_link_libraries(dsp-interaction-tests PRIVATE Qt6::Core Qt6::Gui)
add_test(NAME interactions COMMAND dsp-interaction-tests)

add_executable(dsp-progression-tests tests/progression_tests.cpp)
target_link_libraries(dsp-progression-tests PRIVATE dsp-core)
target_compile_definitions(dsp-progression-tests PRIVATE JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME progression COMMAND dsp-progression-tests)

add_executable(dsp-rule-migration-tests tests/rule_migration_tests.cpp src/InteractionManager.cpp)
target_include_directories(dsp-rule-migration-tests PRIVATE src)
target_link_libraries(dsp-rule-migration-tests PRIVATE Qt6::Core Qt6::Gui)
target_compile_definitions(dsp-rule-migration-tests PRIVATE JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME rule-migration COMMAND dsp-rule-migration-tests)

add_executable(dsp-effect-dispatch-tests tests/effect_dispatch_tests.cpp src/OverlayWidget.cpp src/OverlayInput.cpp src/OverlayRendering.cpp src/AnimationLibrary.cpp src/Service.cpp src/ServiceCombat.cpp src/ServiceSimulation.cpp src/ServiceItems.cpp src/ServiceMovement.cpp src/ServicePersistence.cpp src/ServiceBattlePresentation.cpp src/EffectDispatcher.cpp src/InteractionManager.cpp resources.qrc)
target_link_libraries(dsp-effect-dispatch-tests PRIVATE dsp-core Qt6::Widgets Qt6::Gui Qt6::Network Qt6::OpenGL Qt6::OpenGLWidgets assimp::assimp glm::glm)
target_compile_definitions(dsp-effect-dispatch-tests PRIVATE GLM_ENABLE_EXPERIMENTAL JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
if(WIN32)
    target_link_libraries(dsp-effect-dispatch-tests PRIVATE winmm ole32)
endif()
add_test(NAME effect-dispatch COMMAND dsp-effect-dispatch-tests)

add_executable(dsp-critical-interaction-tests tests/critical_interaction_tests.cpp src/InteractionManager.cpp)
target_include_directories(dsp-critical-interaction-tests PRIVATE src)
target_link_libraries(dsp-critical-interaction-tests PRIVATE Qt6::Core Qt6::Gui)
add_test(NAME critical-interactions COMMAND dsp-critical-interaction-tests)

add_executable(dsp-module-boundary-tests tests/module_boundary_tests.cpp src/OverlayWidget.cpp src/OverlayInput.cpp src/OverlayRendering.cpp src/AnimationLibrary.cpp src/Service.cpp src/ServiceCombat.cpp src/ServiceSimulation.cpp src/ServiceItems.cpp src/ServiceMovement.cpp src/ServicePersistence.cpp src/ServiceBattlePresentation.cpp src/EffectDispatcher.cpp src/InteractionManager.cpp resources.qrc)
target_link_libraries(dsp-module-boundary-tests PRIVATE dsp-core Qt6::Widgets Qt6::Gui Qt6::Network Qt6::OpenGL Qt6::OpenGLWidgets assimp::assimp glm::glm)
target_compile_definitions(dsp-module-boundary-tests PRIVATE GLM_ENABLE_EXPERIMENTAL JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
if(WIN32)
    target_link_libraries(dsp-module-boundary-tests PRIVATE winmm ole32)
endif()
add_test(NAME module-boundaries COMMAND dsp-module-boundary-tests)


add_executable(dsp-persistence-restore-tests tests/persistence_restore_tests.cpp src/OverlayWidget.cpp src/OverlayInput.cpp src/OverlayRendering.cpp src/AnimationLibrary.cpp src/Service.cpp src/ServiceCombat.cpp src/ServiceSimulation.cpp src/ServiceItems.cpp src/ServiceMovement.cpp src/ServicePersistence.cpp src/ServiceBattlePresentation.cpp src/EffectDispatcher.cpp src/InteractionManager.cpp resources.qrc)
target_link_libraries(dsp-persistence-restore-tests PRIVATE dsp-core Qt6::Widgets Qt6::Gui Qt6::Network Qt6::OpenGL Qt6::OpenGLWidgets assimp::assimp glm::glm)
target_compile_definitions(dsp-persistence-restore-tests PRIVATE GLM_ENABLE_EXPERIMENTAL JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
if(WIN32)
    target_link_libraries(dsp-persistence-restore-tests PRIVATE winmm ole32)
endif()
add_test(NAME persistence-restore COMMAND dsp-persistence-restore-tests)


add_executable(dsp-rendering-smoke-tests tests/rendering_smoke_tests.cpp src/OverlayWidget.cpp src/OverlayInput.cpp src/OverlayRendering.cpp src/AnimationLibrary.cpp resources.qrc)
target_include_directories(dsp-rendering-smoke-tests PRIVATE src)
target_link_libraries(dsp-rendering-smoke-tests PRIVATE dsp-core Qt6::Widgets Qt6::Gui Qt6::OpenGL Qt6::OpenGLWidgets assimp::assimp glm::glm)
target_compile_definitions(dsp-rendering-smoke-tests PRIVATE GLM_ENABLE_EXPERIMENTAL JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME rendering-smoke COMMAND dsp-rendering-smoke-tests)
add_test(NAME battle-lightning-contact COMMAND dsp-rendering-smoke-tests --battle-lightning-contact)
set_tests_properties(battle-lightning-contact PROPERTIES RUN_SERIAL TRUE TIMEOUT 90 LABELS "desktop;presentation;vfx")
add_test(NAME revive-no-summon COMMAND dsp-rendering-smoke-tests --revive-no-summon)
set_tests_properties(revive-no-summon PROPERTIES TIMEOUT 60 RUN_SERIAL TRUE)
add_test(NAME rendering-material-policy COMMAND dsp-rendering-smoke-tests --material-policy)
set_tests_properties(rendering-material-policy PROPERTIES TIMEOUT 60 RUN_SERIAL TRUE)
set_tests_properties(rendering-smoke PROPERTIES TIMEOUT 240)
add_test(NAME empty-catalog COMMAND dsp-desktop-tests --empty-catalog)
set_tests_properties(empty-catalog PROPERTIES TIMEOUT 90)
add_test(NAME roster-rendering COMMAND dsp-rendering-smoke-tests --all-characters)
set_tests_properties(roster-rendering PROPERTIES TIMEOUT 14400 RUN_SERIAL TRUE)
add_test(NAME summon-anatomy-regression COMMAND dsp-rendering-smoke-tests --summon-anatomy)
add_test(NAME summon-black-fade COMMAND dsp-rendering-smoke-tests --summon-fade)
set_tests_properties(summon-black-fade PROPERTIES RUN_SERIAL TRUE TIMEOUT 120)
set_tests_properties(summon-anatomy-regression PROPERTIES TIMEOUT 300 RUN_SERIAL TRUE LABELS "desktop;presentation")
if(WIN32)
    add_test(NAME windows-independent-rendering COMMAND dsp-rendering-smoke-tests --independent)
    target_compile_definitions(dsp-rendering-smoke-tests PRIVATE DSP_TEST_NATIVE_TRANSFER)
    target_sources(dsp-rendering-smoke-tests PRIVATE tests/windows_native_transfer.cpp)
    add_test(NAME windows-native-transfer COMMAND dsp-rendering-smoke-tests --native-transfer)
    set_tests_properties(windows-native-transfer PROPERTIES RUN_SERIAL TRUE TIMEOUT 60)
    set_tests_properties(windows-independent-rendering PROPERTIES TIMEOUT 60)
    add_test(NAME windows-production-defaults COMMAND dsp-rendering-smoke-tests --defaults)
    set_tests_properties(windows-production-defaults PROPERTIES TIMEOUT 60)
endif()

add_executable(dsp-simulation-coordination-tests tests/simulation_coordination_tests.cpp src/OverlayWidget.cpp src/OverlayInput.cpp src/OverlayRendering.cpp src/AnimationLibrary.cpp src/Service.cpp src/ServiceCombat.cpp src/ServiceSimulation.cpp src/ServiceItems.cpp src/ServiceMovement.cpp src/ServicePersistence.cpp src/ServiceBattlePresentation.cpp src/EffectDispatcher.cpp src/InteractionManager.cpp resources.qrc)
target_link_libraries(dsp-simulation-coordination-tests PRIVATE dsp-core Qt6::Widgets Qt6::Gui Qt6::Network Qt6::OpenGL Qt6::OpenGLWidgets assimp::assimp glm::glm)
target_compile_definitions(dsp-simulation-coordination-tests PRIVATE GLM_ENABLE_EXPERIMENTAL JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
if(WIN32)
    target_link_libraries(dsp-simulation-coordination-tests PRIVATE winmm ole32)
endif()
add_test(NAME simulation-coordination COMMAND dsp-simulation-coordination-tests)



add_executable(dsp-simulation-policy-tests tests/simulation_policy_tests.cpp)
target_link_libraries(dsp-simulation-policy-tests PRIVATE dsp-core)
target_compile_definitions(dsp-simulation-policy-tests PRIVATE JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME simulation-policies COMMAND dsp-simulation-policy-tests)

add_executable(dsp-nocturne-campaign-stage-tests tests/nocturne_campaign_stage_tests.cpp)
target_link_libraries(dsp-nocturne-campaign-stage-tests PRIVATE dsp-core)
target_compile_definitions(dsp-nocturne-campaign-stage-tests PRIVATE DSP_STAGE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME nocturne-campaign-stages COMMAND dsp-nocturne-campaign-stage-tests)

add_executable(dsp-nocturne-crossover-profile-tests tests/nocturne_crossover_profile_tests.cpp)
target_include_directories(dsp-nocturne-crossover-profile-tests PRIVATE src)
target_link_libraries(dsp-nocturne-crossover-profile-tests PRIVATE dsp-core)
target_compile_definitions(dsp-nocturne-crossover-profile-tests PRIVATE DSP_PROFILE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME nocturne-crossover-profiles COMMAND dsp-nocturne-crossover-profile-tests)

add_executable(dsp-nocturne-encounter-group-policy-tests tests/nocturne_encounter_group_policy_tests.cpp)
target_link_libraries(dsp-nocturne-encounter-group-policy-tests PRIVATE dsp-core)
target_include_directories(dsp-nocturne-encounter-group-policy-tests PRIVATE src)
target_compile_definitions(dsp-nocturne-encounter-group-policy-tests PRIVATE DSP_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME nocturne-encounter-group-policy COMMAND dsp-nocturne-encounter-group-policy-tests)

add_executable(dsp-nocturne-compendium-revival-tests tests/nocturne_compendium_revival_contract_tests.cpp)
target_link_libraries(dsp-nocturne-compendium-revival-tests PRIVATE dsp-core)
target_include_directories(dsp-nocturne-compendium-revival-tests PRIVATE src)
target_compile_definitions(dsp-nocturne-compendium-revival-tests PRIVATE DSP_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME nocturne-compendium-revival-contract COMMAND dsp-nocturne-compendium-revival-tests)

add_executable(dsp-nocturne-non-weight-policy-tests tests/nocturne_non_weight_policy_tests.cpp)
target_link_libraries(dsp-nocturne-non-weight-policy-tests PRIVATE dsp-core)
target_compile_definitions(dsp-nocturne-non-weight-policy-tests PRIVATE DSP_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME nocturne-non-weight-policy COMMAND dsp-nocturne-non-weight-policy-tests)

add_executable(dsp-nocturne-boss-ai-fallback-tests tests/nocturne_boss_ai_fallback_tests.cpp)
target_link_libraries(dsp-nocturne-boss-ai-fallback-tests PRIVATE dsp-core)
target_compile_definitions(dsp-nocturne-boss-ai-fallback-tests PRIVATE DSP_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME nocturne-boss-ai-fallback COMMAND dsp-nocturne-boss-ai-fallback-tests)

add_executable(dsp-nocturne-campaign-balance-tests tests/nocturne_campaign_balance_tests.cpp)
target_link_libraries(dsp-nocturne-campaign-balance-tests PRIVATE dsp-core)
target_compile_definitions(dsp-nocturne-campaign-balance-tests PRIVATE DSP_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME nocturne-campaign-balance COMMAND dsp-nocturne-campaign-balance-tests)

add_executable(dsp-nocturne-phase6-policy-tests tests/nocturne_phase6_policy_tests.cpp)
target_link_libraries(dsp-nocturne-phase6-policy-tests PRIVATE dsp-core)
target_compile_definitions(dsp-nocturne-phase6-policy-tests PRIVATE JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME nocturne-phase6-policies COMMAND dsp-nocturne-phase6-policy-tests)

add_executable(dsp-nocturne-skill-contract-tests tests/nocturne_skill_contract_tests.cpp)
target_link_libraries(dsp-nocturne-skill-contract-tests PRIVATE dsp-core)
target_compile_definitions(dsp-nocturne-skill-contract-tests PRIVATE DSP_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME nocturne-skill-contract COMMAND dsp-nocturne-skill-contract-tests)

add_executable(dsp-nocturne-boss-appearance-tests tests/nocturne_boss_appearance_tests.cpp)
target_include_directories(dsp-nocturne-boss-appearance-tests PRIVATE src)
target_link_libraries(dsp-nocturne-boss-appearance-tests PRIVATE Qt6::Core)
add_test(NAME nocturne-boss-appearances COMMAND dsp-nocturne-boss-appearance-tests)

add_executable(dsp-nocturne-boss-catalog-tests tests/nocturne_boss_catalog_tests.cpp)
target_link_libraries(dsp-nocturne-boss-catalog-tests PRIVATE dsp-core)
target_compile_definitions(dsp-nocturne-boss-catalog-tests PRIVATE DSP_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME nocturne-boss-catalog COMMAND dsp-nocturne-boss-catalog-tests)

add_executable(dsp-nocturne-crossover-contract-tests tests/nocturne_crossover_contract_tests.cpp)
target_link_libraries(dsp-nocturne-crossover-contract-tests PRIVATE dsp-core)
target_compile_definitions(dsp-nocturne-crossover-contract-tests PRIVATE DSP_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME nocturne-crossover-contract COMMAND dsp-nocturne-crossover-contract-tests)

add_executable(dsp-stability-stress-tests tests/stability_stress_tests.cpp)
target_link_libraries(dsp-stability-stress-tests PRIVATE dsp-core)
target_compile_definitions(dsp-stability-stress-tests PRIVATE JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME stability-stress COMMAND dsp-stability-stress-tests)
set_tests_properties(stability-stress PROPERTIES TIMEOUT 120)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME asset-integrity COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/verify_baseline.py)
set_tests_properties(asset-integrity PROPERTIES TIMEOUT 120)

install(DIRECTORY rules DESTINATION bin)
add_executable(dsp-external-rule-tests tests/external_rule_tests.cpp src/InteractionManager.cpp)
target_include_directories(dsp-external-rule-tests PRIVATE src)
target_link_libraries(dsp-external-rule-tests PRIVATE Qt6::Core Qt6::Gui)
target_compile_definitions(dsp-external-rule-tests PRIVATE JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME external-rules COMMAND dsp-external-rule-tests)

add_executable(dsp-character-definition-tests tests/character_definition_tests.cpp)
target_link_libraries(dsp-character-definition-tests PRIVATE dsp-core)
target_compile_definitions(dsp-character-definition-tests PRIVATE JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME character-definitions COMMAND dsp-character-definition-tests)
add_executable(dsp-catalog-removal-tests tests/catalog_removal_tests.cpp)
target_link_libraries(dsp-catalog-removal-tests PRIVATE dsp-core)
target_compile_definitions(dsp-catalog-removal-tests PRIVATE DSP_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME catalog-removals COMMAND dsp-catalog-removal-tests)

add_executable(dsp-arena-catalog-tests tests/arena_catalog_tests.cpp)
target_include_directories(dsp-arena-catalog-tests PRIVATE src)
target_link_libraries(dsp-arena-catalog-tests PRIVATE Qt6::Core Qt6::Gui)
add_test(NAME arena-catalog COMMAND dsp-arena-catalog-tests)

add_executable(dsp-sprite-action-tests tests/sprite_action_tests.cpp)
target_include_directories(dsp-sprite-action-tests PRIVATE src)
target_link_libraries(dsp-sprite-action-tests PRIVATE Qt6::Core Qt6::Gui)
add_test(NAME sprite-actions COMMAND dsp-sprite-action-tests)

add_executable(dsp-move-timing-tests tests/move_timing_tests.cpp)
target_link_libraries(dsp-move-timing-tests PRIVATE dsp-core)
target_compile_definitions(dsp-move-timing-tests PRIVATE JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME move-timing COMMAND dsp-move-timing-tests)

add_test(NAME catalog-audit COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/audit_characters.py)
add_test(NAME nocturne-roster COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/test_nocturne_roster.py)
add_test(NAME nocturne-visual-assets COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/test_nocturne_visual_fixes.py)
add_test(NAME benchmark-report COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/test_benchmark_thor.py)
set_tests_properties(catalog-audit PROPERTIES TIMEOUT 120)

install(DIRECTORY vfx icons docs DESTINATION bin)
install(FILES README.md RELATORIO.md DESTINATION bin)

install(FILES tools/benchmark_thor.py docs/benchmark-desempenho.md DESTINATION bin/docs)

add_executable(dsp-alpha-mask-tests tests/alpha_mask_tests.cpp)
target_include_directories(dsp-alpha-mask-tests PRIVATE src)
target_link_libraries(dsp-alpha-mask-tests PRIVATE Qt6::Core Qt6::Gui)
add_test(NAME alpha-mask COMMAND dsp-alpha-mask-tests)

# Cross-platform visual regressions, isolated from the user's catalog and saves.
# Keep the complete existing CTest suite; these are additional required tests.
foreach(case IN ITEMS level-center facing unlock-visible unlock-layout unlock-skip)
    add_test(NAME battle-presentation-${case}
        COMMAND dsp-desktop-tests --presentation-regression ${case})
    set_tests_properties(battle-presentation-${case} PROPERTIES
        RUN_SERIAL TRUE TIMEOUT 240 LABELS "desktop;presentation")
endforeach()

# Additional cross-platform battle lifecycle regressions.
foreach(case IN ITEMS formation-line formation-crowded boss-progression boss-manual boss-random boss-next-locked arena-fade arena-fade-stop report-timeout-sync report-click-sync campaign-protagonist)
    add_test(NAME battle-${case} COMMAND dsp-desktop-tests --presentation-regression ${case})
    set_tests_properties(battle-${case} PROPERTIES RUN_SERIAL TRUE TIMEOUT 300 LABELS "desktop;presentation")
endforeach()
add_test(NAME campaign-starter-headless
    COMMAND dsp-desktop-tests --presentation-regression campaign-starter-headless)
set_tests_properties(campaign-starter-headless PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=generic;QT_STYLE_OVERRIDE=Fusion"
    LABELS "campaign;nocturne")
add_test(NAME campaign-checkpoint-recovery
    COMMAND dsp-desktop-tests --presentation-regression campaign-checkpoint-recovery)
set_tests_properties(campaign-checkpoint-recovery PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=generic;QT_STYLE_OVERRIDE=Fusion"
    LABELS "campaign;nocturne")
add_test(NAME common-enemy-compendium
    COMMAND dsp-desktop-tests --presentation-regression common-enemy-compendium)
set_tests_properties(common-enemy-compendium PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=generic;QT_STYLE_OVERRIDE=Fusion"
    LABELS "campaign;nocturne")
if(UNIX AND NOT APPLE)
    find_program(DSP_XVFB_RUN xvfb-run)
endif()
if(DSP_XVFB_RUN)
    add_test(NAME campaign-summon-contract
        COMMAND ${DSP_XVFB_RUN} -a -s "-screen 0 1280x800x24 +extension GLX"
            $<TARGET_FILE:dsp-desktop-tests> --presentation-regression campaign-summon-contract)
    set_tests_properties(campaign-summon-contract PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=xcb;QT_OPENGL=software;QT_STYLE_OVERRIDE=Fusion"
        LABELS "campaign;nocturne")
else()
    add_test(NAME campaign-summon-contract
        COMMAND dsp-desktop-tests --presentation-regression campaign-summon-contract)
    set_tests_properties(campaign-summon-contract PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=generic;QT_STYLE_OVERRIDE=Fusion"
        LABELS "campaign;nocturne")
endif()
add_test(NAME campaign-route-to-kagutsuchi
    COMMAND dsp-desktop-tests --presentation-regression campaign-route-to-kagutsuchi)
set_tests_properties(campaign-route-to-kagutsuchi PROPERTIES
    ENVIRONMENT "DSP_CAMPAIGN_SIMULATION=1;QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=generic;QT_STYLE_OVERRIDE=Fusion"
    TIMEOUT 3600 LABELS "campaign;nocturne")
foreach(seed IN ITEMS 2 3)
    add_test(NAME campaign-route-to-kagutsuchi-seed-${seed}
        COMMAND dsp-desktop-tests --presentation-regression campaign-route-to-kagutsuchi-seed-${seed})
    set_tests_properties(campaign-route-to-kagutsuchi-seed-${seed} PROPERTIES
        ENVIRONMENT "DSP_CAMPAIGN_SIMULATION=1;QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=generic;QT_STYLE_OVERRIDE=Fusion"
        TIMEOUT 3600 LABELS "campaign;nocturne")
endforeach()

add_test(NAME herobrine-visibility-recovery
    COMMAND dsp-desktop-tests --presentation-regression herobrine-visibility)
set_tests_properties(herobrine-visibility-recovery PROPERTIES
    RUN_SERIAL TRUE TIMEOUT 240 LABELS "desktop;presentation")
add_test(NAME native-herobrine-vision
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/test_herobrine_visibility.py
        --build ${CMAKE_CURRENT_BINARY_DIR} --rounds 2
        --output ${CMAKE_CURRENT_BINARY_DIR}/native-herobrine-vision)
set_tests_properties(native-herobrine-vision PROPERTIES
    RUN_SERIAL TRUE TIMEOUT 300 SKIP_RETURN_CODE 77 LABELS "desktop;vision")
add_test(NAME native-vision-detector-self-test
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/test_herobrine_visibility.py --self-test)
set_tests_properties(native-vision-detector-self-test PROPERTIES LABELS "vision" TIMEOUT 20)

add_executable(dsp-shared-surface-tests tests/shared_surface_tests.cpp)
target_include_directories(dsp-shared-surface-tests PRIVATE src)
target_compile_definitions(dsp-shared-surface-tests PRIVATE JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsp-shared-surface-tests PRIVATE Qt6::Widgets Qt6::Gui Qt6::OpenGL Qt6::OpenGLWidgets glm::glm)
add_test(NAME shared-desktop-hit-testing COMMAND dsp-shared-surface-tests)

add_test(NAME shared-desktop-frame-coherence COMMAND dsp-shared-surface-tests)
add_test(NAME shared-desktop-facing COMMAND dsp-shared-surface-tests)
add_test(NAME shared-desktop-drag-stability COMMAND dsp-rendering-smoke-tests --shared-drag-stability)
set_tests_properties(shared-desktop-drag-stability PROPERTIES RUN_SERIAL TRUE TIMEOUT 60)
if(WIN32)
    add_test(NAME shared-desktop-drag-depth COMMAND dsp-rendering-smoke-tests --shared-frames)
    set_tests_properties(shared-desktop-drag-depth PROPERTIES RUN_SERIAL TRUE TIMEOUT 60)
endif()

add_test(NAME carry-attachment-regression COMMAND dsp-simulation-policy-tests)

add_executable(dsp-item-catalog-tests tests/item_catalog_tests.cpp)
target_include_directories(dsp-item-catalog-tests PRIVATE src)
target_link_libraries(dsp-item-catalog-tests PRIVATE Qt6::Core Qt6::Gui)
target_compile_definitions(dsp-item-catalog-tests PRIVATE JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME item-catalog-and-pickup COMMAND dsp-item-catalog-tests)

add_executable(dsp-attack-effects-tests tests/attack_effects.cpp)
target_include_directories(dsp-attack-effects-tests PRIVATE src)
target_link_libraries(dsp-attack-effects-tests PRIVATE Qt6::Gui)
add_test(NAME attack-effects COMMAND dsp-attack-effects-tests "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(dsp-status-vfx-tests tests/status_vfx.cpp resources.qrc)
target_include_directories(dsp-status-vfx-tests PRIVATE src)
target_compile_definitions(dsp-status-vfx-tests PRIVATE JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsp-status-vfx-tests PRIVATE Qt6::Gui)
add_test(NAME status-vfx COMMAND dsp-status-vfx-tests)
set_tests_properties(status-vfx PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=generic")

add_executable(dsp-nocturne-routes-tests tests/nocturne_routes.cpp resources.qrc)
target_include_directories(dsp-nocturne-routes-tests PRIVATE src)
target_compile_definitions(dsp-nocturne-routes-tests PRIVATE JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsp-nocturne-routes-tests PRIVATE Qt6::Gui)
add_test(NAME nocturne-routes COMMAND dsp-nocturne-routes-tests)
set_tests_properties(nocturne-routes PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=generic")

add_executable(dsp-encounter-vfx-tests tests/encounter.cpp)
target_include_directories(dsp-encounter-vfx-tests PRIVATE src)
target_compile_definitions(dsp-encounter-vfx-tests PRIVATE JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsp-encounter-vfx-tests PRIVATE Qt6::Gui)
add_test(NAME encounter-vfx COMMAND dsp-encounter-vfx-tests)

add_executable(dsp-effects-visual-audit EXCLUDE_FROM_ALL tests/effects_visual_audit.cpp)
target_include_directories(dsp-effects-visual-audit PRIVATE src)
target_link_libraries(dsp-effects-visual-audit PRIVATE Qt6::Gui)

# Native production item visual audit. Separate from desktop_tests.cpp so
# existing encounter regressions and local changes to them are untouched.
add_executable(dsp-item-vision-tests
    tests/item_vision_tests.cpp
    src/OverlayWidget.cpp src/OverlayInput.cpp src/OverlayRendering.cpp
    src/AnimationLibrary.cpp
    src/Service.cpp src/ServiceCombat.cpp src/ServiceSimulation.cpp
    src/ServiceItems.cpp src/ServiceMovement.cpp src/ServicePersistence.cpp
    src/ServiceBattlePresentation.cpp src/EffectDispatcher.cpp
    src/InteractionManager.cpp resources.qrc)
target_include_directories(dsp-item-vision-tests PRIVATE src)
target_link_libraries(dsp-item-vision-tests PRIVATE
    dsp-core Qt6::Widgets Qt6::Gui Qt6::Network Qt6::OpenGL Qt6::OpenGLWidgets
    assimp::assimp glm::glm)
target_compile_definitions(dsp-item-vision-tests PRIVATE
    GLM_ENABLE_EXPERIMENTAL JACKFROST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
if(WIN32)
    target_link_libraries(dsp-item-vision-tests PRIVATE winmm ole32)
endif()
add_test(NAME native-item-vision
    COMMAND dsp-item-vision-tests "${CMAKE_CURRENT_BINARY_DIR}/native-item-vision")
set_tests_properties(native-item-vision PROPERTIES
    RUN_SERIAL TRUE TIMEOUT 900 SKIP_RETURN_CODE 77 LABELS "desktop;vision")
