// source/game/system -> kinoko.system

#include "Bindings.hh"

#include <game/system/GhostFile.hh>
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

#include <egg/core/Decomp.hh>

#include <algorithm>
#include <cstring>
#include <format>
#include <vector>

namespace Kinoko::Bindings {

void CheckPlayerIdx(size_t idx) {
    const auto &raceConfig = Singleton<System::RaceConfig>("RaceConfig");
    if (idx >= raceConfig.raceScenario().playerCount) {
        throw std::out_of_range("There is no player with that index");
    }
}

namespace {

/// The named buttons, collected from the eButton binding in BindSystem()
std::vector<System::eButton> s_buttons;

/// Compares with any object, as Python expects of `__eq__`
nb::object TimerEq(const System::Timer &self, nb::handle other) {
    if (!nb::isinstance<System::Timer>(other)) {
        return nb::borrow(Py_NotImplemented);
    }
    return nb::bool_(self == nb::cast<const System::Timer &>(other));
}

std::string TimerRepr(const System::Timer &t) {
    return std::format("{}:{:02}.{:03}", t.min, t.sec, t.mil);
}

System::RaceManager &CheckedRaceManager() {
    return Singleton<System::RaceManager>("RaceManager");
}

System::RaceManager::Stage RaceStage() {
    return CheckedRaceManager().stage();
}

System::Timer RaceTimer() {
    return CheckedRaceManager().player().raceTimer();
}

void CheckLap(size_t lap) {
    if (lap < 1 || lap > 3) {
        throw std::out_of_range("lap must be 1, 2 or 3");
    }
}

System::Timer LapSplit(size_t lap) {
    auto &raceMgr = CheckedRaceManager();
    CheckLap(lap);
    return raceMgr.player().getLapSplit(lap);
}

bool IsStageReached(System::RaceManager::Stage stage) {
    return CheckedRaceManager().isStageReached(stage);
}

int CountdownTimer() {
    return CheckedRaceManager().getCountdownTimer();
}

u32 RaceManagerTimer() {
    return CheckedRaceManager().timer();
}

const System::RaceManager::Player *RacePlayer() {
    return &CheckedRaceManager().player();
}

/// Uses the const overload, which doesn't let the bindings advance the RNG
const System::Random *RaceRandom() {
    const System::RaceManager &raceMgr = CheckedRaceManager();
    return &raceMgr.random();
}

const System::TimerManager *RaceTimerManager() {
    return &CheckedRaceManager().timerManager();
}

u16 IntroTimer() {
    return CheckedRaceManager().introTimer();
}

/// @brief A parsed ghost, together with the raw file its input pointer refers to
struct LoadedGhost {
    explicit LoadedGhost(const u8 *rkg) : raw(rkg), file(raw) {}

