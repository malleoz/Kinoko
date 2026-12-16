// source/game/system -> kinoko.system

#include "Bindings.hh"

#include <game/system/KPadController.hh>
#include <game/system/KPadDirector.hh>
#include <game/system/RaceConfig.hh>
#include <game/system/RaceInputState.hh>
#include <game/system/RaceManager.hh>
#include <game/system/Random.hh>
#include <game/system/TimerManager.hh>
#include <game/system/map/MapdataJugemPoint.hh>

#include <nanobind/stl/array.h>
#include <nanobind/stl/string.h>

#include <format>
#include <vector>

namespace Kinoko::Bindings {

using System::eButton;
using System::KPad;
using System::KPadController;
using System::KPadDirector;
using System::RaceConfig;
using System::RaceInputState;
using System::RaceManager;
using System::Random;
using System::Timer;
using System::TimerManager;

void CheckPlayerIdx(size_t idx) {
    const auto &raceConfig = CheckedSingleton<RaceConfig>("RaceConfig");
    if (idx >= raceConfig.raceScenario().playerCount) {
        throw std::out_of_range("There is no player with that index");
    }
}

namespace {

/// The named buttons, collected from the eButton binding in BindSystem()
std::vector<eButton> s_buttons;

/// Compares with any object, as Python expects of `__eq__`
nb::object TimerEq(const Timer &self, nb::handle other) {
    if (!nb::isinstance<Timer>(other)) {
        return nb::borrow(Py_NotImplemented);
    }
    return nb::bool_(self == nb::cast<const Timer &>(other));
}

std::string TimerRepr(const Timer &t) {
    return std::format("{}:{:02}.{:03}", t.min, t.sec, t.mil);
}

RaceManager &CheckedRaceManager() {
    return CheckedSingleton<RaceManager>("RaceManager");
}

RaceManager::Stage RaceStage() {
    return CheckedRaceManager().stage();
}

Timer RaceTimer() {
    return CheckedRaceManager().player().raceTimer();
}

void CheckLap(size_t lap) {
    if (lap < 1 || lap > 3) {
        throw std::out_of_range("lap must be 1, 2 or 3");
    }
}

Timer LapSplit(size_t lap) {
    auto &raceMgr = CheckedRaceManager();
    CheckLap(lap);
    return raceMgr.player().getLapSplit(lap);
}

bool IsStageReached(RaceManager::Stage stage) {
    return CheckedRaceManager().isStageReached(stage);
}

int CountdownTimer() {
    return CheckedRaceManager().getCountdownTimer();
}

u32 RaceManagerTimer() {
    return CheckedRaceManager().timer();
}

const RaceManager::Player *RacePlayer() {
    return &CheckedRaceManager().player();
}

/// Uses the const overload, which doesn't let the bindings advance the RNG
const Random *RaceRandom() {
    const RaceManager &raceMgr = CheckedRaceManager();
    return &raceMgr.random();
}

const TimerManager *RaceTimerManager() {
    return &CheckedRaceManager().timerManager();
}

const System::MapdataJugemPoint *RaceJugemPoint() {
    return CheckedRaceManager().jugemPoint();
}

Timer PlayerLapSplit(const RaceManager::Player &self, size_t lap) {
    CheckLap(lap);
    return self.getLapSplit(lap);
}

Timer PlayerLapTimer(const RaceManager::Player &self, size_t idx) {
    if (idx >= self.lapTimers().size()) {
        throw std::out_of_range("Lap timer index out of range (0 to 2)");
    }
    return self.lapTimer(idx);
}

const RaceConfig::Scenario *RaceScenario() {
    return &CheckedSingleton<RaceConfig>("RaceConfig").raceScenario();
}

const KPad *PlayerInput() {
    return &CheckedSingleton<KPadDirector>("KPadDirector").playerInput();
}

/// Kinoko only has a non-const getter
const KPadController *HostController() {
    return CheckedSingleton<KPadDirector>("KPadDirector").hostController();
}

bool HasButton(const RaceInputState &self, eButton button) {
    return self.buttons.onBit(button);
}

nb::typed<nb::set, eButton> Buttons(const RaceInputState &self) {
    nb::typed<nb::set, eButton> buttons;
    for (eButton button : s_buttons) {
        if (self.buttons.onBit(button)) {
            buttons.add(nb::cast(button));
        }
    }
    return buttons;
}

} // namespace

void BindSystem(nb::module_ &system) {
    // Only KPadGhostController fills in the raw fields; host inputs leave them at their defaults
    static constexpr const char *RAW_DOC =
            "Only set for ghost inputs. Host inputs leave it at its default value.";

    // Inputs
    nb::enum_<System::Trick>(system, "Trick")
            .value("NoTrick", System::Trick::None)
            .value("Up", System::Trick::Up)
            .value("Down", System::Trick::Down)
            .value("Left", System::Trick::Left)
            .value("Right", System::Trick::Right);

    nb::enum_<eButton> buttonEnum(system, "eButton");
    buttonEnum.value("Accelerate", eButton::Accelerate)
            .value("Brake", eButton::Brake)
            .value("Item", eButton::Item)
            .value("Drift", eButton::Drift);
    for (nb::handle member : buttonEnum) {
        s_buttons.push_back(nb::cast<eButton>(member));
    }

    nb::enum_<System::ControlSource>(system, "ControlSource")
            .value("Unknown", System::ControlSource::Unknown)
            .value("Core", System::ControlSource::Core)
            .value("Freestyle", System::ControlSource::Freestyle)
            .value("Classic", System::ControlSource::Classic)
            .value("Gamecube", System::ControlSource::Gamecube)
            .value("Ghost", System::ControlSource::Ghost)
            .value("AI", System::ControlSource::AI)
            .value("Host", System::ControlSource::Host);

    nb::class_<RaceInputState>(system, "RaceInputState")
            .def("has_button", &HasButton, nb::arg("button"), "Checks whether a button is pressed")
            .def_prop_ro("buttons", &Buttons, "The set of buttons that are pressed")
            .def_ro("buttons_raw", &RaceInputState::buttonsRaw, RAW_DOC)
            .def_ro("stick", &RaceInputState::stick)
            .def_ro("stick_x_raw", &RaceInputState::stickXRaw, RAW_DOC)
            .def_ro("stick_y_raw", &RaceInputState::stickYRaw, RAW_DOC)
            .def_ro("trick", &RaceInputState::trick)
            .def_ro("trick_raw", &RaceInputState::trickRaw, RAW_DOC)
            .KINOKO_PROP(RaceInputState, "is_valid", isValid)
            .KINOKO_PROP(RaceInputState, "is_buttons_valid", isButtonsValid)
            .KINOKO_PROP(RaceInputState, "is_trick_valid", isTrickValid);

    nb::class_<KPadController>(system, "KPadController")
            .KINOKO_PROP(KPadController, "control_source", controlSource)
            .KINOKO_REF_PROP(KPadController, "race_input_state", raceInputState)
            .KINOKO_PROP(KPadController, "drift_is_auto", driftIsAuto);

    nb::class_<KPad>(system, "KPad")
            .KINOKO_REF_PROP(KPad, "current_state", currentState)
            .KINOKO_REF_PROP(KPad, "last_state", lastState)
            .KINOKO_PROP(KPad, "drift_is_auto", driftIsAuto);

    nb::class_<KPadDirector>(system, "KPadDirector")
            .def_static("player_input", &PlayerInput, nb::rv_policy::reference)
            .def_static("host_controller", &HostController, nb::rv_policy::reference);

    // Race setup
    nb::class_<RaceConfig> raceConfig(system, "RaceConfig");

    nb::class_<RaceConfig::Player> configPlayer(raceConfig, "Player");

    nb::enum_<RaceConfig::Player::Type>(configPlayer, "Type")
            .value("Local", RaceConfig::Player::Type::Local)
            .value("Ghost", RaceConfig::Player::Type::Ghost)
            .value("NoPlayer", RaceConfig::Player::Type::None);

    configPlayer.def_ro("character", &RaceConfig::Player::character)
            .def_ro("vehicle", &RaceConfig::Player::vehicle)
            .def_ro("type", &RaceConfig::Player::type)
            .def_ro("drift_is_auto", &RaceConfig::Player::driftIsAuto);

    nb::class_<RaceConfig::Scenario>(raceConfig, "Scenario")
            .def_ro("players", &RaceConfig::Scenario::players)
            .def_ro("player_count", &RaceConfig::Scenario::playerCount)
            .def_ro("course", &RaceConfig::Scenario::course);

    raceConfig.def_static("race_scenario", &RaceScenario, nb::rv_policy::reference);

    // Race state
    nb::class_<Timer>(system, "Timer")
            .def_ro("min", &Timer::min)
            .def_ro("sec", &Timer::sec)
            .def_ro("mil", &Timer::mil)
            .def_ro("valid", &Timer::valid)
            .def("__eq__", &TimerEq, nb::sig("def __eq__(self, other: object, /) -> bool"))
            .def("__repr__", &TimerRepr);

    nb::class_<TimerManager>(system, "TimerManager")
            .KINOKO_PROP(TimerManager, "current_timer", currentTimer)
            .KINOKO_PROP(TimerManager, "frame_counter", frameCounter);

    nb::class_<Random>(system, "Random",
            "The game's random number generator. Read-only: drawing a number would advance it and "
            "desync the race")
            .KINOKO_PROP(Random, "val", val)
            .KINOKO_PROP(Random, "seed", seed);

    // The instance is looked up on every call, since reset() replaces it
    nb::class_<RaceManager> raceManager(system, "RaceManager");

    nb::enum_<RaceManager::Stage>(raceManager, "Stage")
            .value("Intro", RaceManager::Stage::Intro)
            .value("Countdown", RaceManager::Stage::Countdown)
            .value("Race", RaceManager::Stage::Race)
            .value("FinishLocal", RaceManager::Stage::FinishLocal)
            .value("FinishGlobal", RaceManager::Stage::FinishGlobal);

    nb::class_<RaceManager::Player>(raceManager, "Player")
            .KINOKO_PROP(RaceManager::Player, "checkpoint_id", checkpointId)
            .KINOKO_PROP(RaceManager::Player, "race_completion", raceCompletion)
            .KINOKO_PROP(RaceManager::Player, "jugem_id", jugemId)
            .KINOKO_PROP(RaceManager::Player, "driving_wrong_way", drivingWrongWay)
            .KINOKO_PROP(RaceManager::Player, "lap_timers", lapTimers)
            .def("lap_timer", &PlayerLapTimer, nb::arg("idx"))
            .KINOKO_PROP(RaceManager::Player, "race_timer", raceTimer)
            .KINOKO_PTR_PROP(RaceManager::Player, "inputs", inputs)
            .def("lap_split", &PlayerLapSplit, nb::arg("lap"));

    raceManager.def_static("stage", &RaceStage)
            .def_static("is_stage_reached", &IsStageReached, nb::arg("stage"))
            .def_static("countdown_timer", &CountdownTimer)
            .def_static("timer", &RaceManagerTimer)
            .def_static("player", &RacePlayer, nb::rv_policy::reference)
            .def_static("timer_manager", &RaceTimerManager, nb::rv_policy::reference)
            .def_static("random", &RaceRandom, nb::rv_policy::reference,
                    "The race's random number generator. Its state changes as the race advances")
            .def_static("jugem_point", &RaceJugemPoint, nb::rv_policy::reference)
            .def_static("race_timer", &RaceTimer)
            .def_static("lap_split", &LapSplit, nb::arg("lap"));
}

} // namespace Kinoko::Bindings
