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

using Field::KColType;
using Kart::BSP;
using Kart::CollisionData;
using Kart::CollisionGroup;
using Kart::eStatus;
using Kart::Hitbox;
using Kart::KartAction;
using Kart::KartBody;
using Kart::KartBoost;
using Kart::KartBurnout;
using Kart::KartCollide;
using Kart::KartDynamics;
using Kart::KartHalfPipe;
using Kart::KartJump;
using Kart::KartMove;
using Kart::KartMoveBike;
using Kart::KartObjectProxy;
using Kart::KartParam;
using Kart::KartPhysics;
using Kart::KartPullPath;
using Kart::KartScale;
using Kart::KartState;
using Kart::KartSub;
using Kart::KartSuspensionPhysics;
using Kart::WheelPhysics;

/// The named members of each flag enum, collected from their bindings in BindKart(). Only these
/// bits are reported when a bitfield is turned into a set (the status has 160 bits, for example).
std::vector<eStatus> s_statusFlags;
std::vector<KartCollide::eSurfaceFlags> s_surfaceFlags;
std::vector<KartAction::eFlags> s_actionFlags;
std::vector<KartMove::eFlags> s_moveFlags;
std::vector<KartMove::ePadType> s_padTypes;
std::vector<KColType> s_kclTypes;
std::vector<System::Trick> s_tricks;

/// Checks a tire or wheel index, since Kinoko doesn't
void CheckTireIdx(const KartObjectProxy &kart, u16 idx) {
    if (idx >= kart.tireCount()) {
        throw std::out_of_range("Tire index out of range (see tire_count)");
    }
}

/// Shared by the classes with a `status()`: @ref KartObjectProxy and @ref KartState
template <typename T>
bool HasStatus(const T &self, eStatus flag) {
    return self.status().onBit(flag);
}

template <typename T>
nb::typed<nb::set, eStatus> StatusFlags(const T &self) {
    return FlagSet(self.status(), s_statusFlags);
}

bool HasSurfaceFlag(const KartCollide &self, KartCollide::eSurfaceFlags flag) {
    return self.surfaceFlags().onBit(flag);
}

nb::typed<nb::set, KartCollide::eSurfaceFlags> SurfaceFlags(const KartCollide &self) {
    return FlagSet(self.surfaceFlags(), s_surfaceFlags);
}

bool HasActionFlag(const KartAction &self, KartAction::eFlags flag) {
    return self.flags().onBit(flag);
}

nb::typed<nb::set, KartAction::eFlags> ActionFlags(const KartAction &self) {
    return FlagSet(self.flags(), s_actionFlags);
}

bool HasMoveFlag(const KartMove &self, KartMove::eFlags flag) {
    return self.flags().onBit(flag);
}

nb::typed<nb::set, KartMove::eFlags> MoveFlags(const KartMove &self) {
    return FlagSet(self.flags(), s_moveFlags);
}

bool HasPadType(const KartMove &self, KartMove::ePadType type) {
    return self.padType().onBit(type);
}

nb::typed<nb::set, KartMove::ePadType> PadTypes(const KartMove &self) {
    return FlagSet(self.padType(), s_padTypes);
}

bool HasClosestFloorFlag(const CollisionData &self, KColType type) {
    return self.closestFloorFlags.onBit(type);
}

nb::typed<nb::set, KColType> ClosestFloorFlags(const CollisionData &self) {
    return FlagSet(self.closestFloorFlags, s_kclTypes);
}

EGG::Vector3f WheelPos(const KartObjectProxy &self, u16 idx) {
    CheckTireIdx(self, idx);
    return self.wheelPos(idx);
}

EGG::Vector3f WheelEdgePos(const KartObjectProxy &self, u16 idx) {
    CheckTireIdx(self, idx);
    return self.wheelEdgePos(idx);
}

const WheelPhysics *TirePhysics(const KartObjectProxy &self, u16 idx) {
    CheckTireIdx(self, idx);
    return self.tirePhysics(idx);
}

/// Kinoko doesn't initialize @ref KartJump::m_nextTrick, so it holds leftover memory until the
/// first trick input
std::optional<System::Trick> NextTrick(const KartJump &self) {
    System::Trick trick = self.nextTrick();
    if (std::find(s_tricks.begin(), s_tricks.end(), trick) == s_tricks.end()) {
        return std::nullopt;
    }
    return trick;
}

const KartSuspensionPhysics *SuspensionPhysics(const KartObjectProxy &self, u16 idx) {
    CheckTireIdx(self, idx);
    return self.suspensionPhysics(idx);
}

const CollisionData *TireCollisionData(const KartObjectProxy &self, u16 idx) {
    CheckTireIdx(self, idx);
    return &self.collisionData(idx);
}

/// Kinoko only has a non-const getter
CollisionGroup *PhysicsHitboxGroup(KartPhysics &self) {
    return self.hitboxGroup();
}

/// Kinoko only has a non-const getter
Hitbox *GroupHitbox(CollisionGroup &self, u16 idx) {
    if (idx >= self.hitboxCount()) {
        throw std::out_of_range("Hitbox index out of range (see hitbox_count)");
    }
    return &self.hitbox(idx);
}

std::array<EGG::Vector3f, 2> BspCuboids(const BSP &self) {
    return {self.cuboids[0], self.cuboids[1]};
}

/// Kinoko stores this as `1.0f` or `0.0f`
bool IsOvertravel(const WheelPhysics &self) {
    return self.isOvertravel() != 0.0f;
}

Kart::KartObject *KartObject(size_t idx) {
    auto &kartMgr = CheckedSingleton<Kart::KartObjectManager>("KartObjectManager");
    CheckPlayerIdx(idx);
    return kartMgr.object(idx);
}

} // namespace

