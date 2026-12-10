#include <tubecity/version.hpp>

#include "version_config.hpp"

std::string_view tubecity::version() noexcept
{
    return TUBECITY_PROJECT_VERSION;
}
