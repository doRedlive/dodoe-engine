// do@Redlive

#include "PhysicsSettingsDialog.h"

#include "runtime/core/log/log_system.h"
#include "runtime/core/project/project_settings.h"

#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QWidget>

namespace cakery {

    PhysicsSettingsDialog::PhysicsSettingsDialog(QWidget* parent)
        : EditorDialog(parent, 520)
    {
        const dodoe::PhysicsSettings settings = dodoe::ProjectSettings::Self().getPhysicsSettings();
        buildHead(tr("Physics Settings"),
                  tr("Configure gravity, fixed timestep and solver sub-steps for 2D and 3D physics."));

        auto* container = new QWidget(this);
        container->setObjectName(QStringLiteral("editorDialogBody"));
        auto* form = new QFormLayout(container);
        form->setContentsMargins(0, 0, 0, 0);
        form->setHorizontalSpacing(12);
        form->setVerticalSpacing(8);

        m_gravitySpin = new QDoubleSpinBox(container);
        m_gravitySpin->setRange(-100.0, 100.0);
        m_gravitySpin->setDecimals(3);
        m_gravitySpin->setSingleStep(0.1);
        m_gravitySpin->setValue(static_cast<double>(settings.gravity));
        form->addRow(tr("Gravity"), m_gravitySpin);

        m_fixedDtSpin = new QDoubleSpinBox(container);
        m_fixedDtSpin->setRange(0.001, 0.1);
        m_fixedDtSpin->setDecimals(5);
        m_fixedDtSpin->setSingleStep(0.001);
        m_fixedDtSpin->setValue(static_cast<double>(settings.fixed_dt));
        form->addRow(tr("Fixed timestep (s)"), m_fixedDtSpin);

        m_workerThreadsSpin = new QSpinBox(container);
        m_workerThreadsSpin->setRange(0, 64);
        m_workerThreadsSpin->setSpecialValueText(tr("Auto"));
        m_workerThreadsSpin->setValue(settings.worker_threads > 0 ? settings.worker_threads : 0);
        form->addRow(tr("Worker threads"), m_workerThreadsSpin);

        m_subStepCount2dSpin = new QSpinBox(container);
        m_subStepCount2dSpin->setRange(1, 32);
        m_subStepCount2dSpin->setValue(settings.sub_step_count_2d);
        form->addRow(tr("2D sub-step count"), m_subStepCount2dSpin);

        m_maxSubSteps2dSpin = new QSpinBox(container);
        m_maxSubSteps2dSpin->setRange(1, 32);
        m_maxSubSteps2dSpin->setValue(settings.max_sub_steps_2d);
        form->addRow(tr("2D max sub-steps"), m_maxSubSteps2dSpin);

        m_subStepCount3dSpin = new QSpinBox(container);
        m_subStepCount3dSpin->setRange(1, 32);
        m_subStepCount3dSpin->setValue(settings.sub_step_count_3d);
        form->addRow(tr("3D sub-step count"), m_subStepCount3dSpin);

        m_maxSubSteps3dSpin = new QSpinBox(container);
        m_maxSubSteps3dSpin->setRange(1, 32);
        m_maxSubSteps3dSpin->setValue(settings.max_sub_steps_3d);
        form->addRow(tr("3D max sub-steps"), m_maxSubSteps3dSpin);

        bodyLayout()->addWidget(container);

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

    void PhysicsSettingsDialog::accept() {
        dodoe::PhysicsSettings settings;
        settings.gravity = static_cast<dodoe::Float>(m_gravitySpin->value());
        settings.fixed_dt = static_cast<dodoe::Float>(m_fixedDtSpin->value());
        settings.worker_threads = m_workerThreadsSpin->value();
        settings.sub_step_count_2d = m_subStepCount2dSpin->value();
        settings.max_sub_steps_2d = m_maxSubSteps2dSpin->value();
        settings.sub_step_count_3d = m_subStepCount3dSpin->value();
        settings.max_sub_steps_3d = m_maxSubSteps3dSpin->value();
        if (!dodoe::ProjectSettings::Self().setPhysicsSettings(settings)) {
            DO_ERROR("PhysicsSettingsDialog: failed to save project settings");
        }
        QDialog::accept();
    }

} // namespace cakery