void BindKart(nb::module_ &kart) {
    nb::enum_<eStatus> statusEnum(kart, "eStatus");
    statusEnum.value("Accelerate", eStatus::Accelerate)
            .value("Brake", eStatus::Brake)
            .value("DriftInput", eStatus::DriftInput)
            .value("DriftManual", eStatus::DriftManual)
            .value("BeforeRespawn", eStatus::BeforeRespawn)
            .value("Wall3Collision", eStatus::Wall3Collision)
            .value("WallCollision", eStatus::WallCollision)
            .value("HopStart", eStatus::HopStart)
            .value("AccelerateStart", eStatus::AccelerateStart)
            .value("GroundStart", eStatus::GroundStart)
            .value("VehicleBodyFloorCollision", eStatus::VehicleBodyFloorCollision)
            .value("AnyWheelCollision", eStatus::AnyWheelCollision)
            .value("AllWheelsCollision", eStatus::AllWheelsCollision)
            .value("StickLeft", eStatus::StickLeft)
            .value("WallCollisionStart", eStatus::WallCollisionStart)
            .value("AirtimeOver20", eStatus::AirtimeOver20)
            .value("StickyRoad", eStatus::StickyRoad)
            .value("TouchingGround", eStatus::TouchingGround)
            .value("Hop", eStatus::Hop)
            .value("Boost", eStatus::Boost)
            .value("DisableAcceleration", eStatus::DisableAcceleration)
            .value("AirStart", eStatus::AirStart)
            .value("StickRight", eStatus::StickRight)
            .value("LargeFlipHit", eStatus::LargeFlipHit)
            .value("MushroomBoost", eStatus::MushroomBoost)
            .value("SlipdriftBuffered", eStatus::SlipdriftBuffered)
            .value("DriftAuto", eStatus::DriftAuto)
            .value("Wheelie", eStatus::Wheelie)
            .value("JumpPad", eStatus::JumpPad)
            .value("RampBoost", eStatus::RampBoost)
            .value("InAction", eStatus::InAction)
            .value("TriggerRespawn", eStatus::TriggerRespawn)
            .value("CannonStart", eStatus::CannonStart)
            .value("InCannon", eStatus::InCannon)
            .value("TrickStart", eStatus::TrickStart)
            .value("InATrick", eStatus::InATrick)
            .value("BoostOffroadInvincibility", eStatus::BoostOffroadInvincibility)
            .value("HalfPipeRamp", eStatus::HalfPipeRamp)
            .value("OverZipper", eStatus::OverZipper)
            .value("JumpPadMushroom", eStatus::JumpPadMushroom)
            .value("ZipperInvisibleWall", eStatus::ZipperInvisibleWall)
            .value("ZipperBoost", eStatus::ZipperBoost)
            .value("ZipperStick", eStatus::ZipperStick)
            .value("ZipperTrick", eStatus::ZipperTrick)
            .value("DisableBackwardsAccel", eStatus::DisableBackwardsAccel)
            .value("RespawnKillY", eStatus::RespawnKillY)
            .value("Burnout", eStatus::Burnout)
            .value("TrickRot", eStatus::TrickRot)
            .value("JumpPadMushroomVelYInc", eStatus::JumpPadMushroomVelYInc)
            .value("ChargingSSMT", eStatus::ChargingSSMT)
            .value("RejectRoad", eStatus::RejectRoad)
            .value("RejectRoadTrigger", eStatus::RejectRoadTrigger)
            .value("Trickable", eStatus::Trickable)
            .value("WheelieRot", eStatus::WheelieRot)
            .value("SkipWheelCalc", eStatus::SkipWheelCalc)
            .value("JumpPadMushroomTrigger", eStatus::JumpPadMushroomTrigger)
            .value("Shocked", eStatus::Shocked)
            .value("MovingWaterStickyRoad", eStatus::MovingWaterStickyRoad)
            .value("NoSparkInvisibleWall", eStatus::NoSparkInvisibleWall)
            .value("CollidingOffroad", eStatus::CollidingOffroad)
            .value("InRespawn", eStatus::InRespawn)
            .value("AfterRespawn", eStatus::AfterRespawn)
            .value("Crushed", eStatus::Crushed)
            .value("JumpPadFixedSpeed", eStatus::JumpPadFixedSpeed)
            .value("MovingWaterDecaySpeed", eStatus::MovingWaterDecaySpeed)
            .value("JumpPadDisableYsusForce", eStatus::JumpPadDisableYsusForce)
            .value("ZipperBypassInvisWall", eStatus::ZipperBypassInvisWall)
            .value("SoftWallSuspension", eStatus::SoftWallSuspension)
            .value("SoftWallPush", eStatus::SoftWallPush)
            .value("SoftWallUnlockRotation", eStatus::SoftWallUnlockRotation)
            .value("HWG", eStatus::HWG)
            .value("AfterCannon", eStatus::AfterCannon)
            .value("ActionMidZipper", eStatus::ActionMidZipper)
            .value("ChargeStartBoost", eStatus::ChargeStartBoost)
            .value("MovingWaterVertical", eStatus::MovingWaterVertical)
            .value("EndHalfPipe", eStatus::EndHalfPipe)
            .value("AutoDrift", eStatus::AutoDrift);

    s_statusFlags = EnumMembers<eStatus>(statusEnum);
    s_kclTypes = EnumMembers<KColType>(nb::type<KColType>());         // Bound by BindField()
    s_tricks = EnumMembers<System::Trick>(nb::type<System::Trick>()); // Bound by BindSystem()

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
    nb::class_<KartJump>(kart, "KartJump",
            "Tricks. Kinoko sets the per-trick values when a trick starts, so before the first "
            "trick they may hold leftover memory")
            .KINOKO_PROP(KartJump, "is_boost_ramp_enabled", isBoostRampEnabled)
            .def_prop_ro(
                    "type", [](const KartJump &self) { return self.type(); },
                    "The current trick's type. Outside a trick (see eStatus.InATrick) this is "
                    "StuntTrickBasic.")
            .def_prop_ro(
                    "variant", [](const KartJump &self) { return self.variant(); },
                    "The current trick's variant. Outside a trick (see eStatus.InATrick) this is "
                    "the last trick's variant.")
            .KINOKO_PROP(KartJump, "trick_delay", trickDelay)
            .def_prop_ro("next_trick", &NextTrick,
                    "The last trick input received, or None before the first one (Kinoko leaves "
                    "it unset until then)")
            .KINOKO_PROP(KartJump, "angle", angle)
            .KINOKO_PROP(KartJump, "target_angle", targetAngle)
            .KINOKO_PROP(KartJump, "rot_speed", rotSpeed)
            .KINOKO_PROP(KartJump, "rot_sign", rotSign)
            .KINOKO_PROP(KartJump, "decay_rate", decayRate)
            .KINOKO_PROP(KartJump, "decay_rate_delta", decayRateDelta)
            .KINOKO_PROP(KartJump, "rot", rot)
            .KINOKO_PROP(KartJump, "leniency_timer", leniencyTimer)
            .KINOKO_REF_PROP(KartJump, "properties", properties);

    nb::class_<KartJump::TrickProperties>(kart, "TrickProperties")
            .def_ro("init_rot_speed", &KartJump::TrickProperties::initRotSpeed)
            .def_ro("min_rot_speed", &KartJump::TrickProperties::minRotSpeed)
            .def_ro("min_decay_rate", &KartJump::TrickProperties::minDecayRate)
            .def_ro("init_decay_rate_delta", &KartJump::TrickProperties::initDecayRateDelta);

    nb::class_<KartHalfPipe> halfPipe(kart, "KartHalfPipe",
            "Half-pipe zippers. Kinoko sets the trick and launch values when the kart leaves a "
            "half-pipe, so before the first one they may hold leftover memory");

    nb::enum_<KartHalfPipe::StuntType>(halfPipe, "StuntType")
            .value("NoStunt", KartHalfPipe::StuntType::None)
            .value("Backflip", KartHalfPipe::StuntType::Backflip)
            .value("Frontflip", KartHalfPipe::StuntType::Frontflip)
            .value("Side360", KartHalfPipe::StuntType::Side360)
            .value("Backside", KartHalfPipe::StuntType::Backside)
            .value("Frontside", KartHalfPipe::StuntType::Frontside)
            .value("Side720", KartHalfPipe::StuntType::Side720);

    halfPipe.KINOKO_PROP(KartHalfPipe, "touching_zipper", touchingZipper)
            .KINOKO_PROP(KartHalfPipe, "stunt", stunt)
            .KINOKO_PROP(KartHalfPipe, "trick", trick)
            .KINOKO_PROP(KartHalfPipe, "stunt_rot", stuntRot)
            .KINOKO_PROP(KartHalfPipe, "launch_rot", launchRot)
            .KINOKO_PROP(KartHalfPipe, "rot_sign", rotSign)
            .KINOKO_PROP(KartHalfPipe, "next_sign", nextSign)
            .KINOKO_PROP(KartHalfPipe, "leniency_timer", leniencyTimer)
            .KINOKO_PROP(KartHalfPipe, "attempted_trick_timer", attemptedTrickTimer)
            .KINOKO_PROP(KartHalfPipe, "landing_boost_delay_timer", landingBoostDelayTimer)
            .KINOKO_PROP(KartHalfPipe, "last_pos", lastPos);

    nb::class_<KartScale> scale(kart, "KartScale");

    nb::enum_<KartScale::CrushState>(scale, "CrushState")
            .value("NoCrush", KartScale::CrushState::None)
            .value("Crush", KartScale::CrushState::Crush)
            .value("Uncrush", KartScale::CrushState::Uncrush);

    nb::enum_<KartScale::ThunderScaleType>(scale, "ThunderScaleType")
            .value("NoScale", KartScale::ThunderScaleType::None)
            .value("ScaleUp", KartScale::ThunderScaleType::ScaleUp)
            .value("ScaleDown", KartScale::ThunderScaleType::ScaleDown)
            .value("ScaleMegaUp", KartScale::ThunderScaleType::ScaleMegaUp)
            .value("ScaleMegaDown", KartScale::ThunderScaleType::ScaleMegaDown);

    scale.KINOKO_PROP(KartScale, "shrink_scale", shrinkScale)
            .KINOKO_PROP(KartScale, "press_scale", pressScale)
            .KINOKO_PROP(KartScale, "shrink_type", shrinkType)
            .KINOKO_PROP(KartScale, "is_calc_shrink", isCalcShrink)
            .KINOKO_PROP(KartScale, "shrink_anm_frame", shrinkAnmFrame)
            .KINOKO_PROP(KartScale, "crush_state", crushState)
            .KINOKO_PROP(KartScale, "is_calc_crush", isCalcCrush)
            .KINOKO_PROP(KartScale, "uncrush_anm_frame", uncrushAnmFrame);

    nb::class_<WheelPhysics>(kart, "WheelPhysics")
            .KINOKO_PROP(WheelPhysics, "pos", pos)
            .KINOKO_PROP(WheelPhysics, "last_top_diff", lastTopDiff)
            .KINOKO_PROP(WheelPhysics, "susp_travel", suspTravel)
            .KINOKO_PROP(WheelPhysics, "topmost_pos", topmostPos)
            .KINOKO_PROP(WheelPhysics, "rel_vel", relVel)
            .KINOKO_PROP(WheelPhysics, "wheel_edge_pos", wheelEdgePos)
            .KINOKO_PTR_PROP(WheelPhysics, "hitbox_group", hitboxGroup)
            .KINOKO_PROP(WheelPhysics, "effective_radius", effectiveRadius)
            .def_prop_ro("is_overtravel", &IsOvertravel)
            .KINOKO_PROP(WheelPhysics, "last_pos", lastPos)
            .KINOKO_PROP(WheelPhysics, "col_vel", colVel)
            .KINOKO_PROP(WheelPhysics, "target_effective_radius", targetEffectiveRadius);

    nb::class_<KartSuspensionPhysics> suspPhysics(kart, "KartSuspensionPhysics");

    nb::enum_<KartSuspensionPhysics::TireType>(suspPhysics, "TireType")
            .value("Kart", KartSuspensionPhysics::TireType::Kart)
            .value("KartReflected", KartSuspensionPhysics::TireType::KartReflected)
            .value("Bike", KartSuspensionPhysics::TireType::Bike);

    suspPhysics.KINOKO_PROP(KartSuspensionPhysics, "tire_type", tireType)
            .KINOKO_PROP(KartSuspensionPhysics, "max_travel_scaled", maxTravelScaled)
            .KINOKO_PROP(KartSuspensionPhysics, "bottom_dir", bottomDir);

    nb::class_<KartBurnout>(kart, "KartBurnout",
            "Start boost burnouts. Kinoko sets timer, phase and amplitude when a burnout "
            "starts, so they only mean something while is_active is True")
            .KINOKO_PROP(KartBurnout, "yaw", yaw)
            .KINOKO_PROP(KartBurnout, "is_active", isActive)
            .KINOKO_PROP(KartBurnout, "timer", timer)
            .KINOKO_PROP(KartBurnout, "phase", phase)
            .KINOKO_PROP(KartBurnout, "amplitude", amplitude);

    // Parameters loaded for the character and vehicle, which don't change during a race
    nb::class_<BSP> bsp(kart, "BSP");

    nb::class_<BSP::Hitbox>(bsp, "Hitbox")
            .def_ro("enable", &BSP::Hitbox::enable)
            .def_ro("position", &BSP::Hitbox::position)
            .def_ro("radius", &BSP::Hitbox::radius)
            .def_ro("walls_only", &BSP::Hitbox::wallsOnly);

    nb::class_<BSP::Wheel>(bsp, "Wheel")
            .def_ro("enable", &BSP::Wheel::enable)
            .def_ro("spring_stiffness", &BSP::Wheel::springStiffness)
            .def_ro("damping_factor", &BSP::Wheel::dampingFactor)
            .def_ro("max_travel", &BSP::Wheel::maxTravel)
            .def_ro("spring_top", &BSP::Wheel::springTop)
            .def_ro("x_rot", &BSP::Wheel::xRot)
            .def_ro("wheel_radius", &BSP::Wheel::wheelRadius)
            .def_ro("sphere_radius", &BSP::Wheel::sphereRadius);

    bsp.def_ro("offset_y", &BSP::offsetY)
            .def_ro("hitboxes", &BSP::hitboxes)
            .def_prop_ro("cuboids", &BspCuboids)
            .def_ro("ang_vel0_factor", &BSP::angVel0Factor)
            .def_ro("wheels", &BSP::wheels)
            .def_ro("rumble_height", &BSP::rumbleHeight)
            .def_ro("rumble_speed", &BSP::rumbleSpeed);

    nb::class_<Kart::KartCameraParam>(kart, "KartCameraParam")
            .def_ro("fov", &Kart::KartCameraParam::fov)
            .def_ro("dist", &Kart::KartCameraParam::dist)
            .def_ro("pos_y", &Kart::KartCameraParam::posY)
            .def_ro("target_pos_y", &Kart::KartCameraParam::targetPosY);

    nb::class_<KartParam> param(kart, "KartParam");

    nb::class_<KartParam::BikeDisp>(param, "BikeDisp")
            .def_ro("camera_dist_y", &KartParam::BikeDisp::m_cameraDistY)
            .def_ro("handle_pos", &KartParam::BikeDisp::m_handlePos)
            .def_ro("handle_rot", &KartParam::BikeDisp::m_handleRot);

    nb::class_<KartParam::KartDisp>(param, "KartDisp")
            .def_ro("camera_dist_y", &KartParam::KartDisp::m_cameraDistY);

    nb::class_<KartParam::Stats> stats(param, "Stats");

    nb::enum_<KartParam::Stats::Body>(stats, "Body")
            .value("Four_Wheel_Kart", KartParam::Stats::Body::Four_Wheel_Kart)
            .value("Handle_Relative_Bike", KartParam::Stats::Body::Handle_Relative_Bike)
            .value("Vehicle_Relative_Bike", KartParam::Stats::Body::Vehicle_Relative_Bike)
            .value("Three_Wheel_Kart", KartParam::Stats::Body::Three_Wheel_Kart);

    nb::enum_<KartParam::Stats::DriftType>(stats, "DriftType")
            .value("Outside_Drift_Kart", KartParam::Stats::DriftType::Outside_Drift_Kart)
            .value("Outside_Drift_Bike", KartParam::Stats::DriftType::Outside_Drift_Bike)
            .value("Inside_Drift_Bike", KartParam::Stats::DriftType::Inside_Drift_Bike);

    // The unused padding fields (_00c, _170, ...) are left out
    stats.def_ro("body", &KartParam::Stats::body)
            .def_ro("drift_type", &KartParam::Stats::driftType)
            .def_ro("weight_class", &KartParam::Stats::weightClass)
            .def_ro("weight", &KartParam::Stats::weight)
            .def_ro("bump_deviation_level", &KartParam::Stats::bumpDeviationLevel)
            .def_ro("speed", &KartParam::Stats::speed)
            .def_ro("turning_speed", &KartParam::Stats::turningSpeed)
            .def_ro("tilt", &KartParam::Stats::tilt)
            .def_ro("acceleration_standard_a", &KartParam::Stats::accelerationStandardA)
            .def_ro("acceleration_standard_t", &KartParam::Stats::accelerationStandardT)
            .def_ro("acceleration_drift_a", &KartParam::Stats::accelerationDriftA)
            .def_ro("acceleration_drift_t", &KartParam::Stats::accelerationDriftT)
            .def_ro("handling_manual_tightness", &KartParam::Stats::handlingManualTightness)
            .def_ro("handling_automatic_tightness", &KartParam::Stats::handlingAutomaticTightness)
            .def_ro("handling_reactivity", &KartParam::Stats::handlingReactivity)
            .def_ro("drift_manual_tightness", &KartParam::Stats::driftManualTightness)
            .def_ro("drift_automatic_tightness", &KartParam::Stats::driftAutomaticTightness)
            .def_ro("drift_reactivity", &KartParam::Stats::driftReactivity)
            .def_ro("drift_outside_target_angle", &KartParam::Stats::driftOutsideTargetAngle)
            .def_ro("drift_outside_decrement", &KartParam::Stats::driftOutsideDecrement)
            .def_ro("mini_turbo_duration", &KartParam::Stats::miniTurboDuration)
            .def_ro("kcl_speed", &KartParam::Stats::kclSpeed)
            .def_ro("kcl_rot", &KartParam::Stats::kclRot)
            .def_ro("max_normal_force", &KartParam::Stats::maxNormalForce)
            .def_ro("mega_scale", &KartParam::Stats::megaScale)
            .def_ro("shrink_scale", &KartParam::Stats::shrinkScale);

    param.KINOKO_REF_PROP(KartParam, "bsp", bsp)
            .KINOKO_REF_PROP(KartParam, "stats", stats)
            .KINOKO_REF_PROP(KartParam, "bike_disp", bikeDisp)
            .KINOKO_REF_PROP(KartParam, "kart_disp", kartDisp)
            .KINOKO_REF_PROP(KartParam, "camera", camera)
            .KINOKO_PROP(KartParam, "player_idx", playerIdx)
            .KINOKO_PROP(KartParam, "is_bike", isBike)
            .KINOKO_PROP(KartParam, "is_vehicle_relative_bike", isVehicleRelativeBike)
            .KINOKO_PROP(KartParam, "susp_count", suspCount)
            .KINOKO_PROP(KartParam, "tire_count", tireCount);

    // Collision
    nb::class_<CollisionData>(kart, "CollisionData")
            .def_ro("tangent_off", &CollisionData::tangentOff)
            .def_ro("floor_nrm", &CollisionData::floorNrm)
            .def_ro("wall_nrm", &CollisionData::wallNrm)
            .def_ro("no_bounce_wall_nrm", &CollisionData::noBounceWallNrm)
            .def_ro("vel", &CollisionData::vel)
            .def_ro("rel_pos", &CollisionData::relPos)
            .def_ro("movement", &CollisionData::movement)
            .def_ro("road_velocity", &CollisionData::roadVelocity)
            .def_ro("speed_factor", &CollisionData::speedFactor)
            .def_ro("rot_factor", &CollisionData::rotFactor)
            .def("has_closest_floor_flag", &HasClosestFloorFlag, nb::arg("type"),
                    "Checks whether the floor's KCL type mask contains a type")
            .def_prop_ro("closest_floor_flags", &ClosestFloorFlags,
                    "The set of KCL types in the floor's type mask")
            .def_ro("closest_floor_settings", &CollisionData::closestFloorSettings)
            .def_ro("closest_wall_flags", &CollisionData::closestWallFlags)
            .def_ro("closest_wall_settings", &CollisionData::closestWallSettings)
            .def_ro("intensity", &CollisionData::intensity)
            .def_ro("col_perpendicularity", &CollisionData::colPerpendicularity)
            .def_ro("is_floor", &CollisionData::bFloor)
            .def_ro("is_wall", &CollisionData::bWall)
            .def_ro("is_invisible_wall", &CollisionData::bInvisibleWall)
            .def_ro("is_trickable", &CollisionData::bTrickable)
            .def_ro("is_moving_water_momentum", &CollisionData::bMovingWaterMomentum)
            .def_ro("is_wall3", &CollisionData::bWall3)
            .def_ro("is_invisible_wall_only", &CollisionData::bInvisibleWallOnly)
            .def_ro("is_moving_water_decay_speed", &CollisionData::bMovingWaterDecaySpeed)
            .def_ro("is_soft_wall", &CollisionData::bSoftWall)
            .def_ro("is_moving_water_sticky_road", &CollisionData::bMovingWaterStickyRoad)
            .def_ro("is_moving_water_disable_accel", &CollisionData::bMovingWaterDisableAccel)
            .def_ro("has_road_vel", &CollisionData::bHasRoadVel)
            .def_ro("is_wall_at_left_closer", &CollisionData::bWallAtLeftCloser)
            .def_ro("is_wall_at_right_closer", &CollisionData::bWallAtRightCloser)
            .def_ro("is_moving_water_vertical", &CollisionData::bMovingWaterVertical);

    nb::class_<Hitbox>(kart, "Hitbox")
            .KINOKO_PTR_PROP(Hitbox, "bsp_hitbox", bspHitbox)
            .KINOKO_PROP(Hitbox, "world_pos", worldPos)
            .KINOKO_PROP(Hitbox, "last_pos", lastPos)
            .KINOKO_PROP(Hitbox, "rel_pos", relPos)
            .KINOKO_PROP(Hitbox, "radius", radius);

    nb::class_<CollisionGroup>(kart, "CollisionGroup")
            .KINOKO_PROP(CollisionGroup, "bounding_radius", boundingRadius)
            .KINOKO_PROP(CollisionGroup, "hitbox_count", hitboxCount)
            .def("hitbox", &GroupHitbox, nb::arg("idx"), nb::rv_policy::reference)
            .KINOKO_REF_PROP(CollisionGroup, "collision_data", collisionData)
            .KINOKO_PROP(CollisionGroup, "hitbox_scale", hitboxScale);

    nb::class_<KartPullPath>(kart, "KartPullPath")
            .KINOKO_PROP(KartPullPath, "incoming_idx", incomingIdx)
            .KINOKO_PROP(KartPullPath, "pull_direction", pullDirection)
            .KINOKO_PROP(KartPullPath, "pull_speed", pullSpeed)
            .KINOKO_PROP(KartPullPath, "max_pull_speed", maxPullSpeed)
            .KINOKO_PROP(KartPullPath, "road_speed_decay", roadSpeedDecay)
            .KINOKO_PROP(KartPullPath, "area_id", areaId);

    nb::class_<KartCollide> collide(kart, "KartCollide");

    nb::enum_<KartCollide::eSurfaceFlags> surfaceEnum(collide, "eSurfaceFlags");
    surfaceEnum.value("Wall", KartCollide::eSurfaceFlags::Wall)
            .value("SolidOOB", KartCollide::eSurfaceFlags::SolidOOB)
            .value("ObjectWall", KartCollide::eSurfaceFlags::ObjectWall)
            .value("ObjectWall3", KartCollide::eSurfaceFlags::ObjectWall3)
            .value("BoostRamp", KartCollide::eSurfaceFlags::BoostRamp)
            .value("Offroad", KartCollide::eSurfaceFlags::Offroad)
            .value("Trickable", KartCollide::eSurfaceFlags::Trickable)
            .value("NotTrickable", KartCollide::eSurfaceFlags::NotTrickable)
            .value("EndHalfPipe", KartCollide::eSurfaceFlags::EndHalfPipe);
    s_surfaceFlags = EnumMembers<KartCollide::eSurfaceFlags>(surfaceEnum);

    collide.KINOKO_REF_PROP(KartCollide, "pull_path", pullPath)
            .KINOKO_PROP(KartCollide, "bounding_radius", boundingRadius)
            .KINOKO_PROP(KartCollide, "floor_moment_rate", floorMomentRate)
            .def("has_surface_flag", &HasSurfaceFlag, nb::arg("flag"),
                    "Checks whether a surface flag is set")
            .def_prop_ro("surface_flags", &SurfaceFlags, "The set of surface flags that are set")
            .KINOKO_PROP(KartCollide, "tangent_off", tangentOff)
            .KINOKO_PROP(KartCollide, "movement", movement)
            .KINOKO_PROP(KartCollide, "sum_hitbox_bottom_height_soft_wall",
                    sumHitboxBottomHeightSoftWall)
            .KINOKO_PROP(KartCollide, "num_soft_wall_collisions", numSoftWallCollisions)
            .KINOKO_PROP(KartCollide, "sum_hitbox_bottom_height_floor_only",
                    sumHitboxBottomHeightFloorOnly)
            .KINOKO_PROP(KartCollide, "num_floor_only_collisions", numFloorOnlyCollisions)
            .KINOKO_PROP(KartCollide, "col_perpendicularity", colPerpendicularity)
            .KINOKO_PROP(KartCollide, "respawn_timer", respawnTimer)
            .KINOKO_PROP(KartCollide, "solid_oob_timer", solidOobTimer)
            .KINOKO_PROP(KartCollide, "shrink_timer", shrinkTimer)
            .KINOKO_PROP(KartCollide, "pole_ang_vel_timer", poleAngVelTimer)
            .KINOKO_PROP(KartCollide, "pole_yaw", poleYaw)
            .KINOKO_PROP(KartCollide, "total_reaction_wall_nrm", totalReactionWallNrm)
            .KINOKO_PROP(KartCollide, "smoothed_back", smoothedBack);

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

    nb::class_<KartAction> action(kart, "KartAction",
            "Spinouts, launches and crushes. Kinoko sets the per-action values when an action "
            "starts, so while current_action is NoAction they may hold leftover memory");

    nb::enum_<KartAction::eFlags> actionEnum(action, "eFlags");
    actionEnum.value("Landing", KartAction::eFlags::Landing)
            .value("FlipBounce", KartAction::eFlags::FlipBounce)
            .value("Rotating", KartAction::eFlags::Rotating)
            .value("LandingFromFlip", KartAction::eFlags::LandingFromFlip);
    s_actionFlags = EnumMembers<KartAction::eFlags>(actionEnum);

    action.def("has_flag", &HasActionFlag, nb::arg("flag"), "Checks whether an action flag is set")
            .def_prop_ro("flags", &ActionFlags, "The set of action flags that are set")
            .KINOKO_PROP(KartAction, "current_action", currentAction)
            .KINOKO_PROP(KartAction, "frame", frame)
            .KINOKO_PROP(KartAction, "priority", priority)
            .KINOKO_PROP(KartAction, "crush_action_duration", crushActionDuration)
            .KINOKO_PROP(KartAction, "rot_angle", rotAngle)
            .KINOKO_PROP(KartAction, "rot_ang_vel", rotAngVel)
            .KINOKO_PROP(KartAction, "final_rot_angle", finalRotAngle)
            .KINOKO_PROP(KartAction, "rotation", rotation)
            .KINOKO_PROP(KartAction, "rot_axis", rotAxis)
            .KINOKO_PROP(KartAction, "rotation_side", rotationSide)
            .KINOKO_PROP(KartAction, "decay_rate", decayRate)
            .KINOKO_PROP(KartAction, "decay_rate_delta", decayRateDelta)
            .KINOKO_PROP(KartAction, "pitch", pitch)
            .KINOKO_PROP(KartAction, "pitch_rot_vel", pitchRotVel)
            .KINOKO_PROP(KartAction, "pitch_traveled", pitchTraveled)
            .KINOKO_PROP(KartAction, "wobble_phase", wobblePhase)
            .KINOKO_PROP(KartAction, "flip_bounce_frames", flipBounceFrames)
            .KINOKO_PROP(KartAction, "landing_rot_angle", landingRotAngle)
            .KINOKO_PROP(KartAction, "ground_start_launch_timer", groundStartLaunchTimer)
            .KINOKO_PROP(KartAction, "launch_dir", launchDir)
            .KINOKO_PROP(KartAction, "hit_depth", hitDepth)
            .KINOKO_PROP(KartAction, "collider_velocity", colliderVelocity)
            .KINOKO_PROP(KartAction, "up", up);

    // Physics
    nb::class_<KartPhysics>(kart, "KartPhysics")
            .KINOKO_PTR_PROP(KartPhysics, "dynamics", dynamics)
            .KINOKO_PROP(KartPhysics, "pose", pose)
            .def_prop_ro("hitbox_group", &PhysicsHitboxGroup, nb::rv_policy::reference)
            .KINOKO_PROP(KartPhysics, "x_axis", xAxis)
            .KINOKO_PROP(KartPhysics, "y_axis", yAxis)
            .KINOKO_PROP(KartPhysics, "z_axis", zAxis)
            .KINOKO_PROP(KartPhysics, "pos", pos)
            .KINOKO_PROP(KartPhysics, "half_length", halfLength)
            .KINOKO_PROP(KartPhysics, "velocity", velocity)
            .KINOKO_PROP(KartPhysics, "moving_obj_vel", movingObjVel)
            .KINOKO_PROP(KartPhysics, "moving_road_vel", movingRoadVel)
            .KINOKO_PROP(KartPhysics, "decaying_stunt_rot", decayingStuntRot)
            .KINOKO_PROP(KartPhysics, "instantaneous_stunt_rot", instantaneousStuntRot)
            .KINOKO_PROP(KartPhysics, "stunt_rot", stuntRot)
            .KINOKO_PROP(KartPhysics, "decaying_extra_rot", decayingExtraRot)
            .KINOKO_PROP(KartPhysics, "instantaneous_extra_rot", instantaneousExtraRot)
            .KINOKO_PROP(KartPhysics, "extra_rot", extraRot);

    nb::class_<KartBody>(kart, "KartBody")
            .KINOKO_PTR_PROP(KartBody, "physics", physics)
            .KINOKO_PROP(KartBody, "sink_depth", sinkDepth)
            .KINOKO_PROP(KartBody, "lean_angle", leanAngle)
            .KINOKO_PROP(KartBody, "target_sink_depth", targetSinkDepth);

    nb::class_<KartSub>(kart, "KartSub")
            .KINOKO_PROP(KartSub, "susp_scale", suspScale)
            .KINOKO_PROP(KartSub, "max_susp_overtravel", maxSuspOvertravel)
            .KINOKO_PROP(KartSub, "min_susp_overtravel", minSuspOvertravel)
            .KINOKO_PROP(KartSub, "floor_collision_count", floorCollisionCount)
            .KINOKO_PROP(KartSub, "moving_obj_collision_count", movingObjCollisionCount)
            .KINOKO_PROP(KartSub, "moving_water_collision_count", movingWaterCollisionCount)
            .KINOKO_PROP(KartSub, "obj_vel", objVel)
            .KINOKO_PROP(KartSub, "side_collision_timer", sideCollisionTimer)
            .def_prop_ro("col_perpendicularity", &KartSub::colPerpendicularity,
                    "Dot product between floor and colliding wall normals. Kinoko only sets it "
                    "on a wall collision, so before the first one it may hold leftover memory");

    nb::class_<KartBoost> boost(kart, "KartBoost");

    nb::enum_<KartBoost::Type>(boost, "Type")
            .value("MiniTurbo", KartBoost::Type::MiniTurbo)
            .value("MushroomAndBoostPanel", KartBoost::Type::MushroomAndBoostPanel)
            .value("TrickAndZipper", KartBoost::Type::TrickAndZipper);

    boost.KINOKO_PROP(KartBoost, "multiplier", multiplier)
            .KINOKO_PROP(KartBoost, "acceleration", acceleration)
            .def_prop_ro("speed_limit", &KartBoost::speedLimit,
                    "The maximum speed while boosting, or -1 if there is no limit")
            .def("timer", &KartBoost::timer, nb::arg("type"),
                    "The remaining frames of a boost type")
            .def("is_active", &KartBoost::isActive, nb::arg("type"),
                    "Checks whether a boost type is active");

    nb::class_<KartMove> move(kart, "KartMove");

    nb::enum_<KartMove::ePadType> padEnum(move, "ePadType");
    padEnum.value("BoostPanel", KartMove::ePadType::BoostPanel)
            .value("BoostRamp", KartMove::ePadType::BoostRamp)
            .value("JumpPad", KartMove::ePadType::JumpPad);
    s_padTypes = EnumMembers<KartMove::ePadType>(padEnum);

    nb::enum_<KartMove::eFlags> moveEnum(move, "eFlags");
    moveEnum.value("Respawned", KartMove::eFlags::Respawned)
            .value("DriftReset", KartMove::eFlags::DriftReset)
            .value("SsmtCharged", KartMove::eFlags::SsmtCharged)
            .value("LaunchBoost", KartMove::eFlags::LaunchBoost)
            .value("SsmtLeeway", KartMove::eFlags::SsmtLeeway)
            .value("TrickableSurface", KartMove::eFlags::TrickableSurface)
            .value("WallBounce", KartMove::eFlags::WallBounce);
    s_moveFlags = EnumMembers<KartMove::eFlags>(moveEnum);

    nb::enum_<KartMove::DrivingDirection>(move, "DrivingDirection")
            .value("Forwards", KartMove::DrivingDirection::Forwards)
            .value("Braking", KartMove::DrivingDirection::Braking)
            .value("WaitingForBackwards", KartMove::DrivingDirection::WaitingForBackwards)
            .value("Backwards", KartMove::DrivingDirection::Backwards);

    // ChargedMt and ChargingSmt share a value, so Python treats ChargingSmt as an alias
    nb::enum_<KartMove::DriftState>(move, "DriftState")
            .value("NotDrifting", KartMove::DriftState::NotDrifting)
            .value("ChargingMt", KartMove::DriftState::ChargingMt)
            .value("ChargedMt", KartMove::DriftState::ChargedMt)
            .value("ChargingSmt", KartMove::DriftState::ChargingSmt)
            .value("ChargedSmt", KartMove::DriftState::ChargedSmt);

    move.KINOKO_PTR_PROP(KartMove, "jump", jump)
            .KINOKO_PTR_PROP(KartMove, "kart_scale", kartScale)
            .KINOKO_PTR_PROP(KartMove, "half_pipe", halfPipe)
            .KINOKO_REF_PROP(KartMove, "burnout", burnout)
            .KINOKO_REF_PROP(KartMove, "boost", boost)
            .KINOKO_PROP(KartMove, "drift_state", driftState)
            .KINOKO_PROP(KartMove, "mt_charge", mtCharge)
            .KINOKO_PROP(KartMove, "kcl_speed_factor", kclSpeedFactor)
            .KINOKO_PROP(KartMove, "kcl_rot_factor", kclRotFactor)
            .KINOKO_PROP(KartMove, "applied_hop_stick_x", getAppliedHopStickX)
            .KINOKO_PROP(KartMove, "soft_speed_limit", softSpeedLimit)
            .KINOKO_PROP(KartMove, "speed", speed)
            .KINOKO_PROP(KartMove, "acceleration", acceleration)
            .KINOKO_PROP(KartMove, "scale", scale)
            .KINOKO_PROP(KartMove, "hard_speed_limit", hardSpeedLimit)
            .KINOKO_PROP(KartMove, "smoothed_up", smoothedUp)
            .KINOKO_PROP(KartMove, "up", up)
            .KINOKO_PROP(KartMove, "total_scale", totalScale)
            .KINOKO_PROP(KartMove, "hitbox_scale", hitboxScale)
            .KINOKO_PROP(KartMove, "dir", dir)
            .KINOKO_PROP(KartMove, "last_dir", lastDir)
            .KINOKO_PROP(KartMove, "int_vel_dir", intVelDir)
            .KINOKO_PROP(KartMove, "smoothed_forward", smoothedForward)
            .KINOKO_PROP(KartMove, "speed_ratio_capped", speedRatioCapped)
            .KINOKO_PROP(KartMove, "speed_ratio", speedRatio)
            .KINOKO_PROP(KartMove, "floor_collision_count", floorCollisionCount)
            .KINOKO_PROP(KartMove, "hop_stick_x", hopStickX)
            .KINOKO_PROP(KartMove, "hop_pos_y", hopPosY)
            .KINOKO_PROP(KartMove, "respawn_boost_timer", respawnBoostTimer)
            .KINOKO_PROP(KartMove, "respawn_post_land_timer", respawnPostLandTimer)
            .KINOKO_PROP(KartMove, "lean_rot", leanRot)
            .def("has_pad_type", &HasPadType, nb::arg("type"),
                    "Checks whether the kart is interacting with a type of pad or ramp")
            .def_prop_ro("pad_types", &PadTypes,
                    "The set of pad and ramp types the kart is interacting with")
            .def("has_flag", &HasMoveFlag, nb::arg("flag"), "Checks whether a movement flag is set")
            .def_prop_ro("flags", &MoveFlags, "The set of movement flags that are set")
            .KINOKO_PROP(KartMove, "base_speed", baseSpeed)
            .KINOKO_PROP(KartMove, "last_speed", lastSpeed)
            .KINOKO_PROP(KartMove, "speed_drag_multiplier", speedDragMultiplier)
            .KINOKO_PROP(KartMove, "landing_dir", landingDir)
            .KINOKO_PROP(KartMove, "dir_diff", dirDiff)
            .KINOKO_PROP(KartMove, "has_landing_dir", hasLandingDir)
            .KINOKO_PROP(KartMove, "outside_drift_angle", outsideDriftAngle)
            .KINOKO_PROP(KartMove, "landing_angle", landingAngle)
            .KINOKO_PROP(KartMove, "outside_drift_last_dir", outsideDriftLastDir)
            .KINOKO_PROP(KartMove, "kcl_wheel_speed_factor", kclWheelSpeedFactor)
            .KINOKO_PROP(KartMove, "kcl_wheel_rot_factor", kclWheelRotFactor)
            .KINOKO_PROP(KartMove, "hop_frame", hopFrame)
            .KINOKO_PROP(KartMove, "hop_up", hopUp)
            .KINOKO_PROP(KartMove, "hop_dir", hopDir)
            .KINOKO_PROP(KartMove, "diving_rot", divingRot)
            .KINOKO_PROP(KartMove, "stand_still_boost_rot", standStillBoostRot)
            .KINOKO_PROP(KartMove, "smt_charge", smtCharge)
            .KINOKO_PROP(KartMove, "outside_drift_bonus", outsideDriftBonus)
            .KINOKO_PROP(KartMove, "zipper_boost_timer", zipperBoostTimer)
            .KINOKO_PROP(KartMove, "zipper_boost_duration", zipperBoostDuration)
            .KINOKO_PROP(KartMove, "offroad_invincibility_timer", offroadInvincibilityTimer)
            .KINOKO_PROP(KartMove, "ssmt_charge", ssmtCharge)
            .KINOKO_PROP(KartMove, "ssmt_leeway_timer", ssmtLeewayTimer)
            .KINOKO_PROP(KartMove, "ssmt_disable_accel_timer", ssmtDisableAccelTimer)
            .KINOKO_PROP(KartMove, "real_turn", realTurn)
            .KINOKO_PROP(KartMove, "weighted_turn", weightedTurn)
            .KINOKO_PROP(KartMove, "shock_speed_multiplier", shockSpeedMultiplier)
            .KINOKO_PROP(KartMove, "mushroom_boost_timer", mushroomBoostTimer)
            .KINOKO_PROP(KartMove, "shock_timer", shockTimer)
            .KINOKO_PROP(KartMove, "crush_timer", crushTimer)
            .KINOKO_PROP(KartMove, "non_zipper_airtime", nonZipperAirtime)
            .KINOKO_PROP(KartMove, "jump_pad_min_speed", jumpPadMinSpeed)
            .KINOKO_PROP(KartMove, "jump_pad_max_speed", jumpPadMaxSpeed)
            .KINOKO_PROP(KartMove, "jump_pad_boost_multiplier", jumpPadBoostMultiplier)
            .KINOKO_PROP(KartMove, "jump_pad_soft_speed_limit", jumpPadSoftSpeedLimit)
            .KINOKO_PROP(KartMove, "ramp_boost_timer", rampBoostTimer)
            .KINOKO_PROP(KartMove, "auto_drift_angle", autoDriftAngle)
            .KINOKO_PROP(KartMove, "auto_drift_start_frame_counter", autoDriftStartFrameCounter)
            .KINOKO_PROP(KartMove, "cannon_length", cannonLength)
            .KINOKO_PROP(KartMove, "cannon_entry_pos", cannonEntryPos)
            .KINOKO_PROP(KartMove, "cannon_dir", cannonDir)
            .KINOKO_PROP(KartMove, "cannon_orthog", cannonOrthog)
            .KINOKO_PROP(KartMove, "cannon_progress", cannonProgress)
            .KINOKO_PROP(KartMove, "hop_vel_y", hopVelY)
            .KINOKO_PROP(KartMove, "time_in_respawn", timeInRespawn)
            .KINOKO_PROP(KartMove, "respawn_pre_land_timer", respawnPreLandTimer)
            .KINOKO_PROP(KartMove, "bump_timer", bumpTimer)
            .KINOKO_PROP(KartMove, "driving_direction", drivingDirection)
            .def_prop_ro("backwards_allow_counter", &KartMove::backwardsAllowCounter,
                    "Frames spent waiting to reverse. Kinoko only sets it once driving_direction "
                    "becomes WaitingForBackwards, so it holds leftover memory until then")
            .KINOKO_PROP(KartMove, "raw_turn", rawTurn);

    // Bikes' KartMove is a KartMoveBike, which KartObjectProxy.move returns as its own type
    nb::class_<KartMoveBike, KartMove>(kart, "KartMoveBike")
            .KINOKO_PROP(KartMoveBike, "lean_rot_cap", leanRotCap)
            .KINOKO_PROP(KartMoveBike, "lean_rot_inc", leanRotInc)
            .KINOKO_PROP(KartMoveBike, "wheelie_rot", wheelieRot)
            .KINOKO_PROP(KartMoveBike, "max_wheelie_rot", maxWheelieRot)
            .KINOKO_PROP(KartMoveBike, "wheelie_frames", wheelieFrames)
            .KINOKO_PROP(KartMoveBike, "wheelie_cooldown", wheelieCooldown)
            .KINOKO_PROP(KartMoveBike, "wheelie_rot_dec", wheelieRotDec)
            .KINOKO_PROP(KartMoveBike, "auto_hard_stick_x_frames", autoHardStickXFrames)
            .KINOKO_PROP(KartMoveBike, "can_wheelie", canWheelie)
            .KINOKO_PROP(KartMoveBike, "wheelie_rot_factor", wheelieRotFactor);

    nb::class_<KartState>(kart, "KartState")
            .KINOKO_PROP(KartState, "is_drifting", isDrifting)
            .KINOKO_PROP(KartState, "cannon_point_id", cannonPointId)
            .KINOKO_PROP(KartState, "boost_ramp_type", boostRampType)
            .KINOKO_PROP(KartState, "jump_pad_variant", jumpPadVariant)
            .KINOKO_PROP(KartState, "stick_x", stickX)
            .KINOKO_PROP(KartState, "stick_y", stickY)
            .KINOKO_PROP(KartState, "airtime", airtime)
            .KINOKO_PROP(KartState, "up", up)
            .KINOKO_PROP(KartState, "soft_wall_nrm", softWallNrm)
            .KINOKO_PROP(KartState, "start_boost_charge", startBoostCharge)
            .KINOKO_PROP(KartState, "wall_bonk_timer", wallBonkTimer)
            .KINOKO_PROP(KartState, "trickable_timer", trickableTimer)
            .KINOKO_PROP(KartState, "hwg_timer", hwgTimer)
            .KINOKO_PROP(KartState, "half_pipe_invisibility_timer", halfPipeInvisibilityTimer)
            .KINOKO_PROP(KartState, "start_boost_idx", startBoostIdx)
            .def("has_status", &HasStatus<KartState>, nb::arg("flag"),
                    "Checks whether a status flag is set")
            .def_prop_ro("status", &StatusFlags<KartState>, "The set of status flags that are set");

    nb::class_<KartDynamics>(kart, "KartDynamics")
            .KINOKO_PROP(KartDynamics, "inv_inertia_tensor", invInertiaTensor)
            .KINOKO_PROP(KartDynamics, "ang_vel0_factor", angVel0Factor)
            .KINOKO_PROP(KartDynamics, "pos", pos)
            .KINOKO_PROP(KartDynamics, "velocity", velocity)
            .KINOKO_PROP(KartDynamics, "gravity", gravity)
            .KINOKO_PROP(KartDynamics, "int_vel", intVel)
            .KINOKO_PROP(KartDynamics, "main_rot", mainRot)
            .KINOKO_PROP(KartDynamics, "full_rot", fullRot)
            .KINOKO_PROP(KartDynamics, "total_force", totalForce)
            .KINOKO_PROP(KartDynamics, "ext_vel", extVel)
            .KINOKO_PROP(KartDynamics, "ang_vel0", angVel0)
            .KINOKO_PROP(KartDynamics, "moving_obj_vel", movingObjVel)
            .KINOKO_PROP(KartDynamics, "moving_road_vel", movingRoadVel)
            .KINOKO_PROP(KartDynamics, "ang_vel2", angVel2)
            .KINOKO_PROP(KartDynamics, "heading_ext_vel", headingExtVel)
            .KINOKO_PROP(KartDynamics, "inertia_tensor", inertiaTensor)
            .KINOKO_PROP(KartDynamics, "acceleration", acceleration)
            .KINOKO_PROP(KartDynamics, "speed_norm", speedNorm)
            .KINOKO_PROP(KartDynamics, "total_torque", totalTorque)
            .KINOKO_PROP(KartDynamics, "stunt_rot", stuntRot)
            .KINOKO_PROP(KartDynamics, "extra_rot", extraRot)
            .KINOKO_PROP(KartDynamics, "up", up)
            .KINOKO_PROP(KartDynamics, "stabilization_factor", stabilizationFactor)
            .KINOKO_PROP(KartDynamics, "stabilize_up", stabilizeUp)
            .KINOKO_PROP(KartDynamics, "ang_vel0_y_factor", angVel0YFactor)
            .KINOKO_PROP(KartDynamics, "scale", scale)
            .KINOKO_PROP(KartDynamics, "is_force_upright", isForceUpright)
            .KINOKO_PROP(KartDynamics, "no_gravity", noGravity)
            .KINOKO_PROP(KartDynamics, "kill_ext_vel_y", killExtVelY);

    nb::class_<KartObjectProxy>(kart, "KartObjectProxy")
            // Subsystems
            .KINOKO_PTR_PROP(KartObjectProxy, "move", move)
            .KINOKO_PTR_PROP(KartObjectProxy, "state", state)
            .KINOKO_PTR_PROP(KartObjectProxy, "dynamics", dynamics)
            .KINOKO_PTR_PROP(KartObjectProxy, "jump", jump)
            .KINOKO_PTR_PROP(KartObjectProxy, "half_pipe", halfPipe)
            .KINOKO_PTR_PROP(KartObjectProxy, "action", action)
            .KINOKO_PTR_PROP(KartObjectProxy, "body", body)
            .KINOKO_PTR_PROP(KartObjectProxy, "collide", collide)
            .KINOKO_PTR_PROP(KartObjectProxy, "collision_group", collisionGroup)
            .KINOKO_PTR_PROP(KartObjectProxy, "param", param)
            .KINOKO_PTR_PROP(KartObjectProxy, "physics", physics)
            .KINOKO_PTR_PROP(KartObjectProxy, "sub", sub)
            .KINOKO_REF_PROP(KartObjectProxy, "bsp", bsp)
            .KINOKO_PTR_PROP(KartObjectProxy, "inputs", inputs)

            // Motion
            .KINOKO_PROP(KartObjectProxy, "pos", pos)
            .KINOKO_PROP(KartObjectProxy, "prev_pos", prevPos)
            .KINOKO_PROP(KartObjectProxy, "main_rot", mainRot)
            .KINOKO_PROP(KartObjectProxy, "full_rot", fullRot)
            .KINOKO_PROP(KartObjectProxy, "velocity", velocity)
            .KINOKO_PROP(KartObjectProxy, "ext_vel", extVel)
            .KINOKO_PROP(KartObjectProxy, "int_vel", intVel)
            .KINOKO_PROP(KartObjectProxy, "ang_vel2", angVel2)
            .KINOKO_PROP(KartObjectProxy, "speed", speed)
            .KINOKO_PROP(KartObjectProxy, "acceleration", acceleration)
            .KINOKO_PROP(KartObjectProxy, "soft_speed_limit", softSpeedLimit)
            .KINOKO_PROP(KartObjectProxy, "speed_ratio", speedRatio)
            .KINOKO_PROP(KartObjectProxy, "speed_ratio_capped", speedRatioCapped)

            // Orientation and shape
            .KINOKO_PROP(KartObjectProxy, "component_x_axis", componentXAxis)
            .KINOKO_PROP(KartObjectProxy, "component_y_axis", componentYAxis)
            .KINOKO_PROP(KartObjectProxy, "component_z_axis", componentZAxis)
            .KINOKO_PROP(KartObjectProxy, "body_right", bodyRight)
            .KINOKO_PROP(KartObjectProxy, "body_up", bodyUp)
            .KINOKO_PROP(KartObjectProxy, "body_forward", bodyForward)
            .KINOKO_PROP(KartObjectProxy, "scale", scale)
            .KINOKO_PROP(KartObjectProxy, "pose", pose)

            // Single values
            .KINOKO_PROP(KartObjectProxy, "is_bike", isBike)
            .KINOKO_PROP(KartObjectProxy, "vehicle_type", vehicleType)
            .KINOKO_PROP(KartObjectProxy, "susp_count", suspCount)
            .KINOKO_PROP(KartObjectProxy, "tire_count", tireCount)
            .KINOKO_PROP(KartObjectProxy, "is_post_respawn", isPostRespawn)
            .KINOKO_PROP(KartObjectProxy, "wall_kcl_type", wallKclType)
            .KINOKO_PROP(KartObjectProxy, "wall_kcl_variant", wallKclVariant)
            .KINOKO_PROP(KartObjectProxy, "hop_stick_x", hopStickX)

            // Status
            .def("has_status", &HasStatus<KartObjectProxy>, nb::arg("flag"),
                    "Checks whether a status flag is set")
            .def_prop_ro("status", &StatusFlags<KartObjectProxy>,
                    "The set of status flags that are set")

            // Wheels
            .def("wheel_pos", &WheelPos, nb::arg("idx"))
            .def("wheel_edge_pos", &WheelEdgePos, nb::arg("idx"))
            .def("tire_physics", &TirePhysics, nb::arg("idx"), nb::rv_policy::reference)
            .def("suspension_physics", &SuspensionPhysics, nb::arg("idx"), nb::rv_policy::reference)

            // Collision
            .KINOKO_REF_PROP(KartObjectProxy, "collision_data", collisionData)
            .def("tire_collision_data", &TireCollisionData, nb::arg("idx"),
                    nb::rv_policy::reference);

    nb::class_<Kart::KartObject, KartObjectProxy>(kart, "KartObject");

    nb::class_<Kart::KartObjectManager>(kart, "KartObjectManager")
            .def_static("object", &KartObject, nb::arg("idx") = 0, nb::rv_policy::reference,
                    "Gets a player's kart. Get it again after reset() or loading a state.");
}

} // namespace Kinoko::Bindings
