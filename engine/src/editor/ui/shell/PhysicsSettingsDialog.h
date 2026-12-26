// do@Redlive

#pragma once

#include "FramelessChrome.h"

class QDoubleSpinBox;
class QSpinBox;

namespace cakery {

    class PhysicsSettingsDialog : public EditorDialog {
        Q_OBJECT

    public:
        explicit PhysicsSettingsDialog(QWidget* parent = nullptr);

    private:
        void accept() override;

        QDoubleSpinBox* m_gravitySpin{ nullptr };
        QDoubleSpinBox* m_fixedDtSpin{ nullptr };
        QSpinBox* m_workerThreadsSpin{ nullptr };
        QSpinBox* m_subStepCount2dSpin{ nullptr };
        QSpinBox* m_maxSubSteps2dSpin{ nullptr };
        QSpinBox* m_subStepCount3dSpin{ nullptr };
        QSpinBox* m_maxSubSteps3dSpin{ nullptr };
    };

} // namespace cakery
