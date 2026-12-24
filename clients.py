"""Три клиента, подключённые к серверу одновременно."""
import socket
import threading

N = 3
barrier = threading.Barrier(N)
print_lock = threading.Lock()  # чтобы строки разных потоков не склеивались


def client(i):
    with socket.create_connection(("127.0.0.1", 5000), timeout=5) as s:
        barrier.wait()  # все три соединения уже открыты
        msg = f"привет от клиента {i}".encode()
        s.sendall(msg)
        data = b""
        while len(data) < len(msg):
            chunk = s.recv(1024)
            if not chunk:
                break
            data += chunk
        with print_lock:
            print(f"клиент {i} получил: {data.decode()}")
        barrier.wait()  # никто не отключается раньше времени


threads = [threading.Thread(target=client, args=(i,)) for i in range(1, N + 1)]
for t in threads:
    t.start()
for t in threads:
    t.join()
