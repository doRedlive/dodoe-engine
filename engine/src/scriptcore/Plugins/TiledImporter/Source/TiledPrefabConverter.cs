namespace GreenCake.TiledImporter;

using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using System.Xml.Linq;
using GreenCake;
using GreenCake.Editor;

internal static class TiledPrefabConverter
{
    private const uint kHexRotationFlag = 0x10000000u;

    private static readonly JsonSerializerOptions s_readOptions = new()
    {
        ReadCommentHandling = JsonCommentHandling.Skip,
        AllowTrailingCommas = true
    };

    private static readonly JsonDocumentOptions s_documentOptions = new()
    {
        CommentHandling = JsonCommentHandling.Skip,
        AllowTrailingCommas = true
    };

    private static readonly JsonWriterOptions s_writerOptions = new()
    {
        Indented = true
    };

    private sealed class ResolvedTileset
    {
        public string Name { get; init; } = "Tileset";
        public uint FirstGid { get; init; }
        public uint TileWidth { get; init; }
        public uint TileHeight { get; init; }
        public uint Columns { get; set; }
        public uint TileCount { get; set; }
        public uint Margin { get; init; }
        public uint Spacing { get; init; }
        public string ImagePath { get; init; } = string.Empty;
        public string TsxPath { get; init; } = string.Empty;
        public Dictionary<uint, Dictionary<string, string>> TileProperties { get; } = new();
    }

    private sealed record PrefabComponent(string TypeName, string Json);

    private sealed record PrefabEntity(ulong Uuid, string Name, List<PrefabComponent> Components);

    public static string Convert(string mapPath, string? prefabPath, string assetDirectory)
    {
        string mapFullPath = ResolveInputPath(mapPath, assetDirectory);
        if (!File.Exists(mapFullPath))
            throw new FileNotFoundException($"Map file not found: {mapFullPath}", mapFullPath);

        string mapDirectory = Path.GetDirectoryName(mapFullPath) ?? ".";
        string mapName = Path.GetFileNameWithoutExtension(mapFullPath);
        if (string.IsNullOrEmpty(mapName))
            mapName = "Tilemap";

        TiledMapData? map;
        try
        {
            map = JsonSerializer.Deserialize<TiledMapData>(File.ReadAllText(mapFullPath), s_readOptions);
        }
        catch (JsonException ex)
        {
            throw new InvalidOperationException($"Invalid Tiled map JSON: {ex.Message}", ex);
        }
        if (map == null)
            throw new InvalidOperationException("Failed to deserialize Tiled map JSON.");
        if (map.Infinite)
            throw new InvalidOperationException("Infinite maps are not supported.");
        if (map.Width <= 0 || map.Height <= 0 || map.TileWidth <= 0 || map.TileHeight <= 0)
            throw new InvalidOperationException("Map has invalid dimensions.");

        var tilesetIds = new List<ulong>();
        foreach (TiledTilesetEntry entry in map.Tilesets)
        {
            ResolvedTileset? tileset = ResolveTileset(entry, map, mapDirectory, mapName, assetDirectory);
            if (tileset == null)
                continue;
            tilesetIds.Add(EnsureTilesetAsset(tileset));
        }

        var tileLayers = new List<TiledLayerData>();
        CollectTileLayers(map.Layers, tileLayers);

        string outputPath = ResolveOutputPath(prefabPath, mapFullPath, assetDirectory);
        int entityCount = WritePrefab(outputPath, mapName, map, tilesetIds, tileLayers);

        if (EditorApplication.IsAvailable)
            EditorApplication.Execute("asset.refresh");

        Debug.Log($"[TiledImporter] Converted '{mapPath}' -> '{FormatOutputPath(outputPath, assetDirectory)}': " +
                  $"{map.Width}x{map.Height}, {tilesetIds.Count} tileset(s), {tileLayers.Count} layer(s), {entityCount} entit(ies).");
        return outputPath;
    }

