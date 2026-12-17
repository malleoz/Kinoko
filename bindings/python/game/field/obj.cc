// source/game/field/obj -> kinoko.field (Kinoko::Field)

#include "Bindings.hh"

#include <game/field/obj/ObjectAmi.hh>
#include <game/field/obj/ObjectAurora.hh>
#include <game/field/obj/ObjectBasabasa.hh>
#include <game/field/obj/ObjectBase.hh>
#include <game/field/obj/ObjectBelt.hh>
#include <game/field/obj/ObjectBeltCrossing.hh>
#include <game/field/obj/ObjectBeltCurveA.hh>
#include <game/field/obj/ObjectBeltEasy.hh>
#include <game/field/obj/ObjectBird.hh>
#include <game/field/obj/ObjectBoble.hh>
#include <game/field/obj/ObjectBreakable.hh>
#include <game/field/obj/ObjectBulldozer.hh>
#include <game/field/obj/ObjectCarA.hh>
#include <game/field/obj/ObjectCarTGE.hh>
#include <game/field/obj/ObjectChoropu.hh>
#include <game/field/obj/ObjectCollidable.hh>
#include <game/field/obj/ObjectCow.hh>
#include <game/field/obj/ObjectCrab.hh>
#include <game/field/obj/ObjectCrane.hh>
#include <game/field/obj/ObjectDokan.hh>
#include <game/field/obj/ObjectDossun.hh>
#include <game/field/obj/ObjectDossunNormal.hh>
#include <game/field/obj/ObjectDossunSyuukai.hh>
#include <game/field/obj/ObjectDossunTsuibi.hh>
#include <game/field/obj/ObjectDossunTsuibiHolder.hh>
#include <game/field/obj/ObjectDossunYokoMove.hh>
#include <game/field/obj/ObjectDossunc.hh>
#include <game/field/obj/ObjectDrivable.hh>
#include <game/field/obj/ObjectEscalator.hh>
#include <game/field/obj/ObjectEscalatorGroup.hh>
#include <game/field/obj/ObjectFireRing.hh>
#include <game/field/obj/ObjectFireSnake.hh>
#include <game/field/obj/ObjectFireSnakeV.hh>
#include <game/field/obj/ObjectFireball.hh>
#include <game/field/obj/ObjectFirebar.hh>
#include <game/field/obj/ObjectFlamePole.hh>
#include <game/field/obj/ObjectFlamePoleFoot.hh>
#include <game/field/obj/ObjectFlamePoleV.hh>
#include <game/field/obj/ObjectHanachan.hh>
#include <game/field/obj/ObjectHeyho.hh>
#include <game/field/obj/ObjectHeyhoBall.hh>
#include <game/field/obj/ObjectHeyhoShip.hh>
#include <game/field/obj/ObjectHeyhoShipManager.hh>
#include <game/field/obj/ObjectHighwayManager.hh>
#include <game/field/obj/ObjectHwanwan.hh>
#include <game/field/obj/ObjectId.hh>
#include <game/field/obj/ObjectItemboxBlock.hh>
#include <game/field/obj/ObjectItemboxLine.hh>
#include <game/field/obj/ObjectKCL.hh>
#include <game/field/obj/ObjectKinoko.hh>
#include <game/field/obj/ObjectKoopaBall.hh>
#include <game/field/obj/ObjectKoopaFigure64.hh>
#include <game/field/obj/ObjectKuribo.hh>
#include <game/field/obj/ObjectNoImpl.hh>
#include <game/field/obj/ObjectObakeBlock.hh>
#include <game/field/obj/ObjectObakeManager.hh>
#include <game/field/obj/ObjectOilSFC.hh>
#include <game/field/obj/ObjectPakkunF.hh>
#include <game/field/obj/ObjectParasolR.hh>
#include <game/field/obj/ObjectPenguin.hh>
#include <game/field/obj/ObjectPillar.hh>
#include <game/field/obj/ObjectPoihana.hh>
#include <game/field/obj/ObjectPress.hh>
#include <game/field/obj/ObjectProjectile.hh>
#include <game/field/obj/ObjectProjectileLauncher.hh>
#include <game/field/obj/ObjectPropeller.hh>
#include <game/field/obj/ObjectPsea.hh>
#include <game/field/obj/ObjectPylon.hh>
#include <game/field/obj/ObjectRock.hh>
#include <game/field/obj/ObjectSanbo.hh>
#include <game/field/obj/ObjectSandcone.hh>
#include <game/field/obj/ObjectShip64.hh>
#include <game/field/obj/ObjectSniper.hh>
#include <game/field/obj/ObjectSunDS.hh>
#include <game/field/obj/ObjectSunManager.hh>
#include <game/field/obj/ObjectTownBridge.hh>
#include <game/field/obj/ObjectTruckWagon.hh>
#include <game/field/obj/ObjectTuribashi.hh>
#include <game/field/obj/ObjectTwistedWay.hh>
#include <game/field/obj/ObjectVolcanoBall.hh>
#include <game/field/obj/ObjectVolcanoBallLauncher.hh>
#include <game/field/obj/ObjectVolcanoPiece.hh>
#include <game/field/obj/ObjectVolcanoRock.hh>
#include <game/field/obj/ObjectWLWallGC.hh>
#include <game/field/obj/ObjectWanwan.hh>
#include <game/field/obj/ObjectWoodbox.hh>
#include <game/field/obj/ObjectWoodboxW.hh>
#include <game/field/obj/ObjectWoodboxWSub.hh>

