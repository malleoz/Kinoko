// source/game/system/map -> kinoko.system (Kinoko::System)

#include "Bindings.hh"

#include <game/system/CourseMap.hh>
#include <game/system/map/MapdataArea.hh>
#include <game/system/map/MapdataCannonPoint.hh>
#include <game/system/map/MapdataCheckPath.hh>
#include <game/system/map/MapdataCheckPoint.hh>
#include <game/system/map/MapdataGeoObj.hh>
#include <game/system/map/MapdataJugemPoint.hh>
#include <game/system/map/MapdataPointInfo.hh>
#include <game/system/map/MapdataStageInfo.hh>
#include <game/system/map/MapdataStartPoint.hh>

#include <nanobind/stl/array.h>
#include <nanobind/stl/string.h>

#include <format>

namespace Kinoko::Bindings {

namespace {

/// Kinoko returns `nullptr` for a bad index, but the bindings raise instead
void CheckIdx(size_t idx, size_t count, const char *countName) {
    if (idx >= count) {
        throw std::out_of_range(std::format("Index out of range (see {})", countName));
    }
}

const System::CourseMap &Map() {
    return Singleton<System::CourseMap>("CourseMap");
}

// CourseMap's static entry points
bool HasPlayerIdx() {
    return Map().hasPlayerIdx();
}

bool HasRailIdx() {
    return Map().hasRailIdx();
}

u32 Version() {
    return Map().version();
}

f32 SkewAngle() {
    return Map().skewAngle();
}

f32 HalfGridWidth() {
    return Map().halfGridWidth();
}

f32 LongitudinalSpacing() {
    return Map().longitudinalSpacing();
}

f32 EvenRowOffset() {
    return Map().evenRowOffset();
}

f32 OddRowOffset() {
    return Map().oddRowOffset();
}

u16 CannonPointCount() {
    return Map().getCannonPointCount();
}

u16 CheckPathCount() {
    return Map().getCheckPathCount();
}

u16 CheckPointCount() {
    return Map().getCheckPointCount();
}

u16 GeoObjCount() {
    return Map().getGeoObjCount();
}

u16 AreaCount() {
    return Map().getAreaCount();
}

u16 PointInfoCount() {
    return Map().getPointInfoCount();
}

u16 JugemPointCount() {
    return Map().getJugemPointCount();
}

u16 StageInfoCount() {
    return Map().getStageInfoCount();
}

u16 StartPointCount() {
    return Map().getStartPointCount();
}

const System::MapdataCannonPoint *CannonPoint(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getCannonPointCount(), "cannon_point_count");
    return map.getCannonPoint(idx);
}

const System::MapdataCheckPath *CheckPath(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getCheckPathCount(), "check_path_count");
    return map.getCheckPath(idx);
}

const System::MapdataCheckPoint *CheckPoint(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getCheckPointCount(), "check_point_count");
    return map.getCheckPoint(idx);
}

const System::MapdataGeoObj *GeoObj(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getGeoObjCount(), "geo_obj_count");
    return map.getGeoObj(idx);
}

const System::MapdataAreaBase *Area(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getAreaCount(), "area_count");
    return map.getArea(idx);
}

const System::MapdataAreaBase *AreaSorted(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getAreaCount(), "area_count");
    return map.getAreaSorted(idx);
}

const System::MapdataPointInfo *PointInfo(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getPointInfoCount(), "point_info_count");
    return map.getPointInfo(idx);
}

const System::MapdataJugemPoint *JugemPoint(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getJugemPointCount(), "jugem_point_count");
    return map.getJugemPoint(idx);
}

const System::MapdataStartPoint *StartPoint(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getStartPointCount(), "start_point_count");
    return map.getStartPoint(idx);
}

const System::MapdataStageInfo *StageInfo() {
    return Map().getStageInfo();
}

const System::MapdataCheckPath *FindCheckpathForCheckpoint(u16 checkpointId) {
    const auto &map = Map();
    CheckIdx(checkpointId, map.getCheckPointCount(), "check_point_count");
    return map.findCheckpathForCheckpoint(checkpointId);
}

const System::MapdataCheckPathAccessor *CheckPathAccessor() {
    return Map().checkPathAccessor();
}

const System::MapdataCheckPointAccessor *CheckPointAccessor() {
    return Map().checkPointAccessor();
}

// Getters with an index on the map data classes
int AreaType(const System::MapdataAreaBase &self) {
    return static_cast<int>(self.type());
}

EGG::Vector3f AreaRotation(const System::MapdataAreaBase &self) {
    return self.rotation();
}

s8 AreaRailId(const System::MapdataAreaBase &self) {
    return self.railId();
}

EGG::Vector3f AreaDimensions(const System::MapdataAreaBase &self) {
    return self.dimensions();
}

u8 CheckPointPrevId(const System::MapdataCheckPoint &self) {
    return self.prevId();
}

u8 CheckPointNextId(const System::MapdataCheckPoint &self) {
    return self.nextId();
}

u16 FinishLineCheckpointId(const System::MapdataCheckPointAccessor &self) {
    return self.finishLineCheckpointId();
}

