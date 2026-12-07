cmake_minimum_required(VERSION 3.24)
project(PainterEngine LANGUAGES CXX)

find_package(PNG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(SDL3 CONFIG REQUIRED)
find_package(Vulkan REQUIRED)
find_program(GLSLANG_VALIDATOR NAMES glslangValidator glslang
    HINTS "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/bin" REQUIRED)

add_library(painter_core STATIC
    src/platform/Window.cpp
    src/scene/Material.cpp
    src/scene/Scene.cpp
    src/scene/Glb.cpp
    src/scene/MeshRegistry.cpp
    src/scene/MeshPacking.cpp
    src/scene/Camera.cpp
    src/render/Depth.cpp
    src/render/ShadowMaps.cpp
    src/render/ShadowPass.cpp
    src/render/Buffer.cpp
    src/render/Textures.cpp
    src/render/MeshBuffers.cpp
    src/render/Device.cpp
    src/render/Pipeline.cpp
    src/render/Swapchain.cpp
    src/render/Renderer.cpp)
target_compile_features(painter_core PUBLIC cxx_std_20)
set_target_properties(painter_core PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(painter_core PUBLIC src)
target_compile_definitions(painter_core PRIVATE $<$<CONFIG:Debug>:PAINTER_VALIDATION>)
target_link_libraries(painter_core PUBLIC glm::glm SDL3::SDL3 Vulkan::Vulkan PNG::PNG ZLIB::ZLIB)

include(cmake/AndroidTarget.cmake)
target_link_libraries(painter_engine PRIVATE painter_core)
set_target_properties(painter_engine PROPERTIES CXX_EXTENSIONS OFF)

# Match CMake's executable directory for single- and multi-config Ninja.
get_property(multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
set(shader_dir "${CMAKE_CURRENT_BINARY_DIR}/$<$<BOOL:${multi_config}>:$<CONFIG>/>shaders")
foreach(stage IN ITEMS scene.vert scene.frag shadow.vert shadow_mask.vert shadow_mask.frag shadow_scene.frag art_lit.frag art_shadow.frag hybrid_lit.frag hybrid_shadow.frag sky.vert sky.frag hud.vert hud.frag)
    set(source "${CMAKE_CURRENT_SOURCE_DIR}/shaders/${stage}")
    set(binary "${shader_dir}/${stage}.spv")
    add_custom_command(OUTPUT "${binary}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${shader_dir}"
        COMMAND "${GLSLANG_VALIDATOR}" -V --target-env vulkan1.1 -o "${binary}" "${source}"
        DEPENDS "${source}" VERBATIM)
    list(APPEND compiled_shaders "${binary}")
endforeach()
add_custom_target(painter_shaders DEPENDS ${compiled_shaders})
add_dependencies(painter_engine painter_shaders)

include(CTest)
if(BUILD_TESTING)
    add_executable(mobile_cpu tests/mobile_cpu.cpp)
    target_link_libraries(mobile_cpu PRIVATE painter_core)
    add_test(NAME mobile_cpu COMMAND mobile_cpu)
    add_executable(mobile_explore tests/mobile_explore.cpp)
    target_compile_features(mobile_explore PRIVATE cxx_std_20)
    target_include_directories(mobile_explore PRIVATE src/platform/mobile)
    add_test(NAME mobile_explore COMMAND mobile_explore)
    add_executable(mobile_jump tests/mobile_jump.cpp)
    target_compile_features(mobile_jump PRIVATE cxx_std_20)
    target_include_directories(mobile_jump PRIVATE src/platform/mobile)
    add_test(NAME mobile_jump COMMAND mobile_jump)
    add_executable(m8a_motion_gpu tests/m8a_motion_gpu.cpp)
    target_link_libraries(m8a_motion_gpu PRIVATE painter_core)
    target_compile_definitions(m8a_motion_gpu PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(m8a_motion_gpu painter_shaders)
    add_test(NAME m8a_motion_gpu COMMAND m8a_motion_gpu "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m8a/valley-courtyard.glb" "${CMAKE_CURRENT_BINARY_DIR}/m8a-motion-ctest" 8)
    set_tests_properties(m8a_motion_gpu PROPERTIES LABELS "display;vulkan" TIMEOUT 60)
    add_executable(m8a_shadow_fit tests/m8a_shadow_fit.cpp)
    target_link_libraries(m8a_shadow_fit PRIVATE painter_core)
    target_compile_definitions(m8a_shadow_fit PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(m8a_shadow_fit painter_shaders)
    add_test(NAME m8a_shadow_fit COMMAND m8a_shadow_fit)
    set_tests_properties(m8a_shadow_fit PROPERTIES LABELS "display;vulkan" TIMEOUT 30)
    add_executable(m8a_cpu tests/m8a_cpu.cpp)
    target_link_libraries(m8a_cpu PRIVATE painter_core)
    add_test(NAME m8a_cpu COMMAND m8a_cpu)
    add_executable(m8a_assets tests/m8a_assets.cpp)
    target_link_libraries(m8a_assets PRIVATE painter_core)
    add_test(NAME m8a_assets COMMAND m8a_assets "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m7b-foliage-v6/v6-courtyard.glb" "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m8a/valley-courtyard.glb")
    add_executable(m8a_gpu tests/m8a_gpu.cpp)
    target_link_libraries(m8a_gpu PRIVATE painter_core)
    target_compile_definitions(m8a_gpu PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb" PAINTER_MASK_FIXTURE="${CMAKE_CURRENT_BINARY_DIR}/mask-a1.glb")
    add_dependencies(m8a_gpu painter_shaders)
    add_test(NAME m8a_gpu COMMAND m8a_gpu)
    set_tests_properties(m8a_gpu PROPERTIES LABELS "display;vulkan" TIMEOUT 30)
    target_compile_definitions(painter_core PUBLIC PAINTER_TESTS)
    add_executable(art_cpu tests/art_cpu.cpp)
    target_link_libraries(art_cpu PRIVATE painter_core)
    add_test(NAME art_cpu COMMAND art_cpu)
    add_executable(hybrid_gpu tests/hybrid_gpu.cpp)
    target_link_libraries(hybrid_gpu PRIVATE painter_core)
    target_compile_definitions(hybrid_gpu PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(hybrid_gpu painter_shaders)
    add_test(NAME hybrid_gpu COMMAND hybrid_gpu)
    set_tests_properties(hybrid_gpu PROPERTIES LABELS "display;vulkan" TIMEOUT 60)
    add_executable(art_gpu tests/art_gpu.cpp)
    target_link_libraries(art_gpu PRIVATE painter_core)
    target_compile_definitions(art_gpu PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(art_gpu painter_shaders)
    add_test(NAME art_gpu COMMAND art_gpu)
    set_tests_properties(art_gpu PROPERTIES LABELS "display;vulkan" TIMEOUT 60)
    add_executable(shadow_projection tests/shadow_projection.cpp)
    target_link_libraries(shadow_projection PRIVATE painter_core)
    add_test(NAME shadow_projection COMMAND shadow_projection)
    add_executable(draw_validation tests/draw_validation.cpp)
    target_link_libraries(draw_validation PRIVATE painter_core)
    add_test(NAME draw_validation COMMAND draw_validation)
    add_executable(renderer_validation tests/renderer_validation.cpp)
    target_link_libraries(renderer_validation PRIVATE painter_core)
    add_dependencies(renderer_validation painter_shaders)
    add_test(NAME renderer_validation COMMAND renderer_validation)
    set_tests_properties(renderer_validation PROPERTIES LABELS "display;vulkan" TIMEOUT 30)
    add_executable(lighting_cpu tests/lighting_cpu.cpp)
    target_link_libraries(lighting_cpu PRIVATE painter_core)
    add_test(NAME lighting_cpu COMMAND lighting_cpu)
    add_executable(shadow_failures tests/shadow_failures.cpp)
    target_link_libraries(shadow_failures PRIVATE painter_core)
    add_dependencies(shadow_failures painter_shaders)
    add_test(NAME shadow_failures COMMAND shadow_failures)
    set_tests_properties(shadow_failures PROPERTIES LABELS "display;vulkan" TIMEOUT 60)
    add_executable(shadow_gpu tests/shadow_gpu.cpp)
    target_link_libraries(shadow_gpu PRIVATE painter_core)
    target_compile_definitions(shadow_gpu PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(shadow_gpu painter_shaders)
    add_test(NAME shadow_gpu COMMAND shadow_gpu)
    set_tests_properties(shadow_gpu PROPERTIES LABELS "display;vulkan" TIMEOUT 60)
    add_executable(lighting_gpu tests/lighting_gpu.cpp)
    target_link_libraries(lighting_gpu PRIVATE painter_core)
    target_compile_definitions(lighting_gpu PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(lighting_gpu painter_shaders)
    add_test(NAME lighting_gpu COMMAND lighting_gpu)
    set_tests_properties(lighting_gpu PROPERTIES LABELS "display;vulkan" TIMEOUT 30)
    add_executable(scene_checks tests/scene_checks.cpp)
    target_link_libraries(scene_checks PRIVATE painter_core)
    add_executable(desktop_controls tests/desktop_controls.cpp)
    target_link_libraries(desktop_controls PRIVATE painter_core)
    add_dependencies(desktop_controls painter_shaders)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    add_test(NAME m8a_terrain COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/m8a_terrain.py" "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m7b-foliage-v6/v6-courtyard.glb")
    add_test(NAME mask_fixture_checks COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mask_fixture_checks.py" "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb" $<TARGET_FILE:glb_probe>)
    add_test(NAME m7b_v6_assets COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/m7b_v6_assets.py" "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m7b-foliage-v6" --regenerate --probe $<TARGET_FILE:glb_probe>)
    add_test(NAME m7b_growth_assets COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/m7b_growth_assets.py" $<TARGET_FILE:glb_probe>)
    add_test(NAME m7b_refined_assets COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/m7b_refined_assets.py" $<TARGET_FILE:glb_probe>)
    add_test(NAME m7b_foliage_assets COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/m7b_foliage_assets.py" $<TARGET_FILE:glb_probe>)
    add_test(NAME m7b_assets COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/m7b_assets.py" $<TARGET_FILE:glb_probe>)
    add_test(NAME m7a_assets COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/m7a_assets.py" $<TARGET_FILE:glb_probe>)
    add_test(NAME glb_rejections COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/glb_rejections.py"
        $<TARGET_FILE:glb_probe> "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/ruined_arch.glb")
    add_executable(glb_probe tests/glb_probe.cpp)
    target_link_libraries(glb_probe PRIVATE painter_core)
    add_test(NAME glb_mutation COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/glb_mutation.py"
        $<TARGET_FILE:glb_probe> "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/ruined_arch.glb")
    add_test(NAME glb_index_cap COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/glb_index_cap.py" $<TARGET_FILE:glb_probe>)
    set_tests_properties(glb_index_cap PROPERTIES TIMEOUT 30)
    add_test(NAME glb_vertex_cap COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/glb_vertex_cap.py" $<TARGET_FILE:glb_probe>)
    set_tests_properties(glb_vertex_cap PROPERTIES TIMEOUT 30)
    add_test(NAME glb_work_cap COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/glb_work_cap.py" $<TARGET_FILE:glb_probe>
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/ruined_arch.glb")
    add_test(NAME glb_numerical COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/glb_numerical.py" $<TARGET_FILE:glb_probe>)
    add_test(NAME glb_synthetic COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/glb_synthetic.py"
        $<TARGET_FILE:glb_probe> "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/ruined_arch.glb")
    add_executable(gpu_failures tests/gpu_failures.cpp)
    target_link_libraries(gpu_failures PRIVATE painter_core)
    add_test(NAME gpu_failures COMMAND gpu_failures)
    set_tests_properties(gpu_failures PROPERTIES LABELS "display;vulkan" TIMEOUT 20)
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/stagger-arch.glb"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/generate_stagger.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb" "${CMAKE_CURRENT_BINARY_DIR}/stagger-arch.glb"
        DEPENDS tests/generate_stagger.py assets/demo/m4/arch_uv_test.glb VERBATIM)
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/separated-arch.glb"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/generate_stagger.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb" "${CMAKE_CURRENT_BINARY_DIR}/separated-arch.glb" 1.0
        DEPENDS tests/generate_stagger.py assets/demo/m4/arch_uv_test.glb VERBATIM)
    add_custom_target(stagger_fixture DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/stagger-arch.glb"
        "${CMAKE_CURRENT_BINARY_DIR}/separated-arch.glb")
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/mask-a1.glb" "${CMAKE_CURRENT_BINARY_DIR}/mask-a1-default.glb" "${CMAKE_CURRENT_BINARY_DIR}/mask-a3-double.glb" "${CMAKE_CURRENT_BINARY_DIR}/mask-a3-opaque.glb"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mask_fixture.py" "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb" "${CMAKE_CURRENT_BINARY_DIR}/mask-a1.glb"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mask_fixture.py" "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb" "${CMAKE_CURRENT_BINARY_DIR}/mask-a1-default.glb" MASK single default
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mask_fixture.py" "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb" "${CMAKE_CURRENT_BINARY_DIR}/mask-a3-double.glb" MASK double
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mask_fixture.py" "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb" "${CMAKE_CURRENT_BINARY_DIR}/mask-a3-opaque.glb" OPAQUE double
        DEPENDS tests/mask_fixture.py assets/demo/m4/arch_uv_test.glb VERBATIM)
    add_custom_target(mask_a1_fixture DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/mask-a1.glb" "${CMAKE_CURRENT_BINARY_DIR}/mask-a1-default.glb" "${CMAKE_CURRENT_BINARY_DIR}/mask-a3-double.glb" "${CMAKE_CURRENT_BINARY_DIR}/mask-a3-opaque.glb")
    add_dependencies(m8a_gpu mask_a1_fixture)
    add_executable(mask_shadow_gpu tests/mask_shadow_gpu.cpp)
    target_link_libraries(mask_shadow_gpu PRIVATE painter_core)
    target_compile_definitions(mask_shadow_gpu PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(mask_shadow_gpu painter_shaders mask_a1_fixture)
    add_test(NAME mask_shadow_gpu COMMAND mask_shadow_gpu "${CMAKE_CURRENT_BINARY_DIR}/mask-a1.glb")
    set_tests_properties(mask_shadow_gpu PROPERTIES LABELS "display;vulkan" TIMEOUT 60)
    add_executable(m7b_v6_depth_diagnostic tests/m7b_v6_depth_diagnostic.cpp)
    target_link_libraries(m7b_v6_depth_diagnostic PRIVATE painter_core)
    target_compile_definitions(m7b_v6_depth_diagnostic PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(m7b_v6_depth_diagnostic painter_shaders)

    add_executable(m7b_growth_depth_diagnostic tests/m7b_growth_depth_diagnostic.cpp)
    target_link_libraries(m7b_growth_depth_diagnostic PRIVATE painter_core)
    target_compile_definitions(m7b_growth_depth_diagnostic PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(m7b_growth_depth_diagnostic painter_shaders)

    add_executable(m7b_refine_depth_diagnostic tests/m7b_refine_depth_diagnostic.cpp)
    target_link_libraries(m7b_refine_depth_diagnostic PRIVATE painter_core)
    target_compile_definitions(m7b_refine_depth_diagnostic PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(m7b_refine_depth_diagnostic painter_shaders)

    add_executable(mask_overlap_diagnostic tests/mask_overlap_diagnostic.cpp)
    target_link_libraries(mask_overlap_diagnostic PRIVATE painter_core)
    target_compile_definitions(mask_overlap_diagnostic PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(mask_overlap_diagnostic painter_shaders mask_a1_fixture)
    add_executable(mask_a3_gpu tests/mask_a3_gpu.cpp)
    target_link_libraries(mask_a3_gpu PRIVATE painter_core)
    target_compile_definitions(mask_a3_gpu PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(mask_a3_gpu painter_shaders mask_a1_fixture)
    add_test(NAME mask_a3_gpu COMMAND mask_a3_gpu "${CMAKE_CURRENT_BINARY_DIR}/mask-a1.glb")
    set_tests_properties(mask_a3_gpu PROPERTIES LABELS "display;vulkan" TIMEOUT 120)
    add_executable(mask_a1_gpu tests/mask_a1_gpu.cpp)
    target_link_libraries(mask_a1_gpu PRIVATE painter_core)
    target_compile_definitions(mask_a1_gpu PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(mask_a1_gpu painter_shaders mask_a1_fixture)
    add_test(NAME mask_a1_gpu COMMAND mask_a1_gpu "${CMAKE_CURRENT_BINARY_DIR}/mask-a1.glb" "${CMAKE_CURRENT_BINARY_DIR}/mask-a1-default.glb")
    set_tests_properties(mask_a1_gpu PROPERTIES LABELS "display;vulkan" TIMEOUT 60)
    add_executable(m7a_gpu_order tests/m7a_gpu_order.cpp)
    target_link_libraries(m7a_gpu_order PRIVATE painter_core)
    target_compile_definitions(m7a_gpu_order PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(m7a_gpu_order painter_shaders)
    add_test(NAME m7a_gpu_order COMMAND m7a_gpu_order "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m7a/ruined_courtyard.glb" "${CMAKE_CURRENT_BINARY_DIR}/m7a-depth.csv")
    set_tests_properties(m7a_gpu_order PROPERTIES LABELS "display;vulkan" TIMEOUT 120)
    add_executable(gpu_arch tests/gpu_arch.cpp)
    target_link_libraries(gpu_arch PRIVATE painter_core)
    target_compile_definitions(gpu_arch PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(gpu_arch painter_shaders stagger_fixture)
    add_test(NAME gpu_arch COMMAND gpu_arch "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_stipple.glb" "${CMAKE_CURRENT_BINARY_DIR}/stagger-arch.glb"
        "${CMAKE_CURRENT_BINARY_DIR}/separated-arch.glb" "${CMAKE_CURRENT_BINARY_DIR}/arch-evidence")
    set_tests_properties(gpu_arch PROPERTIES LABELS "display;vulkan" TIMEOUT 120)
    add_executable(m7b_v6_reference_verify tests/m7b_v6_reference_verify.cpp)
    target_link_libraries(m7b_v6_reference_verify PRIVATE painter_core)
    set(v6_asset "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m7b-foliage-v6/v6-tree.glb")
    set(v6_reference "${CMAKE_CURRENT_BINARY_DIR}/v6-base-reference.glb")
    add_custom_command(OUTPUT "${v6_reference}"
        COMMAND "${CMAKE_COMMAND}" -E rm -f "${v6_reference}"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/m7b_v6_make_reference.py" "${v6_asset}" "${v6_reference}"
        DEPENDS "${v6_asset}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/m7b_v6_make_reference.py" VERBATIM)
    add_custom_target(m7b_v6_reference_fixture DEPENDS "${v6_reference}")
    add_dependencies(m7b_v6_reference_verify m7b_v6_reference_fixture)
    add_test(NAME m7b_v6_reference_verify COMMAND m7b_v6_reference_verify "${v6_asset}" "${v6_reference}")
    foreach(target IN ITEMS m7b_v6_reference_low m7b_v6_reference_high m7b_v6_reference_8x)
        add_executable(${target} tests/m7b_v6_reference_gpu.cpp)
        target_link_libraries(${target} PRIVATE painter_core)
        target_compile_definitions(${target} PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
        add_dependencies(${target} painter_shaders m7b_v6_reference_fixture)
    endforeach()
    target_compile_definitions(m7b_v6_reference_high PRIVATE PAINTER_REFERENCE_HIGH=1)
    target_compile_definitions(m7b_v6_reference_8x PRIVATE PAINTER_REFERENCE_8X=1)
    add_executable(m7b_v6_shadow_reference_gpu tests/m7b_v6_shadow_reference_gpu.cpp)
    target_link_libraries(m7b_v6_shadow_reference_gpu PRIVATE painter_core)
    target_compile_definitions(m7b_v6_shadow_reference_gpu PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(m7b_v6_shadow_reference_gpu painter_shaders m7b_v6_reference_fixture)
    add_test(NAME m7b_v6_shadow_reference_gpu COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/m7b_v6_shadow_pair.py" $<TARGET_FILE:m7b_v6_shadow_reference_gpu> "${v6_asset}" "${v6_reference}" "${CMAKE_CURRENT_BINARY_DIR}/v6-shadow-reference")
    set_tests_properties(m7b_v6_shadow_reference_gpu PROPERTIES LABELS "display;vulkan" TIMEOUT 120)

    add_executable(m7b_v6_sampler_gpu tests/m7b_v6_sampler_gpu.cpp)
    target_link_libraries(m7b_v6_sampler_gpu PRIVATE painter_core)
    target_compile_definitions(m7b_v6_sampler_gpu PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(m7b_v6_sampler_gpu painter_shaders)
    add_test(NAME m7b_v6_sampler_gpu COMMAND m7b_v6_sampler_gpu)
    set_tests_properties(m7b_v6_sampler_gpu PROPERTIES LABELS "display;vulkan" TIMEOUT 40)
    add_test(NAME m7b_v6_color_pair COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/m7b_v6_color_pair.py" $<TARGET_FILE:m7b_v6_reference_low> $<TARGET_FILE:m7b_v6_reference_high> "${v6_asset}" "${v6_reference}" "${CMAKE_CURRENT_BINARY_DIR}/v6-color-reference-test")
    set_tests_properties(m7b_v6_color_pair PROPERTIES LABELS "display;vulkan" TIMEOUT 120)
    add_test(NAME m7b_v6_receiver_gpu COMMAND m7b_growth_receiver_gpu "${v6_asset}")
    set_tests_properties(m7b_v6_receiver_gpu PROPERTIES LABELS "display;vulkan" TIMEOUT 90)
    add_test(NAME m7b_v6_reference_pair COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/m7b_v6_reference_pair.py" $<TARGET_FILE:m7b_v6_reference_low> $<TARGET_FILE:m7b_v6_reference_high> "${v6_asset}" "${v6_reference}" "${CMAKE_CURRENT_BINARY_DIR}/v6-reference-test")
    set_tests_properties(m7b_v6_reference_pair PROPERTIES LABELS "display;vulkan" TIMEOUT 120)

    add_executable(m7b_growth_overdraw_gpu tests/m7b_growth_overdraw_gpu.cpp)
    target_link_libraries(m7b_growth_overdraw_gpu PRIVATE painter_core)
    target_compile_definitions(m7b_growth_overdraw_gpu PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(m7b_growth_overdraw_gpu painter_shaders)

    add_executable(m7b_growth_receiver_gpu tests/m7b_growth_receiver_gpu.cpp)
    target_link_libraries(m7b_growth_receiver_gpu PRIVATE painter_core)
    target_compile_definitions(m7b_growth_receiver_gpu PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(m7b_growth_receiver_gpu painter_shaders)
    add_test(NAME m7b_growth_receiver_gpu COMMAND m7b_growth_receiver_gpu "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m7b-foliage-v5/tree.glb")
    set_tests_properties(m7b_growth_receiver_gpu PROPERTIES LABELS "display;vulkan" TIMEOUT 90)

    add_executable(m7b_growth_motion_gpu tests/m7b_growth_motion_gpu.cpp)
    target_link_libraries(m7b_growth_motion_gpu PRIVATE painter_core)
    target_compile_definitions(m7b_growth_motion_gpu PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(m7b_growth_motion_gpu painter_shaders)
    add_test(NAME m7b_growth_motion_gpu COMMAND m7b_growth_motion_gpu "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m7b-foliage-v5/tree.glb" "${CMAKE_CURRENT_BINARY_DIR}/growth-motion-test" 4)
    set_tests_properties(m7b_growth_motion_gpu PROPERTIES LABELS "display;vulkan" TIMEOUT 90)

    add_executable(coverage_mips_cpu tests/coverage_mips_cpu.cpp)
    target_link_libraries(coverage_mips_cpu PRIVATE painter_core)
    add_test(NAME coverage_mips_cpu COMMAND coverage_mips_cpu)

    add_executable(coverage_mips_gpu tests/coverage_mips_gpu.cpp)
    target_link_libraries(coverage_mips_gpu PRIVATE painter_core)
    target_compile_definitions(coverage_mips_gpu PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(coverage_mips_gpu painter_shaders)
    add_test(NAME coverage_mips_gpu COMMAND coverage_mips_gpu "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m7b-foliage-v4/tree.glb")
    set_tests_properties(coverage_mips_gpu PROPERTIES LABELS "display;vulkan" TIMEOUT 60)

    add_executable(foliage_mips_gpu tests/foliage_mips_gpu.cpp)
    target_link_libraries(foliage_mips_gpu PRIVATE painter_core)
    target_compile_definitions(foliage_mips_gpu PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(foliage_mips_gpu painter_shaders)
    add_test(NAME foliage_mips_gpu COMMAND foliage_mips_gpu "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m7b-foliage-v3/tree.glb" "${CMAKE_CURRENT_BINARY_DIR}/foliage-mips")
    set_tests_properties(foliage_mips_gpu PROPERTIES LABELS "display;vulkan" TIMEOUT 30)

    add_executable(gpu_readback tests/gpu_readback.cpp)
    target_link_libraries(gpu_readback PRIVATE painter_core)
    target_compile_definitions(gpu_readback PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_dependencies(gpu_readback painter_shaders)
    add_test(NAME gpu_readback COMMAND gpu_readback)
    set_tests_properties(gpu_readback PROPERTIES LABELS "display;vulkan" TIMEOUT 20)
    add_executable(png_probe tests/png_probe.cpp)
    target_link_libraries(png_probe PRIVATE painter_core)
    add_test(NAME png_policy COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/png_policy.py" $<TARGET_FILE:png_probe>)
    add_executable(material_checks tests/material_checks.cpp)
    target_link_libraries(material_checks PRIVATE painter_core)
    add_test(NAME material_rejections COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/material_rejections.py" $<TARGET_FILE:glb_probe>
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
    add_test(NAME materials COMMAND material_checks "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.png")
    add_test(NAME present_textured COMMAND painter_engine --frames 60 --asset
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_stipple.glb")
    set_tests_properties(present_textured PROPERTIES LABELS "display;vulkan" TIMEOUT 20)
    add_executable(glb_checks tests/glb_checks.cpp)
    target_link_libraries(glb_checks PRIVATE painter_core)
    add_test(NAME glb_fixture COMMAND glb_checks "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/ruined_arch.glb")
    add_test(NAME present_asset COMMAND painter_engine --frames 60 --asset "${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/ruined_arch.glb")
    set_tests_properties(present_asset PROPERTIES LABELS "display;vulkan" TIMEOUT 20)
    add_test(NAME scene_math COMMAND scene_checks)
    add_test(NAME present_scene COMMAND painter_engine --frames 60)
    set_tests_properties(present_scene PROPERTIES LABELS "display;vulkan" TIMEOUT 20)
endif()
