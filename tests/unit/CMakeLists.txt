dodoe_add_test(UnitTestMath LABEL unit TIMEOUT 60 SOURCES core/test_math.cpp)
dodoe_add_test(UnitTestSaveStore LABEL unit TIMEOUT 60 SOURCES core/test_save_store.cpp)
dodoe_add_test(UnitTestPluginCatalog LABEL unit TIMEOUT 60
    SOURCES core/test_plugin_catalog.cpp core/test_plugin_sdk.cpp)
dodoe_add_test(UnitTestCamera2D LABEL unit TIMEOUT 60 SOURCES core/test_camera_2d.cpp)
dodoe_add_test(UnitTestObject LABEL unit TIMEOUT 60 SOURCES core/test_object.cpp)
dodoe_add_test(UnitTestRenderGraph LABEL unit TIMEOUT 60 SOURCES render/test_render_graph.cpp)
dodoe_add_test(UnitTestFrameSync LABEL unit TIMEOUT 60 SOURCES render/test_frame_sync.cpp)
dodoe_add_test(UnitTestTileGeometry LABEL unit TIMEOUT 60 SOURCES render/test_tile_render_geometry.cpp)
dodoe_add_test(UnitTestTexturePipeline LABEL unit TIMEOUT 60 SOURCES render/test_texture_pipeline.cpp)
dodoe_add_test(UnitTestUI LABEL unit TIMEOUT 60 SOURCES ui/test_ui_input_router.cpp)
add_custom_command(TARGET UnitTestUI POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:UnitTestUI>/engine/res/fonts"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/engine/res/fonts/VonwaonBitmap-16px.ttf"
        "$<TARGET_FILE_DIR:UnitTestUI>/engine/res/fonts/VonwaonBitmap-16px.ttf")

dodoe_add_test(UnitTestCakery LABEL unit TIMEOUT 120
    SOURCES editor/test_console.cpp editor/test_mcp_protocol.cpp editor/test_tile_coord.cpp
            editor/test_material_view_model.cpp editor/test_anim2d_clip_view_model.cpp
            editor/test_animator_controller_view_model.cpp
            editor/test_particle_effect_view_model.cpp
            editor/test_asset_editor_registry.cpp
    LIBS EditorCore)