    internal static string ResolveAssetDirectory(string projectDirectory)
    {
        string assetDirectory = "Assets";
        if (!string.IsNullOrWhiteSpace(projectDirectory) && Directory.Exists(projectDirectory))
        {
            try
            {
                string? projectFile = Directory.EnumerateFiles(projectDirectory, "*.doproj", SearchOption.TopDirectoryOnly).FirstOrDefault();
                if (projectFile != null)
                {
                    using JsonDocument document = JsonDocument.Parse(File.ReadAllText(projectFile), s_documentOptions);
                    if (document.RootElement.ValueKind == JsonValueKind.Object &&
                        document.RootElement.TryGetProperty("Project", out JsonElement project) &&
                        project.ValueKind == JsonValueKind.Object &&
                        project.TryGetProperty("AssetDirectory", out JsonElement directory) &&
                        directory.ValueKind == JsonValueKind.String &&
                        !string.IsNullOrWhiteSpace(directory.GetString()))
                    {
                        assetDirectory = directory.GetString()!;
                    }
                }
            }
            catch (Exception ex)
            {
                Debug.LogWarning($"[TiledImporter] Failed to read project settings: {ex.Message}");
            }
        }
        if (string.IsNullOrWhiteSpace(projectDirectory))
            return string.Empty;
        return Path.GetFullPath(Path.IsPathRooted(assetDirectory) ? assetDirectory : Path.Combine(projectDirectory, assetDirectory));
    }

    private static string ResolveInputPath(string path, string assetDirectory)
    {
        if (Path.IsPathRooted(path))
            return Path.GetFullPath(path);
        if (!string.IsNullOrEmpty(assetDirectory))
        {
            string combined = Path.GetFullPath(Path.Combine(assetDirectory, path));
            if (File.Exists(combined))
                return combined;
        }
        return Path.GetFullPath(path);
    }

    private static string ResolveOutputPath(string? prefabPath, string mapFullPath, string assetDirectory)
    {
        string target;
        if (string.IsNullOrWhiteSpace(prefabPath))
        {
            target = Path.Combine("Prefabs", Path.GetFileNameWithoutExtension(mapFullPath) + ".prefab");
        }
        else
        {
            target = prefabPath!;
            if (!target.EndsWith(".prefab", StringComparison.OrdinalIgnoreCase))
                target += ".prefab";
        }
        if (Path.IsPathRooted(target))
            return Path.GetFullPath(target);
        string baseDirectory = string.IsNullOrEmpty(assetDirectory) ? Directory.GetCurrentDirectory() : assetDirectory;
        return Path.GetFullPath(Path.Combine(baseDirectory, target));
    }

    private static string FormatOutputPath(string outputPath, string assetDirectory)
    {
        if (!string.IsNullOrEmpty(assetDirectory))
        {
            string relative = Path.GetRelativePath(assetDirectory, outputPath);
            if (!IsOutside(relative))
                return relative.Replace('\\', '/');
        }
        return outputPath;
    }

    private static bool IsOutside(string relativePath)
    {
        return relativePath == ".." ||
               relativePath.StartsWith(".." + Path.DirectorySeparatorChar, StringComparison.Ordinal) ||
               relativePath.StartsWith("../", StringComparison.Ordinal);
    }

