// source/game/system -> kinoko.system

#include "Bindings.hh"

#include <game/system/RaceInputState.hh>
#include <game/system/RaceManager.hh>
#include <game/system/TimerManager.hh>

#include <nanobind/stl/string.h>

#include <format>

namespace Kinoko::Bindings {

void BindSystem(nb::module_ &system) {
    nb::enum_<System::Trick>(system, "Trick")
            .value("NoTrick", System::Trick::None)
            .value("Up", System::Trick::Up)
            .value("Down", System::Trick::Down)
            .value("Left", System::Trick::Left)
            .value("Right", System::Trick::Right);

    nb::class_<System::Timer>(system, "Timer")
            .def_ro("min", &System::Timer::min)
            .def_ro("sec", &System::Timer::sec)
            .def_ro("mil", &System::Timer::mil)
            .def_ro("valid", &System::Timer::valid)
            .def("__eq__", [](const System::Timer &a, const System::Timer &b) { return a == b; })
            .def("__repr__", [](const System::Timer &t) {
                return std::format("{}:{:02}.{:03}", t.min, t.sec, t.mil);
            });

    // Kept minimal for now: just enough to read a race's times. The instance is looked up on every
    // access, since reset() replaces it.
    auto raceManager = nb::class_<System::RaceManager>(system, "RaceManager");

    nb::enum_<System::RaceManager::Stage>(raceManager, "Stage")
            .value("Intro", System::RaceManager::Stage::Intro)
            .value("Countdown", System::RaceManager::Stage::Countdown)
            .value("Race", System::RaceManager::Stage::Race)
            .value("FinishLocal", System::RaceManager::Stage::FinishLocal)
            .value("FinishGlobal", System::RaceManager::Stage::FinishGlobal);

    raceManager
            .def_static("stage",
                    []() { return CheckedSingleton<System::RaceManager>("RaceManager").stage(); })
            .def_static("race_timer",
                    []() {
                        return CheckedSingleton<System::RaceManager>("RaceManager")
                                .player()
                                .raceTimer();
                    })
            .def_static(
                    "lap_split",
                    [](size_t lap) {
                        auto &raceMgr = CheckedSingleton<System::RaceManager>("RaceManager");
                        if (lap < 1 || lap > 3) {
                            throw std::out_of_range("lap must be 1, 2 or 3");
                        }
                        return raceMgr.player().getLapSplit(lap);
                    },
                    nb::arg("lap"));
}

} // namespace Kinoko::Bindings
