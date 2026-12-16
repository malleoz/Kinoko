// source/egg/math -> kinoko.egg
// Vector2f, Vector3f, Quatf and Matrix34f are converted to tuples by the casters in Bindings.hh,
// so they aren't bound as classes. Other EGG types go here.

#include "Bindings.hh"

namespace Kinoko::Bindings {

void BindEgg(nb::module_ &egg) {
}

} // namespace Kinoko::Bindings