    private static ResolvedTileset? ResolveTileset(TiledTilesetEntry entry, TiledMapData map,
                                                   string mapDirectory, string mapName, string assetDirectory)
    {
        TiledTilesetEntry tileset = entry;
        string baseDirectory = mapDirectory;

        if (!entry.IsEmbedded)
        {
            string sourcePath = Path.GetFullPath(Path.Combine(mapDirectory, entry.Source!));
            if (!File.Exists(sourcePath))
            {
                Debug.LogWarning($"[TiledImporter] Tileset source not found: {sourcePath}");
                return null;
            }
            TiledTilesetEntry? loaded = LoadExternalTileset(sourcePath);
            if (loaded == null)
            {
                Debug.LogWarning($"[TiledImporter] Unsupported or invalid tileset: {sourcePath}");
                return null;
            }
            loaded.FirstGid = entry.FirstGid;
            tileset = loaded;
            baseDirectory = Path.GetDirectoryName(sourcePath) ?? mapDirectory;
        }

        if (string.IsNullOrEmpty(tileset.Image))
        {
            Debug.LogWarning($"[TiledImporter] Tileset '{tileset.Name ?? entry.Source ?? "?"}' has no atlas image; skipped.");
            return null;
        }

        int tileWidth = tileset.TileWidth ?? map.TileWidth;
        int tileHeight = tileset.TileHeight ?? map.TileHeight;
        int margin = Math.Max(tileset.Margin ?? 0, 0);
        int spacing = Math.Max(tileset.Spacing ?? 0, 0);
        if (tileWidth <= 0 || tileHeight <= 0)
            return null;

        string imageAbsolute = Path.GetFullPath(Path.Combine(baseDirectory, tileset.Image));
        string imageStem = Path.GetFileNameWithoutExtension(imageAbsolute);
        if (string.IsNullOrEmpty(imageStem))
            imageStem = tileset.Name ?? "tileset";
        string tsxPath = Path.Combine(mapDirectory, $"{mapName}_{imageStem}.tsx");

        string imagePath = ResolveImagePath(imageAbsolute, assetDirectory);
        TryReadExistingTileset(tsxPath, assetDirectory, out string? existingImagePath,
                               out uint existingColumns, out uint existingTileCount);
        if (string.IsNullOrEmpty(imagePath) && !string.IsNullOrEmpty(existingImagePath))
            imagePath = existingImagePath!;
        if (string.IsNullOrEmpty(imagePath))
        {
            Debug.LogWarning($"[TiledImporter] Tileset image not found in asset directory: '{tileset.Image}'.");
            return null;
        }

        int imageWidth = tileset.ImageWidth ?? 0;
        int imageHeight = tileset.ImageHeight ?? 0;
        if ((imageWidth <= 0 || imageHeight <= 0) && File.Exists(imageAbsolute))
            (imageWidth, imageHeight) = TryReadImageSize(imageAbsolute);

        int columns = tileset.Columns ?? 0;
        int tileCount = tileset.TileCount ?? 0;
        if (columns <= 0 && imageWidth > 0)
            columns = Math.Max(0, (imageWidth - margin * 2 + spacing) / (tileWidth + spacing));
        if (tileCount <= 0 && columns > 0 && imageHeight > 0)
        {
            int rows = Math.Max(0, (imageHeight - margin * 2 + spacing) / (tileHeight + spacing));
            tileCount = columns * rows;
        }
        if (columns <= 0 && existingColumns > 0)
            columns = (int)existingColumns;
        if (tileCount <= 0 && existingTileCount > 0)
            tileCount = (int)existingTileCount;
        if (columns <= 0 || tileCount <= 0)
        {
            Debug.LogWarning($"[TiledImporter] Tileset '{tileset.Name ?? imageStem}' has no usable columns/tilecount; skipped.");
            return null;
        }

        var resolved = new ResolvedTileset
        {
            Name = string.IsNullOrEmpty(tileset.Name) ? imageStem : tileset.Name!,
            FirstGid = (uint)Math.Max(entry.FirstGid, 1),
            TileWidth = (uint)tileWidth,
            TileHeight = (uint)tileHeight,
            Columns = (uint)columns,
            TileCount = (uint)tileCount,
            Margin = (uint)margin,
            Spacing = (uint)spacing,
            ImagePath = imagePath,
            TsxPath = tsxPath
        };
        foreach (var pair in CollectTileProperties(tileset))
            resolved.TileProperties[pair.Key] = pair.Value;
        return resolved;
    }

    private static string ResolveImagePath(string imageAbsolute, string assetDirectory)
    {
        if (string.IsNullOrEmpty(assetDirectory) || !File.Exists(imageAbsolute))
            return string.Empty;
        string relative = Path.GetRelativePath(assetDirectory, imageAbsolute);
        if (Path.IsPathRooted(relative) || IsOutside(relative))
            return string.Empty;
        return relative.Replace('\\', '/');
    }

    private static void TryReadExistingTileset(string tsxPath, string assetDirectory,
                                               out string? imagePath, out uint columns, out uint tileCount)
    {
        imagePath = null;
        columns = 0;
        tileCount = 0;
        try
        {
            if (!File.Exists(tsxPath))
                return;
            using JsonDocument document = JsonDocument.Parse(File.ReadAllText(tsxPath), s_documentOptions);
            JsonElement root = document.RootElement;
            if (root.ValueKind != JsonValueKind.Object)
                return;
            if (root.TryGetProperty("ImagePath", out JsonElement image) && image.ValueKind == JsonValueKind.String)
            {
                string? value = image.GetString();
                if (!string.IsNullOrWhiteSpace(value))
                {
                    string full = Path.IsPathRooted(value!) ? value! : Path.Combine(assetDirectory, value!);
                    if (File.Exists(full))
                        imagePath = value!.Replace('\\', '/');
                }
            }
            if (root.TryGetProperty("Columns", out JsonElement columnElement) &&
                columnElement.TryGetUInt32(out uint columnCount))
                columns = columnCount;
            if (root.TryGetProperty("TileCount", out JsonElement countElement) &&
                countElement.TryGetUInt32(out uint totalCount))
                tileCount = totalCount;
        }
        catch
        {
            // Existing generated file is optional; ignore malformed leftovers.
        }
    }