s16 AreaParam(const System::MapdataAreaBase &self, size_t idx) {
    CheckIdx(idx, 2, "the 2 parameters");
    return self.param(idx);
}

const System::MapdataCheckPoint *PrevPoint(const System::MapdataCheckPoint &self, size_t idx) {
    CheckIdx(idx, self.prevCount(), "prev_count");
    return self.prevPoint(idx);
}

const System::MapdataCheckPoint *NextPoint(const System::MapdataCheckPoint &self, size_t idx) {
    CheckIdx(idx, self.nextCount(), "next_count");
    return self.nextPoint(idx);
}

s16 GeoObjSetting(const System::MapdataGeoObj &self, size_t idx) {
    CheckIdx(idx, 8, "the 8 settings");
    return self.setting(idx);
}

u8 PointInfoSetting(const System::MapdataPointInfo &self, size_t idx) {
    CheckIdx(idx, 2, "the 2 settings");
    return self.setting(idx);
}

nb::typed<nb::list, System::MapdataPointInfo::Point> PointInfoPoints(nb::handle self) {
    nb::typed<nb::list, System::MapdataPointInfo::Point> points;
    for (const auto &point : nb::cast<const System::MapdataPointInfo &>(self).points()) {
        points.append(nb::cast(&point, nb::rv_policy::reference_internal, self));
    }
    return points;
}

std::array<u16, 2> PointSetting(const System::MapdataPointInfo::Point &self) {
    return {self.setting[0], self.setting[1]};
}

} // namespace

