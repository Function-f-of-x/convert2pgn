#pragma once
#include "configurator.hpp"
#include <filesystem>

namespace convert2pgn::Unifier {

std::filesystem::path unify(const ProgramArgs& args);

}  // namespace Compressor