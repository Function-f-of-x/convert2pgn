// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Function f(x)
#pragma once
#include "configurator.hpp"

namespace convert2pgn {

class Parsor {
public:
  static ProgramArgs parse_args(std::vector<std::string> raw_args);

private:
  static void filter_args(std::vector<std::string> &raw_args);
  static void merge_single_quotes(std::vector<std::string> &raw_args);
  static std::vector<int64_t> parse_frame_range(const std::string &raw_range, std::string_view range_type,
                                                int64_t last_frame);
  static std::vector<int64_t> parse_frame_filter(const std::vector<std::string> &raw_filters,
                                                 std::string_view filter_type, int64_t last_frame = -1);
  static std::unordered_map<int64_t, int64_t> parse_frame_mappings(const std::vector<std::string> &raw_mappings,
                                                                   int64_t last_frame = -1);
  static void check_files(const ProgramArgs &args);
  static void check_files(const ProgramArgs &args, int64_t &last_frame);
  static void print_help();
  static void print_version();
};

} // namespace convert2pgn