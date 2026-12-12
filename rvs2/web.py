"""Уровень 1: веб-сервер (приём запросов, валидация, проксирование).

Переменные окружения:
  WEB_HOST, WEB_PORT - где слушать
  APP_URL            - адрес сервера приложений
  MAX_N              - верхняя граница диапазона 0..N
"""
import json
import logging
import os
import sys
import urllib.error
import urllib.request
from http.server import BaseHTTPRequestHandler, HTTPServer

HOST = os.getenv("WEB_HOST", "127.0.0.1")
PORT = int(os.getenv("WEB_PORT", "8080"))
APP_URL = os.getenv("APP_URL", "http://127.0.0.1:8081/process")
N = int(os.getenv("MAX_N", "1000"))

logging.basicConfig(stream=sys.stdout, level=logging.INFO,
                    format="%(asctime)s [WEB] %(levelname)s %(message)s")
log = logging.getLogger("web")


class Handler(BaseHTTPRequestHandler):
    def reply(self, status, payload):
        data = json.dumps(payload, ensure_ascii=False).encode()
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_POST(self):
        if self.path != "/increment":
            return self.reply(404, {"error": "Not found"})
        try:
            body = json.loads(self.rfile.read(int(self.headers.get("Content-Length", 0))))
            n = int(body["number"])
            if not 0 <= n <= N:
                raise ValueError
        except (ValueError, KeyError, TypeError):
            log.error("Некорректный запрос от %s", self.client_address[0])
            return self.reply(400, {"error": f"Нужно целое число от 0 до {N}"})
        req = urllib.request.Request(APP_URL, json.dumps({"number": n}).encode(),
                                     {"Content-Type": "application/json"})
        try:
            with urllib.request.urlopen(req, timeout=30) as r:
                self.reply(r.status, json.loads(r.read()))
        except urllib.error.HTTPError as e:
            payload = json.loads(e.read())
            log.error("Ошибка от сервера приложений (n=%d): %s", n, payload)
            self.reply(e.code, payload)
        except OSError:
            log.exception("Ошибка обращения к серверу приложений")
            self.reply(502, {"error": "Сервер приложений недоступен"})

    def log_message(self, *a):
        pass


if __name__ == "__main__":
    log.info("Веб-сервер слушает %s:%d, N=%d, APP_URL=%s", HOST, PORT, N, APP_URL)
    HTTPServer((HOST, PORT), Handler).serve_forever()
