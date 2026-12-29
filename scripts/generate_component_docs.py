"""Render the native component catalog and check it against the registered APIs."""
import argparse
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "engine/src"
GEN = SRC / "_generated"
CATALOG = GEN / "reflection/components.schema.json"
PAGE = ROOT / "docs/reference/modules/components.md"


def read(path):
    return path.read_text(encoding="utf-8-sig")


def sections(text, pattern):
    parts = re.split(pattern, text)
    return dict(zip(parts[1::2], parts[2::2]))


def check_bindings(components):
    """Check both directions, including fields removed from a declaration."""
    api = GEN / "script"
    manual = SRC / "runtime/function/script"
    lua = sections(read(api / "lua_bindings_components.generated.cpp"),
                   r'auto component_type = lua.new_usertype<\w+>\("(\w+)"')
    python = sections(read(api / "py_bindings_components.generated.cpp"), r'py::class_<(\w+)> cls')
    cs = sections(read(api / "NativeComponents.generated.cs"), r'public sealed class (\w+) : NativeComponent')
    native = sections(read(api / "script_glue.generated.cpp"), r'static void native_(\w+)_set\(')
    serializers = sections(read(GEN / "serializer/all_serializer.ipp"),
                           r'(\w+)& Serializer::read\(const Json& json_context, \w+& instance\)')
    lua_custom = sections(read(manual / "lua/lua_script_bindings_custom.h"),
                          r'struct LuaComponentBindingCustomizer<(\w+)>')
    py_source = read(manual / "python/py_bindings_custom.h")
    py_custom = sections(py_source,
                         r'void CustomizeComponentBinding\(py::class_<(\w+)>&')
    for lang, blocks in (("lua", lua), ("python", python), ("csharp", cs)):
        if not blocks:
            raise ValueError(f"Cannot find generated {lang} classes")
        for owner in blocks.keys() - components.keys():
            if owner.endswith("Component"):
                raise ValueError(f"{owner}: stale {lang} binding")
    for name, component in components.items():
        expected = {"lua": {}, "python": {}, "csharp": {}}
        reads = sections(serializers.get(name, ""), r'if \(json_context.contains\("(\w+)"\)\) \{')
        lua_properties = sections(lua.get(name, ""), r'component_type\["(\w+)"\] = sol::property\(')
        py_properties = sections(python.get(name, ""), r'\.def_property\("(\w+)",')
        for field in component["fields"]:
            key = field["name"]
            if key not in reads:
                raise ValueError(f"{name}.{key}: missing serializer")
            if "setter" in field or field.get("markDirty"):
                effect = field["setter"] + "(" if "setter" in field else "dirty = true;"
                body = reads[key].partition("\n        }")[0]
                if body.count("instance." + effect) != 1:
                    raise ValueError(f"{name}.{key}: expected one serializer call to {effect}")
                for lang, props, receiver in (("lua", lua_properties, "component->"),
                                              ("python", py_properties, "self.")):
                    if field["bindings"].get(lang) == "auto" and receiver + effect not in props.get(key, ""):
                        raise ValueError(f"{name}.{key}: missing {lang} write behavior")
                if "csharp" in field["bindings"] and "c->" + effect not in native.get(f"{name}_{key}", ""):
                    raise ValueError(f"{name}.{key}: missing C# write behavior")
            for lang, binding in field["bindings"].items():
                if lang == "csharp":
                    expected[lang][binding["name"]] = binding["type"]
                elif binding == "auto":
                    expected[lang][key] = True
                elif binding == "custom":
                    custom = (lua_custom if lang == "lua" else py_custom).get(name, "")
                    if lang == "python" and "BindJointTarget(cls)" in custom:
                        custom += py_source.partition("void BindJointTarget")[2].partition("\n    }")[0]
                    if f'"{key}"' not in custom or name not in (lua if lang == "lua" else python):
                        raise ValueError(f"{name}.{key}: missing custom {lang} adapter")
                else:
                    raise ValueError(f"{name}.{key}: invalid {lang} binding")
        actual = {
            "lua": dict.fromkeys(re.findall(r'component_type\["(\w+)"\] = sol::property', lua.get(name, "")), True),
            "python": dict.fromkeys(re.findall(r'\.def_(?:readwrite|property)\("(\w+)"', python.get(name, "")), True),
            "csharp": {n: t for t, n in re.findall(r'    public (\w+) (\w+)\n', cs.get(name, ""))},
        }
        for lang, entries in expected.items():
            if entries != actual[lang]:
                diff = sorted(entries.items() ^ actual[lang].items())
                raise ValueError(f"{name}: {lang} binding mismatch {diff}")


