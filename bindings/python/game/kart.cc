// source/game/kart -> kinoko.kart

#include "Bindings.hh"

#include <game/kart/CollisionGroup.hh>
#include <game/kart/KartAction.hh>
#include <game/kart/KartBody.hh>
#include <game/kart/KartCollide.hh>
#include <game/kart/KartDynamics.hh>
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
using Kart::KartBurnout;
using Kart::KartCollide;
using Kart::KartDynamics;
using Kart::KartJump;
using Kart::KartMove;
using Kart::KartObjectProxy;
using Kart::KartParam;
using Kart::KartPhysics;
using Kart::KartPullPath;
using Kart::KartScale;
using Kart::KartState;
using Kart::KartSub;
using Kart::WheelPhysics;

/// The named members of each flag enum, collected from their bindings in BindKart(). Only these
/// bits are reported when a bitfield is turned into a set (the status has 160 bits, for example).
std::vector<eStatus> s_statusFlags;
std::vector<KartCollide::eSurfaceFlags> s_surfaceFlags;
std::vector<KartAction::eFlags> s_actionFlags;
std::vector<KColType> s_kclTypes;

template <typename E>
std::vector<E> EnumMembers(nb::handle enumType) {
    std::vector<E> members;
    for (nb::handle member : enumType) {
        members.push_back(nb::cast<E>(member));
    }
    return members;
}

/// Turns a bitfield into the set of named flags that are on
template <typename E, typename Bits>
nb::typed<nb::set, E> FlagSet(const Bits &bits, const std::vector<E> &members) {
    nb::typed<nb::set, E> flags;
    for (E flag : members) {
        if (bits.onBit(flag)) {
            flags.add(nb::cast(flag));
        }
    }
    return flags;
}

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

