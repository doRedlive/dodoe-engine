dodoe_add_test(UnitTestMath LABEL unit TIMEOUT 60 SOURCES core/test_math.cpp)
dodoe_add_test(UnitTestObject LABEL unit TIMEOUT 60 SOURCES core/test_object.cpp)
dodoe_add_test(UnitTestRenderGraph LABEL unit TIMEOUT 60 SOURCES render/test_render_graph.cpp)
dodoe_add_test(UnitTestTileGeometry LABEL unit TIMEOUT 60 SOURCES render/test_tile_render_geometry.cpp)
dodoe_add_test(UnitTestTexturePipeline LABEL unit TIMEOUT 60 SOURCES render/test_texture_pipeline.cpp)
dodoe_add_test(UnitTestUI LABEL unit TIMEOUT 60 SOURCES ui/test_ui_input_router.cpp)

dodoe_add_test(UnitTestCakery LABEL unit TIMEOUT 120
    SOURCES editor/test_console.cpp editor/test_mcp_protocol.cpp editor/test_tile_coord.cpp
            editor/test_material_view_model.cpp editor/test_anim2d_clip_view_model.cpp
            editor/test_animator_controller_view_model.cpp
            editor/test_particle_effect_view_model.cpp
            editor/test_asset_editor_registry.cpp
    LIBS EditorCore)
