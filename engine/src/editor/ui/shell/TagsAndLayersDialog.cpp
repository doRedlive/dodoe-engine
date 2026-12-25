// do@Redlive

#include "TagsAndLayersDialog.h"

#include "ui/common/EditorIcons.h"
#include "runtime/core/log/log_system.h"
#include "runtime/function/tag/tag_manager.h"
#include "ui/common/QtStringInterop.h"

#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QWidget>

namespace cakery {

    namespace {
        QString layerDisplayName(std::size_t index) {
            const dodoe::String& name = dodoe::TagManager::Self().getLayerName(index);
            return name.empty() ? QObject::tr("Layer %1").arg(static_cast<int>(index)) : ToQString(name);
        }

        QLabel* sectionLabel(const QString& text, QWidget* parent) {
            auto* label = new QLabel(text, parent);
            label->setObjectName(QStringLiteral("editorDialogSectionLabel"));
            return label;
        }
    }

    TagsAndLayersDialog::TagsAndLayersDialog(QWidget* parent)
        : EditorDialog(parent, 560)
    {
        auto& tag_manager = dodoe::TagManager::Self();
        buildHead(tr("Tags and Layers"),
                  tr("Manage scene tags and the named layers used by objects."));

        bodyLayout()->addWidget(sectionLabel(tr("Tags"), this));

        auto* tagsRow = new QWidget(this);
        auto* tagsLayout = new QHBoxLayout(tagsRow);
        tagsLayout->setContentsMargins(0, 0, 0, 0);
        tagsLayout->setSpacing(8);
        m_tagList = new QListWidget(tagsRow);
        m_tagList->setObjectName(QStringLiteral("editorDialogTagList"));
        m_tagList->setMinimumHeight(120);
        for (const dodoe::String& tag : tag_manager.getTags()) {
            m_tagList->addItem(ToQString(tag));
        }
        tagsLayout->addWidget(m_tagList, 1);

        auto* tagButtons = new QVBoxLayout();
        tagButtons->setSpacing(6);
        auto* addTagButton = new QPushButton(tagsRow);
        addTagButton->setObjectName(QStringLiteral("editorDialogIconButton"));
        addTagButton->setIcon(editorThemedIcon(QStringLiteral("plus.svg")));
        addTagButton->setIconSize(QSize(14, 14));
        addTagButton->setFixedSize(28, 28);
        addTagButton->setToolTip(tr("Add tag"));
        addTagButton->setCursor(Qt::PointingHandCursor);
        auto* removeTagButton = new QPushButton(tagsRow);
        removeTagButton->setObjectName(QStringLiteral("editorDialogIconButton"));
        removeTagButton->setIcon(editorThemedIcon(QStringLiteral("minus.svg")));
        removeTagButton->setIconSize(QSize(14, 14));
        removeTagButton->setFixedSize(28, 28);
        removeTagButton->setToolTip(tr("Remove selected tag"));
        removeTagButton->setCursor(Qt::PointingHandCursor);
        connect(addTagButton, &QPushButton::clicked, this, &TagsAndLayersDialog::addTag);
        connect(removeTagButton, &QPushButton::clicked, this, &TagsAndLayersDialog::removeSelectedTag);
        tagButtons->addWidget(addTagButton);
        tagButtons->addWidget(removeTagButton);
        tagButtons->addStretch(1);
        tagsLayout->addLayout(tagButtons);
        bodyLayout()->addWidget(tagsRow, 1);

        bodyLayout()->addWidget(sectionLabel(tr("Layers"), this));

        auto* scroll = new QScrollArea(this);
        scroll->setObjectName(QStringLiteral("pmDlgScroll"));
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scroll->setMinimumHeight(220);
        auto* container = new QWidget(scroll);
        container->setObjectName(QStringLiteral("pmDlgBody"));
        auto* form = new QFormLayout(container);
        form->setContentsMargins(0, 0, 0, 0);
        form->setHorizontalSpacing(12);
        form->setVerticalSpacing(8);

        m_nameEdits.resize(dodoe::TagManager::LayerCount);
        for (std::size_t i = 0; i < dodoe::TagManager::LayerCount; ++i) {
            auto* edit = new QLineEdit(layerDisplayName(i), container);
            edit->setPlaceholderText(tr("Layer %1").arg(static_cast<int>(i)));
            form->addRow(tr("Layer %1").arg(static_cast<int>(i)), edit);
            m_nameEdits[i] = edit;
        }

        scroll->setWidget(container);
        bodyLayout()->addWidget(scroll, 2);

        auto* footLayout = buildFoot();
        auto* cancel = new QPushButton(tr("Cancel"), this);
        cancel->setObjectName(QStringLiteral("editorDialogSecondaryButton"));
        auto* save = new QPushButton(tr("Save"), this);
        save->setObjectName(QStringLiteral("editorDialogPrimaryButton"));
        save->setDefault(true);
        save->setCursor(Qt::PointingHandCursor);
        footLayout->addWidget(cancel);
        footLayout->addWidget(save);
        connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
        connect(save, &QPushButton::clicked, this, [this]() { accept(); });
    }

    void TagsAndLayersDialog::addTag() {
        bool ok = false;
        const QString name = requestEditorText(this, tr("Add Tag"), tr("Tag name"),
            QString(), &ok).trimmed();
        if (!ok || name.isEmpty()) {
            return;
        }
        if (m_tagList->findItems(name, Qt::MatchExactly).isEmpty()) {
            m_tagList->addItem(name);
        }
    }

    void TagsAndLayersDialog::removeSelectedTag() {
        const auto selected = m_tagList->selectedItems();
        for (QListWidgetItem* item : selected) {
            delete m_tagList->takeItem(m_tagList->row(item));
        }
    }

    void TagsAndLayersDialog::accept() {
        auto& tag_manager = dodoe::TagManager::Self();

        for (std::size_t i = 0; i < dodoe::TagManager::LayerCount; ++i) {
            tag_manager.setLayerName(i, ToDodoeString(m_nameEdits[i]->text().trimmed()));
        }

        dodoe::DynamicArray<dodoe::String> tags{};
        for (int i = 0; i < m_tagList->count(); ++i) {
            tags.push_back(ToDodoeString(m_tagList->item(i)->text()));
        }
        tag_manager.setTags(std::move(tags));

        if (!tag_manager.save()) {
            DO_ERROR("TagsAndLayersDialog: failed to save project settings");
        }
        QDialog::accept();
    }

} // namespace cakery
