#pragma once
#include "configurator.hpp"
#include <filesystem>

namespace convert2pgn::Compressor {

std::filesystem::path unify(const ProgramArgs& args);

}  // namespace Compressor