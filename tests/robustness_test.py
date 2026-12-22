import socket

HOST, PORT = "127.0.0.1", 49500
UDP_BAD = [b"", b"HELLO|1|1205|Bad|", b"ITTOP|1|HELLO|1205", b"X" * 2000]
TCP_BAD = [b"ITTOP|1|MSG|1205|Bad|no newline", b"", b"ITTOP|1|MSG|1205", b"HELLO|1|1205|Bad|\n"]

udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
for data in UDP_BAD:
    udp.sendto(data, (HOST, PORT))
udp.close()
for data in TCP_BAD:
    with socket.create_connection((HOST, PORT), timeout=3) as tcp:
        tcp.sendall(data)
print("Битые пакеты отправлены: UDP =", len(UDP_BAD), ", TCP =", len(TCP_BAD))