def check_reflection(components):
    directory = GEN / "reflection"
    active = re.findall(r'reflection[\\/]([^"]+)', read(directory / "all_reflection.h"))
    reflected = {}
    for header in active:
        for owner, body in re.findall(r'class Type(\w+Component)Operator \{(.*?)\n\};',
                                      read(directory / header), re.S):
            fields = {}
            for block in body.split("register2fieldmap(")[1:]:
                names = re.findall(r'const char\* \{ return "([^"]+)"', block)
                if len(names) < 3 or names[0] != owner:
                    raise ValueError(f"{owner}: unrecognized reflection record")
                attrs = dict(re.findall(r'out\.emplace_back\("(\w+)", "([^"]*)"\);', block))
                fields[names[1]] = (names[2], attrs, block)
            reflected[owner] = fields
    if components.keys() != reflected.keys():
        raise ValueError(f"Reflection mismatch: {sorted(components.keys() ^ reflected.keys())}")
    for owner, component in components.items():
        fields = reflected[owner]
        if list(fields) != [f["name"] for f in component["fields"]]:
            raise ValueError(f"{owner}: reflected fields differ")
        for field in component["fields"]:
            name = field["name"]
            cpp_type, attrs, block = fields[name]
            bindings = field["bindings"]
            cs = bindings.get("csharp", {})
            expected = {"CSharp": cs.get("name"), "CSharpType": cs.get("type"),
                        "Lua": bindings.get("lua"), "Python": bindings.get("python"),
                        "Setter": field.get("setter"), "MarkDirty": "true" if field.get("markDirty") else None}
            limits = [float(x) for x in attrs["Range"].split(",")] if "Range" in attrs else None
            if (field["type"] != cpp_type or limits != field.get("range") or
                    any(attrs.get(k) != v for k, v in expected.items()) or
                    any((flag in attrs) != field[key] for flag, key in (("ReadOnly", "readOnly"), ("Hidden", "hidden"))) or
                    any((flag in attrs) != (field.get("widget") == flag) for flag in ("LayerMask", "EntityReference"))):
                raise ValueError(f"{owner}.{name}: reflection attributes differ")
            if "setter" in field and f'->{field["setter"]}(' not in block:
                raise ValueError(f"{owner}.{name}: reflection bypasses setter")
            if field.get("markDirty") and "->dirty = true;" not in block:
                raise ValueError(f"{owner}.{name}: missing dirty flag")
            if field.get("widget") == "Array" and ("FieldType::Array;" not in block or
                                                   "bool { return true; }" not in block):
                raise ValueError(f"{owner}.{name}: missing array reflection")


def check_schema(components):
    registered = set(re.findall(r'registerComponent<(\w+)>', read(SRC / "runtime/core/meta/component_db.cpp")))
    if not components or registered != components.keys():
        raise ValueError(f"ComponentDB mismatch: {sorted(registered ^ components.keys())}")
    for owner, component in components.items():
        source = read(SRC / component["source"])
        body = sections(source, r'STRUCT\((\w+),')[owner]
        fields = component["fields"]
        if component["name"] != owner or len({f["name"] for f in fields}) != len(fields):
            raise ValueError(f"{owner}: invalid component or duplicate fields")
        # Check the repository's whitelist declarations for stale generated data.
        # Binding decisions and type conversions always come from the parser.
        if "WhiteListFields" in body.split("{", 1)[0]:
            declarations = re.findall(
                r'META\(([^;{}]*?)\)\s+([\w:<>, \t]+?)\s+(\w+)\s*(?=[;={])', body)
            enabled = [(attrs, t.replace(" ", "").replace("dodoe::", ""), n)
                       for attrs, t, n in declarations if re.search(r'\bEnable\b', attrs)]
            if [(t, n) for _, t, n in enabled] != [(f["type"], f["name"]) for f in fields]:
                raise ValueError(f"{owner}: stale schema, check field declarations")
            for (attrs, _, key), field in zip(enabled, fields):
                limits = re.search(r'\bRange\(([^)]*)\)', attrs)
                values = [float(x) for x in limits[1].split(",")] if limits else None
                tip = re.search(r'\bTooltip\("([^"]*)"\)', attrs)
                if (values != field.get("range") or (values is not None and
                        (len(values) != 2 or not values[0] <= values[1])) or
                        (tip[1] if tip else None) != field.get("tooltip")):
                    raise ValueError(f"{owner}.{key}: stale or invalid Range / Tooltip")
                flags = re.sub(r'"[^"]*"', "", attrs)
                for flag, attr in (("Hidden", "hidden"), ("ReadOnly", "readOnly")):
                    if bool(re.search(rf'\b{flag}\b', flags)) != field[attr]:
                        raise ValueError(f"{owner}.{key}: stale {flag}")
                for flag in ("EntityReference", "LayerMask"):
                    if (flag in flags) != (field.get("widget") == flag):
                        raise ValueError(f"{owner}.{key}: stale {flag}")
                for lang in ("Lua", "Python"):
                    if (lang + "Custom" in flags) != (field["bindings"].get(lang.lower()) == "custom"):
                        raise ValueError(f"{owner}.{key}: stale {lang} adapter")
                if ("NoScript" in flags or "ScriptBind" not in body.split("{", 1)[0]) and field["bindings"]:
                    raise ValueError(f"{owner}.{key}: unexpected script binding")
    check_reflection(components)
    check_bindings(components)


