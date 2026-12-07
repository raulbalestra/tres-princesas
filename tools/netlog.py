#!/usr/bin/env python3
"""Receives the game's UDP debug log (DEBUG=1 builds) and prints it with timestamps.

Usage: tools/netlog.py [--port 5577] [--out build/netlog.txt]
Build with:  make debug NETLOG_HOST=<this Mac's LAN IP>
(With the default NETLOG_HOST=0.0.0.0 the Wii broadcasts, which also works on most home routers.)
"""
import argparse
import datetime
import socket


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", type=int, default=5577)
    ap.add_argument("--out", default=None)
    a = ap.parse_args()
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(("0.0.0.0", a.port))
    out = open(a.out, "a") if a.out else None
    print(f"[netlog] listening on UDP {a.port} (Ctrl+C to stop)")
    try:
        while True:
            data, addr = s.recvfrom(2048)
            line = f"{datetime.datetime.now():%H:%M:%S} {addr[0]} {data.decode('utf-8', 'replace')}"
            print(line, flush=True)
            if out:
                out.write(line + "\n"); out.flush()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
