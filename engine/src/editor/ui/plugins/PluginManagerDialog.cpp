// do@Redlive

#include "PluginManagerDialog.h"
#include "ui/common/QtStringInterop.h"

#include <QDesktopServices>
#include <QFileDialog>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

namespace cakery {

PluginManagerDialog::PluginManagerDialog(PluginController& controller, QWidget* parent)
    : QDialog(parent), m_model(controller),
      m_connection(m_model.changed, m_model.changed.connect([this] { refresh(); }))
{
    setWindowTitle(tr("Plugins"));
    resize(800, 485);
    auto* layout = new QVBoxLayout(this);
    auto* bar = new QHBoxLayout();
    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(tr("Search by name, ID or source"));
    m_install = new QPushButton(tr("Install folder..."), this);
    m_open = new QPushButton(tr("Project folder"), this);
    m_scan = new QPushButton(tr("Rescan"), this);
    bar->addWidget(m_search, 1);
    bar->addWidget(m_install);
    bar->addWidget(m_open);
    bar->addWidget(m_scan);
    layout->addLayout(bar);

    m_table = new QTreeWidget(this);
    m_table->setRootIsDecorated(false);
    m_table->setAlternatingRowColors(true);
    m_table->setHeaderLabels({tr("Plugin"), tr("Version"), tr("Source"), tr("Status"), tr("Action")});
    m_table->header()->setStretchLastSection(false);
    m_table->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    layout->addWidget(m_table, 1);
    m_details = new QLabel(this);
    m_notes = new QLabel(this);
    for (auto* label : {m_details, m_notes}) {
        label->setWordWrap(true);
        label->setTextFormat(Qt::PlainText);
        label->setTextInteractionFlags(Qt::TextSelectableByMouse);
        layout->addWidget(label);
    }

    connect(m_table, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* item) {
        m_details->setText(item ? item->data(0, Qt::UserRole).toString() : QString());
    });
    connect(m_search, &QLineEdit::textChanged, this, &PluginManagerDialog::filterRows);
    connect(m_scan, &QPushButton::clicked, this, [this] { showError(m_model.rescan()); });
    connect(m_open, &QPushButton::clicked, this, &PluginManagerDialog::openFolder);
    connect(m_install, &QPushButton::clicked, this, &PluginManagerDialog::installFolder);
    refresh();
}

void PluginManagerDialog::refresh()
{
    const auto& state = m_model.snapshot();
    m_scan->setEnabled(m_model.canEdit());
    m_install->setEnabled(m_model.canEdit());
    m_open->setEnabled(state.available);
    const auto* current = m_table->currentItem();
    const auto selected = current ? current->data(0, Qt::UserRole + 1).toString() : QString();
    m_table->clear();
    for (const auto& plugin : state.plugins) {
        addPlugin(plugin);
        if (selected == ToQString(plugin.descriptor.id)) {
            m_table->setCurrentItem(m_table->topLevelItem(m_table->topLevelItemCount() - 1));
        }
    }
    filterRows();

    QStringList notes;
    if (!state.available) notes << tr("Open a project to manage plugins.");
    else if (state.running) notes << tr("Stop Play mode to make changes.");
    else if (state.plugins.empty()) notes << tr("Install a folder containing plugin.json.");
    else notes << tr("Only enable plugins from trusted sources.");
    for (const auto& error : state.errors) notes << ToQString(error);
    m_notes->setText(notes.join('\n'));
}

void PluginManagerDialog::addPlugin(const dodoe::PluginStatus& plugin)
{
    const auto& desc = plugin.descriptor;
    const auto source = desc.engine ? tr("Engine") : tr("Project");
    const auto status = !plugin.error.empty() ? tr("Error") : plugin.active ? tr("Enabled") : tr("Disabled");
    auto* item = new QTreeWidgetItem(m_table, {ToQString(desc.name), ToQString(desc.version), source, status});
    QStringList lines{ToQString(desc.id), ToQString(desc.description), ToQString(dodoe::PluginPathString(desc.directory))};
    for (const auto& [id, range] : desc.dependencies) {
        lines << tr("Requires %1 %2").arg(ToQString(id), ToQString(range));
    }
    lines << ToQString(plugin.error);
    lines.removeAll(QString());
    item->setData(0, Qt::UserRole, lines.join('\n'));
    item->setData(0, Qt::UserRole + 1, ToQString(desc.id));
    item->setToolTip(3, ToQString(plugin.error));

    auto* toggle = new QPushButton(plugin.enabled ? tr("Disable") : tr("Enable"), m_table);
    toggle->setEnabled(m_model.canEdit() && m_model.snapshot().writable && plugin.valid);
    m_table->setItemWidget(item, 4, toggle);
    connect(toggle, &QPushButton::clicked, this, [this, id = desc.id, enabled = plugin.enabled] {
        showError(m_model.setEnabled(id, !enabled));
    }, Qt::QueuedConnection);
}

void PluginManagerDialog::filterRows()
{
    QTreeWidgetItem* first = nullptr;
    for (int i = 0; i < m_table->topLevelItemCount(); ++i) {
        auto* item = m_table->topLevelItem(i);
        const auto text = item->text(0) + " " + item->text(2) + " " + item->data(0, Qt::UserRole + 1).toString();
        item->setHidden(!text.contains(m_search->text(), Qt::CaseInsensitive));
        if (!first && !item->isHidden()) first = item;
    }
    if (!m_table->currentItem() || m_table->currentItem()->isHidden()) m_table->setCurrentItem(first);
}

void PluginManagerDialog::installFolder()
{
    const auto source = QFileDialog::getExistingDirectory(this, tr("Select a trusted plugin folder"));
    if (!source.isEmpty()) showError(m_model.install(FsPath(source.toStdWString())));
}

void PluginManagerDialog::openFolder()
{
    const auto result = m_model.prepareDirectory();
    if (!result.ok) return showError(result);
    const auto folder = ToQString(dodoe::PluginPathString(m_model.snapshot().directory));
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(folder))) {
        QMessageBox::warning(this, tr("Plugins"), tr("Could not open %1").arg(folder));
    }
}

void PluginManagerDialog::showError(const Result& result)
{
    if (result.ok) return;
    auto text = ToQString(result.message);
    if (!result.detail.empty()) text += "\n" + ToQString(result.detail);
    QMessageBox::warning(this, tr("Plugins"), text);
}

} // namespace cakery
