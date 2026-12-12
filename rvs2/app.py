"""Уровень 2:

    Вся конфигурация берётся из переменных окружения:
    APP_HOST, APP_PORT                      - где слушать
    DB_HOST, DB_PORT, DB_NAME, DB_USER, DB_PASSWORD - PostgreSQL
    Если DB_HOST не задан, используется SQLite-файл SQLITE_PATH (для локалки).
"""
import json
import logging
import os
import sqlite3
import sys
import time
from contextlib import contextmanager
from http.server import BaseHTTPRequestHandler, HTTPServer

HOST = os.getenv("APP_HOST", "127.0.0.1")
PORT = int(os.getenv("APP_PORT", "8081"))

DB_HOST = os.getenv("DB_HOST")  # не задан -> SQLite
DB_PORT = int(os.getenv("DB_PORT", "5432"))
DB_NAME = os.getenv("DB_NAME", "numbers")
DB_USER = os.getenv("DB_USER")
DB_PASSWORD = os.getenv("DB_PASSWORD")
SQLITE_PATH = os.getenv("SQLITE_PATH", "numbers.db")

PH = "%s" if DB_HOST else "?"  # psycopg2 / sqlite3

# Логи в stdout: их соберёт `docker logs`
logging.basicConfig(stream=sys.stdout, level=logging.INFO,
                    format="%(asctime)s [APP] %(levelname)s %(message)s")
log = logging.getLogger("app")


def connect():
    if DB_HOST:
        import psycopg2
        return psycopg2.connect(host=DB_HOST, port=DB_PORT, dbname=DB_NAME,
                                user=DB_USER, password=DB_PASSWORD, connect_timeout=5)
    return sqlite3.connect(SQLITE_PATH)


@contextmanager
def db():
    conn = connect()
    try:
        with conn:
            yield conn.cursor()
    finally:
        conn.close()


def init_db():
    """БД в соседнем контейнере может стартовать позже - ждём её."""
    for attempt in range(1, 31):
        try:
            with db() as cur:
                cur.execute("CREATE TABLE IF NOT EXISTS processed (value INTEGER PRIMARY KEY)")
            target = f"PostgreSQL {DB_HOST}:{DB_PORT}/{DB_NAME}" if DB_HOST else f"SQLite {SQLITE_PATH}"
            log.info("БД готова: %s", target)
            return
        except Exception as e:
            log.warning("БД недоступна (попытка %d/30): %s", attempt, e)
            time.sleep(2)
    raise SystemExit("БД так и не стала доступна")


def exists(cur, value):
    cur.execute(f"SELECT 1 FROM processed WHERE value = {PH}", (value,))
    return cur.fetchone() is not None


def process(n):
    """Возвращает (http_status, dict)."""
    with db() as cur:
        if exists(cur, n):
            log.error("Исключение #1: число %d уже поступало", n)
            return 409, {"error": "Число уже было обработано", "code": 1}
        if exists(cur, n + 1):
            log.error("Исключение #2: число %d на единицу меньше уже обработанного %d", n, n + 1)
            return 409, {"error": "Число на единицу меньше уже обработанного", "code": 2}
        cur.execute(f"INSERT INTO processed(value) VALUES ({PH})", (n,))
        log.info("Обработано %d -> %d", n, n + 1)
        return 200, {"result": n + 1}


class Handler(BaseHTTPRequestHandler):
    def do_POST(self):
        try:
            body = json.loads(self.rfile.read(int(self.headers.get("Content-Length", 0))))
            status, payload = process(int(body["number"]))
        except (ValueError, KeyError, TypeError):
            status, payload = 400, {"error": "Некорректные данные"}
        except Exception:
            log.exception("Ошибка работы с БД")
            status, payload = 500, {"error": "Внутренняя ошибка"}
        data = json.dumps(payload, ensure_ascii=False).encode()
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def log_message(self, *a):
        pass


if __name__ == "__main__":
    init_db()
    log.info("Сервер приложений слушает %s:%d", HOST, PORT)
    HTTPServer((HOST, PORT), Handler).serve_forever()
