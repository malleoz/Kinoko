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

using System::CourseMap;
using System::MapdataAreaBase;
using System::MapdataCannonPoint;
using System::MapdataCheckPath;
using System::MapdataCheckPathAccessor;
using System::MapdataCheckPoint;
using System::MapdataCheckPointAccessor;
using System::MapdataGeoObj;
using System::MapdataJugemPoint;
using System::MapdataPointInfo;
using System::MapdataStageInfo;
using System::MapdataStartPoint;

/// Kinoko returns `nullptr` for a bad index, but the bindings raise instead
void CheckIdx(size_t idx, size_t count, const char *countName) {
    if (idx >= count) {
        throw std::out_of_range(std::format("Index out of range (see {})", countName));
    }
}

const CourseMap &Map() {
    return CheckedSingleton<CourseMap>("CourseMap");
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

const MapdataCannonPoint *CannonPoint(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getCannonPointCount(), "cannon_point_count");
    return map.getCannonPoint(idx);
}

const MapdataCheckPath *CheckPath(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getCheckPathCount(), "check_path_count");
    return map.getCheckPath(idx);
}

const MapdataCheckPoint *CheckPoint(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getCheckPointCount(), "check_point_count");
    return map.getCheckPoint(idx);
}

const MapdataGeoObj *GeoObj(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getGeoObjCount(), "geo_obj_count");
    return map.getGeoObj(idx);
}

const MapdataAreaBase *Area(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getAreaCount(), "area_count");
    return map.getArea(idx);
}

const MapdataAreaBase *AreaSorted(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getAreaCount(), "area_count");
    return map.getAreaSorted(idx);
}

const MapdataPointInfo *PointInfo(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getPointInfoCount(), "point_info_count");
    return map.getPointInfo(idx);
}

const MapdataJugemPoint *JugemPoint(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getJugemPointCount(), "jugem_point_count");
    return map.getJugemPoint(idx);
}

const MapdataStartPoint *StartPoint(u16 idx) {
    const auto &map = Map();
    CheckIdx(idx, map.getStartPointCount(), "start_point_count");
    return map.getStartPoint(idx);
}

const MapdataStageInfo *StageInfo() {
    return Map().getStageInfo();
}

const MapdataCheckPath *FindCheckpathForCheckpoint(u16 checkpointId) {
    const auto &map = Map();
    CheckIdx(checkpointId, map.getCheckPointCount(), "check_point_count");
    return map.findCheckpathForCheckpoint(checkpointId);
}

const MapdataCheckPathAccessor *CheckPathAccessor() {
    return Map().checkPathAccessor();
}

const MapdataCheckPointAccessor *CheckPointAccessor() {
    return Map().checkPointAccessor();
}

// Getters with an index on the map data classes
int AreaType(const MapdataAreaBase &self) {
    return static_cast<int>(self.type());
}

EGG::Vector3f AreaRotation(const MapdataAreaBase &self) {
    return self.rotation();
}

s8 AreaRailId(const MapdataAreaBase &self) {
    return self.railId();
}

EGG::Vector3f AreaDimensions(const MapdataAreaBase &self) {
    return self.dimensions();
}

u8 CheckPointPrevId(const MapdataCheckPoint &self) {
    return self.prevId();
}

u8 CheckPointNextId(const MapdataCheckPoint &self) {
    return self.nextId();
}

u16 FinishLineCheckpointId(const MapdataCheckPointAccessor &self) {
    return self.finishLineCheckpointId();
}

s16 AreaParam(const MapdataAreaBase &self, size_t idx) {
    CheckIdx(idx, 2, "the 2 parameters");
    return self.param(idx);
}

const MapdataCheckPoint *PrevPoint(const MapdataCheckPoint &self, size_t idx) {
    CheckIdx(idx, self.prevCount(), "prev_count");
    return self.prevPoint(idx);
}

const MapdataCheckPoint *NextPoint(const MapdataCheckPoint &self, size_t idx) {
    CheckIdx(idx, self.nextCount(), "next_count");
    return self.nextPoint(idx);
}

s16 GeoObjSetting(const MapdataGeoObj &self, size_t idx) {
    CheckIdx(idx, 8, "the 8 settings");
    return self.setting(idx);
}

u8 PointInfoSetting(const MapdataPointInfo &self, size_t idx) {
    CheckIdx(idx, 2, "the 2 settings");
    return self.setting(idx);
}

nb::typed<nb::list, MapdataPointInfo::Point> PointInfoPoints(nb::handle self) {
    nb::typed<nb::list, MapdataPointInfo::Point> points;
    for (const auto &point : nb::cast<const MapdataPointInfo &>(self).points()) {
        points.append(nb::cast(&point, nb::rv_policy::reference_internal, self));
    }
    return points;
}

std::array<u16, 2> PointSetting(const MapdataPointInfo::Point &self) {
    return {self.setting[0], self.setting[1]};
}

} // namespace

