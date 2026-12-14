// Copyright (c) Advanced Micro Devices, Inc.
// SPDX-License-Identifier: MIT

#include "rocsys/schema_export.hpp"
#include "rocsys/cli_dispatcher.hpp"
#include "rocsys/options.hpp"
#include "rocsys/schema.hpp"
#include "rocsys/verb/parse.hpp"

#include "common/defines.h"
#include "common/preset_registry.hpp"
#include "parser/cli_parser.hpp"

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>

#include <memory>
#include <string_view>
#include <utility>

namespace rocprofsys::rocsys
{
namespace
{
nlohmann::json
layer_document(std::string_view mode, const verb::catalog& layer)
{
    auto document =
        verb::make_parser(layer, parser::unknown_option::report).export_schema();
    document["mode"] = mode;
    return document;
}
}  // namespace

nlohmann::json
export_schema(const rocm_domains& domains)
{
    auto schemas = nlohmann::json::array();
    schemas.push_back(layer_document(k_common_mode, make_catalog(domains)));
    for(const auto& spec : cli::k_subcommands)
    {
        if(spec.make_catalog != nullptr)
        {
            schemas.push_back(layer_document(
                spec.name, spec.make_catalog(std::make_shared<preset_registry>())));
        }
    }
    return { { "version", ROCPROFSYS_VERSION_STRING },
             { "schemas", std::move(schemas) } };
}
}  // namespace rocprofsys::rocsys
