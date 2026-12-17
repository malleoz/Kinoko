// source/game/field -> kinoko.field

#include "Bindings.hh"

#include <game/field/CourseColMgr.hh>
#include <game/field/KColData.hh>
#include <game/field/KCollisionTypes.hh>
#include <game/field/ObjectCollisionBase.hh>
#include <game/field/ObjectCollisionBox.hh>
#include <game/field/ObjectCollisionConvexHull.hh>
#include <game/field/ObjectCollisionCylinder.hh>
#include <game/field/ObjectCollisionSphere.hh>
#include <game/field/ObjectDirector.hh>
#include <game/field/ObjectDrivableDirector.hh>
#include <game/field/Rail.hh>
#include <game/field/RailInterpolator.hh>
#include <game/field/RailManager.hh>
#include <game/field/obj/ObjectObakeManager.hh>
#include <game/field/obj/ObjectPsea.hh>

#include <game/system/CourseMap.hh>

#include <nanobind/stl/vector.h>

#include <format>

namespace Kinoko::Bindings {

namespace {

void CheckIdx(size_t idx, size_t count, const char *countName) {
    if (idx >= count) {
        throw std::out_of_range(std::format("Index out of range (see {})", countName));
    }
}

// KCL
size_t PrismCount(const Field::KColData &self) {
    return self.prismGeometry().size();
}

const Field::KColData::KCollisionPrismGeometry *PrismGeometry(nb::handle self, size_t idx) {
    const auto &data = nb::cast<const Field::KColData &>(self);
    CheckIdx(idx, data.prismGeometry().size(), "prism_count");
    return &data.prismGeometry()[idx];
}

u16 PrismAttribute(const Field::KColData &self, size_t idx) {
    CheckIdx(idx, self.prismAttributes().size(), "prism_count");
    return self.prismAttributes()[idx];
}

const Field::KColData *CourseKcl() {
    return Singleton<Field::CourseColMgr>("CourseColMgr").data();
}

// Rails
const Field::Rail *RailAt(size_t idx) {
    auto &railMgr = Singleton<Field::RailManager>("RailManager");
    CheckIdx(idx, Singleton<System::CourseMap>("CourseMap").getPointInfoCount(),
            "CourseMap.point_info_count()");
    return railMgr.rail(idx);
}

nb::typed<nb::list, System::MapdataPointInfo::Point> RailPoints(nb::handle self) {
    nb::typed<nb::list, System::MapdataPointInfo::Point> points;
    for (const auto &point : nb::cast<const Field::Rail &>(self).points()) {
        points.append(nb::cast(&point, nb::rv_policy::reference_internal, self));
    }
    return points;
}

EGG::Vector3f RailPointPos(const Field::Rail &self, u16 idx) {
    CheckIdx(idx, self.pointCount(), "point_count");
    return self.pointPos(idx);
}

std::vector<f32> RailPathPercentages(const Field::Rail &self) {
    auto percentages = self.getPathPercentages();
    return {percentages.begin(), percentages.end()};
}

// Object collision shapes
std::vector<EGG::Vector3f> WorldPoints(const Field::ObjectCollisionConvexHull &self) {
    auto points = self.worldPoints();
    return {points.begin(), points.end()};
}

// Object directors. The objects themselves are bound in field/obj.cc.
nb::typed<nb::list, Field::ObjectBase> Objects() {
    nb::typed<nb::list, Field::ObjectBase> objects;
    for (const auto *obj : Singleton<Field::ObjectDirector>("ObjectDirector").objects()) {
        objects.append(nb::cast(obj, nb::rv_policy::reference));
    }
    return objects;
}

nb::typed<nb::list, Field::ObjectBase> ManagedObjects() {
    nb::typed<nb::list, Field::ObjectBase> objects;
    for (const auto *obj : Singleton<Field::ObjectDirector>("ObjectDirector").managedObjects()) {
        objects.append(nb::cast(obj, nb::rv_policy::reference));
    }
    return objects;
}

const Field::ObjectPsea *Psea() {
    return Singleton<Field::ObjectDirector>("ObjectDirector").psea();
}

/// Kinoko requires the course to have rising water for these
const Field::ObjectDirector &RisingWaterDirector() {
    const auto &objDir = Singleton<Field::ObjectDirector>("ObjectDirector");
    if (!objDir.psea()) {
        throw std::runtime_error("This course has no rising water (see psea())");
    }
    return objDir;
}

f32 RisingWaterKillPlaneHeight() {
    return RisingWaterDirector().risingWaterKillPlaneHeight();
}

f32 DistAboveRisingWater(f32 posY) {
    return RisingWaterDirector().distAboveRisingWater(posY);
}

const Field::ObjectObakeManager *ObakeManager() {
    return Singleton<Field::ObjectDrivableDirector>("ObjectDrivableDirector").obakeManager();
}

bool HasCalcObjects() {
    return Singleton<Field::ObjectDrivableDirector>("ObjectDrivableDirector").hasCalcObjects();
}

} // namespace

void BindField(nb::module_ &field) {
    nb::enum_<Field::KColType>(field, "KColType")
            .value("Road", Field::KColType::Road)
            .value("SlipperyRoad", Field::KColType::SlipperyRoad)
            .value("WeakOffRoad", Field::KColType::WeakOffRoad)
            .value("OffRoad", Field::KColType::OffRoad)
            .value("HeavyOffRoad", Field::KColType::HeavyOffRoad)
            .value("SlipperyRoad2", Field::KColType::SlipperyRoad2)
            .value("BoostPad", Field::KColType::BoostPad)
            .value("BoostRamp", Field::KColType::BoostRamp)
            .value("JumpPad", Field::KColType::JumpPad)
            .value("ItemRoad", Field::KColType::ItemRoad)
            .value("SolidOOB", Field::KColType::SolidOOB)
            .value("MovingWater", Field::KColType::MovingWater)
            .value("Wall", Field::KColType::Wall)
            .value("InvisibleWall", Field::KColType::InvisibleWall)
            .value("ItemWall", Field::KColType::ItemWall)
            .value("Wall2", Field::KColType::Wall2)
            .value("FallBoundary", Field::KColType::FallBoundary)
            .value("CannonTrigger", Field::KColType::CannonTrigger)
            .value("ForceRecalculateRoute", Field::KColType::ForceRecalculateRoute)
            .value("HalfpipeRamp", Field::KColType::HalfpipeRamp)
            .value("PlayerWall", Field::KColType::PlayerWall)
            .value("MovingRoad", Field::KColType::MovingRoad)
            .value("StickyRoad", Field::KColType::StickyRoad)
            .value("Road2", Field::KColType::Road2)
            .value("SoundTrigger", Field::KColType::SoundTrigger)
            .value("WeakWall", Field::KColType::WeakWall)
            .value("EffectTrigger", Field::KColType::EffectTrigger)
            .value("ItemStateModifier", Field::KColType::ItemStateModifier)
            .value("HalfpipeInvisibleWall", Field::KColType::HalfpipeInvisibleWall)
            .value("RotatingRoad", Field::KColType::RotatingRoad)
            .value("SpecialWall", Field::KColType::SpecialWall)
            .value("InvisibleWall2", Field::KColType::InvisibleWall2);

    // Course collision (KCL)
    nb::class_<Field::KColData> kcolData(field, "KColData");

    nb::class_<Field::KColData::KCollisionPrismGeometry>(kcolData, "KCollisionPrismGeometry")
            .def_ro("vtx", &Field::KColData::KCollisionPrismGeometry::vtx)
            .def_ro("enrm1", &Field::KColData::KCollisionPrismGeometry::enrm1)
            .def_ro("enrm2", &Field::KColData::KCollisionPrismGeometry::enrm2)
            .def_ro("enrm3", &Field::KColData::KCollisionPrismGeometry::enrm3)
            .def_ro("fnrm", &Field::KColData::KCollisionPrismGeometry::fnrm)
            .def_ro("height", &Field::KColData::KCollisionPrismGeometry::height);

    kcolData.KINOKO_PROP(Field::KColData, "bbox", bbox)
            .def_prop_ro("prism_count", &PrismCount)
            .def("prism_geometry", &PrismGeometry, nb::arg("idx"),
                    nb::rv_policy::reference_internal)
            .def("prism_attribute", &PrismAttribute, nb::arg("idx"),
                    "The tri's KCL attribute. The low 5 bits are its KColType.");

    nb::class_<Field::CourseColMgr>(field, "CourseColMgr")
            .def_static("data", &CourseKcl, nb::rv_policy::reference, "The course's KCL");

    // Rails
    nb::class_<Field::Rail>(field, "Rail")
            .KINOKO_PROP(Field::Rail, "point_count", pointCount)
            .KINOKO_PROP(Field::Rail, "is_oscillating", isOscillating)
            .def_prop_ro("points", &RailPoints)
            .def("point_pos", &RailPointPos, nb::arg("idx"))
            .KINOKO_PROP(Field::Rail, "path_length", getPathLength)
            .def_prop_ro("path_percentages", &RailPathPercentages);

    nb::class_<Field::RailLine, Field::Rail>(field, "RailLine");
    nb::class_<Field::RailSpline, Field::Rail>(field, "RailSpline");

    nb::class_<Field::RailManager>(field, "RailManager")
            .def_static("rail", &RailAt, nb::arg("idx"), nb::rv_policy::reference);

    nb::class_<Field::RailInterpolator>(field, "RailInterpolator")
            .KINOKO_PROP(Field::RailInterpolator, "rail_length", railLength)
            .KINOKO_REF_PROP(Field::RailInterpolator, "cur_point", curPoint)
            .KINOKO_REF_PROP(Field::RailInterpolator, "next_point", nextPoint)
            .KINOKO_PTR_PROP(Field::RailInterpolator, "rail", rail)
            .KINOKO_PROP(Field::RailInterpolator, "point_count", pointCount)
            .KINOKO_PROP(Field::RailInterpolator, "speed", speed)
            .KINOKO_PROP(Field::RailInterpolator, "cur_pos", curPos)
            .KINOKO_PROP(Field::RailInterpolator, "cur_tangent_dir", curTangentDir)
            .KINOKO_PROP(Field::RailInterpolator, "curr_speed", currSpeed)
            .KINOKO_PROP(Field::RailInterpolator, "curr_segment_length", getCurrSegmentLength)
            .KINOKO_PROP(Field::RailInterpolator, "segment_t", segmentT)
            .KINOKO_PROP(Field::RailInterpolator, "is_movement_direction_forward",
                    isMovementDirectionForward)
            .KINOKO_PROP(Field::RailInterpolator, "cur_point_idx", curPointIdx)
            .KINOKO_PROP(Field::RailInterpolator, "next_point_idx", nextPointIdx);

    nb::class_<Field::RailLinearInterpolator, Field::RailInterpolator>(field,
            "RailLinearInterpolator");
    nb::class_<Field::RailSmoothInterpolator, Field::RailInterpolator>(field,
            "RailSmoothInterpolator");

    // Object collision shapes
    nb::class_<Field::ObjectCollisionBase>(field, "ObjectCollisionBase")
            .KINOKO_PROP(Field::ObjectCollisionBase, "velocity", velocity)
            .KINOKO_PROP(Field::ObjectCollisionBase, "bounding_radius", getBoundingRadius);

    nb::class_<Field::ObjectCollisionConvexHull, Field::ObjectCollisionBase>(field,
            "ObjectCollisionConvexHull")
            .def_prop_ro("world_points", &WorldPoints);

    nb::class_<Field::ObjectCollisionBox, Field::ObjectCollisionConvexHull>(field,
            "ObjectCollisionBox");

    nb::class_<Field::ObjectCollisionCylinder, Field::ObjectCollisionBase>(field,
            "ObjectCollisionCylinder")
            .KINOKO_PROP(Field::ObjectCollisionCylinder, "center", center)
            .KINOKO_PROP(Field::ObjectCollisionCylinder, "top", top)
            .KINOKO_PROP(Field::ObjectCollisionCylinder, "bottom", bottom);

    nb::class_<Field::ObjectCollisionSphere, Field::ObjectCollisionBase>(field,
            "ObjectCollisionSphere")
            .KINOKO_PROP(Field::ObjectCollisionSphere, "center", center);

    // The instances are looked up on every call, since reset() replaces them
    nb::class_<Field::ObjectDirector>(field, "ObjectDirector")
            .def_static("objects", &Objects, "Every object on the course")
            .def_static("managed_objects", &ManagedObjects,
                    "The objects that other objects access directly")
            .def_static("psea", &Psea, nb::rv_policy::reference,
                    "The rising water (GCN Peach Beach), or None if the course has none")
            .def_static("rising_water_kill_plane_height", &RisingWaterKillPlaneHeight)
            .def_static("dist_above_rising_water", &DistAboveRisingWater, nb::arg("pos_y"))
            .def_static("wanwan_max_pitch", &Field::ObjectDirector::WanwanMaxPitch);

    nb::class_<Field::ObjectDrivableDirector>(field, "ObjectDrivableDirector")
            .def_static("obake_manager", &ObakeManager, nb::rv_policy::reference,
                    "The SNES Ghost Valley 2 block manager, or None if the course has none")
            .def_static("has_calc_objects", &HasCalcObjects);
}

} // namespace Kinoko::Bindings
