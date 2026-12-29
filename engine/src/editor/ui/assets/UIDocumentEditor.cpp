// do@Redlive
#include "UIDocumentEditor.h"
#include "presentation/assets/UIDocumentViewModel.h"
#include "runtime/function/ui/ui_layout_loader.h"
#include "ui/common/QtStringInterop.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSpinBox>
#include <QSplitter>
#include <QSignalBlocker>
#include <QTreeWidgetItemIterator>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace cakery {
namespace {
using Path = Json::json_pointer;

QString textOf(const Json& obj, const char* key) {
    return obj.contains(key) && obj[key].is_string() ? ToQString(obj[key].get<String>()) : QString{};
}

Json readProperty(const Json& node, const char* key, Json fallback) {
    const auto alias = QString::fromLatin1(key).replace(QRegularExpression("([A-Z])"), "_\\1").toLower().toStdString();
    if (node.contains("props")) {
        const auto& props = node["props"];
        if (props.contains(key)) return props[key];
        if (props.contains(alias)) return props[alias];
    }
    if (node.contains(key)) return node[key];
    return node.contains(alias) ? node[alias] : fallback;
}

QColor background(const Json& node) {
    const auto rgba = readProperty(node, "backgroundColor", Json::array());
    if (!rgba.is_array() || rgba.size() != 4 ||
        !std::all_of(rgba.begin(), rgba.end(), [](const Json& v) { return v.is_number(); })) return Qt::transparent;
    return QColor::fromRgbF(rgba[0].get<float>(), rgba[1].get<float>(), rgba[2].get<float>(), rgba[3].get<float>());
}

QString assetRef(const Json& ref) {
    return ref.is_string() ? ToQString(ref.get<String>()) : textOf(ref, "asset");
}

QStringList controllerMethods(QString module, const QString& assets) {
    module.replace('.', '/');
    QFile source(assets + "/Scripts/" + module + ".lua");
    if (!source.open(QIODevice::ReadOnly)) return {};
    static const QRegularExpression pattern(QStringLiteral(R"(\bfunction\s+[\w.]+:([A-Za-z_]\w*)\s*\()"));
    const auto code = QString::fromUtf8(source.readAll());
    auto matches = pattern.globalMatch(code);
    QStringList names;
    while (matches.hasNext()) names << matches.next().captured(1);
    names.removeDuplicates();
    for (const auto* lifecycle : {"onOpen", "onUpdate", "onClose"}) names.removeAll(QString::fromLatin1(lifecycle));
    return names;
}
}

// Use the engine's own layout rules. Only the preview painter touches Qt images.
// The editor thread must not issue game-thread texture requests.
class DocumentCanvas final : public QWidget {
    struct Item {
        std::string path;
        QRectF rect;
        QColor color;
        QString text;
        QPixmap image;
        int fontSize;
        bool hidden;
    };
    std::vector<Item> items;
    QSizeF logical;
    QTransform transform;
    QPointF pressed;
    QPointF start;
    bool dragging{};

public:
    std::string selected;
    std::function<void(const std::string&)> choose;
    std::function<void(QPointF)> moved;
    std::function<void()> released;

