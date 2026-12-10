#pragma once

#include <string_view>

namespace tubecity {

// The release version from the CMake project.
[[nodiscard]] std::string_view version() noexcept;

}
