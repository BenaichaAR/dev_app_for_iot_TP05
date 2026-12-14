# TP05 - The PC is the reference clock (simple NTP server)
# Run: python3 pc_server.py

import socket
import time

PORT = 5005


def now():
    """PC time in microseconds."""
    return time.time_ns() // 1000


def show(second, pulses):
    """Print the difference between the pulses of all boards for one second."""
    if len(pulses) < 2:
        print(f"second {second}: only {len(pulses)} board, waiting for another one...")
        return
    difference = max(pulses.values()) - min(pulses.values())
    print(f"second {second}: {len(pulses)} boards, difference = {difference / 1000:.2f} ms")


def main():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(("0.0.0.0", PORT))
    print(f"Server ready on port {PORT}, waiting for the boards...")

    current_second = None
    pulses = {}  # board IP -> time when its pulse arrived

    while True:
        data, address = sock.recvfrom(100)
        arrival = now()
        words = data.decode(errors="ignore").split()
        if len(words) != 2 or not words[1].lstrip("-").isdigit():
            continue  # not a message from our boards

        # A board asks for the time: answer "T1 T2 T3"
        if words[0] == "ASK":
            T1 = words[1]
            T2 = arrival
            T3 = now()
            sock.sendto(f"{T1} {T2} {T3}".encode(), address)

        # A board sends its pulse: remember when it arrived
        elif words[0] == "PULSE":
            second = int(words[1])
            if second != current_second:  # a new second starts: show the previous one
                if current_second is not None:
                    show(current_second, pulses)
                current_second = second
                pulses = {}
            pulses[address[0]] = arrival


try:
    main()
except KeyboardInterrupt:
    print("\nStopped")