    private static Dictionary<uint, Dictionary<string, string>> CollectTileProperties(TiledTilesetEntry tileset)
    {
        var result = new Dictionary<uint, Dictionary<string, string>>();
        if (tileset.EngineTileProperties != null)
        {
            foreach (var (key, properties) in tileset.EngineTileProperties)
            {
                if (uint.TryParse(key, NumberStyles.Integer, CultureInfo.InvariantCulture, out uint localId) &&
                    properties.Count > 0)
                    result[localId] = new Dictionary<string, string>(properties);
            }
        }
        if (tileset.Tiles != null)
        {
            foreach (TiledTileData tile in tileset.Tiles)
            {
                if (tile.Properties == null || tile.Properties.Count == 0)
                    continue;
                var properties = new Dictionary<string, string>();
                foreach (TiledProperty property in tile.Properties)
                {
                    if (string.IsNullOrEmpty(property.Name))
                        continue;
                    string? value = PropertyValueToString(property.Value);
                    if (value != null)
                        properties[property.Name] = value;
                }
                if (properties.Count > 0)
                    result[(uint)tile.Id] = properties;
            }
        }
        return result;
    }

    private static string? PropertyValueToString(JsonElement value)
    {
        switch (value.ValueKind)
        {
            case JsonValueKind.String:
                return value.GetString();
            case JsonValueKind.True:
                return "true";
            case JsonValueKind.False:
                return "false";
            case JsonValueKind.Number:
                if (value.TryGetInt64(out long integer))
                    return integer.ToString(CultureInfo.InvariantCulture);
                if (value.TryGetDouble(out double number))
                    return number.ToString(CultureInfo.InvariantCulture);
                return null;
            default:
                return null;
        }
    }

    private static TiledTilesetEntry? LoadExternalTileset(string path)
    {
        string text = File.ReadAllText(path);
        string trimmed = text.TrimStart('\uFEFF', ' ', '\t', '\r', '\n');
        if (trimmed.StartsWith("<", StringComparison.Ordinal))
            return ParseXmlTileset(trimmed);
        try
        {
            return JsonSerializer.Deserialize<TiledTilesetEntry>(trimmed, s_readOptions);
        }
        catch (JsonException ex)
        {
            Debug.LogWarning($"[TiledImporter] Invalid tileset '{path}': {ex.Message}");
            return null;
        }
    }

    private static TiledTilesetEntry? ParseXmlTileset(string xml)
    {
        try
        {
            XDocument document = XDocument.Parse(xml);
            XElement? root = document.Root;
            if (root == null || root.Name.LocalName != "tileset")
                return null;

            var entry = new TiledTilesetEntry
            {
                Name = (string?)root.Attribute("name"),
                TileWidth = ParseNullableInt((string?)root.Attribute("tilewidth")),
                TileHeight = ParseNullableInt((string?)root.Attribute("tileheight")),
                Columns = ParseNullableInt((string?)root.Attribute("columns")),
                TileCount = ParseNullableInt((string?)root.Attribute("tilecount")),
                Margin = ParseNullableInt((string?)root.Attribute("margin")) ?? 0,
                Spacing = ParseNullableInt((string?)root.Attribute("spacing")) ?? 0
            };

            XElement? image = root.Elements().FirstOrDefault(element => element.Name.LocalName == "image");
            if (image != null)
            {
                entry.Image = (string?)image.Attribute("source");
                entry.ImageWidth = ParseNullableInt((string?)image.Attribute("width"));
                entry.ImageHeight = ParseNullableInt((string?)image.Attribute("height"));
            }

            var tiles = new List<TiledTileData>();
            foreach (XElement tileElement in root.Elements().Where(element => element.Name.LocalName == "tile"))
            {
                int? id = ParseNullableInt((string?)tileElement.Attribute("id"));
                if (id == null)
                    continue;
                var properties = new List<TiledProperty>();
                XElement? propertiesElement = tileElement.Elements().FirstOrDefault(element => element.Name.LocalName == "properties");
                if (propertiesElement != null)
                {
                    foreach (XElement propertyElement in propertiesElement.Elements().Where(element => element.Name.LocalName == "property"))
                    {
                        string? name = (string?)propertyElement.Attribute("name");
                        if (string.IsNullOrEmpty(name))
                            continue;
                        string? value = (string?)propertyElement.Attribute("value") ?? propertyElement.Value.Trim();
                        properties.Add(new TiledProperty
                        {
                            Name = name!,
                            Type = (string?)propertyElement.Attribute("type"),
                            Value = JsonSerializer.SerializeToElement(value)
                        });
                    }
                }
                if (properties.Count > 0)
                    tiles.Add(new TiledTileData { Id = id.Value, Properties = properties });
            }
            if (tiles.Count > 0)
                entry.Tiles = tiles;
            return entry;
        }
        catch (Exception ex)
        {
            Debug.LogWarning($"[TiledImporter] Invalid XML tileset: {ex.Message}");
            return null;
        }
    }

