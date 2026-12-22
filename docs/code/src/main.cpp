#include "peer_manager.hpp"
#include "protocol.hpp"
#include "tcp_client.hpp"
#include "tcp_server.hpp"
#include "udp_socket.hpp"

#include <atomic>
#include <chrono>
#include <iostream>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

// Прерываемый сон: проверяем stop каждые 100 мс, чтобы /exit не ждал 3 секунды.
static void sleep_interruptible(const std::atomic<bool>& stop, std::chrono::milliseconds duration) {
    const std::chrono::milliseconds step(100);
    for (std::chrono::milliseconds elapsed(0); !stop.load() && elapsed < duration; elapsed += step) {
        std::this_thread::sleep_for(step);
    }
}

// Поток 1 (UdpBroadcaster): каждые 3 секунды рассылает UDP-маяк HELLO,
// а при выходе отправляет BYE.
static void run_udp_broadcaster(const UdpSocket& socket,
                         const std::string& broadcast_ip,
                         const std::string& my_id,
                         const std::string& my_nickname,
                         const std::atomic<bool>& stop) {
    const std::optional<std::string> hello = ittop::build_hello(my_id, my_nickname);
    const std::optional<std::string> bye = ittop::build_bye(my_id, my_nickname);
    if (!hello.has_value() || !bye.has_value()) {
        return;
    }

    while (!stop.load()) {
        socket.send_to(broadcast_ip, ittop::kPort, hello.value());
        sleep_interruptible(stop, std::chrono::seconds(3));
    }

    // BYE отправляем дважды: UDP не гарантирует доставку.
    socket.send_to(broadcast_ip, ittop::kPort, bye.value());
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    socket.send_to(broadcast_ip, ittop::kPort, bye.value());
}

// Поток 2 (UdpListener): слушает 49500/UDP, отсекает собственные пакеты по SENDER_ID,
// обновляет таблицу пользователей и удаляет тех, кого не слышно более 10 секунд.
static void run_udp_listener(const UdpSocket& socket,
                      PeerManager& peers,
                      const std::string& my_id,
                      const std::atomic<bool>& stop) {
    std::string raw;
    std::string sender_ip;

    while (!stop.load()) {
        if (socket.recv_from(raw, sender_ip)) {
            const std::optional<ittop::Packet> packet = ittop::parse_packet(raw, false);
            if (packet.has_value() && packet.value().sender_id != my_id) {
                if (packet.value().type == ittop::PacketType::Hello) {
                    peers.upsert(packet.value().sender_id, packet.value().nickname, sender_ip);
                } else if (packet.value().type == ittop::PacketType::Bye) {
                    peers.remove(packet.value().sender_id);
                }
            }
        }
        peers.remove_expired(std::chrono::seconds(10));
    }
}

static void print_peers(const PeerManager& peers, std::mutex& console_mutex) {
    const std::vector<std::pair<std::string, PeerInfo>> list = peers.list();
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

    std::lock_guard<std::mutex> lock(console_mutex);
    if (list.empty()) {
        std::cout << "Активных пользователей нет.\n";
        return;
    }

    std::cout << "Активные пользователи (" << list.size() << "):\n";
    for (const std::pair<std::string, PeerInfo>& entry : list) {
        const std::string& id = entry.first;
        const PeerInfo& info = entry.second;
        const std::chrono::seconds::rep age =
            std::chrono::duration_cast<std::chrono::seconds>(now - info.last_seen).count();
        std::cout << "  " << id << " | " << info.nickname << " | " << info.ip << " | " << age << " с назад\n";
    }
}

static void send_msg_command(std::string_view args,
                      const PeerManager& peers,
                      const std::string& my_id,
                      const std::string& my_nickname,
                      std::mutex& console_mutex) {
    while (!args.empty() && args.front() == ' ') {
        args.remove_prefix(1);
    }

    const std::size_t space_pos = args.find(' ');
    if (space_pos == std::string_view::npos) {
        std::lock_guard<std::mutex> lock(console_mutex);
        std::cout << "Использование: /msg <SENDER_ID> <текст>\n";
        return;
    }

    const std::string_view target_id = args.substr(0, space_pos);
    std::string_view text = args.substr(space_pos + 1);
    while (!text.empty() && text.front() == ' ') {
        text.remove_prefix(1);
    }

    if (!ittop::is_valid_sender_id(target_id) || !ittop::is_valid_text(text)) {
        std::lock_guard<std::mutex> lock(console_mutex);
        std::cout << "Некорректный SENDER_ID или пустой текст сообщения.\n";
        return;
    }
    if (target_id == my_id) {
        std::lock_guard<std::mutex> lock(console_mutex);
        std::cout << "Нельзя отправить сообщение самому себе.\n";
        return;
    }

    const std::optional<PeerInfo> peer = peers.find(std::string(target_id));
    if (!peer.has_value()) {
        std::lock_guard<std::mutex> lock(console_mutex);
        std::cout << "Пользователь " << target_id << " не найден в списке онлайн.\n";
        return;
    }

    const std::optional<std::string> packet = ittop::build_msg(my_id, my_nickname, text);
    if (!packet.has_value()) {
        std::lock_guard<std::mutex> lock(console_mutex);
        std::cout << "Ошибка: сообщение превышает лимит " << ittop::kMaxPacketBytes << " байт.\n";
        return;
    }

    TcpClient client;
    const SendResult result = client.send_message(peer.value().ip, ittop::kPort, packet.value());

    std::lock_guard<std::mutex> lock(console_mutex);
    if (result.delivered) {
        std::cout << "Доставлено (" << peer.value().nickname << ", " << peer.value().ip << ")\n";
    } else {
        std::cout << "Не доставлено: " << result.reason << '\n';
    }
}

