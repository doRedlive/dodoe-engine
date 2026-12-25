// do@Redlive

#pragma once

#include "dopch.h"

#include "physics2d_types.h"
#include "physics_debug.h"

namespace dodoe {

    class Physics2DWorld : public Managed<Physics2DWorld, Physics2DWorldCreateInfo> {
        friend class Managed<Physics2DWorld, Physics2DWorldCreateInfo>;

        b2WorldId m_world_id{};
        Int m_sub_step_count{0};
        Float m_fixed_dt{1.0f / 60.0f};
        Int m_max_sub_steps{4};
        Float m_accumulator{0.0f};
        Int m_last_step_count{0};
        Bool m_debug_draw_enabled{false};
        Scope<PhysicsDebugger> m_debugger{nullptr};
        b2DebugDraw m_debug_draw{};
        DynamicArray<Contact2DEvent> m_contact_events{};
        UnorderedSet<UInt64> m_ignored_pairs{};

    public:
        void simulate(Float dt);
        void step(Float dt);
        // Clears accumulated time so the next step() starts from a clean timestep.
        void resetAccumulator();

        [[nodiscard]] b2WorldId getWorldId() const { return m_world_id; }
        [[nodiscard]] Float getFixedDt() const { return m_fixed_dt; }
        [[nodiscard]] Int getLastStepCount() const { return m_last_step_count; }

        void takeContactEvents(DynamicArray<Contact2DEvent>& out_events);
        void raycast(const Vector2f& origin, const Vector2f& direction, Float max_distance,
                     const Query2DFilter& filter, DynamicArray<Raycast2DHit>& out_hits) const;
        void shapeCast(const b2ShapeProxy& proxy, const Vector2f& direction, Float max_distance,
                       const Query2DFilter& filter, DynamicArray<Raycast2DHit>& out_hits) const;
        void overlapAABB(const Vector2f& center, const Vector2f& half_size,
                         const Query2DFilter& filter, DynamicArray<b2ShapeId>& out_shapes) const;

        void enableDebugDraw(Bool enabled) { m_debug_draw_enabled = enabled; }
        void setCollisionIgnored(UInt32 entity_key_a, UInt32 entity_key_b, Bool ignored);

    private:
        Bool initialize(const Physics2DWorldCreateInfo& create_info);
        void shutdown();
        void stepFixed(Float dt);
        void collectContactEvents();
        void drawLine(const b2Vec2& start, const b2Vec2& end, b2HexColor color);

        static UInt64 MakePairKey(UInt32 entity_key_a, UInt32 entity_key_b);
        static Float OnRayCast(b2ShapeId shape_id, b2Vec2 point, b2Vec2 normal, Float fraction, void* context);
        static Float OnShapeCast(b2ShapeId shape_id, b2Vec2 point, b2Vec2 normal, Float fraction, void* context);
        static Bool OnOverlap(b2ShapeId shape_id, void* context);
        static Bool OnCustomFilter(b2ShapeId shape_a, b2ShapeId shape_b, void* context);
        static void OnDrawPolygon(const b2Vec2* vertices, Int vertex_count, b2HexColor color, void* context);
        static void OnDrawSolidPolygon(b2Transform transform, const b2Vec2* vertices, Int vertex_count, Float radius, b2HexColor color, void* context);
        static void OnDrawCircle(b2Vec2 center, Float radius, b2HexColor color, void* context);
        static void OnDrawSolidCircle(b2Transform transform, Float radius, b2HexColor color, void* context);
        static void OnDrawSolidCapsule(b2Vec2 p1, b2Vec2 p2, Float radius, b2HexColor color, void* context);
        static void OnDrawSegment(b2Vec2 p1, b2Vec2 p2, b2HexColor color, void* context);
        static void OnDrawTransform(b2Transform transform, void* context);
        static void OnDrawPoint(b2Vec2 p, Float size, b2HexColor color, void* context);
        static void OnDrawString(b2Vec2 p, const Char* s, b2HexColor color, void* context);
    };

} // dodoe
