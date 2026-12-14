// Copyright (c) Advanced Micro Devices, Inc.
// SPDX-License-Identifier: MIT

#include "rocsys/options.hpp"
#include "rocsys/profile/schema.hpp"
#include "rocsys/schema_export.hpp"

#include "common/defines.h"
#include "common/preset_registry.hpp"
#include "parser/schema.hpp"

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>

#include <algorithm>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

namespace rocprofsys::rocsys::testing
{
namespace
{
rocm_domains
installed()
{
    return { .supported = { "hip_api", "kernel_dispatch" }, .defaults = { "hip_api" } };
}

std::vector<std::string>
values_of(const nlohmann::json& items, const char* key)
{
    auto values = std::vector<std::string>{};
    std::ranges::transform(items, std::back_inserter(values),
                           [key](const nlohmann::json& item) { return item.at(key); });
    return values;
}

/// The row of @p schema whose id is @p param_id; null when it has none.
const nlohmann::json*
find_row(const nlohmann::json& schema, const std::string& param_id)
{
    const auto& rows = schema.at("parameters");
    const auto found = std::ranges::find_if(rows, [&param_id](const nlohmann::json& row) {
        return row.at("id") == param_id;
    });
    return found == rows.end() ? nullptr : &*found;
}
}  // namespace

TEST(rocsys_schema_export, modes_are_common_then_each_subcommand_with_a_catalog)
{
    const auto document = export_schema(installed());
    EXPECT_EQ(document.at("version"), ROCPROFSYS_VERSION_STRING);
    EXPECT_EQ(values_of(document.at("schemas"), "mode"),
              (std::vector<std::string>{ "common", "profile" }));
}

TEST(rocsys_schema_export, common_holds_the_rocsys_options_with_the_installed_domains)
{
    const auto  document = export_schema(installed());
    const auto& common   = document.at("schemas").at(0);
    EXPECT_EQ(values_of(common.at("parameters"), "id"),
              (std::vector<std::string>{ "trace", "output_path", "log_level" }));

    const auto* trace = find_row(common, "trace");
    ASSERT_NE(trace, nullptr);
    EXPECT_EQ(trace->at("choices"), nlohmann::json::parse(R"([
        "mpi", "ucx", "openshmem", "hip", "hip_api", "kernel_dispatch"
    ])"));
    EXPECT_EQ(trace->at("deprecated"), nlohmann::json::parse(R"({
        "replacement": "--trace", "spellings": [ "--traces" ]
    })"));
}

TEST(rocsys_schema_export, profile_holds_every_row_of_its_catalog_with_the_composites)
{
    const auto  document = export_schema(installed());
    const auto& profile  = document.at("schemas").at(1);
    const auto  catalog  = profile::make_catalog(std::make_shared<preset_registry>());
    auto        ids      = std::vector<std::string>{};
    std::ranges::transform(catalog.schema.params(), std::back_inserter(ids),
                           &parser::schema_param::id);
    EXPECT_EQ(values_of(profile.at("parameters"), "id"), ids);

    const auto* output_format = find_row(profile, "output_format");
    ASSERT_NE(output_format, nullptr);
    EXPECT_EQ(output_format->at("arg"), "--output-format");
    EXPECT_EQ(output_format->at("assigns"),
              nlohmann::json::parse(R"({ "cout_output": "false" })"));
    EXPECT_EQ(output_format->at("choice_flags").at("use_rocpd"),
              nlohmann::json::parse(R"([ "rocpd" ])"));
    const auto* trace = find_row(profile, "trace");
    ASSERT_NE(trace, nullptr);
    EXPECT_FALSE(trace->contains("arg"));
}
}  // namespace rocprofsys::rocsys::testing
