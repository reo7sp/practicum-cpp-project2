#pragma once

#include <charconv>
#include <expected>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "types.hpp"

namespace stdx::details {

// Функция для проверки корректности входных данных и выделения из обеих строк интересующих данных для парсинга
template <typename... Ts>
constexpr std::expected<std::pair<std::vector<std::string_view>, std::vector<std::string_view>>, scan_error>
parse_sources(std::string_view input, std::string_view format) {
    std::vector<std::string_view> format_parts;  // Части формата между {}
    std::vector<std::string_view> input_parts;
    size_t start = 0;
    while (true) {
        size_t open = format.find('{', start);
        if (open == std::string_view::npos) {
            break;
        }
        size_t close = format.find('}', open);
        if (close == std::string_view::npos) {
            break;
        }

        // Если между предыдущей } и текущей { есть текст,
        // проверяем его наличие во входной строке
        if (open > start) {
            std::string_view between = format.substr(start, open - start);
            auto pos = input.find(between);
            if (input.size() < between.size() || pos == std::string_view::npos) {
                return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
            }
            if (start != 0) {
                input_parts.emplace_back(input.substr(0, pos));
            }

            input = input.substr(pos + between.size());
        }

        // Сохраняем спецификатор формата (то, что между {})
        format_parts.push_back(format.substr(open + 1, close - open - 1));
        start = close + 1;
    }

    // Проверяем оставшийся текст после последней }
    if (start < format.size()) {
        std::string_view remaining_format = format.substr(start);
        auto pos = input.find(remaining_format);
        if (input.size() < remaining_format.size() || pos == std::string_view::npos) {
            return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
        }
        input_parts.emplace_back(input.substr(0, pos));
        input = input.substr(pos + remaining_format.size());
    } else {
        input_parts.emplace_back(input);
    }

    return std::pair{format_parts, input_parts};
}

template <class T>
using base_t = std::remove_cv_t<T>;

template <class T>
inline constexpr bool can_fmt_u_v = std::is_same_v<uint8_t, base_t<T>> || std::is_same_v<uint16_t, base_t<T>> ||
                                    std::is_same_v<uint32_t, base_t<T>> || std::is_same_v<uint64_t, base_t<T>>;

template <class T>
inline constexpr bool can_fmt_d_v =
    std::is_same_v<int8_t, base_t<T>> || std::is_same_v<int16_t, base_t<T>> || std::is_same_v<int32_t, base_t<T>> ||
    std::is_same_v<int64_t, base_t<T>> || can_fmt_u_v<T>;

template <class T>
inline constexpr bool can_fmt_f_v = std::is_same_v<float, base_t<T>> || std::is_same_v<double, base_t<T>>;

template <class T>
inline constexpr bool can_fmt_s_v =
    std::is_same_v<std::string_view, base_t<T>> || std::is_same_v<std::string, base_t<T>>;

template <class T>
inline constexpr bool can_fmt_v = can_fmt_u_v<T> || can_fmt_d_v<T> || can_fmt_f_v<T> || can_fmt_s_v<T>;

template <class T>
concept CanFmt = can_fmt_v<T>;

template <class T>
concept CanFmtNum = can_fmt_u_v<T> || can_fmt_d_v<T> || can_fmt_f_v<T>;

template <CanFmtNum T>
constexpr std::expected<T, scan_error> parse_value_number(std::string_view input) {
    T num;
    auto [ptr, ec] = std::from_chars(input.data(), input.data() + input.size(), num);
    if (ec != std::errc{})
        return std::unexpected(scan_error{"input not number"});

    return num;
}

template <class T>
concept CanFmtStr = can_fmt_s_v<T>;

template <CanFmtStr T>
constexpr std::expected<T, scan_error> parse_value_string(std::string_view input) {
    return T{input};
}

// Функция для парсинга значения с учетом спецификатора формата
template <CanFmt T>
constexpr std::expected<T, scan_error> parse_value_with_format(std::string_view input, std::string_view fmt) {
    if constexpr (can_fmt_u_v<T>) {
        if (fmt == "" || fmt == "%u")
            return parse_value_number<T>(input);
    }
    if constexpr (can_fmt_d_v<T>) {
        if (fmt == "" || fmt == "%d")
            return parse_value_number<T>(input);
    }
    if constexpr (can_fmt_f_v<T>) {
        if (fmt == "" || fmt == "%f")
            return parse_value_number<T>(input);
    }
    if constexpr (can_fmt_s_v<T>) {
        if (fmt == "" || fmt == "%s")
            return parse_value_string<T>(input);
    }

    return std::unexpected(scan_error{"fmt not match to type"});
}

template <class T>
concept NotCanFmt = !can_fmt_v<T>;

template <NotCanFmt T>
constexpr std::expected<T, scan_error> parse_value_with_format(std::string_view input, std::string_view fmt) {
    return std::unexpected(scan_error{"type parse not implemented"});
}

template <typename T, std::size_t I, typename Tuple>
constexpr std::expected<void, scan_error> parse_value_and_set(Tuple& tup, const std::vector<std::string_view>& inputs,
                                                              const std::vector<std::string_view>& fmts) {
    auto res = parse_value_with_format<T>(inputs[I], fmts[I]);
    if (!res)
        return std::unexpected(res.error());

    std::get<I>(tup) = std::move(*res);

    return {};
}

template <typename... Ts, std::size_t... Is>
constexpr std::expected<scan_result<Ts...>, scan_error> fold_parse_values(const std::vector<std::string_view>& inputs,
                                                                          const std::vector<std::string_view>& formats,
                                                                          std::index_sequence<Is...>) {
    std::tuple<Ts...> tup;
    std::expected<void, scan_error> st{};
    ((st = st ? parse_value_and_set<Ts, Is>(tup, inputs, formats) : st), ...);
    if (!st)
        return std::unexpected(st.error());

    return scan_result<Ts...>{std::move(tup)};
}

}  // namespace stdx::details
