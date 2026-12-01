#pragma once
#include "configurator.hpp"
#include <filesystem>

namespace convert2pgn {

class Compressor {
public:
  static std::filesystem::path compress(const ProgramArgs &args);
};

} // namespace convert2pgn