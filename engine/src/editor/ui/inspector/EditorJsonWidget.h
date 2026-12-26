// do@Redlive
#pragma once
#include "dopch.h"

#include <QImage>
#include <QWidget>

#include "core/bridge/EditorTypes.h"


#include <functional>
#include <memory>
#include <string>
#include <vector>

class QFormLayout;

namespace cakery {

class EditorJsonWidget : public QWidget {
    Q_OBJECT
public:
    explicit EditorJsonWidget(const Json& value, QWidget* parent = nullptr,
                              DynamicArray<String> mixedFields = {},
                              std::shared_ptr<const DynamicArray<EditorEntityRef>> entities = {},
                              std::function<QImage(const QString&, int)> thumbnailProvider = {});
    EditorJsonWidget(const Json& value,
                     DynamicArray<InspectorFieldMetadata> fields,
                     std::shared_ptr<const DynamicArray<AssetBrowserEntry>> assets,
                     QWidget* parent = nullptr,
                     DynamicArray<String> mixedFields = {},
                     std::shared_ptr<const DynamicArray<EditorEntityRef>> entities = {},
                     std::function<QImage(const QString&, int)> thumbnailProvider = {});

    void setValue(const Json& value);
    const Json& value() const { return m_value; }
    void clearMixedField(const QString& path);
    void beginInteractiveEdit();
    void endInteractiveEdit();
    ~EditorJsonWidget() override;

signals:
    void valueChanged();
    void fieldChanged(const QString& path);
    void interactiveEditStarted();
    void interactiveEditFinished();

private:
    void rebuild();
    bool needsRebuild(const Json& oldValue, const Json& newValue, const String& path) const;
    void registerRefresher(const String& path, std::function<void(const Json&)> refresher);
    void refreshChangedValues(const Json& value);
    void buildField(QFormLayout* form, const String& key, const String& path,
                    const Json& value, const InspectorFieldMetadata* metadata = nullptr);
    const InspectorFieldMetadata* metadataForPath(const String& path) const;
    bool isMixedField(const String& path) const { return m_mixedFields.contains(path); }
    QWidget* buildVectorField(const String& path, const Json& value);
    QWidget* buildColorField(const String& path, const Json& value);
    QWidget* buildBoolField(const String& path, const Json& value);
    QWidget* buildLayerField(const String& key, const String& path,
                             const Json& value);
    QWidget* buildAssetReferenceField(const String& path, const Json& value,
                                      const InspectorFieldMetadata& metadata);
    QWidget* buildArrayField(const String& path, const Json& value,
                             const InspectorFieldMetadata* metadata);
    QWidget* buildEntityReferenceField(const String& path, const Json& value);
    Json& valueAt(const String& path);
    const DynamicArray<AssetBrowserEntry>& assets() const;
    const DynamicArray<EditorEntityRef>& entities() const;

    Json m_value;
    bool m_interactiveEdit = false;
    DynamicArray<InspectorFieldMetadata> m_fields;
    std::shared_ptr<const DynamicArray<AssetBrowserEntry>> m_assets;
    std::shared_ptr<const DynamicArray<EditorEntityRef>> m_entities;
    std::function<QImage(const QString&, int)> m_thumbnailProvider;
    UnorderedSet<String> m_mixedFields;
    UnorderedMap<String, std::function<void(const Json&)>> m_valueRefreshers;
};

} // namespace cakery