void BindSystemMap(nb::module_ &system) {
    // Course data from the KMP file, which doesn't change during a race
    nb::class_<System::MapdataCannonPoint>(system, "MapdataCannonPoint")
            .KINOKO_PROP(System::MapdataCannonPoint, "pos", pos)
            .KINOKO_PROP(System::MapdataCannonPoint, "rot", rot)
            .KINOKO_PROP(System::MapdataCannonPoint, "id", id)
            .KINOKO_PROP(System::MapdataCannonPoint, "parameter_idx", parameterIdx);

    nb::class_<System::MapdataCheckPath>(system, "MapdataCheckPath")
            .def("is_point_in_path", &System::MapdataCheckPath::isPointInPath,
                    nb::arg("checkpoint_id"))
            .KINOKO_PROP(System::MapdataCheckPath, "start", start)
            .KINOKO_PROP(System::MapdataCheckPath, "end", end)
            .KINOKO_PROP(System::MapdataCheckPath, "size", size)
            .KINOKO_PROP(System::MapdataCheckPath, "next", next)
            .KINOKO_PROP(System::MapdataCheckPath, "prev", prev)
            .KINOKO_PROP(System::MapdataCheckPath, "depth", depth)
            .KINOKO_PROP(System::MapdataCheckPath, "inv_count", invCount);

    nb::class_<System::MapdataCheckPathAccessor>(system, "MapdataCheckPathAccessor")
            .KINOKO_PROP(System::MapdataCheckPathAccessor, "lap_proportion", lapProportion);

    nb::class_<System::MapdataCheckPoint>(system, "MapdataCheckPoint")
            .KINOKO_PROP(System::MapdataCheckPoint, "is_normal_checkpoint", isNormalCheckpoint)
            .KINOKO_PROP(System::MapdataCheckPoint, "is_finish_line", isFinishLine)
            .KINOKO_PROP(System::MapdataCheckPoint, "jugem_idx", jugemIdx)
            .def_prop_ro(
                    "type", [](const System::MapdataCheckPoint &self) { return self.type(); },
                    "-1 for a normal checkpoint, 0 for the finish line, or the key checkpoint's "
                    "number")
            .KINOKO_PROP(System::MapdataCheckPoint, "next_count", nextCount)
            .KINOKO_PROP(System::MapdataCheckPoint, "prev_count", prevCount)
            .KINOKO_PROP(System::MapdataCheckPoint, "dir", dir)
            .KINOKO_PROP(System::MapdataCheckPoint, "left", left)
            .KINOKO_PROP(System::MapdataCheckPoint, "right", right)
            .KINOKO_PROP(System::MapdataCheckPoint, "midpoint", midpoint)
            .def_prop_ro("prev_id", &CheckPointPrevId,
                    "The ID of the previous checkpoint, or 0xFF if first in its path")
            .def_prop_ro("next_id", &CheckPointNextId,
                    "The ID of the next checkpoint, or 0xFF if last in its path")
            .KINOKO_PROP(System::MapdataCheckPoint, "id", id)
            .def("prev_point", &PrevPoint, nb::arg("idx"), nb::rv_policy::reference)
            .def("next_point", &NextPoint, nb::arg("idx"), nb::rv_policy::reference);

    nb::class_<System::MapdataCheckPointAccessor>(system, "MapdataCheckPointAccessor")
            .KINOKO_PROP(System::MapdataCheckPointAccessor, "last_kcp_type", lastKcpType)
            .def_prop_ro("finish_line_checkpoint_id", &FinishLineCheckpointId,
                    "The ID of the finish line checkpoint, or 0xFFFF if there is none");

    nb::class_<System::MapdataGeoObj>(system, "MapdataGeoObj")
            .KINOKO_PROP(System::MapdataGeoObj, "id", id)
            .KINOKO_PROP(System::MapdataGeoObj, "pos", pos)
            .KINOKO_PROP(System::MapdataGeoObj, "rot", rot)
            .KINOKO_PROP(System::MapdataGeoObj, "scale", scale)
            .KINOKO_PROP(System::MapdataGeoObj, "path_id", pathId)
            .def("setting", &GeoObjSetting, nb::arg("idx"))
            .KINOKO_PROP(System::MapdataGeoObj, "presence_flag", presenceFlag);

    nb::class_<System::MapdataJugemPoint>(system, "MapdataJugemPoint")
            .KINOKO_PROP(System::MapdataJugemPoint, "pos", pos)
            .KINOKO_PROP(System::MapdataJugemPoint, "rot", rot);

    nb::class_<System::MapdataPointInfo> pointInfo(system, "MapdataPointInfo");

    nb::class_<System::MapdataPointInfo::Point>(pointInfo, "Point")
            .def_ro("pos", &System::MapdataPointInfo::Point::pos)
            .def_prop_ro("setting", &PointSetting);

    pointInfo.KINOKO_PROP(System::MapdataPointInfo, "point_count", pointCount)
            .def("setting", &PointInfoSetting, nb::arg("idx"))
            .def_prop_ro("points", &PointInfoPoints);

    nb::class_<System::MapdataAreaBase>(system, "MapdataAreaBase")
            .def("test", &System::MapdataAreaBase::test, nb::arg("pos"),
                    "Checks whether a position is inside the area")
            .def_prop_ro("point_info", &System::MapdataAreaBase::getPointInfo,
                    nb::rv_policy::reference, "The area's route, or None if it has none")
            .def_prop_ro("type", &AreaType, "The KMP area type (Kinoko only names 3, MovingRoad)")
            .KINOKO_PROP(System::MapdataAreaBase, "priority", priority)
            .KINOKO_PROP(System::MapdataAreaBase, "position", position)
            .def_prop_ro("rotation", &AreaRotation, "The rotation in degrees")
            .KINOKO_PROP(System::MapdataAreaBase, "scale", scale)
            .def_prop_ro("rail_id", &AreaRailId,
                    "The index of the area's route, or -1 if it has none")
            .def_prop_ro("dimensions", &AreaDimensions,
                    "The half-width (X), height (Y) and half-depth (Z) of the area")
            .def("param", &AreaParam, nb::arg("idx"))
            .KINOKO_PROP(System::MapdataAreaBase, "index", index);

    nb::class_<System::MapdataStartPoint>(system, "MapdataStartPoint")
            .KINOKO_PROP(System::MapdataStartPoint, "position", position)
            .KINOKO_PROP(System::MapdataStartPoint, "rotation", rotation);

    nb::class_<System::MapdataStageInfo>(system, "MapdataStageInfo")
            .KINOKO_PROP(System::MapdataStageInfo, "pole_position", polePosition)
            .KINOKO_PROP(System::MapdataStageInfo, "translation_mode", translationMode);

    // The instance is looked up on every call, since reset() replaces it
    nb::class_<System::CourseMap>(system, "CourseMap")
            .def_static("has_player_idx", &HasPlayerIdx)
            .def_static("has_rail_idx", &HasRailIdx)
            .def_static("version", &Version)
            .def_static("skew_angle", &SkewAngle)
            .def_static("half_grid_width", &HalfGridWidth)
            .def_static("longitudinal_spacing", &LongitudinalSpacing)
            .def_static("even_row_offset", &EvenRowOffset)
            .def_static("odd_row_offset", &OddRowOffset)
            .def_static("cannon_point_count", &CannonPointCount)
            .def_static("check_path_count", &CheckPathCount)
            .def_static("check_point_count", &CheckPointCount)
            .def_static("geo_obj_count", &GeoObjCount)
            .def_static("area_count", &AreaCount)
            .def_static("point_info_count", &PointInfoCount)
            .def_static("jugem_point_count", &JugemPointCount)
            .def_static("stage_info_count", &StageInfoCount)
            .def_static("start_point_count", &StartPointCount)
            .def_static("cannon_point", &CannonPoint, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("check_path", &CheckPath, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("check_point", &CheckPoint, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("geo_obj", &GeoObj, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("area", &Area, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("area_sorted", &AreaSorted, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("point_info", &PointInfo, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("jugem_point", &JugemPoint, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("start_point", &StartPoint, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("stage_info", &StageInfo, nb::rv_policy::reference,
                    "The stage info, or None if the course has none")
            .def_static("find_checkpath_for_checkpoint", &FindCheckpathForCheckpoint,
                    nb::arg("checkpoint_id"), nb::rv_policy::reference)
            .def_static("check_path_accessor", &CheckPathAccessor, nb::rv_policy::reference)
            .def_static("check_point_accessor", &CheckPointAccessor, nb::rv_policy::reference);
}

} // namespace Kinoko::Bindings
