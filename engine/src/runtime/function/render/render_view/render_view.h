// do@Redlive

#pragma once

#include "dopch.h"

#include "view_extension.h"
#ifdef DODOE_EDITOR_ENABLED
#include "runtime/core/channel/gizmo_channel.h"
#include "runtime/core/channel/pick_channel.h"
#endif

namespace dodoe {

    class RenderScene;

#ifdef DODOE_EDITOR_ENABLED
    struct EditorViewData {
        Ref<const GizmoChannelData> gizmos;
        EditorPickRequest pick;
    };
#endif

    struct ViewInfo {
        Matrix4f view{1.0f};
        Matrix4f projection{1.0f};
        Matrix4f view_projection{1.0f};
        Vector3f position{0.0f};
        Vector4i viewport_rect{0, 0, 0, 0};
    };

    class RenderView {
        Identifier m_id{};
        Vector4i m_viewport_rect{0, 0, 0, 0};
        Matrix4f m_view_matrix{1.0f};
        Matrix4f m_projection_matrix{1.0f};
        Matrix4f m_view_projection_matrix{1.0f};
        Matrix4f m_unjittered_view_projection{1.0f};
        Vector2f m_jitter_ndc{0.0f, 0.0f};
        Vector4f m_background{0.0f, 0.0f, 0.0f, 1.0f};
        ViewExtensionContainer m_extensions{};
        UInt8 m_view_flags{0};
#ifdef DODOE_EDITOR_ENABLED
        EditorViewData m_editor_data{};
#endif

    public:
        RenderView() = default;
        explicit RenderView(const Identifier id) : m_id(id) { }

        void setViewportRect(const Vector4i& rect) { m_viewport_rect = rect; }
        void setMatrices(const Matrix4f& view_matrix, const Matrix4f& projection_matrix);
        void setJitterData(const Vector2f& jitter_ndc, const Matrix4f& unjittered_view_projection);
        void setBackground(const Vector4f& background) { m_background = background; }
        void buildFromViewInfo(const ViewInfo& info);

        void buildVisiblePrimitives(const RenderScene& scene);
        void buildVisibleSprites(const RenderScene& scene);

        static constexpr UInt8 kShowEditorPrimitives = 1 << 0;
#ifdef DODOE_EDITOR_ENABLED
        void setEditorData(const EditorViewData& data) { m_editor_data = data; }
        [[nodiscard]] const EditorViewData& getEditorData() const { return m_editor_data; }
#endif

        void setViewFlags(UInt8 flags) { m_view_flags = flags; }
        void enableViewFlag(UInt8 flag) { m_view_flags |= flag; }
        void disableViewFlag(UInt8 flag) { m_view_flags &= ~flag; }
        [[nodiscard]] Bool hasViewFlag(UInt8 flag) const { return (m_view_flags & flag) != 0; }

        [[nodiscard]] Identifier getId() const { return m_id; }
        [[nodiscard]] const Vector4i& getViewportRect() const { return m_viewport_rect; }
        [[nodiscard]] const Matrix4f& getViewMatrix() const { return m_view_matrix; }
        [[nodiscard]] const Matrix4f& getProjectionMatrix() const { return m_projection_matrix; }
        [[nodiscard]] const Matrix4f& getViewProjectionMatrix() const { return m_view_projection_matrix; }
        [[nodiscard]] const Matrix4f& getUnjitteredViewProjection() const { return m_unjittered_view_projection; }
        [[nodiscard]] const Vector2f& getJitterNdc() const { return m_jitter_ndc; }
        [[nodiscard]] const Vector4f& getBackground() const { return m_background; }

        template<typename TExtension, typename... TArgs>
        TExtension& getOrCreateExtension(TArgs&&... args) {
            return m_extensions.getOrCreate<TExtension>(std::forward<TArgs>(args)...);
        }

        template<typename TExtension>
        TExtension* getExtension() {
            return m_extensions.get<TExtension>();
        }

        template<typename TExtension>
        const TExtension* getExtension() const {
            return m_extensions.get<TExtension>();
        }

        template<typename TExtension>
        Bool hasExtension() const {
            return m_extensions.has<TExtension>();
        }

        void resetExtensions() {
            m_extensions.reset();
        }
    };

} // dodoe