def render(components):
    count = sum(len(c["fields"]) for c in components.values())
    lines = [
        "# 原生组件字段速查", "",
        "[组件开发指南](../../guides/field-schema.md) · [JSON 目录](../../../engine/src/_generated/reflection/components.schema.json) · [运行时模块](README.md)", "",
        f"共 {len(components)} 个组件，{count} 个反射字段。由 `scripts/generate_component_docs.py` 生成，修改入口在组件声明。", "",
        "Lua 和 Python 使用第一列的字段名。**手写**表示值的转换由绑定代码负责。横线表示该语言没有登记此字段。C# 列给出属性名和类型。范围是 Inspector 的默认提示。", "",
    ]
    modes = {None: "—", "auto": "自动", "custom": "手写"}
    for owner, component in sorted(components.items()):
        lines.extend([f"## {owner}", "", f"[查看声明](../../../engine/src/{component['source']})", ""])
        if not component["fields"]:
            lines.extend(["此组件没有反射字段。", ""])
            continue
        lines.extend(["| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |",
                      "|---|---|---|---|---|---|"])
        for field in component["fields"]:
            bindings = field["bindings"]
            cs = bindings.get("csharp")
            notes = []
            if field["hidden"]:
                notes.append("隐藏")
            if field["readOnly"]:
                notes.append("只读")
            if "range" in field:
                notes.append(" ～ ".join(f"{value:g}" for value in field["range"]))
            if "widget" in field:
                notes.append(field["widget"])
            if "enum" in field:
                notes.append("、".join(f"`{e['name']}={e['value']}`" for e in field["enum"]))
            if "tooltip" in field:
                notes.append(field["tooltip"].replace("|", r"\|").replace("\n", " "))
            if "setter" in field:
                notes.append(f"`{field['setter']}()`")
            elif field.get("markDirty"):
                notes.append("写入后标脏")
            cells = [f"`{field['name']}`", f"`{field['type']}`", modes[bindings.get("lua")],
                     modes[bindings.get("python")], f"`{cs['name']}` ({cs['type']})" if cs else "—",
                     " · ".join(notes) or "—"]
            lines.append("| " + " | ".join(cells) + " |")
        lines.append("")
    return "\n".join(lines)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    task = parser.add_mutually_exclusive_group()
    task.add_argument("--check", action="store_true", help="Check bindings and Markdown without writing")
    task.add_argument("--component", help="Print one component as JSON without writing")
    args = parser.parse_args(argv)
    try:
        catalog = json.loads(read(CATALOG))
        if catalog["schemaVersion"] != 1:
            raise ValueError("Unsupported schema version")
        components = catalog["components"]
        check_schema(components)
        if args.component:
            print(json.dumps(components[args.component], ensure_ascii=False, indent=2))
            return 0
        content = render(components)
        if args.check:
            if not PAGE.exists() or read(PAGE) != content:
                raise ValueError("Stale Markdown. Run python scripts/generate_component_docs.py")
        else:
            PAGE.write_text(content, encoding="utf-8")
        print(f"{len(components)} components, {sum(len(c['fields']) for c in components.values())} fields checked")
        return 0
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(f"Component catalog: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
