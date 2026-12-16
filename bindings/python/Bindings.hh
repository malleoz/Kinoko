#pragma once

/// @file Bindings.hh
/// @brief Shared declarations for the _kinoko Python module
/// @details Each bindings file mirrors a directory in source/ and registers its classes into the
/// Python submodule for their C++ namespace (e.g. Kinoko::Kart -> kinoko.kart).
///
/// Rules for every bindings file:
/// - Only bind read-only getters. Python must not be able to change the simulation.
/// - Return pointers into game memory with nb::rv_policy::reference. Python never owns them, and
///   they become invalid after KHostSystem.reset(), KHostSystem.destroy_instance() or loading a
///   state. This is documented for users rather than checked, so look singletons up again on
///   every access rather than storing them.
/// - Look singletons up with @ref CheckedSingleton, so a missing one raises instead of crashing.
/// - Copy small value types into Python. EGG's math types become tuples (see the end of this
///   file); other plain structs can be bound as classes with read-only fields.

#include <Common.hh>

#include <egg/math/Matrix.hh>
#include <egg/math/Quat.hh>
#include <egg/math/Vector.hh>

#include <nanobind/nanobind.h>

#include <stdexcept>

namespace nb = nanobind;

namespace Kinoko::Bindings {

/// @brief Gets a singleton's instance, or throws if it doesn't exist
/// @tparam T The singleton class, which has a static `Instance()`
/// @param name The class name to report in the error
template <typename T>
T &CheckedSingleton(const char *name) {
    auto *instance = T::Instance();
    if (!instance) {
        throw std::runtime_error(std::string(name) +
                " doesn't exist (has KHostSystem.init() been called?)");
    }
    return *instance;
}

// One function per bindings file. module.cc calls them in dependency order, since nanobind needs a
// base class to be registered before the classes derived from it.

void BindHost(nb::module_ &kinoko, nb::module_ &host); // host.cc
void BindEgg(nb::module_ &egg);                       // egg/math.cc
void BindSystem(nb::module_ &system);                 // game/system.cc
void BindSystemMap(nb::module_ &system);              // game/system/map.cc
void BindKart(nb::module_ &kart);                     // game/kart.cc
void BindItem(nb::module_ &item);                     // game/item.cc
void BindField(nb::module_ &field);                   // game/field.cc
void BindFieldJugem(nb::module_ &field);              // game/field/jugem.cc
void BindFieldObj(nb::module_ &field);                // game/field/obj.cc
void BindRender(nb::module_ &render);                 // game/render.cc
void BindScene(nb::module_ &scene);                   // game/scene.cc

} // namespace Kinoko::Bindings

// EGG's math types are converted to and from tuples instead of being bound as classes, so every
// getter that returns one gives Python a copy:
// - Vector2f: (x, y)
// - Vector3f: (x, y, z)
// - Quatf: (x, y, z, w), the same order as in memory
// - Matrix34f: three rows of (m0, m1, m2, m3)
namespace nanobind::detail {

/// @brief Reads a tuple of exactly `n` numbers
/// @return `false` if `src` isn't a tuple of `n` numbers
inline bool LoadFloatTuple(handle src, Kinoko::f32 *out, size_t n) noexcept {
    if (!PyTuple_Check(src.ptr()) || static_cast<size_t>(PyTuple_GET_SIZE(src.ptr())) != n) {
        return false;
    }

    for (size_t i = 0; i < n; ++i) {
        double d = PyFloat_AsDouble(PyTuple_GET_ITEM(src.ptr(), i));
        if (d == -1.0 && PyErr_Occurred()) {
            PyErr_Clear();
            return false;
        }
        out[i] = static_cast<Kinoko::f32>(d);
    }
    return true;
}

template <>
struct type_caster<Kinoko::EGG::Vector2f> {
    NB_TYPE_CASTER(Kinoko::EGG::Vector2f, const_name("tuple[float, float]"))

    bool from_python(handle src, uint32_t, cleanup_list *) noexcept {
        Kinoko::f32 f[2];
        if (!LoadFloatTuple(src, f, 2)) {
            return false;
        }
        value = Value(f[0], f[1]);
        return true;
    }

    static handle from_cpp(const Value &v, rv_policy, cleanup_list *) noexcept {
        return make_tuple(v.x, v.y).release();
    }
};

template <>
struct type_caster<Kinoko::EGG::Vector3f> {
    NB_TYPE_CASTER(Kinoko::EGG::Vector3f, const_name("tuple[float, float, float]"))

    bool from_python(handle src, uint32_t, cleanup_list *) noexcept {
        Kinoko::f32 f[3];
        if (!LoadFloatTuple(src, f, 3)) {
            return false;
        }
        value = Value(f[0], f[1], f[2]);
        return true;
    }

    static handle from_cpp(const Value &v, rv_policy, cleanup_list *) noexcept {
        return make_tuple(v.x, v.y, v.z).release();
    }
};

template <>
struct type_caster<Kinoko::EGG::Quatf> {
    NB_TYPE_CASTER(Kinoko::EGG::Quatf, const_name("tuple[float, float, float, float]"))

    bool from_python(handle src, uint32_t, cleanup_list *) noexcept {
        Kinoko::f32 f[4];
        if (!LoadFloatTuple(src, f, 4)) {
            return false;
        }
        value = Value(f[3], f[0], f[1], f[2]);
        return true;
    }

    static handle from_cpp(const Value &q, rv_policy, cleanup_list *) noexcept {
        return make_tuple(q.v.x, q.v.y, q.v.z, q.w).release();
    }
};

template <>
struct type_caster<Kinoko::EGG::Matrix34f> {
    NB_TYPE_CASTER(Kinoko::EGG::Matrix34f,
            const_name("tuple[tuple[float, float, float, float], tuple[float, float, float, "
                       "float], tuple[float, float, float, float]]"))

    bool from_python(handle src, uint32_t, cleanup_list *) noexcept {
        if (!PyTuple_Check(src.ptr()) || PyTuple_GET_SIZE(src.ptr()) != 3) {
            return false;
        }

        for (size_t row = 0; row < 3; ++row) {
            Kinoko::f32 f[4];
            if (!LoadFloatTuple(PyTuple_GET_ITEM(src.ptr(), row), f, 4)) {
                return false;
            }
            for (size_t col = 0; col < 4; ++col) {
                value[row, col] = f[col];
            }
        }
        return true;
    }

    static handle from_cpp(const Value &m, rv_policy, cleanup_list *) noexcept {
        auto row = [&m](size_t r) { return make_tuple(m[r, 0], m[r, 1], m[r, 2], m[r, 3]); };
        return make_tuple(row(0), row(1), row(2)).release();
    }
};

} // namespace nanobind::detail
