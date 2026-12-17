// source/host: KHostSystem (Kinoko namespace) and Host::Init (Kinoko::Host namespace)

#include "Bindings.hh"

#include <host/Context.hh>
#include <host/Environment.hh>
#include <host/KHostSystem.hh>

namespace Kinoko::Bindings {

namespace {

using Config = KHostSystem::Config;

// Counts the KHostSystems created, so a saved state can tell whether its KHostSystem still exists
u64 s_instanceId = 0;

// Ties a savestate Context with the s_instanceId that it was created from
struct SavedState {
    Host::Context context;
    u64 instanceId;
};

// Rejects calls made through a Python reference that outlived KHostSystem::DestroyInstance()
KHostSystem &CheckedInstance(KHostSystem &sys) {
    if (KHostSystem::Instance() != &sys) {
        throw std::runtime_error("This KHostSystem has been destroyed");
    }
    return sys;
}

void CheckInputs(bool valid) {
    if (!valid) {
        throw std::invalid_argument(
                "Inputs were rejected (invalid, or init() has not been called)");
    }
}

KHostSystem *CreateInstance() {
    if (KHostSystem::Instance()) {
        throw std::runtime_error("A KHostSystem already exists");
    }

    ++s_instanceId;

    return KHostSystem::CreateInstance();
}

void DestroyInstance() {
    if (!KHostSystem::Instance()) {
        throw std::runtime_error("There is no KHostSystem to destroy");
    }

    KHostSystem::DestroyInstance();
}

void Configure(KHostSystem &sys, const KHostSystem::Config &config) {
    if (!CheckedInstance(sys).configure(config)) {
        throw std::invalid_argument("Invalid course, character or vehicle");
    }
}

void Init(KHostSystem &sys) {
    if (CheckedInstance(sys).isInitialized()) {
        throw std::runtime_error("init() has already been called");
    }

    sys.init();
}

void Calc(KHostSystem &sys) {
    CheckedInstance(sys).calc();
}

void Reset(KHostSystem &sys) {
    if (!CheckedInstance(sys).reset()) {
        throw std::runtime_error("init() has not been called");
    }
}

void SetInputs(KHostSystem &sys, u16 buttons, f32 stickX, f32 stickY, System::Trick trick) {
    CheckInputs(CheckedInstance(sys).setInputs(buttons, stickX, stickY, trick));
}

void SetInputsRawStick(KHostSystem &sys, u16 buttons, u8 stickXRaw, u8 stickYRaw,
        System::Trick trick) {
    CheckInputs(CheckedInstance(sys).setInputsRawStick(buttons, stickXRaw, stickYRaw, trick));
}

bool HasCountdownStarted(KHostSystem &sys) {
    return CheckedInstance(sys).hasCountdownStarted();
}

bool HasRaceStarted(KHostSystem &sys) {
    return CheckedInstance(sys).hasRaceStarted();
}

bool HasRaceFinished(KHostSystem &sys) {
    return CheckedInstance(sys).hasRaceFinished();
}

bool IsInitialized(KHostSystem &sys) {
    return CheckedInstance(sys).isInitialized();
}

KHostSystem::Config GetConfig(KHostSystem &sys) {
    return CheckedInstance(sys).config();
}

SavedState SaveState(KHostSystem &sys) {
    auto context = CheckedInstance(sys).saveState();
    if (!context) {
        throw std::runtime_error("init() has not been called");
    }

    return SavedState{std::move(*context), s_instanceId};
}

void LoadState(KHostSystem &sys, const SavedState &state) {
    CheckedInstance(sys);

    if (state.instanceId != s_instanceId) {
        throw std::runtime_error("This state was saved by a KHostSystem that has been destroyed");
    }

    if (!sys.loadState(state.context)) {
        throw std::runtime_error("init() has not been called");
    }
}

} // namespace

void BindHost(nb::module_ &kinoko, nb::module_ &host) {
    host.def("init", &Host::Init,
            "Allocates Kinoko's memory and sets CPU behavior for denormalized floats. Call this "
            "before creating KHostSystem and on any other thread that will interface with Kinoko.");

    nb::class_<SavedState>(host, "Context",
            "A saved state of the game, from KHostSystem.save_state(). Only the KHostSystem  "
            "instance that saved it can load it.");

    auto hostSystem = nb::class_<KHostSystem>(kinoko, "KHostSystem");

    nb::class_<KHostSystem::Config>(hostSystem, "Config")
            .def(nb::init<>())
            .def_rw("course", &KHostSystem::Config::course)
            .def_rw("character", &KHostSystem::Config::character)
            .def_rw("vehicle", &KHostSystem::Config::vehicle)
            .def_rw("drift_is_auto", &KHostSystem::Config::driftIsAuto);

    hostSystem.def_static("create_instance", &CreateInstance, nb::rv_policy::reference)
            .def_static("destroy_instance", &DestroyInstance)
            .def_static("instance", &KHostSystem::Instance, nb::rv_policy::reference,
                    "Returns the KHostSystem, or None if there isn't one")
            .def("configure", &Configure, nb::arg("config"))
            .def("init", &Init)
            .def("calc", &Calc)
            .def("reset", &Reset)
            .def("set_inputs", &SetInputs, nb::arg("buttons"), nb::arg("stick_x"),
                    nb::arg("stick_y"), nb::arg("trick") = System::Trick::None)
            .def("set_inputs_raw_stick", &SetInputsRawStick, nb::arg("buttons"),
                    nb::arg("stick_x_raw"), nb::arg("stick_y_raw"),
                    nb::arg("trick") = System::Trick::None)
            .def("has_countdown_started", &HasCountdownStarted)
            .def("has_race_started", &HasRaceStarted)
            .def("has_race_finished", &HasRaceFinished)
            .def("is_initialized", &IsInitialized)
            .def("config", &GetConfig)
            .def("save_state", &SaveState,
                    "Saves the game's state. The config and any script state aren't saved.")
            .def("load_state", &LoadState, nb::arg("state"),
                    "Loads a state saved by save_state(). The config isn't restored, so the next "
                    "reset() uses the current one. Objects obtained before the load refer to the "
                    "replaced state. Some objects may be safe to continue using if the replaced "
                    "state and the loaded state are from the same race instance, but it is best to "
                    "re-fetch all objects to be safe.");
}

} // namespace Kinoko::Bindings