#include <game/field/ObjectDirector.hh>
#include <game/field/ObjectFlowTable.hh>

#include <game/system/map/MapdataGeoObj.hh>

#include <nanobind/stl/optional.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/variant.h>

#include <vector>

namespace Kinoko::Bindings {

namespace {

/// The named members of the enums, collected from their bindings in BindFieldObj()
std::vector<Field::ObjectId> s_objectIds;
std::vector<Field::ObjectBase::eLoadFlags> s_loadFlags;

/// Objects Kinoko doesn't implement keep their KMP ID, which may not be a named ObjectId
std::variant<Field::ObjectId, u16> Id(const Field::ObjectBase &self) {
    Field::ObjectId id = self.id();
    if (std::find(s_objectIds.begin(), s_objectIds.end(), id) != s_objectIds.end()) {
        return id;
    }
    return static_cast<u16>(id);
}

/// @brief Checks whether the object has an entry in ObjFlow.bin
/// @details ObjectBase's getName(), getResources() and getKclName(), and ObjectCollidable's
/// getCollisionRadius(), read the entry without checking for one. Kinoko only calls them for
/// objects that have one, but manager objects (e.g. ObjectHighwayManager) don't.
bool HasFlowEntry(const Field::ObjectBase &self) {
    const auto &flowTable = Singleton<Field::ObjectDirector>("ObjectDirector").flowTable();
    return flowTable.set(flowTable.slot(self.id())) != nullptr;
}

std::optional<std::string> Name(const Field::ObjectBase &self) {
    if (!HasFlowEntry(self)) {
        return std::nullopt;
    }
    return self.getName();
}

std::optional<std::string> Resources(const Field::ObjectBase &self) {
    if (!HasFlowEntry(self)) {
        return std::nullopt;
    }
    return self.getResources();
}

std::optional<std::string> KclName(const Field::ObjectBase &self) {
    if (!HasFlowEntry(self)) {
        return std::nullopt;
    }
    return self.getKclName();
}

std::optional<f32> CollisionRadius(const Field::ObjectBase &self) {
    if (!HasFlowEntry(self)) {
        return std::nullopt;
    }
    return self.getCollisionRadius();
}

bool HasLoadFlag(const Field::ObjectBase &self, Field::ObjectBase::eLoadFlags flag) {
    return self.loadFlags().onBit(flag);
}

nb::typed<nb::set, Field::ObjectBase::eLoadFlags> LoadFlags(const Field::ObjectBase &self) {
    nb::typed<nb::set, Field::ObjectBase::eLoadFlags> flags;
    auto loadFlags = self.loadFlags();
    for (auto flag : s_loadFlags) {
        if (loadFlags.onBit(flag)) {
            flags.add(nb::cast(flag));
        }
    }
    return flags;
}

nb::typed<nb::list, Field::ObjectBirdFollower> BirdFollowers(const Field::ObjectBird &self) {
    nb::typed<nb::list, Field::ObjectBirdFollower> followers;
    for (const auto *follower : self.followers()) {
        followers.append(nb::cast(follower, nb::rv_policy::reference));
    }
    return followers;
}

const System::MapdataGeoObj *MapObj(const Field::ObjectBase &self) {
    return self.mapObj();
}

} // namespace

void BindFieldObj(nb::module_ &field) {
    nb::enum_<Field::ObjectId> idEnum(field, "ObjectId");
    idEnum.value("NoObject", Field::ObjectId::None)
            .value("Psea", Field::ObjectId::Psea)
            .value("Itembox", Field::ObjectId::Itembox)
            .value("DummyPole", Field::ObjectId::DummyPole)
            .value("Woodbox", Field::ObjectId::Woodbox)
            .value("SunDS", Field::ObjectId::SunDS)
            .value("WLWallGC", Field::ObjectId::WLWallGC)
            .value("CarA1", Field::ObjectId::CarA1)
            .value("Basabasa", Field::ObjectId::Basabasa)
            .value("HeyhoShipGBA", Field::ObjectId::HeyhoShipGBA)
            .value("KoopaBall", Field::ObjectId::KoopaBall)
            .value("KartTruck", Field::ObjectId::KartTruck)
            .value("CarBody", Field::ObjectId::CarBody)
            .value("W_Woodbox", Field::ObjectId::W_Woodbox)
            .value("ItemboxLine", Field::ObjectId::ItemboxLine)
            .value("VolcanoBall", Field::ObjectId::VolcanoBall)
            .value("PenguinS", Field::ObjectId::PenguinS)
            .value("PenguinM", Field::ObjectId::PenguinM)
            .value("Dossunc", Field::ObjectId::Dossunc)
            .value("DossuncSoko", Field::ObjectId::DossuncSoko)
            .value("Boble", Field::ObjectId::Boble)
            .value("Hanachan", Field::ObjectId::Hanachan)
            .value("Seagull", Field::ObjectId::Seagull)
            .value("Crab", Field::ObjectId::Crab)
            .value("BasabasaDummy", Field::ObjectId::BasabasaDummy)
            .value("CarA2", Field::ObjectId::CarA2)
            .value("CarA3", Field::ObjectId::CarA3)
            .value("Hwanwan", Field::ObjectId::Hwanwan)
            .value("HeyhoBallGBA", Field::ObjectId::HeyhoBallGBA)
            .value("DokanSFC", Field::ObjectId::DokanSFC)
            .value("CastleTree1c", Field::ObjectId::CastleTree1c)
            .value("MarioTreeGCc", Field::ObjectId::MarioTreeGCc)
            .value("PeachTreeGCc", Field::ObjectId::PeachTreeGCc)
            .value("ObakeBlockSFCc", Field::ObjectId::ObakeBlockSFCc)
            .value("WLDokanGC", Field::ObjectId::WLDokanGC)
            .value("MarioGo64c", Field::ObjectId::MarioGo64c)
            .value("KinokoT1", Field::ObjectId::KinokoT1)
            .value("Pylon", Field::ObjectId::Pylon)
            .value("PalmTree", Field::ObjectId::PalmTree)
            .value("Parasol", Field::ObjectId::Parasol)
            .value("HeyhoTreeGBAc", Field::ObjectId::HeyhoTreeGBAc)
            .value("GardenTreeDSc", Field::ObjectId::GardenTreeDSc)
            .value("DKtreeA64c", Field::ObjectId::DKtreeA64c)
            .value("DKTreeB64c", Field::ObjectId::DKTreeB64c)
            .value("TownTreeDsc", Field::ObjectId::TownTreeDsc)
            .value("OilSFC", Field::ObjectId::OilSFC)
            .value("ParasolR", Field::ObjectId::ParasolR)
            .value("ObakeBlock2SFCc", Field::ObjectId::ObakeBlock2SFCc)
            .value("ObakeBlock3SFCc", Field::ObjectId::ObakeBlock3SFCc)
            .value("KoopaFigure64", Field::ObjectId::KoopaFigure64)
            .value("Kuribo", Field::ObjectId::Kuribo)
            .value("Choropu", Field::ObjectId::Choropu)
            .value("Cow", Field::ObjectId::Cow)
            .value("PakkunF", Field::ObjectId::PakkunF)
            .value("WLFirebarGC", Field::ObjectId::WLFirebarGC)
            .value("Wanwan", Field::ObjectId::Wanwan)
            .value("Poihana", Field::ObjectId::Poihana)
            .value("DKRockGC", Field::ObjectId::DKRockGC)
            .value("Sanbo", Field::ObjectId::Sanbo)
            .value("Choropu2", Field::ObjectId::Choropu2)
            .value("TruckWagon", Field::ObjectId::TruckWagon)
            .value("Heyho", Field::ObjectId::Heyho)
            .value("Press", Field::ObjectId::Press)
            .value("PressSoko", Field::ObjectId::PressSoko)
            .value("WLFireRingGC", Field::ObjectId::WLFireRingGC)
            .value("PakkunDokan", Field::ObjectId::PakkunDokan)
            .value("FireSnake", Field::ObjectId::FireSnake)
            .value("KoopaFirebar", Field::ObjectId::KoopaFirebar)
            .value("Propeller", Field::ObjectId::Propeller)
            .value("DCPillarC", Field::ObjectId::DCPillarC)
            .value("FireSnakeV", Field::ObjectId::FireSnakeV)
            .value("PuchiPakkun", Field::ObjectId::PuchiPakkun)
            .value("KinokoUd", Field::ObjectId::KinokoUd)
            .value("KinokoBend", Field::ObjectId::KinokoBend)
            .value("VolcanoRock", Field::ObjectId::VolcanoRock)
            .value("BulldozerL", Field::ObjectId::BulldozerL)
            .value("BulldozerR", Field::ObjectId::BulldozerR)
            .value("KinokoNm", Field::ObjectId::KinokoNm)
            .value("Crane", Field::ObjectId::Crane)
            .value("VolcanoPiece", Field::ObjectId::VolcanoPiece)
            .value("FlamePole", Field::ObjectId::FlamePole)
            .value("TwistedWay", Field::ObjectId::TwistedWay)
            .value("TownBridge", Field::ObjectId::TownBridge)
            .value("DKShip64", Field::ObjectId::DKShip64)
            .value("Turibashi", Field::ObjectId::Turibashi)
            .value("FlamePoleEff", Field::ObjectId::FlamePoleEff)
            .value("Aurora", Field::ObjectId::Aurora)
            .value("DCPillar", Field::ObjectId::DCPillar)
            .value("Sandcone", Field::ObjectId::Sandcone)
            .value("Ami", Field::ObjectId::Ami)
            .value("FlamePoleV", Field::ObjectId::FlamePoleV)
            .value("FlamePoleVBig", Field::ObjectId::FlamePoleVBig)
            .value("Mdush", Field::ObjectId::Mdush)
            .value("BeltEasy", Field::ObjectId::BeltEasy)
            .value("BeltCrossing", Field::ObjectId::BeltCrossing)
            .value("BeltCurveA", Field::ObjectId::BeltCurveA)
            .value("Escalator", Field::ObjectId::Escalator)
            .value("EscalatorGroup", Field::ObjectId::EscalatorGroup);
    for (nb::handle member : idEnum) {
        s_objectIds.push_back(nb::cast<Field::ObjectId>(member));
    }

    nb::class_<Field::ObjectBase> base(field, "ObjectBase");

    nb::enum_<Field::ObjectBase::eLoadFlags> loadFlagEnum(base, "eLoadFlags");
    loadFlagEnum.value("Calc", Field::ObjectBase::eLoadFlags::Calc)
            .value("Draw", Field::ObjectBase::eLoadFlags::Draw)
            .value("AlwaysRecalc", Field::ObjectBase::eLoadFlags::AlwaysRecalc);
    for (nb::handle member : loadFlagEnum) {
        s_loadFlags.push_back(nb::cast<Field::ObjectBase::eLoadFlags>(member));
    }

    static constexpr const char *FLOW_DOC = "None if the object has no entry in ObjFlow.bin";

    // transform() isn't bound: despite being a getter, it can change the object's state
    base.def_prop_ro("id", &Id, "The object's ObjectId, or an int if Kinoko doesn't name it")
            .def_prop_ro("name", &Name, FLOW_DOC)
            .def_prop_ro("resources", &Resources, FLOW_DOC)
            .def_prop_ro("kcl_name", &KclName, FLOW_DOC)
            .def("has_load_flag", &HasLoadFlag, nb::arg("flag"),
                    "Checks whether a load flag is set")
            .def_prop_ro("load_flags", &LoadFlags, "The set of load flags that are set")
            .KINOKO_PROP(Field::ObjectBase, "position", getPosition)
            .def_prop_ro("collision_radius", &CollisionRadius, FLOW_DOC)
            .KINOKO_PTR_PROP(Field::ObjectBase, "rail_interpolator", railInterpolator)
            .def_prop_ro("map_obj", &MapObj, nb::rv_policy::reference,
                    "The object's entry in the course KMP, or None if it has none")
            .KINOKO_PROP(Field::ObjectBase, "pos", pos)
            .KINOKO_PROP(Field::ObjectBase, "scale", scale)
            .KINOKO_PROP(Field::ObjectBase, "rot", rot);

    // Every object class is registered, so Python sees an object's real class rather than the
    // type its getter returns. Most only override ObjectBase's virtual getters.
    nb::class_<Field::ObjectCollidable, Field::ObjectBase>(field, "ObjectCollidable")
            .KINOKO_PTR_PROP(Field::ObjectCollidable, "collision", collision);
    nb::class_<Field::ObjectCow, Field::ObjectCollidable>(field, "ObjectCow");
    nb::class_<Field::ObjectCowFollower, Field::ObjectCow>(field, "ObjectCowFollower");
    nb::class_<Field::ObjectCowHerd, Field::ObjectCollidable>(field, "ObjectCowHerd");
    nb::class_<Field::ObjectCowLeader, Field::ObjectCow>(field, "ObjectCowLeader");
    nb::class_<Field::ObjectCrab, Field::ObjectCollidable>(field, "ObjectCrab");
    nb::class_<Field::ObjectDokan, Field::ObjectCollidable>(field, "ObjectDokan");
    nb::class_<Field::ObjectDossun, Field::ObjectCollidable>(field, "ObjectDossun");
    nb::class_<Field::ObjectDossunNormal, Field::ObjectDossun>(field, "ObjectDossunNormal");
    nb::class_<Field::ObjectDossunSyuukai, Field::ObjectDossun>(field, "ObjectDossunSyuukai");
    nb::class_<Field::ObjectDossunTsuibi, Field::ObjectDossun>(field, "ObjectDossunTsuibi");
    nb::class_<Field::ObjectDossunTsuibiHolder, Field::ObjectCollidable>(field,
            "ObjectDossunTsuibiHolder");
    nb::class_<Field::ObjectDossunYokoMove, Field::ObjectDossun>(field, "ObjectDossunYokoMove");
    nb::class_<Field::ObjectDossunc, Field::ObjectCollidable>(field, "ObjectDossunc");
    nb::class_<Field::ObjectDrivable, Field::ObjectBase>(field, "ObjectDrivable");
    nb::class_<Field::ObjectEscalatorGroup, Field::ObjectCollidable>(field, "ObjectEscalatorGroup");
    nb::class_<Field::ObjectFireRing, Field::ObjectCollidable>(field, "ObjectFireRing");
    nb::class_<Field::ObjectFireSnakeKid, Field::ObjectCollidable>(field, "ObjectFireSnakeKid");
    nb::class_<Field::ObjectFireball, Field::ObjectCollidable>(field, "ObjectFireball")
            .KINOKO_PROP(Field::ObjectFireball, "distance", distance)
            .KINOKO_PROP(Field::ObjectFireball, "angle", angle);
    nb::class_<Field::ObjectFirebar, Field::ObjectCollidable>(field, "ObjectFirebar");
    nb::class_<Field::ObjectFlamePole, Field::ObjectCollidable>(field, "ObjectFlamePole");
    nb::class_<Field::ObjectFlamePoleV, Field::ObjectCollidable>(field, "ObjectFlamePoleV");
    nb::class_<Field::ObjectHanachan, Field::ObjectCollidable>(field, "ObjectHanachan");
    nb::class_<Field::ObjectHanachanPart, Field::ObjectCollidable>(field, "ObjectHanachanPart");
    nb::class_<Field::ObjectHeyho, Field::ObjectCollidable>(field, "ObjectHeyho");
    nb::class_<Field::ObjectHighwayManager, Field::ObjectCollidable>(field, "ObjectHighwayManager")
            .KINOKO_PROP(Field::ObjectHighwayManager, "squash_timer", squashTimer);
    nb::class_<Field::ObjectHwanwan, Field::ObjectCollidable>(field, "ObjectHwanwan");
    nb::class_<Field::ObjectHwanwanManager, Field::ObjectCollidable>(field, "ObjectHwanwanManager");
    nb::class_<Field::ObjectItemboxBlock, Field::ObjectCollidable>(field, "ObjectItemboxBlock");
    nb::class_<Field::ObjectItemboxLine, Field::ObjectCollidable>(field, "ObjectItemboxLine");
    nb::class_<Field::ObjectKCL, Field::ObjectDrivable>(field, "ObjectKCL")
            .KINOKO_PTR_PROP(Field::ObjectKCL, "kcl_data", kclData)
            .KINOKO_PROP(Field::ObjectKCL, "col_radius_additional_length",
                    colRadiusAdditionalLength)
            .def("scale_y", &Field::ObjectKCL::getScaleY, nb::arg("time_offset"));
    nb::class_<Field::ObjectKinoko, Field::ObjectKCL>(field, "ObjectKinoko");
    nb::class_<Field::ObjectKinokoBend, Field::ObjectKinoko>(field, "ObjectKinokoBend");
    nb::class_<Field::ObjectKinokoNm, Field::ObjectKCL>(field, "ObjectKinokoNm");
    nb::class_<Field::ObjectKinokoUd, Field::ObjectKinoko>(field, "ObjectKinokoUd");
    nb::class_<Field::ObjectKoopaBall, Field::ObjectCollidable>(field, "ObjectKoopaBall");
    nb::class_<Field::ObjectKoopaFigure64, Field::ObjectCollidable>(field, "ObjectKoopaFigure64");
    nb::class_<Field::ObjectKuribo, Field::ObjectCollidable>(field, "ObjectKuribo");
    nb::class_<Field::ObjectNoImpl, Field::ObjectBase>(field, "ObjectNoImpl");

    nb::class_<Field::ObjectObakeBlock, Field::ObjectBase> obakeBlock(field, "ObjectObakeBlock");

    nb::enum_<Field::ObjectObakeBlock::FallState>(obakeBlock, "FallState")
            .value("Rest", Field::ObjectObakeBlock::FallState::Rest)
            .value("Falling", Field::ObjectObakeBlock::FallState::Falling)
            .value("FinishedFalling", Field::ObjectObakeBlock::FallState::FinishedFalling);

    obakeBlock.KINOKO_PROP(Field::ObjectObakeBlock, "fall_state", fallState)
            .KINOKO_PROP(Field::ObjectObakeBlock, "fall_frame", fallFrame);
    nb::class_<Field::ObjectObakeManager, Field::ObjectDrivable>(field, "ObjectObakeManager");
    nb::class_<Field::ObjectOilSFC, Field::ObjectCollidable>(field, "ObjectOilSFC");
    nb::class_<Field::ObjectPakkunF, Field::ObjectCollidable>(field, "ObjectPakkunF");
    nb::class_<Field::ObjectParasolR, Field::ObjectCollidable>(field, "ObjectParasolR");
    nb::class_<Field::ObjectPenguin, Field::ObjectCollidable>(field, "ObjectPenguin");
    nb::class_<Field::ObjectPenguinS, Field::ObjectPenguin>(field, "ObjectPenguinS");
    nb::class_<Field::ObjectPillar, Field::ObjectKCL>(field, "ObjectPillar");
    nb::class_<Field::ObjectPillarBase, Field::ObjectKCL>(field, "ObjectPillarBase");
    nb::class_<Field::ObjectPillarC, Field::ObjectCollidable>(field, "ObjectPillarC");
    nb::class_<Field::ObjectPoihanaBase, Field::ObjectCollidable>(field, "ObjectPoihanaBase");
    nb::class_<Field::ObjectPress, Field::ObjectCollidable>(field, "ObjectPress");
    nb::class_<Field::ObjectPressSenko, Field::ObjectPress>(field, "ObjectPressSenko");
    nb::class_<Field::ObjectProjectile, Field::ObjectCollidable>(field, "ObjectProjectile")
            .KINOKO_PROP(Field::ObjectProjectile, "idx", idx);
    nb::class_<Field::ObjectProjectileLauncher, Field::ObjectCollidable>(field,
            "ObjectProjectileLauncher")
            .def_prop_ro("launch_point_idx", &Field::ObjectProjectileLauncher::launchPointIdx,
                    "The rail point to launch a projectile from this frame, or -1");
    nb::class_<Field::ObjectPropeller, Field::ObjectCollidable>(field, "ObjectPropeller");
    nb::class_<Field::ObjectPsea, Field::ObjectCollidable>(field, "ObjectPsea");
    nb::class_<Field::ObjectPylon, Field::ObjectCollidable>(field, "ObjectPylon");
    nb::class_<Field::ObjectRock, Field::ObjectCollidable>(field, "ObjectRock");
    nb::class_<Field::ObjectSanbo, Field::ObjectCollidable>(field, "ObjectSanbo");
    nb::class_<Field::ObjectSandcone, Field::ObjectKCL>(field, "ObjectSandcone");
    nb::class_<Field::ObjectShip64, Field::ObjectCollidable>(field, "ObjectShip64");
    nb::class_<Field::ObjectSniper, Field::ObjectCollidable>(field, "ObjectSniper");
    nb::class_<Field::ObjectSunDS, Field::ObjectProjectileLauncher>(field, "ObjectSunDS");
    nb::class_<Field::ObjectSunManager, Field::ObjectSniper>(field, "ObjectSunManager");
    nb::class_<Field::ObjectTownBridge, Field::ObjectKCL>(field, "ObjectTownBridge");
    nb::class_<Field::ObjectTruckWagon, Field::ObjectCollidable>(field, "ObjectTruckWagon");
    nb::class_<Field::ObjectTruckWagonCart, Field::ObjectCollidable>(field, "ObjectTruckWagonCart")
            .KINOKO_PROP(Field::ObjectTruckWagonCart, "is_active", isActive);
    nb::class_<Field::ObjectTuribashi, Field::ObjectDrivable>(field, "ObjectTuribashi");
    nb::class_<Field::ObjectTwistedWay, Field::ObjectDrivable>(field, "ObjectTwistedWay");
    nb::class_<Field::ObjectVolcanoBall, Field::ObjectCollidable>(field, "ObjectVolcanoBall");
    nb::class_<Field::ObjectVolcanoBallLauncher, Field::ObjectCollidable>(field,
            "ObjectVolcanoBallLauncher");
    nb::class_<Field::ObjectVolcanoPiece, Field::ObjectKCL>(field, "ObjectVolcanoPiece");
    nb::class_<Field::ObjectVolcanoRock, Field::ObjectKCL>(field, "ObjectVolcanoRock");
    nb::class_<Field::ObjectWLWallGC, Field::ObjectKCL>(field, "ObjectWLWallGC");
    nb::class_<Field::ObjectWanwan, Field::ObjectCollidable>(field, "ObjectWanwan");
    nb::class_<Field::ObjectWanwanPile, Field::ObjectCollidable>(field, "ObjectWanwanPile");
    nb::class_<Field::ObjectWoodboxW, Field::ObjectCollidable>(field, "ObjectWoodboxW");
    nb::class_<Field::ObjectAmi, Field::ObjectDrivable>(field, "ObjectAmi");
    nb::class_<Field::ObjectAurora, Field::ObjectDrivable>(field, "ObjectAurora");
    nb::class_<Field::ObjectBasabasa, Field::ObjectCollidable>(field, "ObjectBasabasa");
    nb::class_<Field::ObjectBasabasaDummy, Field::ObjectCollidable>(field, "ObjectBasabasaDummy")
            .KINOKO_PROP(Field::ObjectBasabasaDummy, "active", active);
    nb::class_<Field::ObjectBelt, Field::ObjectDrivable>(field, "ObjectBelt");
    nb::class_<Field::ObjectBeltCrossing, Field::ObjectBelt>(field, "ObjectBeltCrossing");
    nb::class_<Field::ObjectBeltCurveA, Field::ObjectBelt>(field, "ObjectBeltCurveA");
    nb::class_<Field::ObjectBeltEasy, Field::ObjectBelt>(field, "ObjectBeltEasy");
    nb::class_<Field::ObjectBird, Field::ObjectCollidable>(field, "ObjectBird")
            .KINOKO_PTR_PROP(Field::ObjectBird, "leader", leader)
            .def_prop_ro("followers", &BirdFollowers);
    nb::class_<Field::ObjectBirdLeader, Field::ObjectCollidable>(field, "ObjectBirdLeader");
    nb::class_<Field::ObjectBoble, Field::ObjectCollidable>(field, "ObjectBoble");
    nb::class_<Field::ObjectBreakable, Field::ObjectCollidable>(field, "ObjectBreakable");
    nb::class_<Field::ObjectBulldozer, Field::ObjectKCL>(field, "ObjectBulldozer");
    nb::class_<Field::ObjectCarA, Field::ObjectCollidable>(field, "ObjectCarA");
    nb::class_<Field::ObjectCarTGE, Field::ObjectCollidable>(field, "ObjectCarTGE")
            .KINOKO_PROP(Field::ObjectCarTGE, "squashed", squashed);
    nb::class_<Field::ObjectChoropu, Field::ObjectCollidable>(field, "ObjectChoropu");
    nb::class_<Field::ObjectChoropuGround, Field::ObjectCollidable>(field, "ObjectChoropuGround")
            .KINOKO_PROP(Field::ObjectChoropuGround, "height", height);
    nb::class_<Field::ObjectChoropuHoll, Field::ObjectCollidable>(field, "ObjectChoropuHoll");
    nb::class_<Field::ObjectCrane, Field::ObjectKCL>(field, "ObjectCrane");
    nb::class_<Field::ObjectEscalator, Field::ObjectKCL>(field, "ObjectEscalator");
    nb::class_<Field::ObjectFireSnake, Field::ObjectProjectile>(field, "ObjectFireSnake");
    nb::class_<Field::ObjectFireSnakeV, Field::ObjectFireSnake>(field, "ObjectFireSnakeV");
    nb::class_<Field::ObjectFlamePoleFoot, Field::ObjectKCL>(field, "ObjectFlamePoleFoot");
    nb::class_<Field::ObjectHanachanBody, Field::ObjectHanachanPart>(field, "ObjectHanachanBody");
    nb::class_<Field::ObjectHanachanHead, Field::ObjectHanachanPart>(field, "ObjectHanachanHead");
    nb::class_<Field::ObjectHeyhoBall, Field::ObjectProjectile>(field, "ObjectHeyhoBall");
    nb::class_<Field::ObjectHeyhoShip, Field::ObjectProjectileLauncher>(field, "ObjectHeyhoShip");
    nb::class_<Field::ObjectHeyhoShipManager, Field::ObjectSniper>(field, "ObjectHeyhoShipManager");
    nb::class_<Field::ObjectPoihana, Field::ObjectPoihanaBase>(field, "ObjectPoihana");
    nb::class_<Field::ObjectWoodbox, Field::ObjectBreakable>(field, "ObjectWoodbox");
    nb::class_<Field::ObjectWoodboxWSub, Field::ObjectWoodbox>(field, "ObjectWoodboxWSub");
    nb::class_<Field::ObjectBirdFollower, Field::ObjectBirdLeader>(field, "ObjectBirdFollower");
}

} // namespace Kinoko::Bindings
