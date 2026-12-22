#include "protocol.hpp"

#include <array>
#include <optional>
#include <string_view>

namespace ittop {

static bool is_digit(char ch) noexcept {
    return ch >= '0' && ch <= '9';
}

static bool has_forbidden_chars(std::string_view text, bool forbid_pipe) noexcept {
    for (char ch : text) {
        if (ch == '\0' || ch == '\r' || ch == '\n') {
            return true;
        }
        if (forbid_pipe && ch == '|') {
            return true;
        }
    }
    return false;
}

static bool is_type_allowed(PacketType type, bool tcp) noexcept {
    if (tcp) {
        return type == PacketType::Msg || type == PacketType::Ack;
    }
    return type == PacketType::Hello || type == PacketType::Bye;
}

static std::optional<std::string> build(PacketType type,
                                 std::string_view sender_id,
                                 std::string_view nickname,
                                 std::string_view payload,
                                 bool tcp) {
    if (!is_type_allowed(type, tcp)) {
        return std::nullopt;
    }
    if (!is_valid_sender_id(sender_id) || !is_valid_nickname(nickname)) {
        return std::nullopt;
    }
    if (type == PacketType::Msg) {
        if (!is_valid_text(payload)) {
            return std::nullopt;
        }
    } else if (!payload.empty()) {
        return std::nullopt;
    }

    std::string result;
    result.reserve(kMaxPacketBytes);
    result.append(kSignature);
    result.push_back('|');
    result.append(kVersion);
    result.push_back('|');
    result.append(type_to_string(type));
    result.push_back('|');
    result.append(sender_id);
    result.push_back('|');
    result.append(nickname);
    result.push_back('|');
    result.append(payload);
    if (tcp) {
        result.push_back('\n');
    }

    if (result.size() > kMaxPacketBytes) {
        return std::nullopt;
    }
    return result;
}

std::string_view type_to_string(PacketType type) noexcept {
    switch (type) {
    case PacketType::Hello:
        return "HELLO";
    case PacketType::Bye:
        return "BYE";
    case PacketType::Msg:
        return "MSG";
    case PacketType::Ack:
        return "ACK";
    }
    return "";
}

std::optional<PacketType> type_from_string(std::string_view text) noexcept {
    if (text == "HELLO") {
        return PacketType::Hello;
    }
    if (text == "BYE") {
        return PacketType::Bye;
    }
    if (text == "MSG") {
        return PacketType::Msg;
    }
    if (text == "ACK") {
        return PacketType::Ack;
    }
    return std::nullopt;
}

bool is_valid_sender_id(std::string_view sender_id) noexcept {
    if (sender_id.empty()) {
        return false;
    }

    std::size_t i = 0;
    while (i < sender_id.size() && is_digit(sender_id.at(i))) {
        i++;
    }
    if (i == 0) {
        return false;
    }
    if (i == sender_id.size()) {
        return true;
    }

    // Допускается один суффикс вида _N (цифры после подчёркивания).
    if (sender_id.at(i) != '_') {
        return false;
    }
    i++;
    if (i == sender_id.size()) {
        return false;
    }
    while (i < sender_id.size()) {
        if (!is_digit(sender_id.at(i))) {
            return false;
        }
        i++;
    }
    return true;
}

bool is_valid_nickname(std::string_view nickname) noexcept {
    if (nickname.empty() || nickname.size() > 64) {
        return false;
    }
    return !has_forbidden_chars(nickname, true);
}

bool is_valid_text(std::string_view text) noexcept {
    if (text.empty()) {
        return false;
    }
    return !has_forbidden_chars(text, false);
}

std::optional<std::string> build_hello(std::string_view sender_id, std::string_view nickname) {
    return build(PacketType::Hello, sender_id, nickname, {}, false);
}

std::optional<std::string> build_bye(std::string_view sender_id, std::string_view nickname) {
    return build(PacketType::Bye, sender_id, nickname, {}, false);
}

std::optional<std::string> build_msg(std::string_view sender_id,
                                     std::string_view nickname,
                                     std::string_view text) {
    return build(PacketType::Msg, sender_id, nickname, text, true);
}

std::optional<std::string> build_ack(std::string_view sender_id, std::string_view nickname) {
    return build(PacketType::Ack, sender_id, nickname, {}, true);
}

std::optional<Packet> parse_packet(std::string_view raw, bool tcp) noexcept {
    if (raw.empty() || raw.size() > kMaxPacketBytes) {
        return std::nullopt;
    }
    if (raw.find('\0') != std::string_view::npos) {
        return std::nullopt;
    }

    if (tcp) {
        if (raw.back() != '\n') {
            return std::nullopt;
        }
        raw.remove_suffix(1);
    }

    if (raw.find('\r') != std::string_view::npos || raw.find('\n') != std::string_view::npos) {
        return std::nullopt;
    }

    // Делим строку ровно по первым пяти '|': символ '|' внутри текста MSG сохраняется.
    std::array<std::size_t, 5> sep{};
    std::size_t search_pos = 0;
    for (std::size_t i = 0; i < sep.size(); i++) {
        const std::size_t found = raw.find('|', search_pos);
        if (found == std::string_view::npos) {
            return std::nullopt;
        }
        sep.at(i) = found;
        search_pos = found + 1;
    }

    const std::string_view signature = raw.substr(0, sep.at(0));
    const std::string_view version = raw.substr(sep.at(0) + 1, sep.at(1) - sep.at(0) - 1);
    const std::string_view type_text = raw.substr(sep.at(1) + 1, sep.at(2) - sep.at(1) - 1);
    const std::string_view sender_id = raw.substr(sep.at(2) + 1, sep.at(3) - sep.at(2) - 1);
    const std::string_view nickname = raw.substr(sep.at(3) + 1, sep.at(4) - sep.at(3) - 1);
    const std::string_view payload = raw.substr(sep.at(4) + 1);

    if (signature != kSignature || version != kVersion) {
        return std::nullopt;
    }

    const std::optional<PacketType> type = type_from_string(type_text);
    if (!type.has_value() || !is_type_allowed(type.value(), tcp)) {
        return std::nullopt;
    }
    if (!is_valid_sender_id(sender_id) || !is_valid_nickname(nickname)) {
        return std::nullopt;
    }

    if (type.value() == PacketType::Msg) {
        if (!is_valid_text(payload)) {
            return std::nullopt;
        }
    } else if (!payload.empty()) {
        return std::nullopt;
    }

    return Packet{type.value(), std::string(sender_id), std::string(nickname), std::string(payload)};
}

} // namespace ittop
