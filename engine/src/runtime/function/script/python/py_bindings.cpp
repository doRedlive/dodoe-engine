// do@Redlive

#ifdef DODOE_PYTHON_ENABLED

#include "py_bindings.h"

#include "py_bindings_ui.h"

#include <pybind11/embed.h>
#include <pybind11/eval.h>

PYBIND11_EMBEDDED_MODULE(dodoe, m) {
    dodoe::py_bindings::RegisterAll(m);
    py::exec(R"(
class ScriptBehaviour:
    def __init__(self, entity):
        self.entity = entity

    def onStart(self):
        pass

    def onUpdate(self, dt):
        pass

    def onFixedUpdate(self, fixed_dt):
        pass

    def onFinalize(self):
        pass
)", m.attr("__dict__"));
}

namespace dodoe::py_bindings {

    void RegisterAll(py::module_& dodoe_module) {
        RegisterCore(dodoe_module);
        RegisterResource(dodoe_module);
        RegisterEntity(dodoe_module);
        RegisterGeneratedComponents(dodoe_module);
        RegisterUI(dodoe_module);
        RegisterWorld(dodoe_module);
        RegisterPhysics(dodoe_module);
        RegisterTilemap(dodoe_module);
    }

} // namespace dodoe::py_bindings

#endif // DODOE_PYTHON_ENABLED