    private static int? ParseNullableInt(string? text)
    {
        if (string.IsNullOrWhiteSpace(text))
            return null;
        return int.TryParse(text, NumberStyles.Integer, CultureInfo.InvariantCulture, out int value) ? value : null;
    }

    private static (int width, int height) TryReadImageSize(string path)
    {
        try
        {
            using FileStream stream = File.OpenRead(path);
            Span<byte> header = stackalloc byte[24];
            int read = stream.Read(header);
            if (read >= 24 && header[0] == 0x89 && header[1] == 0x50 && header[2] == 0x4E && header[3] == 0x47)
            {
                int width = (header[16] << 24) | (header[17] << 16) | (header[18] << 8) | header[19];
                int height = (header[20] << 24) | (header[21] << 16) | (header[22] << 8) | header[23];
                return (width, height);
            }
            if (read >= 26 && header[0] == 'B' && header[1] == 'M')
            {
                int width = BitConverter.ToInt32(header.Slice(18, 4));
                int height = Math.Abs(BitConverter.ToInt32(header.Slice(22, 4)));
                return (width, height);
            }
        }
        catch
        {
            // Image size is only a fallback for tilesets missing width/height metadata.
        }
        return (0, 0);
    }

    private static ulong EnsureTilesetAsset(ResolvedTileset tileset)
    {
        string metaPath = tileset.TsxPath + ".meta";
        ulong assetId = ReadMetaGuid(metaPath);
        if (assetId == 0)
        {
            assetId = NewUuid();
            WriteTilesetMeta(metaPath, assetId);
        }
        WriteEngineTileset(tileset.TsxPath, tileset);
        return assetId;
    }

    private static ulong ReadMetaGuid(string metaPath)
    {
        try
        {
            if (!File.Exists(metaPath))
                return 0;
            using JsonDocument document = JsonDocument.Parse(File.ReadAllText(metaPath), s_documentOptions);
            if (document.RootElement.ValueKind == JsonValueKind.Object &&
                document.RootElement.TryGetProperty("guid", out JsonElement guid) &&
                guid.ValueKind == JsonValueKind.Number &&
                guid.TryGetUInt64(out ulong value) && value != 0)
                return value;
        }
        catch
        {
            // Malformed meta is replaced with a freshly generated guid.
        }
        return 0;
    }

    private static void WriteTilesetMeta(string metaPath, ulong guid)
    {
        using var stream = new MemoryStream();
        using (var writer = new Utf8JsonWriter(stream, s_writerOptions))
        {
            writer.WriteStartObject();
            writer.WriteNumber("guid", guid);
            writer.WriteString("importer", "TilesetImporter");
            writer.WriteStartObject("settings");
            writer.WriteEndObject();
            writer.WriteEndObject();
        }
        File.WriteAllBytes(metaPath, stream.ToArray());
    }

    private static void WriteEngineTileset(string path, ResolvedTileset tileset)
    {
        using var stream = new MemoryStream();
        using (var writer = new Utf8JsonWriter(stream, s_writerOptions))
        {
            writer.WriteStartObject();
            writer.WriteString("Name", tileset.Name);
            writer.WriteNumber("FirstGid", tileset.FirstGid);
            writer.WriteNumber("TileWidth", tileset.TileWidth);
            writer.WriteNumber("TileHeight", tileset.TileHeight);
            writer.WriteNumber("Columns", tileset.Columns);
            writer.WriteNumber("TileCount", tileset.TileCount);
            writer.WriteNumber("Margin", tileset.Margin);
            writer.WriteNumber("Spacing", tileset.Spacing);
            writer.WriteString("ImagePath", tileset.ImagePath);
            writer.WriteNumber("TextureId", 0);
            if (tileset.TileProperties.Count > 0)
            {
                writer.WriteStartObject("TileProperties");
                foreach (var (localId, properties) in tileset.TileProperties.OrderBy(pair => pair.Key))
                {
                    writer.WriteStartObject(localId.ToString(CultureInfo.InvariantCulture));
                    foreach (var (key, value) in properties.OrderBy(pair => pair.Key, StringComparer.Ordinal))
                        writer.WriteString(key, value);
                    writer.WriteEndObject();
                }
                writer.WriteEndObject();
            }
            writer.WriteEndObject();
        }
        File.WriteAllBytes(path, stream.ToArray());
    }

