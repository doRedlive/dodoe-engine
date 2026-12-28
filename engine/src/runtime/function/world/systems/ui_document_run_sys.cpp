#include "ui_document_run_sys.h"

#include "runtime/core/context/system_context.h"
#include "runtime/function/ui/ui_manager.h"
#include "runtime/function/world/components/active_component.h"
#include "runtime/function/world/components/ui_document_component.h"
#include "runtime/function/world/entity.h"
#include "runtime/resource/resource_manager.h"

namespace dodoe {

    void UIDocumentRunSystem::start(Registry& reg) {
        UIManager* ui_manager = GetUIManager();
        if (!ui_manager) return;
        auto documents = reg.view<UIDocumentComponent>();
        documents.each([&](Entity entity, UIDocumentComponent& document) {
            if (entity.hasComponent<ActiveComponent>() &&
                !entity.getComponent<ActiveComponent>().isActiveSelf()) return;

            const ObjectHandle document_handle = [&] {
                if (auto* document_object = ResourceManager::Self().loadSync<UIDocument>(document.document.getObjectID())) {
                    return document_object->getHandle();
                }
                return ObjectHandle{};
            }();
            UIDocument* resolved = document_handle.getAs<UIDocument>();
            if (!resolved) {
                return;
            }

            if (!ui_manager->open(resolved->getDocument(), &reg)) {
                DO_WARN("UIDocumentRunSystem: failed to load UIDocument '{}'", resolved->getName());
            }
        });
    }

    void UIDocumentRunSystem::finalize(Registry& reg) {
        if (UIManager* ui_manager = GetUIManager()) ui_manager->closeScene(reg);
    }

} // namespace dodoe
