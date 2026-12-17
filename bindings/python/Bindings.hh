#pragma once

/// @file Bindings.hh
/// @brief Shared declarations for the _kinoko Python module
/// @details Each bindings file mirrors a directory in source/ and registers its classes into the
/// Python submodule for their C++ namespace (e.g. Kinoko::Kart namespace -> kinoko.kart submodule).

#include <Common.hh>

#include <egg/math/BoundBox.hh>
#include <egg/math/Matrix.hh>
#include <egg/math/Quat.hh>
#include <egg/math/Vector.hh>

#include <nanobind/nanobind.h>

#include <concepts>
#include <stdexcept>
#include <vector>

namespace nb = nanobind;

/// @brief Binds a getter without parameters as a read-only property that returns a copy
/// @param T The C++ class type
/// @param name The name for the property
/// @param getter The name of the C++ class's getter function
#define KINOKO_PROP(T, name, getter) def_prop_ro(name, [](const T &self) { return self.getter(); })

/// @brief Binds a getter that returns a pointer into game memory as a read-only property
/// @param T The C++ class type
/// @param name The name for the property
/// @param getter The name of the C++ class's getter function
/// @warning The lifecycle of the pointed-to memory is not managed by Python, so users need to
/// re-fetch pointers if the race is restarted.
#define KINOKO_PTR_PROP(T, name, getter) \
    def_prop_ro(name, [](const T &self) { return self.getter(); }, nb::rv_policy::reference)

/// @brief Binds a getter that returns a reference into game memory as a read-only property
/// @param T The C++ class type
/// @param name The name for the property
/// @param getter The name of the C++ class's getter function
/// @warning The lifecycle of the reference is not managed by Python, so users need to re-fetch
/// references if the race is restarted.
#define KINOKO_REF_PROP(T, name, getter) \
    def_prop_ro(name, [](const T &self) { return &self.getter(); }, nb::rv_policy::reference)

/// @brief Houses the bindings that enable a Python script to interface with Kinoko
namespace Kinoko::Bindings {

/// @brief A class with a static `Instance()` function that returns a pointer to its singleton
template <typename T>
concept SingletonClass = requires {
    { T::Instance() } -> std::convertible_to<T *>;
};

/// @brief Gets a singleton's instance, or throws if it doesn't exist
/// @tparam T The singleton class
/// @param name The class name to report in the error
/// @return A reference to the singleton instance
template <SingletonClass T>
T &Singleton(const char *name) {
    auto *instance = T::Instance();
    if (!instance) {
        throw std::runtime_error(
                std::string(name) + " doesn't exist (has KHostSystem.init() been called?)");
    }

    return *instance;
}

/// @brief Collects the members of a bound enum
/// @tparam E The C++ enum type
/// @param enumType The Python enum class that nanobind created for `E`
/// @return The enum's members, in the order they were bound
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
/// @tparam E The C++ enum type for the flags
/// @tparam Bits The bitfield type, which has an `onBit(E)` function (e.g. EGG::TBitFlag)
/// @param bits The bitfield to read
/// @param members The flags to check, from @ref EnumMembers
/// @return The members of `members` that are on in `bits`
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

/// @brief Throws `IndexError` if there is no player with this index
/// @param idx The index to check
/// @details Defined in @ref game/system.cc
void CheckPlayerIdx(size_t idx);

/// @brief Creates the bindings for the @ref Host namespace
/// @param kinoko The top-level `kinoko` module
/// @param host The `kinoko.host` submodule
/// @details Defined in @ref host.cc
void BindHost(nb::module_ &kinoko, nb::module_ &host);

/// @brief Creates the bindings for @ref Common.hh
/// @param kinoko The top-level `kinoko` module
/// @details Defined in @ref common.cc
void BindCommon(nb::module_ &kinoko);

/// @brief Creates the bindings for the @ref System namespace
/// @param system The `system` module
/// @details Defined in @ref game/system.cc
void BindSystem(nb::module_ &system);

/// @brief Creates the bindings for the map family of classes in the @ref System namespace
/// @param system The `system` module
/// @details Defined in @ref game/system/map.cc
void BindSystemMap(nb::module_ &system);

/// @brief Creates the bindings for the @ref Kart namespace
/// @param kart The `kart` module
/// @details Defined in @ref game/kart.cc
void BindKart(nb::module_ &kart);

/// @brief Creates the bindings for the @ref Item namespace
/// @param item The `item` module
/// @details Defined in @ref game/item.cc
void BindItem(nb::module_ &item);

/// @brief Creates the bindings for the @ref Field namespace
/// @param field The `field` module
/// @details Defined in @ref game/field.cc
void BindField(nb::module_ &field);

/// @brief Creates the bindings for the object classes in the @ref Field namespace
/// @param field The `field` module
/// @details Defined in @ref game/field/obj.cc
void BindFieldObj(nb::module_ &field);

} // namespace Kinoko::Bindings

namespace nanobind::detail {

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