int main(int argc, char* argv[]) {
    net::init_console();

    net::NetSession session;
    if (!session.is_ok()) {
        std::cerr << "Ошибка инициализации Winsock.\n";
        return 1;
    }

    std::vector<std::string> arguments;
    arguments.reserve(static_cast<std::size_t>(argc));
    for (int i = 0; i < argc; i++) {
        arguments.push_back(argv[i]);
    }

    // Аргументы запуска: [broadcast_ip] [sender_id] [nickname]
    const std::string broadcast_ip =
        (arguments.size() >= 2 && !arguments.at(1).empty()) ? arguments.at(1) : std::string(ittop::kDefaultBroadcast);
    const std::string my_id =
        (arguments.size() >= 3 && !arguments.at(2).empty()) ? arguments.at(2) : std::string(ittop::kDefaultSenderId);
    const std::string my_nickname =
        (arguments.size() >= 4 && !arguments.at(3).empty()) ? arguments.at(3) : std::string(ittop::kDefaultNickname);

    if (!ittop::is_valid_sender_id(my_id) || !ittop::is_valid_nickname(my_nickname)) {
        std::cerr << "Некорректный SENDER_ID или NICKNAME (в нике запрещён символ '|').\n";
        return 1;
    }

    PeerManager peers;
    std::mutex console_mutex;
    std::atomic<bool> stop{false};

    UdpSocket broadcaster;
    if (!broadcaster.open_broadcaster()) {
        std::cerr << "Не удалось открыть UDP-сокет для рассылки HELLO.\n";
        return 1;
    }

    UdpSocket listener;
    if (!listener.open_listener(ittop::kPort, 500)) {
        std::cerr << "Не удалось занять порт " << ittop::kPort << "/UDP.\n";
        return 1;
    }

    TcpServer server(my_id, my_nickname, console_mutex);
    if (!server.start(ittop::kPort)) {
        std::cerr << "Не удалось занять порт " << ittop::kPort << "/TCP.\n";
        return 1;
    }

    // Потоки 1-3; поток 4 - main (чтение команд с терминала).
    std::thread broadcaster_thread(run_udp_broadcaster, std::cref(broadcaster), std::cref(broadcast_ip),
                                   std::cref(my_id), std::cref(my_nickname), std::cref(stop));
    std::thread listener_thread(run_udp_listener, std::cref(listener), std::ref(peers),
                                std::cref(my_id), std::cref(stop));
    std::thread server_thread(&TcpServer::run, &server, std::cref(stop));

    {
        std::lock_guard<std::mutex> lock(console_mutex);
        std::cout << "ITTOP чат запущен: ID=" << my_id << ", ник=" << my_nickname
                  << ", порт=" << ittop::kPort << ", broadcast=" << broadcast_ip << "\n";
        std::cout << "Команды: /list, /msg <SENDER_ID> <текст>, /exit\n";
    }

    std::string line;
    while (std::getline(std::cin, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }
        if (line == "/exit") {
            break;
        }
        if (line == "/list") {
            print_peers(peers, console_mutex);
            continue;
        }
        if (line.rfind("/msg", 0) == 0 && (line.size() == 4 || line.at(4) == ' ')) {
            send_msg_command(std::string_view(line).substr(4), peers, my_id, my_nickname, console_mutex);
            continue;
        }

        std::lock_guard<std::mutex> lock(console_mutex);
        std::cout << "Неизвестная команда. Доступны: /list, /msg <SENDER_ID> <текст>, /exit\n";
    }

    stop.store(true);
    broadcaster_thread.join();
    listener_thread.join();
    server_thread.join();

    {
        std::lock_guard<std::mutex> lock(console_mutex);
        std::cout << "Выход выполнен.\n";
    }
    return 0;
}
