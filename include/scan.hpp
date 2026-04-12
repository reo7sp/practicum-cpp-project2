#pragma once

#include <expected>

#include "parse.hpp"
#include "types.hpp"

namespace stdx {

template <typename... Ts>
constexpr std::expected<details::scan_result<Ts...>, details::scan_error> scan(std::string_view input,
                                                                               std::string_view format) {
    auto res_sources = details::parse_sources(input, format);
    if (!res_sources)
        return std::unexpected(res_sources.error());

    auto& [formats, inputs] = *res_sources;
    if (formats.size() != sizeof...(Ts) || inputs.size() != sizeof...(Ts))
        return std::unexpected(details::scan_error{"input count invalid"});

    auto res_fold = details::fold_parse_values<Ts...>(inputs, formats, std::index_sequence_for<Ts...>{});

    return res_fold;
}

}  // namespace stdx
