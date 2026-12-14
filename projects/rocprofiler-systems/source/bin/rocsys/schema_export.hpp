// Copyright (c) Advanced Micro Devices, Inc.
// SPDX-License-Identifier: MIT

#pragma once

#include "rocsys/options.hpp"

#include <nlohmann/json_fwd.hpp>

#include <string_view>

namespace rocprofsys::rocsys
{
/// The mode of the rocsys options, which every subcommand that reads options takes.
inline constexpr std::string_view k_common_mode = "common";

/**
 * Every option rocsys reads, as JSON, for a program that builds a rocsys command line,
 * such as ROCm Optiq. "version" is the rocprofiler-systems version. "schemas" holds one
 * parser::schema_document() per layer, each with a "mode": k_common_mode for the rocsys
 * options, then, in k_subcommands order, one for each subcommand whose options rocsys
 * reads, named as the subcommand, such as "profile". Choices a backend lists are
 * included, so --trace lists @p domains.supported.
 * @throws std::logic_error if a catalog is invalid, which is a bug in the catalog.
 */
[[nodiscard]] nlohmann::json
export_schema(const rocm_domains& domains);
}  // namespace rocprofsys::rocsys