    void refresh(Json doc, const QString& assets) {
        items.clear();
        auto preview = doc;
        auto strip = [&](auto&& self, Json& node) -> void {
            auto clear = [](Json& values) {
                for (auto key : {"texture", "backgroundImage", "background_image", "background_texture",
                                 "fontPath", "font_path", "font"})
                    values.erase(key);
            };
            clear(node);
            if (node.contains("props")) clear(node["props"]);
            if (node.contains("children")) for (auto& child : node["children"]) self(self, child);
        };
        strip(strip, preview["root"]);
        auto root = dodoe::UILayoutLoader::LoadFromJson(preview);
        if (!root) { update(); return; }
        auto size = root->getSize();
        if (size.x <= 0 || size.y <= 0) root->setSize({1280, 720});
        size = root->getSize();
        logical = QSizeF(size.x, size.y);
        auto collect = [&](auto&& self, dodoe::UIElement* element, const Json& node,
                           const std::string& path, bool hidden) -> void {
            const auto rect = element->getScreenRect();
            const auto type = textOf(node, "type");
            const auto caption = readProperty(node, type == "Button" ? "label" : "text", "");
            const auto image = assetRef(readProperty(node, type == "Image" ? "texture" : "backgroundImage", ""));
            const auto font = readProperty(node, "fontSize", 16);
            hidden = hidden || !element->isVisible();
            items.push_back({path, {rect.pos.x, rect.pos.y, rect.size.x, rect.size.y}, background(node),
                caption.is_string() ? ToQString(caption.get<String>()) : QString{},
                image.isEmpty() ? QPixmap{} : QPixmap(QDir(assets).filePath(image)),
                font.is_number_integer() ? std::clamp(font.get<int>(), 1, 256) : 16, hidden});
            if (node.contains("children")) {
                for (size_t i = 0; i < node["children"].size(); ++i)
                    self(self, element->getChildren()[i].get(), node["children"][i],
                         path + "/children/" + std::to_string(i), hidden);
            }
        };
        collect(collect, root.get(), doc["root"], "/root", false);
        update();
    }

    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.fillRect(rect(), QColor("#17191e"));
        if (items.empty()) { p.drawText(rect(), Qt::AlignCenter, tr("No preview")); return; }
        const double scale = std::max(.01, std::min((width()-32)/logical.width(), (height()-32)/logical.height()));
        transform.reset();
        transform.translate((width()-logical.width()*scale)/2, (height()-logical.height()*scale)/2);
        transform.scale(scale, scale);
        p.setTransform(transform);
        p.fillRect(QRectF(QPointF(), logical), QColor("#2a303b"));
        QRectF focus;
        for (const auto& item : items) {
            if (item.hidden && item.path != selected) continue;
            const auto& r = item.rect;
            p.fillRect(r, item.color);
            if (!item.image.isNull()) p.drawPixmap(r.toRect(), item.image);
            p.setPen(QPen(QColor("#697382"), 0, Qt::DotLine));
            p.drawRect(r);
            auto f = font();
            f.setPixelSize(item.fontSize);
            p.setFont(f);
            p.setPen(Qt::white);
            p.drawText(r, Qt::AlignCenter, item.text);
            if (item.path == selected) focus = r;
        }
        p.setPen(QPen(QColor("#56c6ff"), 2 / scale));
        p.drawRect(focus);
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() != Qt::LeftButton) return;
        pressed = transform.inverted().map(event->position());
        for (auto it = items.rbegin(); it != items.rend(); ++it) {
            if (it->hidden || !it->rect.contains(pressed)) continue;
            dragging = it->path != "/root";
            const auto path = it->path;
            choose(path);
            return;
        }
    }
    void mouseMoveEvent(QMouseEvent* event) override {
        if (dragging) moved(start + transform.inverted().map(event->position()) - pressed);
    }
    void mouseReleaseEvent(QMouseEvent*) override {
        if (dragging) released();
        dragging = false;
    }
    void setStart(QPointF position) { start = position; }
};

UIDocumentEditor::UIDocumentEditor(Scope<AssetEditorViewModel> model, QWidget* parent)
    : AssetEditorPanel(std::move(model), parent), m_model(*static_cast<UIDocumentViewModel*>(viewModel())) {
    m_model.load();
    QDir dir = QFileInfo(assetPath()).absoluteDir();
    m_assets = dir.path();
    while (dir.dirName().compare("Assets", Qt::CaseInsensitive) != 0 && dir.cdUp()) {}
    if (!dir.isRoot()) m_assets = dir.path();
}

