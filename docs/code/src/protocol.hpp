#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

// Текстовый протокол ITTOP:
//   ITTOP|1|<TYPE>|<SENDER_ID>|<NICKNAME>|<PAYLOAD>
//
//   UDP: HELLO (маяк присутствия), BYE (выход из сети)
//   TCP: MSG (личное сообщение), ACK (подтверждение); строка заканчивается '\n'
namespace ittop {

inline constexpr std::uint16_t kPort = 49500;
inline constexpr std::size_t kMaxPacketBytes = 1024;

inline constexpr std::string_view kSignature = "ITTOP";
inline constexpr std::string_view kVersion = "1";

inline constexpr std::string_view kDefaultBroadcast = "255.255.255.255";
inline constexpr std::string_view kDefaultSenderId = "1205";
inline constexpr std::string_view kDefaultNickname = "Sergey";

enum class PacketType {
    Hello,
    Bye,
    Msg,
    Ack
};

struct Packet {
    PacketType type = PacketType::Hello;
    std::string sender_id;
    std::string nickname;
    std::string payload;
};

std::string_view type_to_string(PacketType type) noexcept;
std::optional<PacketType> type_from_string(std::string_view text) noexcept;

// SENDER_ID: цифры, при необходимости с суффиксом _N (например, 1205 или 1205_1).
bool is_valid_sender_id(std::string_view sender_id) noexcept;

// NICKNAME: непустой, без '|' и управляющих символов.
bool is_valid_nickname(std::string_view nickname) noexcept;

// Текст MSG: непустой, без '\n', '\r' и '\0' (символ '|' в тексте разрешён).
bool is_valid_text(std::string_view text) noexcept;

std::optional<std::string> build_hello(std::string_view sender_id, std::string_view nickname);
std::optional<std::string> build_bye(std::string_view sender_id, std::string_view nickname);
std::optional<std::string> build_msg(std::string_view sender_id,
                                     std::string_view nickname,
                                     std::string_view text);
std::optional<std::string> build_ack(std::string_view sender_id, std::string_view nickname);

// Разбор строки протокола. tcp = true: обязателен '\n' в конце, допустимы только MSG/ACK.
// tcp = false: допустимы только HELLO/BYE. Любой мусор возвращает std::nullopt.
std::optional<Packet> parse_packet(std::string_view raw, bool tcp) noexcept;

} // namespace ittop
