#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "ignis/shader.h"
#include "ignis/texture.h"
#include "ignis/hash.h"

namespace py = pybind11;

PYBIND11_MODULE(ignis, m) {
    m.doc() = "IGNIS core Python bindings";

    m.def("hash_spirv", [](py::bytes blob) {
        auto view = std::string_view(blob);
        ignis::SpirvBlob spirv(view.size() / 4);
        std::memcpy(spirv.data(), view.data(), view.size());
        return ignis::hashSpirv(spirv);
    }, py::arg("blob"), "Compute xxHash64 of a SPIR-V blob");

    m.def("xxhash64", [](py::bytes data, uint64_t seed) {
        auto view = std::string_view(data);
        return ignis::xxhash64(
            {reinterpret_cast<const uint8_t*>(view.data()), view.size()}, seed);
    }, py::arg("data"), py::arg("seed") = 0, "Compute xxHash64 of raw bytes");
}