void UIDocumentEditor::buildEditor() {
    auto* layout = new QVBoxLayout(this);
    auto* header = new QHBoxLayout;
    layout->addLayout(header);
    createHeaderTitle(header);
    createHeaderStatus(tr("UI Document"), header);
    if (!m_model.isLoaded()) { setHeaderStatus(ToQString(m_model.lastError())); return; }
    auto* types = new QComboBox;
    types->addItems({"Panel", "Button", "Label", "Image", "StackLayout", "GridLayout"});
    header->addWidget(types);
    auto* add = new QPushButton(tr("Add child"));
    auto* remove = new QPushButton(tr("Delete"));
    header->addWidget(add);
    header->addWidget(remove);
    createHeaderSaveButton(header);
    auto* splitter = new QSplitter;
    layout->addWidget(splitter);
    m_tree = new QTreeWidget;
    m_tree->setHeaderLabel(tr("Hierarchy"));
    m_canvas = new DocumentCanvas;
    m_inspector = new QScrollArea;
    m_inspector->setWidgetResizable(true);
    splitter->addWidget(m_tree);
    splitter->addWidget(m_canvas);
    splitter->addWidget(m_inspector);
    splitter->setSizes({180, 680, 280});
    splitter->setStretchFactor(1, 1);

    connect(add, &QPushButton::clicked, this, [this, types] { addChild(types->currentText()); });
    connect(remove, &QPushButton::clicked, this, [this] { deleteNode(); });
    connect(m_tree, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* item) {
        if (item) select(item->data(0, Qt::UserRole).toString().toStdString());
    });
    m_canvas->choose = [this](const std::string& path) {
        select(path);
        const auto node = m_model.toJson().at(Path(path));
        auto pos = node.value("position", Json::array({0,0}));
        m_canvas->setStart({pos[0].get<double>(), pos[1].get<double>()});
    };
    m_canvas->moved = [this](QPointF pos) {
        change([&](Json& node) { node["position"] = {qRound(pos.x()), qRound(pos.y())}; });
    };
    m_canvas->released = [this] { inspect(); };
    rebuildTree();
    m_canvas->refresh(m_model.toJson(), m_assets);
}

void UIDocumentEditor::select(const std::string& path) {
    m_path = path;
    m_canvas->selected = path;
    m_canvas->update();
    QSignalBlocker block(m_tree);
    for (QTreeWidgetItemIterator it(m_tree); *it; ++it) {
        if ((*it)->data(0, Qt::UserRole).toString().toStdString() == path) {
            m_tree->setCurrentItem(*it);
            break;
        }
    }
    inspect();
}

void UIDocumentEditor::rebuildTree() {
    QSignalBlocker block(m_tree);
    m_tree->clear();
    auto add = [&](auto&& self, QTreeWidgetItem* parent, const Json& node, const std::string& path) -> void {
        auto* item = new QTreeWidgetItem(parent, {textOf(node,"id") + "  ·  " + textOf(node,"type")});
        item->setData(0, Qt::UserRole, ToQString(path));
        if (node.contains("children"))
            for (size_t i = 0; i < node["children"].size(); ++i)
                self(self, item, node["children"][i], path + "/children/" + std::to_string(i));
    };
    add(add, m_tree->invisibleRootItem(), m_model.toJson().at("root"), "/root");
    m_tree->expandAll();
    select(m_path);
}

void UIDocumentEditor::change(const std::function<void(Json&)>& edit, bool structure) {
    auto doc = m_model.toJson();
    edit(doc.at(Path(m_path)));
    if (!m_model.replace(std::move(doc))) {
        setHeaderStatus(ToQString(m_model.lastError()));
        inspect();
        return;
    }
    setHeaderStatus(tr("UI Document"));
    if (structure) rebuildTree();
    m_canvas->refresh(m_model.toJson(), m_assets);
}

void UIDocumentEditor::addChild(const QString& type) {
    auto doc = m_model.toJson();
    auto& children = doc.at(Path(m_path))["children"];
    const auto name = type.toStdString();
    int index = 1;
    Json node = {{"type", name}, {"size", {160, 44}}, {"position", {12, 12}}};
    if (name == "Button" || name == "Panel") node["props"]["backgroundColor"] = {0.16,0.35,0.56,1};
    if (name == "Button") node["props"]["label"] = "Button";
    if (name == "Label") node["props"]["text"] = "Label";
    if (name == "Image" || name == "Label") node["props"]["raycastTarget"] = false;
    children.push_back(node);
    std::unordered_set<std::string> existing;
    for (QTreeWidgetItemIterator it(m_tree); *it; ++it) {
        const auto key = (*it)->data(0, Qt::UserRole).toString().toStdString();
        existing.insert(doc.at(Path(key)).value("id", std::string{}));
    }
    while (existing.contains(name + std::to_string(index))) ++index;
    children.back()["id"] = name + std::to_string(index);
    m_path += "/children/" + std::to_string(children.size()-1);
    m_model.replace(std::move(doc));
    rebuildTree();
    m_canvas->refresh(m_model.toJson(), m_assets);
}

