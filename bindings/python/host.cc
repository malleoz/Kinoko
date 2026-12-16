// source/host: KHostSystem (Kinoko namespace) and Host::Init (Kinoko::Host namespace)

#include "Bindings.hh"

#include <host/Environment.hh>
#include <host/KHostSystem.hh>

namespace Kinoko::Bindings {

namespace {

/// Python can only reach @ref KHostSystem through @ref KHostSystem::Instance(), so this rejects
/// calls made through a Python reference that outlived @ref KHostSystem::DestroyInstance()
KHostSystem &CheckedInstance(KHostSystem &sys) {
    if (KHostSystem::Instance() != &sys) {
        throw std::runtime_error("This KHostSystem has been destroyed");
    }
    return sys;
}

void CheckInputs(bool valid) {
    if (!valid) {
        throw std::invalid_argument("Inputs were rejected (invalid, or init() has not been called)");
    }
}

} // namespace

void BindHost(nb::module_ &kinoko, nb::module_ &host) {
    host.def("init", &Host::Init,
            "Allocates Kinoko's memory and sets the float environment. Call this before creating "
            "a KHostSystem, and on any other thread before it runs Kinoko");

    auto hostSystem = nb::class_<KHostSystem>(kinoko, "KHostSystem");

    // The enums are plain ints for now; configure() rejects invalid values
    nb::class_<KHostSystem::Config>(hostSystem, "Config")
            .def(nb::init<>())
            .def_prop_rw(
                    "course",
                    [](const KHostSystem::Config &c) { return static_cast<int>(c.course); },
                    [](KHostSystem::Config &c, int v) { c.course = static_cast<Course>(v); })
            .def_prop_rw(
                    "character",
                    [](const KHostSystem::Config &c) { return static_cast<int>(c.character); },
                    [](KHostSystem::Config &c, int v) { c.character = static_cast<Character>(v); })
            .def_prop_rw(
                    "vehicle",
                    [](const KHostSystem::Config &c) { return static_cast<int>(c.vehicle); },
                    [](KHostSystem::Config &c, int v) { c.vehicle = static_cast<Vehicle>(v); })
            .def_rw("drift_is_auto", &KHostSystem::Config::driftIsAuto);

    hostSystem
            .def_static(
                    "create_instance",
                    []() {
                        if (KHostSystem::Instance()) {
                            throw std::runtime_error("A KHostSystem already exists");
                        }
                        return KHostSystem::CreateInstance();
                    },
                    nb::rv_policy::reference)
            .def_static("destroy_instance",
                    []() {
                        if (!KHostSystem::Instance()) {
                            throw std::runtime_error("There is no KHostSystem to destroy");
                        }
                        KHostSystem::DestroyInstance();
                    })
            .def_static("instance", &KHostSystem::Instance, nb::rv_policy::reference,
                    "Returns the KHostSystem, or None if there isn't one")
            .def("configure",
                    [](KHostSystem &sys, const KHostSystem::Config &config) {
                        if (!CheckedInstance(sys).configure(config)) {
                            throw std::invalid_argument("Invalid course, character or vehicle");
                        }
                    },
                    nb::arg("config"))
            .def("init",
                    [](KHostSystem &sys) {
                        if (CheckedInstance(sys).isInitialized()) {
                            throw std::runtime_error("init() has already been called");
                        }
                        sys.init();
                    })
            .def("calc", [](KHostSystem &sys) { CheckedInstance(sys).calc(); })
            .def("reset",
                    [](KHostSystem &sys) {
                        if (!CheckedInstance(sys).reset()) {
                            throw std::runtime_error("init() has not been called");
                        }
                    })
            .def("set_inputs",
                    [](KHostSystem &sys, u16 buttons, f32 stickX, f32 stickY, System::Trick trick) {
                        CheckInputs(CheckedInstance(sys).setInputs(buttons, stickX, stickY, trick));
                    },
                    nb::arg("buttons"), nb::arg("stick_x"), nb::arg("stick_y"),
                    nb::arg("trick") = System::Trick::None)
            .def("set_inputs_raw_stick",
                    [](KHostSystem &sys, u16 buttons, u8 stickXRaw, u8 stickYRaw,
                            System::Trick trick) {
                        CheckInputs(CheckedInstance(sys).setInputsRawStick(buttons, stickXRaw,
                                stickYRaw, trick));
                    },
                    nb::arg("buttons"), nb::arg("stick_x_raw"), nb::arg("stick_y_raw"),
                    nb::arg("trick") = System::Trick::None)
            .def("has_countdown_started",
                    [](KHostSystem &sys) { return CheckedInstance(sys).hasCountdownStarted(); })
            .def("has_race_started",
                    [](KHostSystem &sys) { return CheckedInstance(sys).hasRaceStarted(); })
            .def("has_race_finished",
                    [](KHostSystem &sys) { return CheckedInstance(sys).hasRaceFinished(); })
            .def("is_initialized",
                    [](KHostSystem &sys) { return CheckedInstance(sys).isInitialized(); })
            .def("config", [](KHostSystem &sys) { return CheckedInstance(sys).config(); });
}

} // namespace Kinoko::Bindings
