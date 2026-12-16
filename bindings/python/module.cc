#include "Bindings.hh"

using namespace Kinoko::Bindings;

NB_MODULE(_kinoko, m) {
    m.doc() = "Python bindings for Kinoko\n"
              "\n"
              "Objects that refer to game memory, such as singletons and the objects their getters "
              "return, are only valid until KHostSystem.reset(), KHostSystem.destroy_instance() "
              "or a state is loaded. Don't keep them across those calls: get them again "
              "afterwards. Using a stale object reads freed or replaced memory.";

    // One submodule per C++ namespace
    auto egg = m.def_submodule("egg", "Kinoko::EGG");
    auto system = m.def_submodule("system", "Kinoko::System");
    auto kart = m.def_submodule("kart", "Kinoko::Kart");
    auto item = m.def_submodule("item", "Kinoko::Item");
    auto field = m.def_submodule("field", "Kinoko::Field");
    auto render = m.def_submodule("render", "Kinoko::Render");
    auto scene = m.def_submodule("scene", "Kinoko::Scene");
    auto host = m.def_submodule("host", "Kinoko::Host");

    // Base classes must be registered before the classes derived from them, and a default argument
    // is converted when its function is bound, so its type must be registered first too
    BindEgg(egg);
    BindSystem(system);
    BindSystemMap(system);
    BindKart(kart);
    BindItem(item);
    BindField(field);
    BindFieldJugem(field);
    BindFieldObj(field);
    BindRender(render);
    BindScene(scene);
    BindHost(m, host); // Needs System::Trick for set_inputs' default argument
}
