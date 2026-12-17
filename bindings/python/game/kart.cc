// source/game/kart -> kinoko.kart

#include "Bindings.hh"

#include <game/kart/CollisionGroup.hh>
#include <game/kart/KartAction.hh>
#include <game/kart/KartBody.hh>
#include <game/kart/KartBoost.hh>
#include <game/kart/KartCollide.hh>
#include <game/kart/KartDynamics.hh>
#include <game/kart/KartHalfPipe.hh>
#include <game/kart/KartJump.hh>
#include <game/kart/KartMove.hh>
#include <game/kart/KartObject.hh>
#include <game/kart/KartObjectManager.hh>
#include <game/kart/KartParam.hh>
#include <game/kart/KartPhysics.hh>
#include <game/kart/KartPullPath.hh>
#include <game/kart/KartScale.hh>
#include <game/kart/KartState.hh>
#include <game/kart/KartSub.hh>
#include <game/kart/KartSuspensionPhysics.hh>
#include <game/kart/Status.hh>

#include <game/system/KPadController.hh>

#include <nanobind/stl/array.h>
#include <nanobind/stl/optional.h>

#include <vector>

namespace Kinoko::Bindings {

namespace {

/// The named members of each flag enum, collected from their bindings in BindKart(). Only these
/// bits are reported when a bitfield is turned into a set (the status has 160 bits, for example).
std::vector<Kart::eStatus> s_statusFlags;
std::vector<Kart::KartCollide::eSurfaceFlags> s_surfaceFlags;
std::vector<Kart::KartAction::eFlags> s_actionFlags;
std::vector<Kart::KartMove::eFlags> s_moveFlags;
std::vector<Kart::KartMove::ePadType> s_padTypes;
std::vector<Field::KColType> s_kclTypes;
std::vector<System::Trick> s_tricks;

/// Checks a tire or wheel index, since Kinoko doesn't
void CheckTireIdx(const Kart::KartObjectProxy &kart, u16 idx) {
    if (idx >= kart.tireCount()) {
        throw std::out_of_range("Tire index out of range (see tire_count)");
    }
}

/// Shared by the classes with a `status()`: @ref KartObjectProxy and @ref KartState
template <typename T>
bool HasStatus(const T &self, Kart::eStatus flag) {
    return self.status().onBit(flag);
}

template <typename T>
nb::typed<nb::set, Kart::eStatus> StatusFlags(const T &self) {
    return FlagSet(self.status(), s_statusFlags);
}

bool HasSurfaceFlag(const Kart::KartCollide &self, Kart::KartCollide::eSurfaceFlags flag) {
    return self.surfaceFlags().onBit(flag);
}

nb::typed<nb::set, Kart::KartCollide::eSurfaceFlags> SurfaceFlags(const Kart::KartCollide &self) {
    return FlagSet(self.surfaceFlags(), s_surfaceFlags);
}

bool HasActionFlag(const Kart::KartAction &self, Kart::KartAction::eFlags flag) {
    return self.flags().onBit(flag);
}

nb::typed<nb::set, Kart::KartAction::eFlags> ActionFlags(const Kart::KartAction &self) {
    return FlagSet(self.flags(), s_actionFlags);
}

bool HasMoveFlag(const Kart::KartMove &self, Kart::KartMove::eFlags flag) {
    return self.flags().onBit(flag);
}

nb::typed<nb::set, Kart::KartMove::eFlags> MoveFlags(const Kart::KartMove &self) {
    return FlagSet(self.flags(), s_moveFlags);
}

bool HasPadType(const Kart::KartMove &self, Kart::KartMove::ePadType type) {
    return self.padType().onBit(type);
}

nb::typed<nb::set, Kart::KartMove::ePadType> PadTypes(const Kart::KartMove &self) {
    return FlagSet(self.padType(), s_padTypes);
}

bool HasClosestFloorFlag(const Kart::CollisionData &self, Field::KColType type) {
    return self.closestFloorFlags.onBit(type);
}

nb::typed<nb::set, Field::KColType> ClosestFloorFlags(const Kart::CollisionData &self) {
    return FlagSet(self.closestFloorFlags, s_kclTypes);
}

EGG::Vector3f WheelPos(const Kart::KartObjectProxy &self, u16 idx) {
    CheckTireIdx(self, idx);
    return self.wheelPos(idx);
}

EGG::Vector3f WheelEdgePos(const Kart::KartObjectProxy &self, u16 idx) {
    CheckTireIdx(self, idx);
    return self.wheelEdgePos(idx);
}

const Kart::WheelPhysics *TirePhysics(const Kart::KartObjectProxy &self, u16 idx) {
    CheckTireIdx(self, idx);
    return self.tirePhysics(idx);
}

/// Kinoko doesn't initialize @ref KartJump::m_nextTrick, so it holds leftover memory until the
/// first trick input
std::optional<System::Trick> NextTrick(const Kart::KartJump &self) {
    System::Trick trick = self.nextTrick();
    if (std::find(s_tricks.begin(), s_tricks.end(), trick) == s_tricks.end()) {
        return std::nullopt;
    }
    return trick;
}

const Kart::KartSuspensionPhysics *SuspensionPhysics(const Kart::KartObjectProxy &self, u16 idx) {
    CheckTireIdx(self, idx);
    return self.suspensionPhysics(idx);
}

const Kart::CollisionData *TireCollisionData(const Kart::KartObjectProxy &self, u16 idx) {
    CheckTireIdx(self, idx);
    return &self.collisionData(idx);
}

/// Kinoko only has a non-const getter
Kart::CollisionGroup *PhysicsHitboxGroup(Kart::KartPhysics &self) {
    return self.hitboxGroup();
}

/// Kinoko only has a non-const getter
Kart::Hitbox *GroupHitbox(Kart::CollisionGroup &self, u16 idx) {
    if (idx >= self.hitboxCount()) {
        throw std::out_of_range("Hitbox index out of range (see hitbox_count)");
    }
    return &self.hitbox(idx);
}

std::array<EGG::Vector3f, 2> BspCuboids(const Kart::BSP &self) {
    return {self.cuboids[0], self.cuboids[1]};
}

/// Kinoko stores this as `1.0f` or `0.0f`
bool IsOvertravel(const Kart::WheelPhysics &self) {
    return self.isOvertravel() != 0.0f;
}

Kart::KartObject *KartObject(size_t idx) {
    auto &kartMgr = Singleton<Kart::KartObjectManager>("KartObjectManager");
    CheckPlayerIdx(idx);
    return kartMgr.object(idx);
}

} // namespace

void BindKart(nb::module_ &kart) {
    nb::enum_<Kart::eStatus> statusEnum(kart, "eStatus");
    statusEnum.value("Accelerate", Kart::eStatus::Accelerate)
            .value("Brake", Kart::eStatus::Brake)
            .value("DriftInput", Kart::eStatus::DriftInput)
            .value("DriftManual", Kart::eStatus::DriftManual)
            .value("BeforeRespawn", Kart::eStatus::BeforeRespawn)
            .value("Wall3Collision", Kart::eStatus::Wall3Collision)
            .value("WallCollision", Kart::eStatus::WallCollision)
            .value("HopStart", Kart::eStatus::HopStart)
            .value("AccelerateStart", Kart::eStatus::AccelerateStart)
            .value("GroundStart", Kart::eStatus::GroundStart)
            .value("VehicleBodyFloorCollision", Kart::eStatus::VehicleBodyFloorCollision)
            .value("AnyWheelCollision", Kart::eStatus::AnyWheelCollision)
            .value("AllWheelsCollision", Kart::eStatus::AllWheelsCollision)
            .value("StickLeft", Kart::eStatus::StickLeft)
            .value("WallCollisionStart", Kart::eStatus::WallCollisionStart)
            .value("AirtimeOver20", Kart::eStatus::AirtimeOver20)
            .value("StickyRoad", Kart::eStatus::StickyRoad)
            .value("TouchingGround", Kart::eStatus::TouchingGround)
            .value("Hop", Kart::eStatus::Hop)
            .value("Boost", Kart::eStatus::Boost)
            .value("DisableAcceleration", Kart::eStatus::DisableAcceleration)
            .value("AirStart", Kart::eStatus::AirStart)
            .value("StickRight", Kart::eStatus::StickRight)
            .value("LargeFlipHit", Kart::eStatus::LargeFlipHit)
            .value("MushroomBoost", Kart::eStatus::MushroomBoost)
            .value("SlipdriftBuffered", Kart::eStatus::SlipdriftBuffered)
            .value("DriftAuto", Kart::eStatus::DriftAuto)
            .value("Wheelie", Kart::eStatus::Wheelie)
            .value("JumpPad", Kart::eStatus::JumpPad)
            .value("RampBoost", Kart::eStatus::RampBoost)
            .value("InAction", Kart::eStatus::InAction)
            .value("TriggerRespawn", Kart::eStatus::TriggerRespawn)
            .value("CannonStart", Kart::eStatus::CannonStart)
            .value("InCannon", Kart::eStatus::InCannon)
            .value("TrickStart", Kart::eStatus::TrickStart)
            .value("InATrick", Kart::eStatus::InATrick)
            .value("BoostOffroadInvincibility", Kart::eStatus::BoostOffroadInvincibility)
            .value("HalfPipeRamp", Kart::eStatus::HalfPipeRamp)
            .value("OverZipper", Kart::eStatus::OverZipper)
            .value("JumpPadMushroom", Kart::eStatus::JumpPadMushroom)
            .value("ZipperInvisibleWall", Kart::eStatus::ZipperInvisibleWall)
            .value("ZipperBoost", Kart::eStatus::ZipperBoost)
            .value("ZipperStick", Kart::eStatus::ZipperStick)
            .value("ZipperTrick", Kart::eStatus::ZipperTrick)
            .value("DisableBackwardsAccel", Kart::eStatus::DisableBackwardsAccel)
            .value("RespawnKillY", Kart::eStatus::RespawnKillY)
            .value("Burnout", Kart::eStatus::Burnout)
            .value("TrickRot", Kart::eStatus::TrickRot)
            .value("JumpPadMushroomVelYInc", Kart::eStatus::JumpPadMushroomVelYInc)
            .value("ChargingSSMT", Kart::eStatus::ChargingSSMT)
            .value("RejectRoad", Kart::eStatus::RejectRoad)
            .value("RejectRoadTrigger", Kart::eStatus::RejectRoadTrigger)
            .value("Trickable", Kart::eStatus::Trickable)
            .value("WheelieRot", Kart::eStatus::WheelieRot)
            .value("SkipWheelCalc", Kart::eStatus::SkipWheelCalc)
            .value("JumpPadMushroomTrigger", Kart::eStatus::JumpPadMushroomTrigger)
            .value("Shocked", Kart::eStatus::Shocked)
            .value("MovingWaterStickyRoad", Kart::eStatus::MovingWaterStickyRoad)
            .value("NoSparkInvisibleWall", Kart::eStatus::NoSparkInvisibleWall)
            .value("CollidingOffroad", Kart::eStatus::CollidingOffroad)
            .value("InRespawn", Kart::eStatus::InRespawn)
            .value("AfterRespawn", Kart::eStatus::AfterRespawn)
            .value("Crushed", Kart::eStatus::Crushed)
            .value("JumpPadFixedSpeed", Kart::eStatus::JumpPadFixedSpeed)
            .value("MovingWaterDecaySpeed", Kart::eStatus::MovingWaterDecaySpeed)
            .value("JumpPadDisableYsusForce", Kart::eStatus::JumpPadDisableYsusForce)
            .value("ZipperBypassInvisWall", Kart::eStatus::ZipperBypassInvisWall)
            .value("SoftWallSuspension", Kart::eStatus::SoftWallSuspension)
            .value("SoftWallPush", Kart::eStatus::SoftWallPush)
            .value("SoftWallUnlockRotation", Kart::eStatus::SoftWallUnlockRotation)
            .value("HWG", Kart::eStatus::HWG)
            .value("AfterCannon", Kart::eStatus::AfterCannon)
            .value("ActionMidZipper", Kart::eStatus::ActionMidZipper)
            .value("ChargeStartBoost", Kart::eStatus::ChargeStartBoost)
            .value("MovingWaterVertical", Kart::eStatus::MovingWaterVertical)
            .value("EndHalfPipe", Kart::eStatus::EndHalfPipe)
            .value("AutoDrift", Kart::eStatus::AutoDrift);

    s_statusFlags = EnumMembers<Kart::eStatus>(statusEnum);
    s_kclTypes = EnumMembers<Field::KColType>(nb::type<Field::KColType>()); // Bound by BindField()
    s_tricks = EnumMembers<System::Trick>(nb::type<System::Trick>());       // Bound by BindSystem()

    nb::enum_<Kart::TrickType>(kart, "TrickType")
            .value("StuntTrickBasic", Kart::TrickType::StuntTrickBasic)
            .value("BikeFlipTrickNose", Kart::TrickType::BikeFlipTrickNose)
            .value("BikeFlipTrickTail", Kart::TrickType::BikeFlipTrickTail)
            .value("FlipTrickYLeft", Kart::TrickType::FlipTrickYLeft)
            .value("FlipTrickYRight", Kart::TrickType::FlipTrickYRight)
            .value("KartFlipTrickZ", Kart::TrickType::KartFlipTrickZ)
            .value("BikeSideStuntTrick", Kart::TrickType::BikeSideStuntTrick);

    nb::enum_<Kart::TrickVariant>(kart, "TrickVariant")
            .value("StuntTrick", Kart::TrickVariant::StuntTrick)
            .value("SingleFlipTrick", Kart::TrickVariant::SingleFlipTrick)
            .value("DoubleFlipTrick", Kart::TrickVariant::DoubleFlipTrick);

    // KartJump and KartScale don't publicly derive from KartObjectProxy, so they have no Python
    // base
    nb::class_<Kart::KartJump>(kart, "KartJump",
            "Tricks. Kinoko sets the per-trick values when a trick starts, so before the first "
            "trick they may hold leftover memory")
            .KINOKO_PROP(Kart::KartJump, "is_boost_ramp_enabled", isBoostRampEnabled)
            .def_prop_ro(
                    "type", [](const Kart::KartJump &self) { return self.type(); },
                    "The current trick's type. Outside a trick (see eStatus.InATrick) this is "
                    "StuntTrickBasic.")
            .def_prop_ro(
                    "variant", [](const Kart::KartJump &self) { return self.variant(); },
                    "The current trick's variant. Outside a trick (see eStatus.InATrick) this is "
                    "the last trick's variant.")
            .KINOKO_PROP(Kart::KartJump, "trick_delay", trickDelay)
            .def_prop_ro("next_trick", &NextTrick,
                    "The last trick input received, or None before the first one (Kinoko leaves "
                    "it unset until then)")
            .KINOKO_PROP(Kart::KartJump, "angle", angle)
            .KINOKO_PROP(Kart::KartJump, "target_angle", targetAngle)
            .KINOKO_PROP(Kart::KartJump, "rot_speed", rotSpeed)
            .KINOKO_PROP(Kart::KartJump, "rot_sign", rotSign)
            .KINOKO_PROP(Kart::KartJump, "decay_rate", decayRate)
            .KINOKO_PROP(Kart::KartJump, "decay_rate_delta", decayRateDelta)
            .KINOKO_PROP(Kart::KartJump, "rot", rot)
            .KINOKO_PROP(Kart::KartJump, "leniency_timer", leniencyTimer)
            .KINOKO_REF_PROP(Kart::KartJump, "properties", properties);

    nb::class_<Kart::KartJump::TrickProperties>(kart, "TrickProperties")
            .def_ro("init_rot_speed", &Kart::KartJump::TrickProperties::initRotSpeed)
            .def_ro("min_rot_speed", &Kart::KartJump::TrickProperties::minRotSpeed)
            .def_ro("min_decay_rate", &Kart::KartJump::TrickProperties::minDecayRate)
            .def_ro("init_decay_rate_delta", &Kart::KartJump::TrickProperties::initDecayRateDelta);

    nb::class_<Kart::KartHalfPipe> halfPipe(kart, "KartHalfPipe",
            "Half-pipe zippers. Kinoko sets the trick and launch values when the kart leaves a "
            "half-pipe, so before the first one they may hold leftover memory");

    nb::enum_<Kart::KartHalfPipe::StuntType>(halfPipe, "StuntType")
            .value("NoStunt", Kart::KartHalfPipe::StuntType::None)
            .value("Backflip", Kart::KartHalfPipe::StuntType::Backflip)
            .value("Frontflip", Kart::KartHalfPipe::StuntType::Frontflip)
            .value("Side360", Kart::KartHalfPipe::StuntType::Side360)
            .value("Backside", Kart::KartHalfPipe::StuntType::Backside)
            .value("Frontside", Kart::KartHalfPipe::StuntType::Frontside)
            .value("Side720", Kart::KartHalfPipe::StuntType::Side720);

    halfPipe.KINOKO_PROP(Kart::KartHalfPipe, "touching_zipper", touchingZipper)
            .KINOKO_PROP(Kart::KartHalfPipe, "stunt", stunt)
            .KINOKO_PROP(Kart::KartHalfPipe, "trick", trick)
            .KINOKO_PROP(Kart::KartHalfPipe, "stunt_rot", stuntRot)
            .KINOKO_PROP(Kart::KartHalfPipe, "launch_rot", launchRot)
            .KINOKO_PROP(Kart::KartHalfPipe, "rot_sign", rotSign)
            .KINOKO_PROP(Kart::KartHalfPipe, "next_sign", nextSign)
            .KINOKO_PROP(Kart::KartHalfPipe, "leniency_timer", leniencyTimer)
            .KINOKO_PROP(Kart::KartHalfPipe, "attempted_trick_timer", attemptedTrickTimer)
            .KINOKO_PROP(Kart::KartHalfPipe, "landing_boost_delay_timer", landingBoostDelayTimer)
            .KINOKO_PROP(Kart::KartHalfPipe, "last_pos", lastPos);

    nb::class_<Kart::KartScale> scale(kart, "KartScale");

    nb::enum_<Kart::KartScale::CrushState>(scale, "CrushState")
            .value("NoCrush", Kart::KartScale::CrushState::None)
            .value("Crush", Kart::KartScale::CrushState::Crush)
            .value("Uncrush", Kart::KartScale::CrushState::Uncrush);

    nb::enum_<Kart::KartScale::ThunderScaleType>(scale, "ThunderScaleType")
            .value("NoScale", Kart::KartScale::ThunderScaleType::None)
            .value("ScaleUp", Kart::KartScale::ThunderScaleType::ScaleUp)
            .value("ScaleDown", Kart::KartScale::ThunderScaleType::ScaleDown)
            .value("ScaleMegaUp", Kart::KartScale::ThunderScaleType::ScaleMegaUp)
            .value("ScaleMegaDown", Kart::KartScale::ThunderScaleType::ScaleMegaDown);

    scale.KINOKO_PROP(Kart::KartScale, "shrink_scale", shrinkScale)
            .KINOKO_PROP(Kart::KartScale, "press_scale", pressScale)
            .KINOKO_PROP(Kart::KartScale, "shrink_type", shrinkType)
            .KINOKO_PROP(Kart::KartScale, "is_calc_shrink", isCalcShrink)
            .KINOKO_PROP(Kart::KartScale, "shrink_anm_frame", shrinkAnmFrame)
            .KINOKO_PROP(Kart::KartScale, "crush_state", crushState)
            .KINOKO_PROP(Kart::KartScale, "is_calc_crush", isCalcCrush)
            .KINOKO_PROP(Kart::KartScale, "uncrush_anm_frame", uncrushAnmFrame);

    nb::class_<Kart::WheelPhysics>(kart, "WheelPhysics")
            .KINOKO_PROP(Kart::WheelPhysics, "pos", pos)
            .KINOKO_PROP(Kart::WheelPhysics, "last_top_diff", lastTopDiff)
            .KINOKO_PROP(Kart::WheelPhysics, "susp_travel", suspTravel)
            .KINOKO_PROP(Kart::WheelPhysics, "topmost_pos", topmostPos)
            .KINOKO_PROP(Kart::WheelPhysics, "rel_vel", relVel)
            .KINOKO_PROP(Kart::WheelPhysics, "wheel_edge_pos", wheelEdgePos)
            .KINOKO_PTR_PROP(Kart::WheelPhysics, "hitbox_group", hitboxGroup)
            .KINOKO_PROP(Kart::WheelPhysics, "effective_radius", effectiveRadius)
            .def_prop_ro("is_overtravel", &IsOvertravel)
            .KINOKO_PROP(Kart::WheelPhysics, "last_pos", lastPos)
            .KINOKO_PROP(Kart::WheelPhysics, "col_vel", colVel)
            .KINOKO_PROP(Kart::WheelPhysics, "target_effective_radius", targetEffectiveRadius);

    nb::class_<Kart::KartSuspensionPhysics> suspPhysics(kart, "KartSuspensionPhysics");

    nb::enum_<Kart::KartSuspensionPhysics::TireType>(suspPhysics, "TireType")
            .value("Kart", Kart::KartSuspensionPhysics::TireType::Kart)
            .value("KartReflected", Kart::KartSuspensionPhysics::TireType::KartReflected)
            .value("Bike", Kart::KartSuspensionPhysics::TireType::Bike);

    suspPhysics.KINOKO_PROP(Kart::KartSuspensionPhysics, "tire_type", tireType)
            .KINOKO_PROP(Kart::KartSuspensionPhysics, "max_travel_scaled", maxTravelScaled)
            .KINOKO_PROP(Kart::KartSuspensionPhysics, "bottom_dir", bottomDir);

    nb::class_<Kart::KartBurnout>(kart, "KartBurnout",
            "Start boost burnouts. Kinoko sets timer, phase and amplitude when a burnout "
            "starts, so they only mean something while is_active is True")
            .KINOKO_PROP(Kart::KartBurnout, "yaw", yaw)
            .KINOKO_PROP(Kart::KartBurnout, "is_active", isActive)
            .KINOKO_PROP(Kart::KartBurnout, "timer", timer)
            .KINOKO_PROP(Kart::KartBurnout, "phase", phase)
            .KINOKO_PROP(Kart::KartBurnout, "amplitude", amplitude);

    // Parameters loaded for the character and vehicle, which don't change during a race
    nb::class_<Kart::BSP> bsp(kart, "BSP");

    nb::class_<Kart::BSP::Hitbox>(bsp, "Hitbox")
            .def_ro("enable", &Kart::BSP::Hitbox::enable)
            .def_ro("position", &Kart::BSP::Hitbox::position)
            .def_ro("radius", &Kart::BSP::Hitbox::radius)
            .def_ro("walls_only", &Kart::BSP::Hitbox::wallsOnly);

    nb::class_<Kart::BSP::Wheel>(bsp, "Wheel")
            .def_ro("enable", &Kart::BSP::Wheel::enable)
            .def_ro("spring_stiffness", &Kart::BSP::Wheel::springStiffness)
            .def_ro("damping_factor", &Kart::BSP::Wheel::dampingFactor)
            .def_ro("max_travel", &Kart::BSP::Wheel::maxTravel)
            .def_ro("spring_top", &Kart::BSP::Wheel::springTop)
            .def_ro("x_rot", &Kart::BSP::Wheel::xRot)
            .def_ro("wheel_radius", &Kart::BSP::Wheel::wheelRadius)
            .def_ro("sphere_radius", &Kart::BSP::Wheel::sphereRadius);

    bsp.def_ro("offset_y", &Kart::BSP::offsetY)
            .def_ro("hitboxes", &Kart::BSP::hitboxes)
            .def_prop_ro("cuboids", &BspCuboids)
            .def_ro("ang_vel0_factor", &Kart::BSP::angVel0Factor)
            .def_ro("wheels", &Kart::BSP::wheels)
            .def_ro("rumble_height", &Kart::BSP::rumbleHeight)
            .def_ro("rumble_speed", &Kart::BSP::rumbleSpeed);

    nb::class_<Kart::KartCameraParam>(kart, "KartCameraParam")
            .def_ro("fov", &Kart::KartCameraParam::fov)
            .def_ro("dist", &Kart::KartCameraParam::dist)
            .def_ro("pos_y", &Kart::KartCameraParam::posY)
            .def_ro("target_pos_y", &Kart::KartCameraParam::targetPosY);

    nb::class_<Kart::KartParam> param(kart, "KartParam");

    nb::class_<Kart::KartParam::BikeDisp>(param, "BikeDisp")
            .def_ro("camera_dist_y", &Kart::KartParam::BikeDisp::m_cameraDistY)
            .def_ro("handle_pos", &Kart::KartParam::BikeDisp::m_handlePos)
            .def_ro("handle_rot", &Kart::KartParam::BikeDisp::m_handleRot);

    nb::class_<Kart::KartParam::KartDisp>(param, "KartDisp")
            .def_ro("camera_dist_y", &Kart::KartParam::KartDisp::m_cameraDistY);

    nb::class_<Kart::KartParam::Stats> stats(param, "Stats");

    nb::enum_<Kart::KartParam::Stats::Body>(stats, "Body")
            .value("Four_Wheel_Kart", Kart::KartParam::Stats::Body::Four_Wheel_Kart)
            .value("Handle_Relative_Bike", Kart::KartParam::Stats::Body::Handle_Relative_Bike)
            .value("Vehicle_Relative_Bike", Kart::KartParam::Stats::Body::Vehicle_Relative_Bike)
            .value("Three_Wheel_Kart", Kart::KartParam::Stats::Body::Three_Wheel_Kart);

    nb::enum_<Kart::KartParam::Stats::DriftType>(stats, "DriftType")
            .value("Outside_Drift_Kart", Kart::KartParam::Stats::DriftType::Outside_Drift_Kart)
            .value("Outside_Drift_Bike", Kart::KartParam::Stats::DriftType::Outside_Drift_Bike)
            .value("Inside_Drift_Bike", Kart::KartParam::Stats::DriftType::Inside_Drift_Bike);

    // The unused padding fields (_00c, _170, ...) are left out
    stats.def_ro("body", &Kart::KartParam::Stats::body)
            .def_ro("drift_type", &Kart::KartParam::Stats::driftType)
            .def_ro("weight_class", &Kart::KartParam::Stats::weightClass)
            .def_ro("weight", &Kart::KartParam::Stats::weight)
            .def_ro("bump_deviation_level", &Kart::KartParam::Stats::bumpDeviationLevel)
            .def_ro("speed", &Kart::KartParam::Stats::speed)
            .def_ro("turning_speed", &Kart::KartParam::Stats::turningSpeed)
            .def_ro("tilt", &Kart::KartParam::Stats::tilt)
            .def_ro("acceleration_standard_a", &Kart::KartParam::Stats::accelerationStandardA)
            .def_ro("acceleration_standard_t", &Kart::KartParam::Stats::accelerationStandardT)
            .def_ro("acceleration_drift_a", &Kart::KartParam::Stats::accelerationDriftA)
            .def_ro("acceleration_drift_t", &Kart::KartParam::Stats::accelerationDriftT)
            .def_ro("handling_manual_tightness", &Kart::KartParam::Stats::handlingManualTightness)
            .def_ro("handling_automatic_tightness",
                    &Kart::KartParam::Stats::handlingAutomaticTightness)
            .def_ro("handling_reactivity", &Kart::KartParam::Stats::handlingReactivity)
            .def_ro("drift_manual_tightness", &Kart::KartParam::Stats::driftManualTightness)
            .def_ro("drift_automatic_tightness", &Kart::KartParam::Stats::driftAutomaticTightness)
            .def_ro("drift_reactivity", &Kart::KartParam::Stats::driftReactivity)
            .def_ro("drift_outside_target_angle", &Kart::KartParam::Stats::driftOutsideTargetAngle)
            .def_ro("drift_outside_decrement", &Kart::KartParam::Stats::driftOutsideDecrement)
            .def_ro("mini_turbo_duration", &Kart::KartParam::Stats::miniTurboDuration)
            .def_ro("kcl_speed", &Kart::KartParam::Stats::kclSpeed)
            .def_ro("kcl_rot", &Kart::KartParam::Stats::kclRot)
            .def_ro("max_normal_force", &Kart::KartParam::Stats::maxNormalForce)
            .def_ro("mega_scale", &Kart::KartParam::Stats::megaScale)
            .def_ro("shrink_scale", &Kart::KartParam::Stats::shrinkScale);

    param.KINOKO_REF_PROP(Kart::KartParam, "bsp", bsp)
            .KINOKO_REF_PROP(Kart::KartParam, "stats", stats)
            .KINOKO_REF_PROP(Kart::KartParam, "bike_disp", bikeDisp)
            .KINOKO_REF_PROP(Kart::KartParam, "kart_disp", kartDisp)
            .KINOKO_REF_PROP(Kart::KartParam, "camera", camera)
            .KINOKO_PROP(Kart::KartParam, "player_idx", playerIdx)
            .KINOKO_PROP(Kart::KartParam, "is_bike", isBike)
            .KINOKO_PROP(Kart::KartParam, "is_vehicle_relative_bike", isVehicleRelativeBike)
            .KINOKO_PROP(Kart::KartParam, "susp_count", suspCount)
            .KINOKO_PROP(Kart::KartParam, "tire_count", tireCount);

    // Collision
    nb::class_<Kart::CollisionData>(kart, "CollisionData")
            .def_ro("tangent_off", &Kart::CollisionData::tangentOff)
            .def_ro("floor_nrm", &Kart::CollisionData::floorNrm)
            .def_ro("wall_nrm", &Kart::CollisionData::wallNrm)
            .def_ro("no_bounce_wall_nrm", &Kart::CollisionData::noBounceWallNrm)
            .def_ro("vel", &Kart::CollisionData::vel)
            .def_ro("rel_pos", &Kart::CollisionData::relPos)
            .def_ro("movement", &Kart::CollisionData::movement)
            .def_ro("road_velocity", &Kart::CollisionData::roadVelocity)
            .def_ro("speed_factor", &Kart::CollisionData::speedFactor)
            .def_ro("rot_factor", &Kart::CollisionData::rotFactor)
            .def("has_closest_floor_flag", &HasClosestFloorFlag, nb::arg("type"),
                    "Checks whether the floor's KCL type mask contains a type")
            .def_prop_ro("closest_floor_flags", &ClosestFloorFlags,
                    "The set of KCL types in the floor's type mask")
            .def_ro("closest_floor_settings", &Kart::CollisionData::closestFloorSettings)
            .def_ro("closest_wall_flags", &Kart::CollisionData::closestWallFlags)
            .def_ro("closest_wall_settings", &Kart::CollisionData::closestWallSettings)
            .def_ro("intensity", &Kart::CollisionData::intensity)
            .def_ro("col_perpendicularity", &Kart::CollisionData::colPerpendicularity)
            .def_ro("is_floor", &Kart::CollisionData::bFloor)
            .def_ro("is_wall", &Kart::CollisionData::bWall)
            .def_ro("is_invisible_wall", &Kart::CollisionData::bInvisibleWall)
            .def_ro("is_trickable", &Kart::CollisionData::bTrickable)
            .def_ro("is_moving_water_momentum", &Kart::CollisionData::bMovingWaterMomentum)
            .def_ro("is_wall3", &Kart::CollisionData::bWall3)
            .def_ro("is_invisible_wall_only", &Kart::CollisionData::bInvisibleWallOnly)
            .def_ro("is_moving_water_decay_speed", &Kart::CollisionData::bMovingWaterDecaySpeed)
            .def_ro("is_soft_wall", &Kart::CollisionData::bSoftWall)
            .def_ro("is_moving_water_sticky_road", &Kart::CollisionData::bMovingWaterStickyRoad)
            .def_ro("is_moving_water_disable_accel", &Kart::CollisionData::bMovingWaterDisableAccel)
            .def_ro("has_road_vel", &Kart::CollisionData::bHasRoadVel)
            .def_ro("is_wall_at_left_closer", &Kart::CollisionData::bWallAtLeftCloser)
            .def_ro("is_wall_at_right_closer", &Kart::CollisionData::bWallAtRightCloser)
            .def_ro("is_moving_water_vertical", &Kart::CollisionData::bMovingWaterVertical);

    nb::class_<Kart::Hitbox>(kart, "Hitbox")
            .KINOKO_PTR_PROP(Kart::Hitbox, "bsp_hitbox", bspHitbox)
            .KINOKO_PROP(Kart::Hitbox, "world_pos", worldPos)
            .KINOKO_PROP(Kart::Hitbox, "last_pos", lastPos)
            .KINOKO_PROP(Kart::Hitbox, "rel_pos", relPos)
            .KINOKO_PROP(Kart::Hitbox, "radius", radius);

    nb::class_<Kart::CollisionGroup>(kart, "CollisionGroup")
            .KINOKO_PROP(Kart::CollisionGroup, "bounding_radius", boundingRadius)
            .KINOKO_PROP(Kart::CollisionGroup, "hitbox_count", hitboxCount)
            .def("hitbox", &GroupHitbox, nb::arg("idx"), nb::rv_policy::reference)
            .KINOKO_REF_PROP(Kart::CollisionGroup, "collision_data", collisionData)
            .KINOKO_PROP(Kart::CollisionGroup, "hitbox_scale", hitboxScale);

    nb::class_<Kart::KartPullPath>(kart, "KartPullPath")
            .KINOKO_PROP(Kart::KartPullPath, "incoming_idx", incomingIdx)
            .KINOKO_PROP(Kart::KartPullPath, "pull_direction", pullDirection)
            .KINOKO_PROP(Kart::KartPullPath, "pull_speed", pullSpeed)
            .KINOKO_PROP(Kart::KartPullPath, "max_pull_speed", maxPullSpeed)
            .KINOKO_PROP(Kart::KartPullPath, "road_speed_decay", roadSpeedDecay)
            .KINOKO_PROP(Kart::KartPullPath, "area_id", areaId);

    nb::class_<Kart::KartCollide> collide(kart, "KartCollide");

    nb::enum_<Kart::KartCollide::eSurfaceFlags> surfaceEnum(collide, "eSurfaceFlags");
    surfaceEnum.value("Wall", Kart::KartCollide::eSurfaceFlags::Wall)
            .value("SolidOOB", Kart::KartCollide::eSurfaceFlags::SolidOOB)
            .value("ObjectWall", Kart::KartCollide::eSurfaceFlags::ObjectWall)
            .value("ObjectWall3", Kart::KartCollide::eSurfaceFlags::ObjectWall3)
            .value("BoostRamp", Kart::KartCollide::eSurfaceFlags::BoostRamp)
            .value("Offroad", Kart::KartCollide::eSurfaceFlags::Offroad)
            .value("Trickable", Kart::KartCollide::eSurfaceFlags::Trickable)
            .value("NotTrickable", Kart::KartCollide::eSurfaceFlags::NotTrickable)
            .value("EndHalfPipe", Kart::KartCollide::eSurfaceFlags::EndHalfPipe);
    s_surfaceFlags = EnumMembers<Kart::KartCollide::eSurfaceFlags>(surfaceEnum);

    collide.KINOKO_REF_PROP(Kart::KartCollide, "pull_path", pullPath)
            .KINOKO_PROP(Kart::KartCollide, "bounding_radius", boundingRadius)
            .KINOKO_PROP(Kart::KartCollide, "floor_moment_rate", floorMomentRate)
            .def("has_surface_flag", &HasSurfaceFlag, nb::arg("flag"),
                    "Checks whether a surface flag is set")
            .def_prop_ro("surface_flags", &SurfaceFlags, "The set of surface flags that are set")
            .KINOKO_PROP(Kart::KartCollide, "tangent_off", tangentOff)
            .KINOKO_PROP(Kart::KartCollide, "movement", movement)
            .KINOKO_PROP(Kart::KartCollide, "sum_hitbox_bottom_height_soft_wall",
                    sumHitboxBottomHeightSoftWall)
            .KINOKO_PROP(Kart::KartCollide, "num_soft_wall_collisions", numSoftWallCollisions)
            .KINOKO_PROP(Kart::KartCollide, "sum_hitbox_bottom_height_floor_only",
                    sumHitboxBottomHeightFloorOnly)
            .KINOKO_PROP(Kart::KartCollide, "num_floor_only_collisions", numFloorOnlyCollisions)
            .KINOKO_PROP(Kart::KartCollide, "col_perpendicularity", colPerpendicularity)
            .KINOKO_PROP(Kart::KartCollide, "respawn_timer", respawnTimer)
            .KINOKO_PROP(Kart::KartCollide, "solid_oob_timer", solidOobTimer)
            .KINOKO_PROP(Kart::KartCollide, "shrink_timer", shrinkTimer)
            .KINOKO_PROP(Kart::KartCollide, "pole_ang_vel_timer", poleAngVelTimer)
            .KINOKO_PROP(Kart::KartCollide, "pole_yaw", poleYaw)
            .KINOKO_PROP(Kart::KartCollide, "total_reaction_wall_nrm", totalReactionWallNrm)
            .KINOKO_PROP(Kart::KartCollide, "smoothed_back", smoothedBack);

    nb::enum_<Kart::Action>(kart, "Action")
            .value("NoAction", Kart::Action::None)
            .value("SpinOnce", Kart::Action::SpinOnce)
            .value("SpinTwice", Kart::Action::SpinTwice)
            .value("ForwardLaunch", Kart::Action::ForwardLaunch)
            .value("AwayFlipOnce", Kart::Action::AwayFlipOnce)
            .value("AwayFlipTwice", Kart::Action::AwayFlipTwice)
            .value("Sideways", Kart::Action::Sideways)
            .value("LaunchSpinLoseItem", Kart::Action::LaunchSpinLoseItem)
            .value("ExplosionLoseItem", Kart::Action::ExplosionLoseItem)
            .value("HighLaunchLoseItem", Kart::Action::HighLaunchLoseItem)
            .value("FireSpin", Kart::Action::FireSpin)
            .value("LongCrushLoseItem", Kart::Action::LongCrushLoseItem)
            .value("ShortCrushLoseItem", Kart::Action::ShortCrushLoseItem)
            .value("SpinShrink", Kart::Action::SpinShrink)
            .value("CrushRespawn", Kart::Action::CrushRespawn);

    nb::class_<Kart::KartAction> action(kart, "KartAction",
            "Spinouts, launches and crushes. Kinoko sets the per-action values when an action "
            "starts, so while current_action is NoAction they may hold leftover memory");

    nb::enum_<Kart::KartAction::eFlags> actionEnum(action, "eFlags");
    actionEnum.value("Landing", Kart::KartAction::eFlags::Landing)
            .value("FlipBounce", Kart::KartAction::eFlags::FlipBounce)
            .value("Rotating", Kart::KartAction::eFlags::Rotating)
            .value("LandingFromFlip", Kart::KartAction::eFlags::LandingFromFlip);
    s_actionFlags = EnumMembers<Kart::KartAction::eFlags>(actionEnum);

    action.def("has_flag", &HasActionFlag, nb::arg("flag"), "Checks whether an action flag is set")
            .def_prop_ro("flags", &ActionFlags, "The set of action flags that are set")
            .KINOKO_PROP(Kart::KartAction, "current_action", currentAction)
            .KINOKO_PROP(Kart::KartAction, "frame", frame)
            .KINOKO_PROP(Kart::KartAction, "priority", priority)
            .KINOKO_PROP(Kart::KartAction, "crush_action_duration", crushActionDuration)
            .KINOKO_PROP(Kart::KartAction, "rot_angle", rotAngle)
            .KINOKO_PROP(Kart::KartAction, "rot_ang_vel", rotAngVel)
            .KINOKO_PROP(Kart::KartAction, "final_rot_angle", finalRotAngle)
            .KINOKO_PROP(Kart::KartAction, "rotation", rotation)
            .KINOKO_PROP(Kart::KartAction, "rot_axis", rotAxis)
            .KINOKO_PROP(Kart::KartAction, "rotation_side", rotationSide)
            .KINOKO_PROP(Kart::KartAction, "decay_rate", decayRate)
            .KINOKO_PROP(Kart::KartAction, "decay_rate_delta", decayRateDelta)
            .KINOKO_PROP(Kart::KartAction, "pitch", pitch)
            .KINOKO_PROP(Kart::KartAction, "pitch_rot_vel", pitchRotVel)
            .KINOKO_PROP(Kart::KartAction, "pitch_traveled", pitchTraveled)
            .KINOKO_PROP(Kart::KartAction, "wobble_phase", wobblePhase)
            .KINOKO_PROP(Kart::KartAction, "flip_bounce_frames", flipBounceFrames)
            .KINOKO_PROP(Kart::KartAction, "landing_rot_angle", landingRotAngle)
            .KINOKO_PROP(Kart::KartAction, "ground_start_launch_timer", groundStartLaunchTimer)
            .KINOKO_PROP(Kart::KartAction, "launch_dir", launchDir)
            .KINOKO_PROP(Kart::KartAction, "hit_depth", hitDepth)
            .KINOKO_PROP(Kart::KartAction, "collider_velocity", colliderVelocity)
            .KINOKO_PROP(Kart::KartAction, "up", up);

    // Physics
    nb::class_<Kart::KartPhysics>(kart, "KartPhysics")
            .KINOKO_PTR_PROP(Kart::KartPhysics, "dynamics", dynamics)
            .KINOKO_PROP(Kart::KartPhysics, "pose", pose)
            .def_prop_ro("hitbox_group", &PhysicsHitboxGroup, nb::rv_policy::reference)
            .KINOKO_PROP(Kart::KartPhysics, "x_axis", xAxis)
            .KINOKO_PROP(Kart::KartPhysics, "y_axis", yAxis)
            .KINOKO_PROP(Kart::KartPhysics, "z_axis", zAxis)
            .KINOKO_PROP(Kart::KartPhysics, "pos", pos)
            .KINOKO_PROP(Kart::KartPhysics, "half_length", halfLength)
            .KINOKO_PROP(Kart::KartPhysics, "velocity", velocity)
            .KINOKO_PROP(Kart::KartPhysics, "moving_obj_vel", movingObjVel)
            .KINOKO_PROP(Kart::KartPhysics, "moving_road_vel", movingRoadVel)
            .KINOKO_PROP(Kart::KartPhysics, "decaying_stunt_rot", decayingStuntRot)
            .KINOKO_PROP(Kart::KartPhysics, "instantaneous_stunt_rot", instantaneousStuntRot)
            .KINOKO_PROP(Kart::KartPhysics, "stunt_rot", stuntRot)
            .KINOKO_PROP(Kart::KartPhysics, "decaying_extra_rot", decayingExtraRot)
            .KINOKO_PROP(Kart::KartPhysics, "instantaneous_extra_rot", instantaneousExtraRot)
            .KINOKO_PROP(Kart::KartPhysics, "extra_rot", extraRot);

    nb::class_<Kart::KartBody>(kart, "KartBody")
            .KINOKO_PTR_PROP(Kart::KartBody, "physics", physics)
            .KINOKO_PROP(Kart::KartBody, "sink_depth", sinkDepth)
            .KINOKO_PROP(Kart::KartBody, "lean_angle", leanAngle)
            .KINOKO_PROP(Kart::KartBody, "target_sink_depth", targetSinkDepth);

    nb::class_<Kart::KartSub>(kart, "KartSub")
            .KINOKO_PROP(Kart::KartSub, "susp_scale", suspScale)
            .KINOKO_PROP(Kart::KartSub, "max_susp_overtravel", maxSuspOvertravel)
            .KINOKO_PROP(Kart::KartSub, "min_susp_overtravel", minSuspOvertravel)
            .KINOKO_PROP(Kart::KartSub, "floor_collision_count", floorCollisionCount)
            .KINOKO_PROP(Kart::KartSub, "moving_obj_collision_count", movingObjCollisionCount)
            .KINOKO_PROP(Kart::KartSub, "moving_water_collision_count", movingWaterCollisionCount)
            .KINOKO_PROP(Kart::KartSub, "obj_vel", objVel)
            .KINOKO_PROP(Kart::KartSub, "side_collision_timer", sideCollisionTimer)
            .def_prop_ro("col_perpendicularity", &Kart::KartSub::colPerpendicularity,
                    "Dot product between floor and colliding wall normals. Kinoko only sets it "
                    "on a wall collision, so before the first one it may hold leftover memory");

    nb::class_<Kart::KartBoost> boost(kart, "KartBoost");

    nb::enum_<Kart::KartBoost::Type>(boost, "Type")
            .value("MiniTurbo", Kart::KartBoost::Type::MiniTurbo)
            .value("MushroomAndBoostPanel", Kart::KartBoost::Type::MushroomAndBoostPanel)
            .value("TrickAndZipper", Kart::KartBoost::Type::TrickAndZipper);

    boost.KINOKO_PROP(Kart::KartBoost, "multiplier", multiplier)
            .KINOKO_PROP(Kart::KartBoost, "acceleration", acceleration)
            .def_prop_ro("speed_limit", &Kart::KartBoost::speedLimit,
                    "The maximum speed while boosting, or -1 if there is no limit")
            .def("timer", &Kart::KartBoost::timer, nb::arg("type"),
                    "The remaining frames of a boost type")
            .def("is_active", &Kart::KartBoost::isActive, nb::arg("type"),
                    "Checks whether a boost type is active");

    nb::class_<Kart::KartMove> move(kart, "KartMove");

    nb::enum_<Kart::KartMove::ePadType> padEnum(move, "ePadType");
    padEnum.value("BoostPanel", Kart::KartMove::ePadType::BoostPanel)
            .value("BoostRamp", Kart::KartMove::ePadType::BoostRamp)
            .value("JumpPad", Kart::KartMove::ePadType::JumpPad);
    s_padTypes = EnumMembers<Kart::KartMove::ePadType>(padEnum);

    nb::enum_<Kart::KartMove::eFlags> moveEnum(move, "eFlags");
    moveEnum.value("Respawned", Kart::KartMove::eFlags::Respawned)
            .value("DriftReset", Kart::KartMove::eFlags::DriftReset)
            .value("SsmtCharged", Kart::KartMove::eFlags::SsmtCharged)
            .value("LaunchBoost", Kart::KartMove::eFlags::LaunchBoost)
            .value("SsmtLeeway", Kart::KartMove::eFlags::SsmtLeeway)
            .value("TrickableSurface", Kart::KartMove::eFlags::TrickableSurface)
            .value("WallBounce", Kart::KartMove::eFlags::WallBounce);
    s_moveFlags = EnumMembers<Kart::KartMove::eFlags>(moveEnum);

    nb::enum_<Kart::KartMove::DrivingDirection>(move, "DrivingDirection")
            .value("Forwards", Kart::KartMove::DrivingDirection::Forwards)
            .value("Braking", Kart::KartMove::DrivingDirection::Braking)
            .value("WaitingForBackwards", Kart::KartMove::DrivingDirection::WaitingForBackwards)
            .value("Backwards", Kart::KartMove::DrivingDirection::Backwards);

    // ChargedMt and ChargingSmt share a value, so Python treats ChargingSmt as an alias
    nb::enum_<Kart::KartMove::DriftState>(move, "DriftState")
            .value("NotDrifting", Kart::KartMove::DriftState::NotDrifting)
            .value("ChargingMt", Kart::KartMove::DriftState::ChargingMt)
            .value("ChargedMt", Kart::KartMove::DriftState::ChargedMt)
            .value("ChargingSmt", Kart::KartMove::DriftState::ChargingSmt)
            .value("ChargedSmt", Kart::KartMove::DriftState::ChargedSmt);

    move.KINOKO_PTR_PROP(Kart::KartMove, "jump", jump)
            .KINOKO_PTR_PROP(Kart::KartMove, "kart_scale", kartScale)
            .KINOKO_PTR_PROP(Kart::KartMove, "half_pipe", halfPipe)
            .KINOKO_REF_PROP(Kart::KartMove, "burnout", burnout)
            .KINOKO_REF_PROP(Kart::KartMove, "boost", boost)
            .KINOKO_PROP(Kart::KartMove, "drift_state", driftState)
            .KINOKO_PROP(Kart::KartMove, "mt_charge", mtCharge)
            .KINOKO_PROP(Kart::KartMove, "kcl_speed_factor", kclSpeedFactor)
            .KINOKO_PROP(Kart::KartMove, "kcl_rot_factor", kclRotFactor)
            .KINOKO_PROP(Kart::KartMove, "applied_hop_stick_x", getAppliedHopStickX)
            .KINOKO_PROP(Kart::KartMove, "soft_speed_limit", softSpeedLimit)
            .KINOKO_PROP(Kart::KartMove, "speed", speed)
            .KINOKO_PROP(Kart::KartMove, "acceleration", acceleration)
            .KINOKO_PROP(Kart::KartMove, "scale", scale)
            .KINOKO_PROP(Kart::KartMove, "hard_speed_limit", hardSpeedLimit)
            .KINOKO_PROP(Kart::KartMove, "smoothed_up", smoothedUp)
            .KINOKO_PROP(Kart::KartMove, "up", up)
            .KINOKO_PROP(Kart::KartMove, "total_scale", totalScale)
            .KINOKO_PROP(Kart::KartMove, "hitbox_scale", hitboxScale)
            .KINOKO_PROP(Kart::KartMove, "dir", dir)
            .KINOKO_PROP(Kart::KartMove, "last_dir", lastDir)
            .KINOKO_PROP(Kart::KartMove, "int_vel_dir", intVelDir)
            .KINOKO_PROP(Kart::KartMove, "smoothed_forward", smoothedForward)
            .KINOKO_PROP(Kart::KartMove, "speed_ratio_capped", speedRatioCapped)
            .KINOKO_PROP(Kart::KartMove, "speed_ratio", speedRatio)
            .KINOKO_PROP(Kart::KartMove, "floor_collision_count", floorCollisionCount)
            .KINOKO_PROP(Kart::KartMove, "hop_stick_x", hopStickX)
            .KINOKO_PROP(Kart::KartMove, "hop_pos_y", hopPosY)
            .KINOKO_PROP(Kart::KartMove, "respawn_boost_timer", respawnBoostTimer)
            .KINOKO_PROP(Kart::KartMove, "respawn_post_land_timer", respawnPostLandTimer)
            .KINOKO_PROP(Kart::KartMove, "lean_rot", leanRot)
            .def("has_pad_type", &HasPadType, nb::arg("type"),
                    "Checks whether the kart is interacting with a type of pad or ramp")
            .def_prop_ro("pad_types", &PadTypes,
                    "The set of pad and ramp types the kart is interacting with")
            .def("has_flag", &HasMoveFlag, nb::arg("flag"), "Checks whether a movement flag is set")
            .def_prop_ro("flags", &MoveFlags, "The set of movement flags that are set")
            .KINOKO_PROP(Kart::KartMove, "base_speed", baseSpeed)
            .KINOKO_PROP(Kart::KartMove, "last_speed", lastSpeed)
            .KINOKO_PROP(Kart::KartMove, "speed_drag_multiplier", speedDragMultiplier)
            .KINOKO_PROP(Kart::KartMove, "landing_dir", landingDir)
            .KINOKO_PROP(Kart::KartMove, "dir_diff", dirDiff)
            .KINOKO_PROP(Kart::KartMove, "has_landing_dir", hasLandingDir)
            .KINOKO_PROP(Kart::KartMove, "outside_drift_angle", outsideDriftAngle)
            .KINOKO_PROP(Kart::KartMove, "landing_angle", landingAngle)
            .KINOKO_PROP(Kart::KartMove, "outside_drift_last_dir", outsideDriftLastDir)
            .KINOKO_PROP(Kart::KartMove, "kcl_wheel_speed_factor", kclWheelSpeedFactor)
            .KINOKO_PROP(Kart::KartMove, "kcl_wheel_rot_factor", kclWheelRotFactor)
            .KINOKO_PROP(Kart::KartMove, "hop_frame", hopFrame)
            .KINOKO_PROP(Kart::KartMove, "hop_up", hopUp)
            .KINOKO_PROP(Kart::KartMove, "hop_dir", hopDir)
            .KINOKO_PROP(Kart::KartMove, "diving_rot", divingRot)
            .KINOKO_PROP(Kart::KartMove, "stand_still_boost_rot", standStillBoostRot)
            .KINOKO_PROP(Kart::KartMove, "smt_charge", smtCharge)
            .KINOKO_PROP(Kart::KartMove, "outside_drift_bonus", outsideDriftBonus)
            .KINOKO_PROP(Kart::KartMove, "zipper_boost_timer", zipperBoostTimer)
            .KINOKO_PROP(Kart::KartMove, "zipper_boost_duration", zipperBoostDuration)
            .KINOKO_PROP(Kart::KartMove, "offroad_invincibility_timer", offroadInvincibilityTimer)
            .KINOKO_PROP(Kart::KartMove, "ssmt_charge", ssmtCharge)
            .KINOKO_PROP(Kart::KartMove, "ssmt_leeway_timer", ssmtLeewayTimer)
            .KINOKO_PROP(Kart::KartMove, "ssmt_disable_accel_timer", ssmtDisableAccelTimer)
            .KINOKO_PROP(Kart::KartMove, "real_turn", realTurn)
            .KINOKO_PROP(Kart::KartMove, "weighted_turn", weightedTurn)
            .KINOKO_PROP(Kart::KartMove, "shock_speed_multiplier", shockSpeedMultiplier)
            .KINOKO_PROP(Kart::KartMove, "mushroom_boost_timer", mushroomBoostTimer)
            .KINOKO_PROP(Kart::KartMove, "shock_timer", shockTimer)
            .KINOKO_PROP(Kart::KartMove, "crush_timer", crushTimer)
            .KINOKO_PROP(Kart::KartMove, "non_zipper_airtime", nonZipperAirtime)
            .KINOKO_PROP(Kart::KartMove, "jump_pad_min_speed", jumpPadMinSpeed)
            .KINOKO_PROP(Kart::KartMove, "jump_pad_max_speed", jumpPadMaxSpeed)
            .KINOKO_PROP(Kart::KartMove, "jump_pad_boost_multiplier", jumpPadBoostMultiplier)
            .KINOKO_PROP(Kart::KartMove, "jump_pad_soft_speed_limit", jumpPadSoftSpeedLimit)
            .KINOKO_PROP(Kart::KartMove, "ramp_boost_timer", rampBoostTimer)
            .KINOKO_PROP(Kart::KartMove, "auto_drift_angle", autoDriftAngle)
            .KINOKO_PROP(Kart::KartMove, "auto_drift_start_frame_counter",
                    autoDriftStartFrameCounter)
            .KINOKO_PROP(Kart::KartMove, "cannon_length", cannonLength)
            .KINOKO_PROP(Kart::KartMove, "cannon_entry_pos", cannonEntryPos)
            .KINOKO_PROP(Kart::KartMove, "cannon_dir", cannonDir)
            .KINOKO_PROP(Kart::KartMove, "cannon_orthog", cannonOrthog)
            .KINOKO_PROP(Kart::KartMove, "cannon_progress", cannonProgress)
            .KINOKO_PROP(Kart::KartMove, "hop_vel_y", hopVelY)
            .KINOKO_PROP(Kart::KartMove, "time_in_respawn", timeInRespawn)
            .KINOKO_PROP(Kart::KartMove, "respawn_pre_land_timer", respawnPreLandTimer)
            .KINOKO_PROP(Kart::KartMove, "bump_timer", bumpTimer)
            .KINOKO_PROP(Kart::KartMove, "driving_direction", drivingDirection)
            .def_prop_ro("backwards_allow_counter", &Kart::KartMove::backwardsAllowCounter,
                    "Frames spent waiting to reverse. Kinoko only sets it once driving_direction "
                    "becomes WaitingForBackwards, so it holds leftover memory until then")
            .KINOKO_PROP(Kart::KartMove, "raw_turn", rawTurn);

    // Bikes' KartMove is a KartMoveBike, which KartObjectProxy.move returns as its own type
    nb::class_<Kart::KartMoveBike, Kart::KartMove>(kart, "KartMoveBike")
            .KINOKO_PROP(Kart::KartMoveBike, "lean_rot_cap", leanRotCap)
            .KINOKO_PROP(Kart::KartMoveBike, "lean_rot_inc", leanRotInc)
            .KINOKO_PROP(Kart::KartMoveBike, "wheelie_rot", wheelieRot)
            .KINOKO_PROP(Kart::KartMoveBike, "max_wheelie_rot", maxWheelieRot)
            .KINOKO_PROP(Kart::KartMoveBike, "wheelie_frames", wheelieFrames)
            .KINOKO_PROP(Kart::KartMoveBike, "wheelie_cooldown", wheelieCooldown)
            .KINOKO_PROP(Kart::KartMoveBike, "wheelie_rot_dec", wheelieRotDec)
            .KINOKO_PROP(Kart::KartMoveBike, "auto_hard_stick_x_frames", autoHardStickXFrames)
            .KINOKO_PROP(Kart::KartMoveBike, "can_wheelie", canWheelie)
            .KINOKO_PROP(Kart::KartMoveBike, "wheelie_rot_factor", wheelieRotFactor);

    nb::class_<Kart::KartState>(kart, "KartState")
            .KINOKO_PROP(Kart::KartState, "is_drifting", isDrifting)
            .KINOKO_PROP(Kart::KartState, "cannon_point_id", cannonPointId)
            .KINOKO_PROP(Kart::KartState, "boost_ramp_type", boostRampType)
            .KINOKO_PROP(Kart::KartState, "jump_pad_variant", jumpPadVariant)
            .KINOKO_PROP(Kart::KartState, "stick_x", stickX)
            .KINOKO_PROP(Kart::KartState, "stick_y", stickY)
            .KINOKO_PROP(Kart::KartState, "airtime", airtime)
            .KINOKO_PROP(Kart::KartState, "up", up)
            .KINOKO_PROP(Kart::KartState, "soft_wall_nrm", softWallNrm)
            .KINOKO_PROP(Kart::KartState, "start_boost_charge", startBoostCharge)
            .KINOKO_PROP(Kart::KartState, "wall_bonk_timer", wallBonkTimer)
            .KINOKO_PROP(Kart::KartState, "trickable_timer", trickableTimer)
            .KINOKO_PROP(Kart::KartState, "hwg_timer", hwgTimer)
            .KINOKO_PROP(Kart::KartState, "half_pipe_invisibility_timer", halfPipeInvisibilityTimer)
            .KINOKO_PROP(Kart::KartState, "start_boost_idx", startBoostIdx)
            .def("has_status", &HasStatus<Kart::KartState>, nb::arg("flag"),
                    "Checks whether a status flag is set")
            .def_prop_ro("status", &StatusFlags<Kart::KartState>,
                    "The set of status flags that are set");

    nb::class_<Kart::KartDynamics>(kart, "KartDynamics")
            .KINOKO_PROP(Kart::KartDynamics, "inv_inertia_tensor", invInertiaTensor)
            .KINOKO_PROP(Kart::KartDynamics, "ang_vel0_factor", angVel0Factor)
            .KINOKO_PROP(Kart::KartDynamics, "pos", pos)
            .KINOKO_PROP(Kart::KartDynamics, "velocity", velocity)
            .KINOKO_PROP(Kart::KartDynamics, "gravity", gravity)
            .KINOKO_PROP(Kart::KartDynamics, "int_vel", intVel)
            .KINOKO_PROP(Kart::KartDynamics, "main_rot", mainRot)
            .KINOKO_PROP(Kart::KartDynamics, "full_rot", fullRot)
            .KINOKO_PROP(Kart::KartDynamics, "total_force", totalForce)
            .KINOKO_PROP(Kart::KartDynamics, "ext_vel", extVel)
            .KINOKO_PROP(Kart::KartDynamics, "ang_vel0", angVel0)
            .KINOKO_PROP(Kart::KartDynamics, "moving_obj_vel", movingObjVel)
            .KINOKO_PROP(Kart::KartDynamics, "moving_road_vel", movingRoadVel)
            .KINOKO_PROP(Kart::KartDynamics, "ang_vel2", angVel2)
            .KINOKO_PROP(Kart::KartDynamics, "heading_ext_vel", headingExtVel)
            .KINOKO_PROP(Kart::KartDynamics, "inertia_tensor", inertiaTensor)
            .KINOKO_PROP(Kart::KartDynamics, "acceleration", acceleration)
            .KINOKO_PROP(Kart::KartDynamics, "speed_norm", speedNorm)
            .KINOKO_PROP(Kart::KartDynamics, "total_torque", totalTorque)
            .KINOKO_PROP(Kart::KartDynamics, "stunt_rot", stuntRot)
            .KINOKO_PROP(Kart::KartDynamics, "extra_rot", extraRot)
            .KINOKO_PROP(Kart::KartDynamics, "up", up)
            .KINOKO_PROP(Kart::KartDynamics, "stabilization_factor", stabilizationFactor)
            .KINOKO_PROP(Kart::KartDynamics, "stabilize_up", stabilizeUp)
            .KINOKO_PROP(Kart::KartDynamics, "ang_vel0_y_factor", angVel0YFactor)
            .KINOKO_PROP(Kart::KartDynamics, "scale", scale)
            .KINOKO_PROP(Kart::KartDynamics, "is_force_upright", isForceUpright)
            .KINOKO_PROP(Kart::KartDynamics, "no_gravity", noGravity)
            .KINOKO_PROP(Kart::KartDynamics, "kill_ext_vel_y", killExtVelY);

    nb::class_<Kart::KartObjectProxy>(kart, "KartObjectProxy")
            // Subsystems
            .KINOKO_PTR_PROP(Kart::KartObjectProxy, "move", move)
            .KINOKO_PTR_PROP(Kart::KartObjectProxy, "state", state)
            .KINOKO_PTR_PROP(Kart::KartObjectProxy, "dynamics", dynamics)
            .KINOKO_PTR_PROP(Kart::KartObjectProxy, "jump", jump)
            .KINOKO_PTR_PROP(Kart::KartObjectProxy, "half_pipe", halfPipe)
            .KINOKO_PTR_PROP(Kart::KartObjectProxy, "action", action)
            .KINOKO_PTR_PROP(Kart::KartObjectProxy, "body", body)
            .KINOKO_PTR_PROP(Kart::KartObjectProxy, "collide", collide)
            .KINOKO_PTR_PROP(Kart::KartObjectProxy, "collision_group", collisionGroup)
            .KINOKO_PTR_PROP(Kart::KartObjectProxy, "param", param)
            .KINOKO_PTR_PROP(Kart::KartObjectProxy, "physics", physics)
            .KINOKO_PTR_PROP(Kart::KartObjectProxy, "sub", sub)
            .KINOKO_REF_PROP(Kart::KartObjectProxy, "bsp", bsp)
            .KINOKO_PTR_PROP(Kart::KartObjectProxy, "inputs", inputs)

            // Motion
            .KINOKO_PROP(Kart::KartObjectProxy, "pos", pos)
            .KINOKO_PROP(Kart::KartObjectProxy, "prev_pos", prevPos)
            .KINOKO_PROP(Kart::KartObjectProxy, "main_rot", mainRot)
            .KINOKO_PROP(Kart::KartObjectProxy, "full_rot", fullRot)
            .KINOKO_PROP(Kart::KartObjectProxy, "velocity", velocity)
            .KINOKO_PROP(Kart::KartObjectProxy, "ext_vel", extVel)
            .KINOKO_PROP(Kart::KartObjectProxy, "int_vel", intVel)
            .KINOKO_PROP(Kart::KartObjectProxy, "ang_vel2", angVel2)
            .KINOKO_PROP(Kart::KartObjectProxy, "speed", speed)
            .KINOKO_PROP(Kart::KartObjectProxy, "acceleration", acceleration)
            .KINOKO_PROP(Kart::KartObjectProxy, "soft_speed_limit", softSpeedLimit)
            .KINOKO_PROP(Kart::KartObjectProxy, "speed_ratio", speedRatio)
            .KINOKO_PROP(Kart::KartObjectProxy, "speed_ratio_capped", speedRatioCapped)

            // Orientation and shape
            .KINOKO_PROP(Kart::KartObjectProxy, "component_x_axis", componentXAxis)
            .KINOKO_PROP(Kart::KartObjectProxy, "component_y_axis", componentYAxis)
            .KINOKO_PROP(Kart::KartObjectProxy, "component_z_axis", componentZAxis)
            .KINOKO_PROP(Kart::KartObjectProxy, "body_right", bodyRight)
            .KINOKO_PROP(Kart::KartObjectProxy, "body_up", bodyUp)
            .KINOKO_PROP(Kart::KartObjectProxy, "body_forward", bodyForward)
            .KINOKO_PROP(Kart::KartObjectProxy, "scale", scale)
            .KINOKO_PROP(Kart::KartObjectProxy, "pose", pose)

            // Single values
            .KINOKO_PROP(Kart::KartObjectProxy, "is_bike", isBike)
            .KINOKO_PROP(Kart::KartObjectProxy, "vehicle_type", vehicleType)
            .KINOKO_PROP(Kart::KartObjectProxy, "susp_count", suspCount)
            .KINOKO_PROP(Kart::KartObjectProxy, "tire_count", tireCount)
            .KINOKO_PROP(Kart::KartObjectProxy, "is_post_respawn", isPostRespawn)
            .KINOKO_PROP(Kart::KartObjectProxy, "wall_kcl_type", wallKclType)
            .KINOKO_PROP(Kart::KartObjectProxy, "wall_kcl_variant", wallKclVariant)
            .KINOKO_PROP(Kart::KartObjectProxy, "hop_stick_x", hopStickX)

            // Status
            .def("has_status", &HasStatus<Kart::KartObjectProxy>, nb::arg("flag"),
                    "Checks whether a status flag is set")
            .def_prop_ro("status", &StatusFlags<Kart::KartObjectProxy>,
                    "The set of status flags that are set")

            // Wheels
            .def("wheel_pos", &WheelPos, nb::arg("idx"))
            .def("wheel_edge_pos", &WheelEdgePos, nb::arg("idx"))
            .def("tire_physics", &TirePhysics, nb::arg("idx"), nb::rv_policy::reference)
            .def("suspension_physics", &SuspensionPhysics, nb::arg("idx"), nb::rv_policy::reference)

            // Collision
            .KINOKO_REF_PROP(Kart::KartObjectProxy, "collision_data", collisionData)
            .def("tire_collision_data", &TireCollisionData, nb::arg("idx"),
                    nb::rv_policy::reference);

    nb::class_<Kart::KartObject, Kart::KartObjectProxy>(kart, "KartObject");

    nb::class_<Kart::KartObjectManager>(kart, "KartObjectManager")
            .def_static("object", &KartObject, nb::arg("idx") = 0, nb::rv_policy::reference,
                    "Gets a player's kart. Get it again after reset() or loading a state.");
}

} // namespace Kinoko::Bindings
