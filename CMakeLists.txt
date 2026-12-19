cmake_minimum_required(VERSION 3.22)
project(Gameand VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.10
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Gameand
  COMPANY_NAME "Gameand Audio"
  BUNDLE_ID "org.gameand.audio.physicalpiano"
  PLUGIN_MANUFACTURER_CODE Gmnd
  PLUGIN_CODE Gpno
  FORMATS VST3 Standalone
  PRODUCT_NAME "Gameand Physical Piano"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(Gameand PRIVATE
  source/PluginProcessor.cpp
  source/PluginProcessor.h
  source/PluginEditor.cpp
  source/PluginEditor.h
  source/physics/StiffString.cpp
  source/physics/StiffString.h
  source/physics/PianoScale.cpp
  source/physics/PianoDynamics.cpp
  source/physics/PianoStringLoss.cpp
  source/physics/PianoHammerFeltCalibration.cpp
  source/physics/PianoUnisonTuning.cpp
  source/physics/PianoScale.h
  source/physics/GeneralizedSymmetricEigen.cpp
  source/physics/ModalPiano.cpp
  source/physics/ModalPiano.h
  source/physics/OrthotropicPlateMaterial.h
  source/physics/PassiveStringBridge.cpp
  source/physics/PassiveStringBridge.h
  source/physics/MovingBridgeString.cpp
  source/physics/MovingBridgeString.h
  source/physics/CoupledPianoCourse.cpp
  source/physics/CoupledPianoCourse.h
)

target_compile_definitions(Gameand PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Gameand PRIVATE
  juce::juce_audio_utils
  juce::juce_dsp
  PUBLIC
  juce::juce_recommended_config_flags
  juce::juce_recommended_lto_flags
  juce::juce_recommended_warning_flags
)

if(MSVC)
  target_compile_options(Gameand PRIVATE /W4 /permissive-)
endif()

include(CTest)
if(BUILD_TESTING)
  # Each test source owns its own main(); keep them in separate executables.
  add_executable(gameand_stiff_string_tests
    source/physics/StiffString.cpp
    source/physics/PassiveStringBridge.cpp
    tests/physics/StiffStringTests.cpp
  )
  target_include_directories(gameand_stiff_string_tests PRIVATE source/physics)
  target_compile_features(gameand_stiff_string_tests PRIVATE cxx_std_20)

  add_executable(gameand_piano_scale_tests
    source/physics/PianoScale.cpp
    source/physics/PianoDynamics.cpp
    source/physics/PianoStringLoss.cpp
    source/physics/PianoHammerFeltCalibration.cpp
    source/physics/PianoUnisonTuning.cpp
    source/physics/StiffString.cpp
    source/physics/PassiveStringBridge.cpp
    tests/physics/PianoScaleTests.cpp
  )
  target_include_directories(gameand_piano_scale_tests PRIVATE source/physics)
  target_compile_features(gameand_piano_scale_tests PRIVATE cxx_std_20)

  add_executable(gameand_modal_piano_tests
    source/physics/ModalPiano.cpp
    source/physics/GeneralizedSymmetricEigen.cpp
    tests/physics/ModalPianoTests.cpp
  )
  target_include_directories(gameand_modal_piano_tests PRIVATE source/physics)
  target_compile_features(gameand_modal_piano_tests PRIVATE cxx_std_20)

  if(MSVC)
    target_compile_options(gameand_stiff_string_tests PRIVATE /W4 /permissive-)
    target_compile_options(gameand_modal_piano_tests PRIVATE /W4 /permissive-)
    target_compile_options(gameand_piano_scale_tests PRIVATE /W4 /permissive-)
  endif()

  add_test(NAME gameand_stiff_string_tests COMMAND gameand_stiff_string_tests)
  add_test(NAME gameand_modal_piano_tests COMMAND gameand_modal_piano_tests)
  add_test(NAME gameand_piano_scale_tests COMMAND gameand_piano_scale_tests)

  add_executable(gameand_passive_bridge_tests
    source/physics/PassiveStringBridge.cpp
    tests/physics/PassiveStringBridgeTests.cpp
  )
  target_include_directories(gameand_passive_bridge_tests PRIVATE source/physics)
  target_compile_features(gameand_passive_bridge_tests PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(gameand_passive_bridge_tests PRIVATE /W4 /permissive-)
  endif()
  add_test(NAME gameand_passive_bridge_tests COMMAND gameand_passive_bridge_tests)

  add_executable(gameand_coupled_piano_course_tests
    source/physics/CoupledPianoCourse.cpp
    source/physics/ModalPiano.cpp
    source/physics/GeneralizedSymmetricEigen.cpp
    tests/physics/CoupledPianoCourseTests.cpp
  )
  target_include_directories(gameand_coupled_piano_course_tests PRIVATE source/physics)
  target_compile_features(gameand_coupled_piano_course_tests PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(gameand_coupled_piano_course_tests PRIVATE /W4 /permissive-)
  endif()
  add_test(NAME gameand_coupled_piano_course_tests COMMAND gameand_coupled_piano_course_tests)

  add_executable(gameand_moving_bridge_string_tests
    source/physics/MovingBridgeString.cpp
    tests/physics/MovingBridgeStringTests.cpp
  )
  target_include_directories(gameand_moving_bridge_string_tests PRIVATE source/physics)
  target_compile_features(gameand_moving_bridge_string_tests PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(gameand_moving_bridge_string_tests PRIVATE /W4 /permissive-)
  endif()
  add_test(NAME gameand_moving_bridge_string_tests COMMAND gameand_moving_bridge_string_tests)

  add_executable(gameand_midi_soundboard_integration_tests
    source/physics/StiffString.cpp
    source/physics/PassiveStringBridge.cpp
    source/physics/ModalPiano.cpp
    source/physics/GeneralizedSymmetricEigen.cpp
    source/physics/PianoScale.cpp
    tests/physics/MidiSoundboardIntegrationTests.cpp
  )
  target_include_directories(gameand_midi_soundboard_integration_tests PRIVATE source/physics)
  target_compile_features(gameand_midi_soundboard_integration_tests PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(gameand_midi_soundboard_integration_tests PRIVATE /W4 /permissive-)
  endif()
  add_test(NAME gameand_midi_soundboard_integration_tests COMMAND gameand_midi_soundboard_integration_tests)

  # Exercise the actual JUCE AudioProcessor MIDI event path, not just the
  # underlying physics classes. This is diagnostic and remains a failed
  # project case until the final piano model is accepted.
  add_executable(gameand_processor_render_tests
    tests/processor/ProcessorRenderTests.cpp
  )
  target_include_directories(gameand_processor_render_tests PRIVATE source)
  target_compile_features(gameand_processor_render_tests PRIVATE cxx_std_20)
  target_link_libraries(gameand_processor_render_tests PRIVATE
    Gameand
    juce::juce_audio_utils
    juce::juce_dsp
  )
  if(MSVC)
    target_compile_options(gameand_processor_render_tests PRIVATE /W4 /permissive-)
  endif()
  add_test(NAME gameand_processor_render_tests COMMAND gameand_processor_render_tests)
  # All polyphony cases are functional/numerical checks only. Six- and
  # sixteen-note render timing is deliberately excluded from acceptance.
  set_tests_properties(gameand_processor_render_tests PROPERTIES RUN_SERIAL TRUE)

  # Isolate per-course and shared soundboard costs without adding timers to
  # the production audio callback. This is diagnostic, not a quality gate.
  add_executable(gameand_physics_component_profile_tests
    source/physics/CoupledPianoCourse.cpp
    source/physics/ModalPiano.cpp
    source/physics/GeneralizedSymmetricEigen.cpp
    tests/processor/PhysicsComponentProfileTests.cpp
  )
  target_include_directories(gameand_physics_component_profile_tests PRIVATE source/physics)
  target_compile_features(gameand_physics_component_profile_tests PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(gameand_physics_component_profile_tests PRIVATE /W4 /permissive-)
  endif()
  # Keep the timing profiler available as a manually invoked diagnostic target,
  # but do not register it with CTest: six-/sixteen-note performance is excluded.

  add_executable(gameand_generalized_eigen_tests
    source/physics/GeneralizedSymmetricEigen.cpp
    tests/physics/GeneralizedSymmetricEigenTests.cpp
  )
  target_include_directories(gameand_generalized_eigen_tests PRIVATE source/physics)
  target_compile_features(gameand_generalized_eigen_tests PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(gameand_generalized_eigen_tests PRIVATE /W4 /permissive-)
  endif()
  add_test(NAME gameand_generalized_eigen_tests COMMAND gameand_generalized_eigen_tests)

  add_executable(gameand_orthotropic_plate_element_tests
    tests/physics/OrthotropicPlateElementTests.cpp
  )
  target_include_directories(gameand_orthotropic_plate_element_tests PRIVATE source/physics)
  target_compile_features(gameand_orthotropic_plate_element_tests PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(gameand_orthotropic_plate_element_tests PRIVATE /W4 /permissive-)
  endif()
  add_test(NAME gameand_orthotropic_plate_element_tests COMMAND gameand_orthotropic_plate_element_tests)

  add_executable(gameand_orthotropic_plate_mesh_tests
    tests/physics/OrthotropicPlateMeshTests.cpp
  )
  target_include_directories(gameand_orthotropic_plate_mesh_tests PRIVATE source/physics)
  target_compile_features(gameand_orthotropic_plate_mesh_tests PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(gameand_orthotropic_plate_mesh_tests PRIVATE /W4 /permissive-)
  endif()
  add_test(NAME gameand_orthotropic_plate_mesh_tests COMMAND gameand_orthotropic_plate_mesh_tests)

  add_executable(gameand_orthotropic_plate_edge_foundation_tests
    tests/physics/OrthotropicPlateEdgeFoundationTests.cpp
  )
  target_include_directories(gameand_orthotropic_plate_edge_foundation_tests PRIVATE source/physics)
  target_compile_features(gameand_orthotropic_plate_edge_foundation_tests PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(gameand_orthotropic_plate_edge_foundation_tests PRIVATE /W4 /permissive-)
  endif()
  add_test(NAME gameand_orthotropic_plate_edge_foundation_tests COMMAND gameand_orthotropic_plate_edge_foundation_tests)

  add_executable(gameand_sparse_plate_constraint_tests
    tests/physics/SparsePlateConstraintTests.cpp
  )
  target_include_directories(gameand_sparse_plate_constraint_tests PRIVATE source/physics)
  target_compile_features(gameand_sparse_plate_constraint_tests PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(gameand_sparse_plate_constraint_tests PRIVATE /W4 /permissive-)
  endif()
  add_test(NAME gameand_sparse_plate_constraint_tests COMMAND gameand_sparse_plate_constraint_tests)


  add_executable(gameand_sparse_generalized_eigen_tests
    source/physics/GeneralizedSymmetricEigen.cpp
    tests/physics/SparseGeneralizedSymmetricEigenTests.cpp
  )
  target_include_directories(gameand_sparse_generalized_eigen_tests PRIVATE source/physics)
  target_compile_features(gameand_sparse_generalized_eigen_tests PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(gameand_sparse_generalized_eigen_tests PRIVATE /W4 /permissive-)
  endif()
  add_test(NAME gameand_sparse_generalized_eigen_tests COMMAND gameand_sparse_generalized_eigen_tests)

  add_executable(gameand_orthotropic_plate_rib_tests
    tests/physics/OrthotropicPlateRibElementTests.cpp
  )
  target_include_directories(gameand_orthotropic_plate_rib_tests PRIVATE source/physics)
  target_compile_features(gameand_orthotropic_plate_rib_tests PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(gameand_orthotropic_plate_rib_tests PRIVATE /W4 /permissive-)
  endif()
  add_test(NAME gameand_orthotropic_plate_rib_tests COMMAND gameand_orthotropic_plate_rib_tests)

  add_executable(gameand_coupled_orthotropic_plate_eigenmodes_tests
    source/physics/GeneralizedSymmetricEigen.cpp
    tests/physics/CoupledOrthotropicPlateEigenmodesTests.cpp
  )
  target_include_directories(gameand_coupled_orthotropic_plate_eigenmodes_tests PRIVATE source/physics)
  target_compile_features(gameand_coupled_orthotropic_plate_eigenmodes_tests PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(gameand_coupled_orthotropic_plate_eigenmodes_tests PRIVATE /W4 /permissive-)
  endif()
  add_test(NAME gameand_coupled_orthotropic_plate_eigenmodes_tests
    COMMAND gameand_coupled_orthotropic_plate_eigenmodes_tests)

  add_executable(gameand_coupled_orthotropic_plate_soundboard_tests
    source/physics/GeneralizedSymmetricEigen.cpp
    tests/physics/CoupledOrthotropicPlateSoundboardTests.cpp
  )
  target_include_directories(gameand_coupled_orthotropic_plate_soundboard_tests PRIVATE source/physics)
  target_compile_features(gameand_coupled_orthotropic_plate_soundboard_tests PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(gameand_coupled_orthotropic_plate_soundboard_tests PRIVATE /W4 /permissive-)
  endif()
  add_test(NAME gameand_coupled_orthotropic_plate_soundboard_tests
    COMMAND gameand_coupled_orthotropic_plate_soundboard_tests)

  add_executable(gameand_orthotropic_plate_rib_assembly_tests
    tests/physics/OrthotropicPlateRibAssemblyTests.cpp
  )
  target_include_directories(gameand_orthotropic_plate_rib_assembly_tests PRIVATE source/physics)
  target_compile_features(gameand_orthotropic_plate_rib_assembly_tests PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(gameand_orthotropic_plate_rib_assembly_tests PRIVATE /W4 /permissive-)
  endif()
  add_test(NAME gameand_orthotropic_plate_rib_assembly_tests COMMAND gameand_orthotropic_plate_rib_assembly_tests)

  add_executable(gameand_orthotropic_plate_material_tests
    tests/physics/OrthotropicPlateMaterialTests.cpp
  )
  target_include_directories(gameand_orthotropic_plate_material_tests PRIVATE source/physics)
  target_compile_features(gameand_orthotropic_plate_material_tests PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(gameand_orthotropic_plate_material_tests PRIVATE /W4 /permissive-)
  endif()
  add_test(NAME gameand_orthotropic_plate_material_tests COMMAND gameand_orthotropic_plate_material_tests)
endif()