    private static ulong NewUuid()
    {
        Span<byte> bytes = stackalloc byte[8];
        while (true)
        {
            RandomNumberGenerator.Fill(bytes);
            ulong value = BitConverter.ToUInt64(bytes);
            if (value != 0)
                return value;
        }
    }

    private static void CollectTileLayers(IEnumerable<TiledLayerData> layers, List<TiledLayerData> output)
    {
        foreach (TiledLayerData layer in layers)
        {
            if (layer.Type == "tilelayer")
            {
                output.Add(layer);
            }
            else if (layer.Type == "group" && layer.Layers != null)
            {
                CollectTileLayers(layer.Layers, output);
            }
        }
    }

    private static int WritePrefab(string outputPath, string mapName, TiledMapData map,
                                   List<ulong> tilesetIds, List<TiledLayerData> tileLayers)
    {
        ulong rootUuid = NewUuid();
        var entities = new List<PrefabEntity>();
        var rootComponents = new List<PrefabComponent>
        {
            Component("IDComponent", new { id = rootUuid, name = mapName }),
            Component("TagComponent", new { tag = "default" }),
            TransformComponent(),
            Component("ActiveComponent", new { active_self = true }),
            Component("HierarchyComponent", new { child_count = tileLayers.Count, parent_uuid = 0UL }),
            Component("TilemapComponent", new
            {
                map_width = (uint)map.Width,
                map_height = (uint)map.Height,
                tile_width = (uint)map.TileWidth,
                tile_height = (uint)map.TileHeight,
                pixels_per_unit = 1.0f,
                tilesets = tilesetIds.Select(id => new { asset_id = id, sub_object_id = 0 }).ToArray()
            })
        };
        entities.Add(new PrefabEntity(rootUuid, mapName, rootComponents));

        for (int layerIndex = 0; layerIndex < tileLayers.Count; ++layerIndex)
        {
            TiledLayerData layer = tileLayers[layerIndex];
            int width = layer.Width > 0 ? layer.Width : map.Width;
            int height = layer.Height > 0 ? layer.Height : map.Height;
            uint[] tiles = DecodeLayerTiles(layer, width, height);
            ulong layerUuid = NewUuid();
            string layerName = string.IsNullOrEmpty(layer.Name) ? $"Layer {layerIndex}" : layer.Name;
            int offsetX = (int)MathF.Round(layer.OffsetX);
            int offsetY = -(int)MathF.Round(layer.OffsetY);
            var components = new List<PrefabComponent>
            {
                Component("IDComponent", new { id = layerUuid, name = layerName }),
                Component("TagComponent", new { tag = "default" }),
                TransformComponent(),
                Component("ActiveComponent", new { active_self = true }),
                Component("HierarchyComponent", new { child_count = 0, parent_uuid = rootUuid }),
                Component("TileLayerComponent", new
                {
                    layer_name = layerName,
                    layer_width = (uint)width,
                    layer_height = (uint)height,
                    tiles,
                    visible = layer.Visible,
                    opacity = layer.Opacity,
                    offset_x = offsetX,
                    offset_y = offsetY,
                    sorting_layer = -1,
                    order_in_layer = 0
                })
            };
            entities.Add(new PrefabEntity(layerUuid, layerName, components));
        }

        string? directory = Path.GetDirectoryName(outputPath);
        if (!string.IsNullOrEmpty(directory))
            Directory.CreateDirectory(directory);

        using var stream = new MemoryStream();
        using (var writer = new Utf8JsonWriter(stream, s_writerOptions))
        {
            writer.WriteStartObject();
            writer.WriteString("m_name", mapName);
            writer.WriteStartArray("m_entities");
            foreach (PrefabEntity entity in entities)
                WriteEntity(writer, entity);
            writer.WriteEndArray();
            writer.WriteEndObject();
        }
        File.WriteAllBytes(outputPath, stream.ToArray());
        return entities.Count;
    }