/// Kinoko only has a non-const getter
KartBurnout *MoveBurnout(KartMove &self) {
    return &self.burnout();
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
    s_kclTypes = EnumMembers<KColType>(nb::type<KColType>()); // Bound by BindField()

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
    nb::class_<KartJump>(kart, "KartJump")
            .KINOKO_PROP(KartJump, "is_boost_ramp_enabled", isBoostRampEnabled)
            .def_prop_ro(
                    "type", [](const KartJump &self) { return self.type(); },
                    "The current trick's type. Outside a trick (see eStatus.InATrick) this is "
                    "StuntTrickBasic.")
            .def_prop_ro(
                    "variant", [](const KartJump &self) { return self.variant(); },
                    "The current trick's variant. Outside a trick (see eStatus.InATrick) this is "
                    "the last trick's variant.")
            .KINOKO_PROP(KartJump, "trick_delay", trickDelay);

    nb::class_<KartScale>(kart, "KartScale")
            .KINOKO_PROP(KartScale, "shrink_scale", shrinkScale)
            .KINOKO_PROP(KartScale, "press_scale", pressScale);

    nb::class_<WheelPhysics>(kart, "WheelPhysics")
            .KINOKO_PROP(WheelPhysics, "pos", pos)
            .KINOKO_PROP(WheelPhysics, "last_top_diff", lastTopDiff)
            .KINOKO_PROP(WheelPhysics, "susp_travel", suspTravel)
            .KINOKO_PROP(WheelPhysics, "topmost_pos", topmostPos)
            .KINOKO_PROP(WheelPhysics, "rel_vel", relVel)
            .KINOKO_PROP(WheelPhysics, "wheel_edge_pos", wheelEdgePos)
            .KINOKO_PTR_PROP(WheelPhysics, "hitbox_group", hitboxGroup)
            .KINOKO_PROP(WheelPhysics, "effective_radius", effectiveRadius)
            .def_prop_ro("is_overtravel", &IsOvertravel);

    nb::class_<KartBurnout>(kart, "KartBurnout").KINOKO_PROP(KartBurnout, "yaw", yaw);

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
            .KINOKO_REF_PROP(CollisionGroup, "collision_data", collisionData);

    nb::class_<KartPullPath>(kart, "KartPullPath")
            .KINOKO_PROP(KartPullPath, "incoming_idx", incomingIdx)
            .KINOKO_PROP(KartPullPath, "pull_direction", pullDirection)
            .KINOKO_PROP(KartPullPath, "pull_speed", pullSpeed)
            .KINOKO_PROP(KartPullPath, "max_pull_speed", maxPullSpeed)
            .KINOKO_PROP(KartPullPath, "road_speed_decay", roadSpeedDecay);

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
            .KINOKO_PROP(KartCollide, "col_perpendicularity", colPerpendicularity);

    nb::class_<KartAction> action(kart, "KartAction");

    nb::enum_<KartAction::eFlags> actionEnum(action, "eFlags");
    actionEnum.value("Landing", KartAction::eFlags::Landing)
            .value("FlipBounce", KartAction::eFlags::FlipBounce)
            .value("Rotating", KartAction::eFlags::Rotating)
            .value("LandingFromFlip", KartAction::eFlags::LandingFromFlip);
    s_actionFlags = EnumMembers<KartAction::eFlags>(actionEnum);

    action.def("has_flag", &HasActionFlag, nb::arg("flag"), "Checks whether an action flag is set")
            .def_prop_ro("flags", &ActionFlags, "The set of action flags that are set");

    // Physics
    nb::class_<KartPhysics>(kart, "KartPhysics")
            .KINOKO_PTR_PROP(KartPhysics, "dynamics", dynamics)
            .KINOKO_PROP(KartPhysics, "pose", pose)
            .def_prop_ro("hitbox_group", &PhysicsHitboxGroup, nb::rv_policy::reference)
            .KINOKO_PROP(KartPhysics, "x_axis", xAxis)
            .KINOKO_PROP(KartPhysics, "y_axis", yAxis)
            .KINOKO_PROP(KartPhysics, "z_axis", zAxis)
            .KINOKO_PROP(KartPhysics, "pos", pos)
            .KINOKO_PROP(KartPhysics, "half_length", halfLength);

    nb::class_<KartBody>(kart, "KartBody")
            .KINOKO_PTR_PROP(KartBody, "physics", physics)
            .KINOKO_PROP(KartBody, "sink_depth", sinkDepth);

    nb::class_<KartSub>(kart, "KartSub").KINOKO_PROP(KartSub, "susp_scale", suspScale);

    nb::class_<KartMove> move(kart, "KartMove");

    // ChargedMt and ChargingSmt share a value, so Python treats ChargingSmt as an alias
    nb::enum_<KartMove::DriftState>(move, "DriftState")
            .value("NotDrifting", KartMove::DriftState::NotDrifting)
            .value("ChargingMt", KartMove::DriftState::ChargingMt)
            .value("ChargedMt", KartMove::DriftState::ChargedMt)
            .value("ChargingSmt", KartMove::DriftState::ChargingSmt)
            .value("ChargedSmt", KartMove::DriftState::ChargedSmt);

    move.KINOKO_PTR_PROP(KartMove, "jump", jump)
            .KINOKO_PTR_PROP(KartMove, "kart_scale", kartScale)
            .def_prop_ro("burnout", &MoveBurnout, nb::rv_policy::reference)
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
            .KINOKO_PROP(KartMove, "lean_rot", leanRot);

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
            .KINOKO_PROP(KartDynamics, "heading_ext_vel", headingExtVel);

    nb::class_<KartObjectProxy>(kart, "KartObjectProxy")
            // Subsystems
            .KINOKO_PTR_PROP(KartObjectProxy, "move", move)
            .KINOKO_PTR_PROP(KartObjectProxy, "state", state)
            .KINOKO_PTR_PROP(KartObjectProxy, "dynamics", dynamics)
            .KINOKO_PTR_PROP(KartObjectProxy, "jump", jump)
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