void UIDocumentEditor::deleteNode() {
    if (m_path == "/root") return;
    auto doc = m_model.toJson();
    auto child = Path(m_path);
    auto list = child.parent_pointer();
    doc.at(list).erase(static_cast<size_t>(std::stoul(child.back())));
    m_path = list.parent_pointer().to_string();
    m_model.replace(std::move(doc));
    rebuildTree();
    m_canvas->refresh(m_model.toJson(), m_assets);
}

void UIDocumentEditor::inspect() {
    if (auto* old = m_inspector->takeWidget()) {
        // A focus change during a tree rebuild must not edit the newly selected control.
        for (auto* field : old->findChildren<QWidget*>()) field->blockSignals(true);
        old->hide();
        old->deleteLater();
    }
    auto* box = new QWidget;
    auto* form = new QFormLayout(box);
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    const auto doc = m_model.toJson();
    const auto node = doc.at(Path(m_path));
    const auto type = textOf(node, "type");
    const auto module = textOf(doc, "controller");
    auto line = [&](QString title, QString text, std::function<void(QString)> commit, QString filter = QString()) {
        auto* field = new QLineEdit(text);
        auto* row = new QHBoxLayout;
        row->addWidget(field);
        form->addRow(title, row);
        connect(field, &QLineEdit::editingFinished, box, [field, commit] {
            if (!field->isModified()) return;
            field->setModified(false);
            commit(field->text());
        });
        if (!filter.isEmpty()) {
            auto* browse = new QPushButton("…");
            browse->setMaximumWidth(32);
            row->addWidget(browse);
            connect(browse, &QPushButton::clicked, box, [this, field, filter, commit] {
                const bool script = filter.endsWith("lua)");
                const QDir dir(script ? m_assets + "/Scripts" : m_assets);
                auto file = QFileDialog::getOpenFileName(this, tr("Choose asset"), dir.path(), filter);
                if (file.isEmpty()) return;
                auto ref = dir.relativeFilePath(file);
                if (ref.startsWith("../") || QDir::isAbsolutePath(ref)) {
                    setHeaderStatus(tr("Choose a file within %1").arg(dir.path()));
                    return;
                }
                if (script) { ref.chop(4); ref.replace('/', '.'); }
                field->setText(ref);
                commit(ref);
            });
        }
    };
    line(tr("Controller"), module, [this](QString value) {
        auto document = m_model.toJson();
        document["controller"] = value.trimmed().toStdString();
        m_model.replace(std::move(document));
        inspect();
    }, "Lua (*.lua)");
    form->addRow(new QLabel(type));
    line(tr("ID"), textOf(node,"id"), [this](QString value) {
        change([&](Json& n) { n["id"] = value.trimmed().toStdString(); }, true);
    });
    auto pair = [&](const char* key) {
        auto* row = new QHBoxLayout;
        auto values = node.value(key, Json::array({0,0}));
        for (int i = 0; i < 2; ++i) {
            auto* spin = new QDoubleSpinBox;
            spin->setRange(-65536,65536);
            spin->setDecimals(3);
            spin->setKeyboardTracking(false);
            spin->setSingleStep(QString(key).startsWith("anchor") || QString(key) == "pivot" ? .1 : 1);
            spin->setValue(values[i].get<double>());
            row->addWidget(spin);
            connect(spin, &QDoubleSpinBox::valueChanged, box, [this,key,i](double value) {
                change([&](Json& n) {
                    if (!n.contains(key)) n[key] = {0,0};
                    n[key][i] = value;
                });
            });
        }
        form->addRow(QString::fromLatin1(key), row);
    };
    if (m_path != "/root") {
        pair("position");
        pair("anchor_min");
        pair("anchor_max");
        pair("pivot");
    }
    pair("size");
    auto check = [&](const char* key, bool fallback) {
        auto* button = new QCheckBox;
        const auto value = readProperty(node,key,fallback);
        button->setChecked(value.is_boolean() ? value.get<bool>() : fallback);
        form->addRow(QString::fromLatin1(key), button);
        connect(button, &QCheckBox::toggled, box, [this,key](bool checked) {
            change([&](Json& n) { n["props"][key] = checked; });
        });
    };
    check("visible", true);
    if (type == "Button" || type == "Label" || type == "Image") {
        check("interactable", true);
        check("raycastTarget", true);
    }
    if (type == "Button") {
        check("toggle", false);
        check("checked", false);
    }
    if (type == "Panel" || type == "Button") {
        const auto color = background(node);
        auto* colorButton = new QPushButton(color.name(QColor::HexArgb));
        form->addRow(tr("Background"), colorButton);
        connect(colorButton, &QPushButton::clicked, box, [this,color] {
            auto chosen = QColorDialog::getColor(color, this, tr("Background"), QColorDialog::ShowAlphaChannel);
            if (!chosen.isValid()) return;
            change([&](Json& n) {
                n["props"]["backgroundColor"] = {chosen.redF(),chosen.greenF(),chosen.blueF(),chosen.alphaF()};
            });
            inspect();
        });
    }
    if (type == "Label" || type == "Button") {
        auto key = type == "Label" ? "text" : "label";
        line(tr("Text"), assetRef(readProperty(node,key,"")), [this,key](QString value) {
            change([&](Json& n) { n["props"][key] = value.toStdString(); });
        });
        line(tr("Font"), assetRef(readProperty(node,"fontPath",readProperty(node,"font",""))), [this](QString value) {
            change([&](Json& n) { n["props"]["fontPath"] = value.toStdString(); });
        }, "Fonts (*.ttf *.otf *.ttc)");
        auto* spin = new QSpinBox;
        spin->setRange(1,256);
        auto size = readProperty(node,"fontSize",16);
        spin->setValue(size.is_number_integer() ? size.get<int>() : 16);
        form->addRow(tr("Font size"), spin);
        connect(spin, &QSpinBox::valueChanged, box, [this](int value) {
            change([&](Json& n) { n["props"]["fontSize"] = value; });
        });
    }
    if (type == "Image" || type == "Panel") {
        auto key = type == "Panel" ? "backgroundImage" : "texture";
        line(tr("Image"), assetRef(readProperty(node,key,"")), [this,key](QString value) {
            change([&](Json& n) {
                if (value.isEmpty()) { n.erase(key); if (n.contains("props")) n["props"].erase(key); }
                else n["props"][key] = value.toStdString();
            });
        }, "Images (*.png *.jpg *.jpeg *.bmp *.tga)");
    }
    if (type == "Button" || type == "Label" || type == "Image") {
        form->addRow(new QLabel(tr("Events")));
        const auto methods = controllerMethods(module, m_assets);
        const auto events = node.value("events", Json::object());
        for (const auto* event : dodoe::ui_document::kEvents) {
            if (QString(event) == "onValueChanged" && type != "Button") continue;
            const auto listeners = events.value(event, Json::array());
            for (size_t i = 0; i <= listeners.size(); ++i) {
                auto* combo = new QComboBox;
                combo->setEditable(true);
                combo->addItems(methods);
                combo->setCurrentText(i < listeners.size() ? textOf(listeners[i],"method") : QString{});
                combo->lineEdit()->setPlaceholderText(tr("Method"));
                auto* button = new QPushButton(i < listeners.size() ? "−" : "+");
                button->setMaximumWidth(30);
                auto* row = new QHBoxLayout;
                row->addWidget(combo,1);
                row->addWidget(button);
                form->addRow(QString::fromLatin1(event), row);
                auto commit = [this,combo,event,i] {
                    auto name = combo->currentText().trimmed().toStdString();
                    if (name.empty()) return;
                    change([&](Json& n) { n["events"][event][i]["method"] = name; });
                };
                if (i == listeners.size()) {
                    connect(button,&QPushButton::clicked,box,[this,commit] { commit(); inspect(); });
                } else {
                    connect(combo->lineEdit(), &QLineEdit::editingFinished, box, commit);
                    connect(combo, &QComboBox::activated, box, commit);
                    connect(button,&QPushButton::clicked,box,[this,event,i] {
                        change([&](Json& n) { n["events"][event].erase(i); });
                        inspect();
                    });
                }
            }
        }
    }
    m_inspector->setWidget(box);
}

} // namespace cakery
