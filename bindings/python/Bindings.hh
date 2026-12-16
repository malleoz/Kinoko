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
/// - Name things in snake_case. Getters without parameters become properties (@ref KINOKO_PROP,
///   @ref KINOKO_PTR_PROP); getters with parameters become methods, and indices are range-checked.

#include <Common.hh>

#include <egg/math/BoundBox.hh>
#include <egg/math/Matrix.hh>
#include <egg/math/Quat.hh>
#include <egg/math/Vector.hh>

#include <nanobind/nanobind.h>

#include <stdexcept>
#include <vector>

namespace nb = nanobind;

/// @brief Binds a getter without parameters as a read-only property that returns a copy
/// @details Use after a `.`, e.g. `cls.KINOKO_PROP(Kart::KartMove, "speed", speed)`.
#define KINOKO_PROP(T, name, getter) def_prop_ro(name, [](const T &self) { return self.getter(); })

/// @brief Binds a getter that returns a pointer into game memory as a read-only property
/// @details Python doesn't own the result, which becomes invalid when the game memory does.
#define KINOKO_PTR_PROP(T, name, getter) \
    def_prop_ro(name, [](const T &self) { return self.getter(); }, nb::rv_policy::reference)

/// @brief Binds a getter that returns a reference into game memory as a read-only property
/// @details Like @ref KINOKO_PTR_PROP, but takes the address of the reference the getter returns,
/// so Python reads the game's object instead of a copy.
#define KINOKO_REF_PROP(T, name, getter) \
    def_prop_ro(name, [](const T &self) { return &self.getter(); }, nb::rv_policy::reference)

namespace Kinoko::Bindings {

/// @brief Gets a singleton's instance, or throws if it doesn't exist
/// @tparam T The singleton class, which has a static `Instance()`
/// @param name The class name to report in the error
template <typename T>
T &CheckedSingleton(const char *name) {
    auto *instance = T::Instance();
    if (!instance) {
        throw std::runtime_error(
                std::string(name) + " doesn't exist (has KHostSystem.init() been called?)");
    }
    return *instance;
}

/// @brief Collects the members of a bound enum
/// @details Only these members are reported when @ref FlagSet turns a bitfield into a set.
template <typename E>
std::vector<E> EnumMembers(nb::handle enumType) {
    std::vector<E> members;
    for (nb::handle member : enumType) {
        members.push_back(nb::cast<E>(member));
    }
    return members;
}

/// @brief Turns a bitfield into the set of named flags that are on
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

/// @brief Throws `IndexError` if there is no player with this index (defined in game/system.cc)
void CheckPlayerIdx(size_t idx);

// One function per bindings file. module.cc calls them in dependency order, since nanobind needs a
// base class to be registered before the classes derived from it.

void BindHost(nb::module_ &kinoko, nb::module_ &host); // host.cc
void BindCommon(nb::module_ &kinoko);                  // common.cc
void BindSystem(nb::module_ &system);                  // game/system.cc
void BindSystemMap(nb::module_ &system);               // game/system/map.cc
void BindKart(nb::module_ &kart);                      // game/kart.cc
void BindItem(nb::module_ &item);                      // game/item.cc
void BindField(nb::module_ &field);                    // game/field.cc
void BindFieldObj(nb::module_ &field);                 // game/field/obj.cc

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

template <>
struct type_caster<Kinoko::EGG::BoundBox3f> {
    NB_TYPE_CASTER(Kinoko::EGG::BoundBox3f,
            const_name("tuple[tuple[float, float, float], tuple[float, float, float]]"))

    bool from_python(handle src, uint32_t, cleanup_list *) noexcept {
        if (!PyTuple_Check(src.ptr()) || PyTuple_GET_SIZE(src.ptr()) != 2) {
            return false;
        }

        Kinoko::f32 lo[3], hi[3];
        if (!LoadFloatTuple(PyTuple_GET_ITEM(src.ptr(), 0), lo, 3) ||
                !LoadFloatTuple(PyTuple_GET_ITEM(src.ptr(), 1), hi, 3)) {
            return false;
        }
        value.min = Kinoko::EGG::Vector3f(lo[0], lo[1], lo[2]);
        value.max = Kinoko::EGG::Vector3f(hi[0], hi[1], hi[2]);
        return true;
    }

    static handle from_cpp(const Value &b, rv_policy, cleanup_list *) noexcept {
        return make_tuple(b.min, b.max).release();
    }
};

} // namespace nanobind::detail
