"""Loopback-only HTTP API for development; do not expose to a network."""
import argparse
import json
import sqlite3
import time
from collections import deque
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path

from auth import AuthError, AuthStore
from init_db import initialize, ROOT

MAX_BODY = 4096


class LocalServer(HTTPServer):
    def __init__(self, port, store):
        self.store = store
        self.auth_attempts = deque()
        super().__init__(("127.0.0.1", port), Handler)

    def get_request(self):
        connection, address = super().get_request()
        connection.settimeout(5)
        return connection, address

    def limit_auth(self):
        now = time.monotonic()
        while self.auth_attempts and self.auth_attempts[0] <= now - 60:
            self.auth_attempts.popleft()
        if len(self.auth_attempts) >= 12:
            raise AuthError(429, "try_again_later")
        self.auth_attempts.append(now)


class Handler(BaseHTTPRequestHandler):
    # No access logs: never print credentials, tokens or user input.
    def log_message(self, format, *args):
        pass

    def reply(self, status, payload):
        data = json.dumps(payload, separators=(",", ":")).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Connection", "close")
        self.end_headers()
        self.close_connection = True
        try:
            self.wfile.write(data)
        except (TimeoutError, ConnectionError):
            self.close_connection = True

    def guard(self):
        port = self.server.server_port
        if self.headers.get_all("Host") != [f"127.0.0.1:{port}"] or self.headers.get("Origin") is not None:
            raise AuthError(403, "local_clients_only")

    def read_json(self):
        lengths = self.headers.get_all("Content-Length") or []
        if self.headers.get("Transfer-Encoding") is not None or len(lengths) != 1:
            raise AuthError(400, "invalid_body")
        length = lengths[0]
        if not length.isascii() or not length.isdigit() or len(length) > 5:
            raise AuthError(400, "invalid_body")
        size = int(length)
        if not 0 < size <= MAX_BODY:
            raise AuthError(413, "invalid_body_size")
        if self.headers.get_content_type() != "application/json":
            raise AuthError(415, "json_required")
        raw = self.rfile.read(size)
        if len(raw) != size:
            raise AuthError(400, "invalid_body")
        try:
            body = json.loads(raw.decode("utf-8"))
        except (ValueError, UnicodeError, RecursionError):
            raise AuthError(400, "invalid_json") from None
        if not isinstance(body, dict):
            raise AuthError(400, "invalid_json")
        return body

    def bearer(self):
        headers = self.headers.get_all("Authorization") or []
        if len(headers) != 1 or not headers[0].startswith("Bearer "):
            raise AuthError(401, "invalid_session")
        return headers[0][7:]

    def dispatch(self, method):
        try:
            self.guard()
            store = self.server.store
            if method == "GET" and self.path == "/health":
                self.reply(200, {"status": "ok", "mode": "local-development"})
            elif method == "GET" and self.path == "/v1/me":
                self.reply(200, store.profile(self.bearer()))
            elif method == "POST" and self.path in ("/v1/register", "/v1/login"):
                self.server.limit_auth()
                body = self.read_json()
                if self.path == "/v1/register":
                    if set(body) != {"username", "password", "display_name"}:
                        raise AuthError(400, "invalid_registration")
                    self.reply(201, store.register(**body))
                else:
                    if set(body) != {"username", "password"}:
                        raise AuthError(400, "invalid_credentials")
                    self.reply(200, store.login(**body))
            elif method == "POST" and self.path == "/v1/logout":
                store.logout(self.bearer())
                self.reply(200, {"logged_out": True})
            else:
                self.reply(404, {"error": "not_found"})
        except AuthError as error:
            self.reply(error.status, {"error": str(error)})
        except (sqlite3.Error, ValueError, RuntimeError):
            self.reply(500, {"error": "internal_error"})
        except (TimeoutError, ConnectionError):
            self.close_connection = True

    def do_GET(self):
        self.dispatch("GET")

    def do_POST(self):
        self.dispatch("POST")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--db", type=Path, default=ROOT / "data" / "shadow_dev.sqlite3")
    parser.add_argument("--port", type=int, default=8765)
    args = parser.parse_args()
    if not 1024 <= args.port <= 65535:
        parser.error("port must be between 1024 and 65535")
    initialize(args.db)
    with LocalServer(args.port, AuthStore(args.db)) as server:
        print(f"Local development API: http://127.0.0.1:{args.port}")
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass


if __name__ == "__main__":
    main()
