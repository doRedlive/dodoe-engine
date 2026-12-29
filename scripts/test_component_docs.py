"""Regression tests for the component catalog. All mutations are in memory."""
import json
import unittest
from unittest.mock import patch

if __package__:
    from . import generate_component_docs as docs
else:
    import generate_component_docs as docs


class ComponentDocsTests(unittest.TestCase):
    def setUp(self):
        self.components = json.loads(docs.read(docs.CATALOG))["components"]

    def field(self, owner, name):
        return next(f for f in self.components[owner]["fields"] if f["name"] == name)

    def test_repository_and_rendering(self):
        docs.check_schema(self.components)
        self.assertEqual(docs.render(self.components), docs.read(docs.PAGE))
        self.assertEqual(self.components["AudioListenerComponent"]["fields"], [])
        self.assertEqual(self.field("MeshRendererComponent", "override_materials")["widget"], "Array")
        self.assertEqual(self.field("HierarchyComponent", "parent_uuid")["widget"], "EntityReference")
        self.assertEqual(self.field("CameraComponent", "type")["bindings"], {})
        self.assertTrue(self.field("CameraComponent", "type")["enum"])

    def test_range_drift(self):
        self.field("CameraComponent", "fov")["range"] = [1, 180]
        with self.assertRaisesRegex(ValueError, r"CameraComponent.fov"):
            docs.check_schema(self.components)

    def test_unknown_field(self):
        self.field("TagComponent", "tag")["name"] = "tagName"
        with self.assertRaisesRegex(ValueError, "TagComponent"):
            docs.check_schema(self.components)

    def test_missing_automatic_binding(self):
        for language in ("lua", "python", "csharp"):
            with self.subTest(language=language):
                bindings = self.field("CameraComponent", "fov")["bindings"]
                with patch.dict(bindings):
                    del bindings[language]
                    with self.assertRaisesRegex(ValueError, f"CameraComponent: {language}"):
                        docs.check_bindings(self.components)

    def test_missing_custom_adapter(self):
        original = docs.read

        def without_clip(path):
            data = original(path)
            return data.replace('"clip"', '"removed"') if path.name == "py_bindings_custom.h" else data

        with patch.object(docs, "read", without_clip):
            with self.assertRaisesRegex(ValueError, r"AudioSourceComponent.clip"):
                docs.check_bindings(self.components)

    def test_serializer_matches_full_component_name(self):
        original = docs.read

        def duplicate_dirty(path):
            data = original(path)
            if path.name != "all_serializer.ipp":
                return data
            start = data.index("\nInstancedMeshRendererComponent& Serializer::read(")
            return data[:start] + data[start:].replace("instance.dirty = true;",
                                                       "instance.dirty = true; instance.dirty = true;", 1)

        with patch.object(docs, "read", duplicate_dirty):
            with self.assertRaisesRegex(ValueError, r"InstancedMeshRendererComponent.mesh"):
                docs.check_bindings(self.components)

    def test_setter_reaches_every_generated_writer(self):
        self.assertEqual(self.field("TagComponent", "tag")["setter"], "setTag")
        for path, call in (
            ("reflection/tag_component.reflection.gen.h", "->setTag(*static_cast<FieldType*>(value))"),
            ("serializer/all_serializer.ipp", "instance.setTag(value)"),
            ("script/py_bindings_components.generated.cpp", "self.setTag(value)"),
            ("script/lua_bindings_components.generated.cpp", "component->setTag(value)"),
            ("script/script_glue.generated.cpp", "c->setTag(v)"),
        ):
            with self.subTest(path=path):
                self.assertIn(call, docs.read(docs.GEN / path))


if __name__ == "__main__":
    unittest.main()
