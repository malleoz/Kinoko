#include <nanobind/nanobind.h>

namespace nb = nanobind;

NB_MODULE(_kinoko, m) {
    m.doc() = "Python bindings for Kinoko";
}
