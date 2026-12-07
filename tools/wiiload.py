#!/usr/bin/env python3
"""Wiiload client, protocol "HAXX" version 0.5 with zlib compression.

Sends a .dol/.elf to the Homebrew Channel listening on TCP 4299.

Wire format (all integers big-endian):
    "HAXX"                     4 bytes magic
    major=0, minor=5           1 byte each
    args_len                   uint16  (length of the NUL-separated argv block)
    compressed_len             uint32
    uncompressed_len           uint32  (0 would mean "not compressed")
    <compressed payload>       zlib stream (RFC1950), sent in chunks
    <args block>               argv[0]\\0argv[1]\\0...

Usage: wiiload.py [--host IP] [--port 4299] file.dol [args...]
Host defaults to $WIILOAD (accepts "tcp:192.168.0.8") or 192.168.0.8.
"""
import argparse
import os
import socket
import struct
import sys
import time
import zlib

DEFAULT_HOST = "192.168.0.8"
CHUNK = 4 * 1024


def default_host():
    env = os.environ.get("WIILOAD", "")
    if env.startswith("tcp:"):
        env = env[4:]
    return env or DEFAULT_HOST


def send(host, port, path, args, timeout=10.0):
    data = open(path, "rb").read()
    comp = zlib.compress(data, 6)
    argv = [os.path.basename(path)] + list(args)
    argblock = b"".join(a.encode("utf-8") + b"\0" for a in argv)
    if len(argblock) > 0xFFFF:
        raise ValueError("arguments too long")

    header = b"HAXX" + bytes([0, 5]) + struct.pack(">HII", len(argblock), len(comp), len(data))
    print(f"[wiiload] {path}: {len(data)} bytes, zlib {len(comp)} bytes ({100*len(comp)/max(1,len(data)):.0f}%)")
    print(f"[wiiload] connecting to {host}:{port} ...")
    t0 = time.time()
    with socket.create_connection((host, port), timeout=timeout) as s:
        s.settimeout(30.0)
        s.sendall(header)
        sent = 0
        while sent < len(comp):
            n = s.send(comp[sent:sent + CHUNK])
            sent += n
            pct = 100 * sent // len(comp)
            sys.stdout.write(f"\r[wiiload] sending {pct:3d}%")
            sys.stdout.flush()
        s.sendall(argblock)
        sys.stdout.write("\n")
    print(f"[wiiload] done in {time.time()-t0:.1f}s")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--host", default=default_host())
    ap.add_argument("--port", type=int, default=4299)
    ap.add_argument("file")
    ap.add_argument("args", nargs="*")
    a = ap.parse_args()
    try:
        send(a.host, a.port, a.file, a.args)
    except (OSError, ValueError) as e:
        print(f"[wiiload] error: {e}", file=sys.stderr)
        print("[wiiload] is the Wii on the Homebrew Channel main screen, on the same network?", file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()