    private static PrefabComponent TransformComponent() => Component("TransformComponent", new
    {
        position = new[] { 0.0, 0.0, 0.0 },
        rotation = new[] { 0.0, 0.0, 0.0 },
        scale = new[] { 1.0, 1.0, 1.0 }
    });

    private static PrefabComponent Component<T>(string typeName, T value)
        => new(typeName, JsonSerializer.Serialize(value));

    private static void WriteEntity(Utf8JsonWriter writer, PrefabEntity entity)
    {
        writer.WriteStartObject();
        writer.WriteNumber("m_uuid", entity.Uuid);
        writer.WriteString("m_name", entity.Name);
        writer.WriteStartArray("m_native_components");
        foreach (PrefabComponent component in entity.Components)
        {
            writer.WriteStartObject();
            writer.WriteString("m_type_name", component.TypeName);
            writer.WriteString("m_component", component.Json);
            writer.WriteEndObject();
        }
        writer.WriteEndArray();
        writer.WriteStartArray("m_managed_components");
        writer.WriteEndArray();
        writer.WriteEndObject();
    }

    private static uint[] DecodeLayerTiles(TiledLayerData layer, int width, int height)
    {
        int expected = checked(width * height);
        uint[] source = ReadGids(layer, expected);
        var result = new uint[expected];
        for (int y = 0; y < height; ++y)
        {
            int sourceRow = height - 1 - y;
            for (int x = 0; x < width; ++x)
            {
                long sourceIndex = (long)sourceRow * width + x;
                uint gid = sourceIndex >= 0 && sourceIndex < source.Length ? source[sourceIndex] : 0;
                result[y * width + x] = gid & ~kHexRotationFlag;
            }
        }
        return result;
    }

    private static uint[] ReadGids(TiledLayerData layer, int expected)
    {
        JsonElement data = layer.Data;
        if (data.ValueKind == JsonValueKind.Array)
        {
            var tiles = new uint[data.GetArrayLength()];
            int index = 0;
            foreach (JsonElement item in data.EnumerateArray())
                tiles[index++] = ReadGidNumber(item);
            return tiles;
        }
        if (data.ValueKind == JsonValueKind.String)
        {
            string text = data.GetString() ?? string.Empty;
            string encoding = (layer.Encoding ?? string.Empty).Trim().ToLowerInvariant();
            if (encoding == "base64")
            {
                byte[] raw = Decompress(Convert.FromBase64String(text), layer.Compression);
                int count = raw.Length / 4;
                var tiles = new uint[count];
                for (int i = 0; i < count; ++i)
                {
                    int offset = i * 4;
                    tiles[i] = (uint)(raw[offset] | (raw[offset + 1] << 8) |
                                      (raw[offset + 2] << 16) | (raw[offset + 3] << 24));
                }
                return tiles;
            }
            if (encoding == "csv" || text.IndexOf(',') >= 0)
            {
                string[] parts = text.Split(',', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries);
                var tiles = new uint[parts.Length];
                for (int i = 0; i < parts.Length; ++i)
                {
                    tiles[i] = uint.TryParse(parts[i], NumberStyles.Integer, CultureInfo.InvariantCulture, out uint gid)
                        ? gid : 0;
                }
                return tiles;
            }
        }
        return new uint[expected];
    }

    private static uint ReadGidNumber(JsonElement item)
    {
        if (item.ValueKind == JsonValueKind.Number)
        {
            if (item.TryGetUInt32(out uint gid))
                return gid;
            if (item.TryGetInt64(out long signed))
                return unchecked((uint)signed);
        }
        return 0;
    }

    private static byte[] Decompress(byte[] data, string? compression)
    {
        string mode = (compression ?? string.Empty).Trim().ToLowerInvariant();
        if (mode.Length == 0)
            return data;
        using var input = new MemoryStream(data);
        using Stream? decompressor = mode switch
        {
            "zlib" => new ZLibStream(input, CompressionMode.Decompress),
            "gzip" => new GZipStream(input, CompressionMode.Decompress),
            _ => null
        };
        if (decompressor == null)
            throw new NotSupportedException($"Unsupported Tiled layer compression: {compression}");
        using var output = new MemoryStream();
        decompressor.CopyTo(output);
        return output.ToArray();
    }
}
