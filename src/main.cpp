// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Function f(x)
#include <exception>
#include <numeric>

#include "compressor.hpp"
#include "configurator.hpp"
#include "parsor.hpp"

using namespace convert2pgn;

int main(int argc, char *argv[]) noexcept {
  try {
    std::vector<std::string> raw_args(argv, argv + argc);
    std::unordered_map<std::string_view, LogLevel::Type> possible_value_map = {
        {"silent", LogLevel::SILENT}, {"fatal", LogLevel::FATAL}, {"error", LogLevel::ERROR}, {"warn", LogLevel::WARN}, {"warning", LogLevel::WARN},
        {"info", LogLevel::INFO},     {"debug", LogLevel::DEBUG}, {"trace", LogLevel::TRACE}, {"0", LogLevel::SILENT},  {"1", LogLevel::FATAL},
        {"2", LogLevel::ERROR},       {"3", LogLevel::WARN},      {"4", LogLevel::INFO},      {"5", LogLevel::DEBUG},   {"6", LogLevel::TRACE}};
    for (const auto &&[index, arg] : raw_args | std::views::enumerate) {
      if (arg == "--loglevel") {
        if (static_cast<size_t>(index + 1) < raw_args.size()) {
          if (possible_value_map.contains(raw_args[static_cast<size_t>(index + 1)])) {
            g_logger.set_max_log_level(possible_value_map[raw_args[static_cast<size_t>(index + 1)]]);
          }
        }
      } else if (arg == "--verbose") {
        g_logger.set_verbose(true);
      }
    }
    g_logger.debug("Minimal logger initialization complete!");
    g_logger.info("Convert2pgn - a utility to convert any type of media into a Chess.com compatible PGN animation");
    g_logger.debug("Count of args: {}", argc);
    g_logger.debug("Vector of args: {}", std::accumulate(argv, argv + argc, std::string{}, [](std::string a, char *b) -> std::string {
                     a += '[';
                     a += std::string(b);
                     a += "] ";
                     return a;
                   }));

    g_logger.set_caller("Parsor");
    ProgramArgs args = Parsor::parse_args(raw_args);
    g_logger.set_caller("Main");

    if (!args.has_input_file) {
      g_logger.fatal("Error: GUI is not supported yet, please provide an input file.");
      return 1;
    }

    [[maybe_unused]] auto compressed_path = Compressor::compress(args);
  } catch (const ProgramError &e) {
    const std::string_view error_type(e.what());
    if (error_type == "show_menu") {
      return 0;
    } else if (error_type == "invalid_arg") {
      return 2;
    } else if (error_type == "input_file_error") {
      return 66;
    } else {
      return 1;
    } 
  } catch (const std::exception &e) {
    try {
      g_logger.with_caller("Main").fatal("Catched an unhandled exception: {}", e.what());
    } catch (...) {
      return 1;
    }
    return 1;
  } catch (...) {
    try {
      g_logger.with_caller("Main").fatal("Catched an unhandled exception C++ doesn't even know exists");
    } catch (...) {
      return 1;
    }
    return 1;
  }
  return 0;
}