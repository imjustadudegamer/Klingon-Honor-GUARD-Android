#!/usr/bin/env python3
r"""Minimal self-hosted KHG master list.

KHG's IpServer.UdpServerUplink sends a GameSpy-shaped UDP heartbeat:
    \heartbeat\<queryport>\gamename\unreal
to MasterServerAddress:MasterServerPort (default 27900).

This tool records the source IP + game port (7777) and serves a plain list:
    GET http://<master>:8080/servers
    <game-ip>:7777|<label>

Set in the host's Unreal.ini:
    [IpServer.UdpServerUplink]
    DoUplink=True
    MasterServerAddress=<master-ip>
    MasterServerPort=27900
and on clients:
    [KHG.Master]
    Url=http://<master-ip>:8080/servers

No authentication, no NAT traversal, no game data.  Run it only on a network
you trust; it is deliberately dependency-free (stdlib only).
"""
import argparse
import socket
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

SERVERS = {}
LOCK = threading.Lock()
TTL_SECONDS = 360
GAME_PORT = 7777


def parse_heartbeat(payload):
    if not payload.startswith("\\heartbeat\\"):
        return None
    parts = payload.strip("\\").split("\\")
    fields = dict(zip(parts[0::2], parts[1::2]))
    try:
        return int(fields.get("heartbeat", "0"))
    except ValueError:
        return None


def udp_loop(bind, port):
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    sock.bind((bind, port))
    print(f"[khg-master] UDP heartbeat on {bind}:{port}")
    while True:
        try:
            data, addr = sock.recvfrom(2048)
            text = data.decode("latin-1", "replace")
            query_port = parse_heartbeat(text)
            if query_port is None:
                continue
            with LOCK:
                SERVERS[addr[0]] = (time.time(), GAME_PORT, query_port)
            print(f"[khg-master] heartbeat {addr[0]} game={GAME_PORT} query={query_port}")
        except Exception as exc:
            print(f"[khg-master] udp error: {exc}")


class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path.split("?")[0] not in ("/servers", "/"):
            self.send_error(404)
            return
        now = time.time()
        lines = ["# ip:gameport|label"]
        with LOCK:
            for ip, (seen, game_port, query_port) in sorted(SERVERS.items()):
                if now - seen <= TTL_SECONDS:
                    lines.append(f"{ip}:{game_port}|{ip}")
        body = ("\n".join(lines) + "\n").encode("utf-8")
        self.send_response(200)
        self.send_header("Content-Type", "text/plain; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, fmt, *args):
        print("[khg-master] http " + fmt % args)


def main():
    ap = argparse.ArgumentParser(description="KHG self-hosted master list")
    ap.add_argument("--bind", default="0.0.0.0")
    ap.add_argument("--udp-port", type=int, default=27900)
    ap.add_argument("--http-port", type=int, default=8080)
    args = ap.parse_args()
    threading.Thread(target=udp_loop, args=(args.bind, args.udp_port), daemon=True).start()
    httpd = ThreadingHTTPServer((args.bind, args.http_port), Handler)
    print(f"[khg-master] HTTP list on http://{args.bind}:{args.http_port}/servers")
    try:
        httpd.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