void BindSystemMap(nb::module_ &system) {
    // Course data from the KMP file, which doesn't change during a race
    nb::class_<MapdataCannonPoint>(system, "MapdataCannonPoint")
            .KINOKO_PROP(MapdataCannonPoint, "pos", pos)
            .KINOKO_PROP(MapdataCannonPoint, "rot", rot)
            .KINOKO_PROP(MapdataCannonPoint, "id", id)
            .KINOKO_PROP(MapdataCannonPoint, "parameter_idx", parameterIdx);

    nb::class_<MapdataCheckPath>(system, "MapdataCheckPath")
            .def("is_point_in_path", &MapdataCheckPath::isPointInPath, nb::arg("checkpoint_id"))
            .KINOKO_PROP(MapdataCheckPath, "start", start)
            .KINOKO_PROP(MapdataCheckPath, "end", end)
            .KINOKO_PROP(MapdataCheckPath, "size", size)
            .KINOKO_PROP(MapdataCheckPath, "next", next)
            .KINOKO_PROP(MapdataCheckPath, "prev", prev)
            .KINOKO_PROP(MapdataCheckPath, "depth", depth)
            .KINOKO_PROP(MapdataCheckPath, "inv_count", invCount);

    nb::class_<MapdataCheckPathAccessor>(system, "MapdataCheckPathAccessor")
            .KINOKO_PROP(MapdataCheckPathAccessor, "lap_proportion", lapProportion);

    nb::class_<MapdataCheckPoint>(system, "MapdataCheckPoint")
            .KINOKO_PROP(MapdataCheckPoint, "is_normal_checkpoint", isNormalCheckpoint)
            .KINOKO_PROP(MapdataCheckPoint, "is_finish_line", isFinishLine)
            .KINOKO_PROP(MapdataCheckPoint, "jugem_idx", jugemIdx)
            .def_prop_ro(
                    "type", [](const MapdataCheckPoint &self) { return self.type(); },
                    "-1 for a normal checkpoint, 0 for the finish line, or the key checkpoint's "
                    "number")
            .KINOKO_PROP(MapdataCheckPoint, "next_count", nextCount)
            .KINOKO_PROP(MapdataCheckPoint, "prev_count", prevCount)
            .KINOKO_PROP(MapdataCheckPoint, "dir", dir)
            .KINOKO_PROP(MapdataCheckPoint, "left", left)
            .KINOKO_PROP(MapdataCheckPoint, "right", right)
            .KINOKO_PROP(MapdataCheckPoint, "midpoint", midpoint)
            .def_prop_ro("prev_id", &CheckPointPrevId,
                    "The ID of the previous checkpoint, or 0xFF if first in its path")
            .def_prop_ro("next_id", &CheckPointNextId,
                    "The ID of the next checkpoint, or 0xFF if last in its path")
            .KINOKO_PROP(MapdataCheckPoint, "id", id)
            .def("prev_point", &PrevPoint, nb::arg("idx"), nb::rv_policy::reference)
            .def("next_point", &NextPoint, nb::arg("idx"), nb::rv_policy::reference);

    nb::class_<MapdataCheckPointAccessor>(system, "MapdataCheckPointAccessor")
            .KINOKO_PROP(MapdataCheckPointAccessor, "last_kcp_type", lastKcpType)
            .def_prop_ro("finish_line_checkpoint_id", &FinishLineCheckpointId,
                    "The ID of the finish line checkpoint, or 0xFFFF if there is none");

    nb::class_<MapdataGeoObj>(system, "MapdataGeoObj")
            .KINOKO_PROP(MapdataGeoObj, "id", id)
            .KINOKO_PROP(MapdataGeoObj, "pos", pos)
            .KINOKO_PROP(MapdataGeoObj, "rot", rot)
            .KINOKO_PROP(MapdataGeoObj, "scale", scale)
            .KINOKO_PROP(MapdataGeoObj, "path_id", pathId)
            .def("setting", &GeoObjSetting, nb::arg("idx"))
            .KINOKO_PROP(MapdataGeoObj, "presence_flag", presenceFlag);

    nb::class_<MapdataJugemPoint>(system, "MapdataJugemPoint")
            .KINOKO_PROP(MapdataJugemPoint, "pos", pos)
            .KINOKO_PROP(MapdataJugemPoint, "rot", rot);

    nb::class_<MapdataPointInfo> pointInfo(system, "MapdataPointInfo");

    nb::class_<MapdataPointInfo::Point>(pointInfo, "Point")
            .def_ro("pos", &MapdataPointInfo::Point::pos)
            .def_prop_ro("setting", &PointSetting);

    pointInfo.KINOKO_PROP(MapdataPointInfo, "point_count", pointCount)
            .def("setting", &PointInfoSetting, nb::arg("idx"))
            .def_prop_ro("points", &PointInfoPoints);

    nb::class_<MapdataAreaBase>(system, "MapdataAreaBase")
            .def("test", &MapdataAreaBase::test, nb::arg("pos"),
                    "Checks whether a position is inside the area")
            .def_prop_ro("point_info", &MapdataAreaBase::getPointInfo, nb::rv_policy::reference,
                    "The area's route, or None if it has none")
            .def_prop_ro("type", &AreaType, "The KMP area type (Kinoko only names 3, MovingRoad)")
            .KINOKO_PROP(MapdataAreaBase, "priority", priority)
            .KINOKO_PROP(MapdataAreaBase, "position", position)
            .def_prop_ro("rotation", &AreaRotation, "The rotation in degrees")
            .KINOKO_PROP(MapdataAreaBase, "scale", scale)
            .def_prop_ro("rail_id", &AreaRailId,
                    "The index of the area's route, or -1 if it has none")
            .def_prop_ro("dimensions", &AreaDimensions,
                    "The half-width (X), height (Y) and half-depth (Z) of the area")
            .def("param", &AreaParam, nb::arg("idx"))
            .KINOKO_PROP(MapdataAreaBase, "index", index);

    nb::class_<MapdataStartPoint>(system, "MapdataStartPoint")
            .KINOKO_PROP(MapdataStartPoint, "position", position)
            .KINOKO_PROP(MapdataStartPoint, "rotation", rotation);

    nb::class_<MapdataStageInfo>(system, "MapdataStageInfo")
            .KINOKO_PROP(MapdataStageInfo, "pole_position", polePosition)
            .KINOKO_PROP(MapdataStageInfo, "translation_mode", translationMode);

    // The instance is looked up on every call, since reset() replaces it
    nb::class_<CourseMap>(system, "CourseMap")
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