    System::RawGhostFile raw;
    System::GhostFile file;
};

/// @brief Reads the next byte of Yaz-compressed data, or throws if the data ends early
u8 NextYazByte(const u8 *src, size_t size, size_t &idx) {
    if (idx >= size) {
        throw std::invalid_argument("The ghost's compressed input data is truncated");
    }
    return src[idx++];
}

/// @brief Walks Yaz-compressed data without writing it, so that malformed data raises instead of
/// reaching the PANIC in EGG::Decomp::DecodeSZS()
void CheckYaz(const u8 *src, size_t size, s32 expandSize) {
    size_t srcIdx = 0x10;
    u8 code = 0;
    u8 byte = 0;

    for (s32 destIdx = 0; destIdx < expandSize; code >>= 1) {
        if (!code) {
            code = 0x80;
            byte = NextYazByte(src, size, srcIdx);
        }

        if (byte & code) {
            NextYazByte(src, size, srcIdx);
            ++destIdx;
            continue;
        }

        s32 dist = NextYazByte(src, size, srcIdx) << 8;
        dist |= NextYazByte(src, size, srcIdx);
        s32 runSrcIdx = destIdx - (dist & 0xfff);
        s32 runLen = (dist >> 12) == 0 ? NextYazByte(src, size, srcIdx) + 0x12 : (dist >> 12) + 2;
        if (runSrcIdx < 1 || destIdx + runLen > expandSize) {
            throw std::invalid_argument("The ghost's compressed input data is malformed");
        }
        destIdx += runLen;
    }
}

/// @brief Validates an RKG file and copies it into a buffer that RawGhostFile can read in full
/// @details Kinoko aborts the process on an invalid ghost, so everything it would reject is checked
/// here first. RawGhostFile copies RKG_MAX_FILE_SIZE bytes from an uncompressed ghost, so the copy
/// is zero-padded to at least that size.
std::vector<u8> CheckedRkg(nb::bytes data) {
    const u8 *src = static_cast<const u8 *>(data.data());
    size_t size = data.size();

    if (size < System::RKG_HEADER_SIZE) {
        throw std::invalid_argument("The data is too short to be an RKG file");
    }
    if (!System::RawGhostFile::IsValid(src)) {
        throw std::invalid_argument("Invalid RKG header");
    }

    u32 course = parse<u32>(*reinterpret_cast<const u32 *>(src + 0x4)) >> 0x2 & 0x3F;
    if (course > static_cast<u32>(Course::GBA_Shy_Guy_Beach)) {
        throw std::invalid_argument("The ghost's course is not a race course");
    }

    if (System::RawGhostFile::IsCompressed(src)) {
        // The header is followed by the compressed size (4 bytes), then the Yaz data
        constexpr size_t YAZ_OFFSET = System::RKG_HEADER_SIZE + 0x4;
        if (size < YAZ_OFFSET + 0x10) {
            throw std::invalid_argument("The ghost's compressed input data is truncated");
        }

        const u8 *yaz = src + YAZ_OFFSET;
        s32 expandSize = EGG::Decomp::GetExpandSize(yaz);
        if (expandSize <= 0 ||
                static_cast<u32>(expandSize) > System::RKG_UNCOMPRESSED_INPUT_DATA_SECTION_SIZE) {
            throw std::invalid_argument("The ghost's compressed input data has an invalid size");
        }
        CheckYaz(yaz, size - YAZ_OFFSET, expandSize);
    }

    std::vector<u8> buffer(std::max(size, System::RKG_MAX_FILE_SIZE), 0);
    std::memcpy(buffer.data(), src, size);
    return buffer;
}

void InitGhost(LoadedGhost *self, nb::bytes data) {
    std::vector<u8> buffer = CheckedRkg(data);
    new (self) LoadedGhost(buffer.data());
}

System::Timer GhostRaceTimer(const LoadedGhost &self) {
    return self.file.raceTimer();
}

constexpr size_t GHOST_LAP_COUNT = 5;

System::Timer GhostLapTimer(const LoadedGhost &self, size_t idx) {
    if (idx >= GHOST_LAP_COUNT) {
        throw std::out_of_range("Lap timer index out of range (0 to 4)");
    }
    return self.file.lapTimer(idx);
}

std::array<System::Timer, GHOST_LAP_COUNT> GhostLapTimers(const LoadedGhost &self) {
    std::array<System::Timer, GHOST_LAP_COUNT> timers;
    for (size_t i = 0; i < GHOST_LAP_COUNT; ++i) {
        timers[i] = self.file.lapTimer(i);
    }
    return timers;
}

Character GhostCharacter(const LoadedGhost &self) {
    return self.file.character();
}

Vehicle GhostVehicle(const LoadedGhost &self) {
    return self.file.vehicle();
}

Course GhostCourse(const LoadedGhost &self) {
    return self.file.course();
}

bool GhostDriftIsAuto(const LoadedGhost &self) {
    return self.file.driftIsAuto();
}

const System::MapdataJugemPoint *RaceJugemPoint() {
    return CheckedRaceManager().jugemPoint();
}

System::Timer PlayerLapSplit(const System::RaceManager::Player &self, size_t lap) {
    CheckLap(lap);
    return self.getLapSplit(lap);
}

f32 PlayerCheckpointFactor(const System::RaceManager::Player &self) {
    return self.checkpointFactor();
}

System::Timer PlayerLapTimer(const System::RaceManager::Player &self, size_t idx) {
    if (idx >= self.lapTimers().size()) {
        throw std::out_of_range("Lap timer index out of range (0 to 2)");
    }
    return self.lapTimer(idx);
}

const System::RaceConfig::Scenario *RaceScenario() {
    return &Singleton<System::RaceConfig>("RaceConfig").raceScenario();
}

const System::KPad *PlayerInput() {
    return &Singleton<System::KPadDirector>("KPadDirector").playerInput();
}

/// Kinoko only has a non-const getter
const System::KPadController *HostController() {
    return Singleton<System::KPadDirector>("KPadDirector").hostController();
}

bool HasButton(const System::RaceInputState &self, System::eButton button) {
    return self.buttons.onBit(button);
}

nb::typed<nb::set, System::eButton> Buttons(const System::RaceInputState &self) {
    nb::typed<nb::set, System::eButton> buttons;
    for (System::eButton button : s_buttons) {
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

    nb::enum_<System::eButton> buttonEnum(system, "eButton");
    buttonEnum.value("Accelerate", System::eButton::Accelerate)
            .value("Brake", System::eButton::Brake)
            .value("Item", System::eButton::Item)
            .value("Drift", System::eButton::Drift);
    for (nb::handle member : buttonEnum) {
        s_buttons.push_back(nb::cast<System::eButton>(member));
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

    nb::class_<System::RaceInputState>(system, "RaceInputState")
            .def("has_button", &HasButton, nb::arg("button"), "Checks whether a button is pressed")
            .def_prop_ro("buttons", &Buttons, "The set of buttons that are pressed")
            .def_ro("buttons_raw", &System::RaceInputState::buttonsRaw, RAW_DOC)
            .def_ro("stick", &System::RaceInputState::stick)
            .def_ro("stick_x_raw", &System::RaceInputState::stickXRaw, RAW_DOC)
            .def_ro("stick_y_raw", &System::RaceInputState::stickYRaw, RAW_DOC)
            .def_ro("trick", &System::RaceInputState::trick)
            .def_ro("trick_raw", &System::RaceInputState::trickRaw, RAW_DOC)
            .KINOKO_PROP(System::RaceInputState, "is_valid", isValid)
            .KINOKO_PROP(System::RaceInputState, "is_buttons_valid", isButtonsValid)
            .KINOKO_PROP(System::RaceInputState, "is_trick_valid", isTrickValid);

    nb::class_<System::KPadController>(system, "KPadController")
            .KINOKO_PROP(System::KPadController, "control_source", controlSource)
            .KINOKO_REF_PROP(System::KPadController, "race_input_state", raceInputState)
            .KINOKO_PROP(System::KPadController, "drift_is_auto", driftIsAuto)
            .KINOKO_PROP(System::KPadController, "connected", connected);

    nb::class_<System::KPad>(system, "KPad")
            .KINOKO_REF_PROP(System::KPad, "current_state", currentState)
            .KINOKO_REF_PROP(System::KPad, "last_state", lastState)
            .KINOKO_PROP(System::KPad, "drift_is_auto", driftIsAuto);

    nb::class_<System::KPadDirector>(system, "KPadDirector")
            .def_static("player_input", &PlayerInput, nb::rv_policy::reference)
            .def_static("host_controller", &HostController, nb::rv_policy::reference);

    // Race setup
    nb::class_<System::RaceConfig> raceConfig(system, "RaceConfig");

    nb::class_<System::RaceConfig::Player> configPlayer(raceConfig, "Player");

    nb::enum_<System::RaceConfig::Player::Type>(configPlayer, "Type")
            .value("Local", System::RaceConfig::Player::Type::Local)
            .value("Ghost", System::RaceConfig::Player::Type::Ghost)
            .value("NoPlayer", System::RaceConfig::Player::Type::None);

    configPlayer.def_ro("character", &System::RaceConfig::Player::character)
            .def_ro("vehicle", &System::RaceConfig::Player::vehicle)
            .def_ro("type", &System::RaceConfig::Player::type)
            .def_ro("drift_is_auto", &System::RaceConfig::Player::driftIsAuto);

    nb::class_<System::RaceConfig::Scenario>(raceConfig, "Scenario")
            .def_ro("players", &System::RaceConfig::Scenario::players)
            .def_ro("player_count", &System::RaceConfig::Scenario::playerCount)
            .def_ro("course", &System::RaceConfig::Scenario::course);

    raceConfig.def_static("race_scenario", &RaceScenario, nb::rv_policy::reference);

    nb::class_<LoadedGhost>(system, "GhostFile", "The header of a ghost (.rkg) file")
            .def("__init__", &InitGhost, nb::arg("data"),
                    "Parses the contents of a .rkg file, compressed or not. Raises ValueError if "
                    "the file is invalid")
            .def_prop_ro("race_timer", &GhostRaceTimer, "The finishing time")
            .def("lap_timer", &GhostLapTimer, nb::arg("idx"),
                    "Gets the time of one lap. Laps the race doesn't have are 0:00.000")
            .def_prop_ro("lap_timers", &GhostLapTimers,
                    "The times of all 5 lap slots. Laps the race doesn't have are 0:00.000")
            .def_prop_ro("character", &GhostCharacter)
            .def_prop_ro("vehicle", &GhostVehicle)
            .def_prop_ro("course", &GhostCourse)
            .def_prop_ro("drift_is_auto", &GhostDriftIsAuto);

    // Race state
    nb::class_<System::Timer>(system, "Timer")
            .def_ro("min", &System::Timer::min)
            .def_ro("sec", &System::Timer::sec)
            .def_ro("mil", &System::Timer::mil)
            .def_ro("valid", &System::Timer::valid)
            .def("__eq__", &TimerEq, nb::sig("def __eq__(self, other: object, /) -> bool"))
            .def("__repr__", &TimerRepr);

    nb::class_<System::TimerManager>(system, "TimerManager")
            .KINOKO_PROP(System::TimerManager, "current_timer", currentTimer)
            .KINOKO_PROP(System::TimerManager, "frame_counter", frameCounter)
            .KINOKO_PROP(System::TimerManager, "started", started);

    nb::class_<System::Random>(system, "Random",
            "The game's random number generator. Read-only: drawing a number would advance it and "
            "desync the race")
            .KINOKO_PROP(System::Random, "val", val)
            .KINOKO_PROP(System::Random, "seed", seed);

    // The instance is looked up on every call, since reset() replaces it
    nb::class_<System::RaceManager> raceManager(system, "RaceManager");

    nb::enum_<System::RaceManager::Stage>(raceManager, "Stage")
            .value("Intro", System::RaceManager::Stage::Intro)
            .value("Countdown", System::RaceManager::Stage::Countdown)
            .value("Race", System::RaceManager::Stage::Race)
            .value("FinishLocal", System::RaceManager::Stage::FinishLocal)
            .value("FinishGlobal", System::RaceManager::Stage::FinishGlobal);

    nb::class_<System::RaceManager::Player>(raceManager, "Player")
            .KINOKO_PROP(System::RaceManager::Player, "checkpoint_id", checkpointId)
            .KINOKO_PROP(System::RaceManager::Player, "race_completion", raceCompletion)
            .KINOKO_PROP(System::RaceManager::Player, "jugem_id", jugemId)
            .KINOKO_PROP(System::RaceManager::Player, "driving_wrong_way", drivingWrongWay)
            .KINOKO_PROP(System::RaceManager::Player, "current_lap", currentLap)
            .KINOKO_PROP(System::RaceManager::Player, "lap_completion", lapCompletion)
            .KINOKO_PROP(System::RaceManager::Player, "max_lap", maxLap)
            .KINOKO_PROP(System::RaceManager::Player, "max_kcp", maxKcp)
            .def_prop_ro("checkpoint_factor", &PlayerCheckpointFactor,
                    "The proportion of a lap that the current checkpoint covers. -1.0 until the "
                    "player's checkpoint is first computed")
            .KINOKO_PROP(System::RaceManager::Player, "checkpoint_start_lap_completion",
                    checkpointStartLapCompletion)
            .KINOKO_PROP(System::RaceManager::Player, "lap_timers", lapTimers)
            .def("lap_timer", &PlayerLapTimer, nb::arg("idx"))
            .KINOKO_PROP(System::RaceManager::Player, "race_timer", raceTimer)
            .KINOKO_PTR_PROP(System::RaceManager::Player, "inputs", inputs)
            .def("lap_split", &PlayerLapSplit, nb::arg("lap"));

    raceManager.def_static("stage", &RaceStage)
            .def_static("is_stage_reached", &IsStageReached, nb::arg("stage"))
            .def_static("countdown_timer", &CountdownTimer)
            .def_static("timer", &RaceManagerTimer)
            .def_static("intro_timer", &IntroTimer, "Frames elapsed before the countdown")
            .def_static("player", &RacePlayer, nb::rv_policy::reference)
            .def_static("timer_manager", &RaceTimerManager, nb::rv_policy::reference)
            .def_static("random", &RaceRandom, nb::rv_policy::reference,
                    "The race's random number generator. Its state changes as the race advances")
            .def_static("jugem_point", &RaceJugemPoint, nb::rv_policy::reference)
            .def_static("race_timer", &RaceTimer)
            .def_static("lap_split", &LapSplit, nb::arg("lap"));
}

} // namespace Kinoko::Bindings
