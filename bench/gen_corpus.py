#!/usr/bin/env python3
"""Generate a deterministic test corpus for the Scripal vs. regex benchmark.

The text mixes log lines, invoices, sensor readings and prose (with some
German umlauts and misspellings), the kind of text AI agents search in.

Numbers only appear in clean contexts (no '+' signs, no digit,digit, no
leading-dot decimals, no exponents), so that hand-written regexes can
reproduce Scripal's number rules exactly and both sides must find the
same matches.

usage:
  gen_corpus.py --size 10 --out corpus.txt             one file, 10 MB
  gen_corpus.py --size 50 --files 500 --out corpus_dir  50 MB in 500 files
"""
import argparse
import os
import random

LEVELS = ["INFO", "INFO", "INFO", "DEBUG", "WARN", "ERROR"]
METHODS = ["GET", "GET", "POST", "PUT", "DELETE"]
RESOURCES = ["orders", "invoices", "users", "items", "reports"]
CUSTOMERS = ["Müller GmbH", "Acme Corp", "Schröder & Söhne", "Globex", "Initech", "Umbrella Ltd", "Weißbräu AG"]
WORDS = ("the of and to in is was for on that with as by at from this are be or an have not it which "
         "report order delivery customer invoice payment shipment warehouse account balance contract "
         "server request response latency memory network storage cluster deployment release update "
         "Lieferung Rechnung Kunde Bestellung Größe Übersicht Prüfung Änderung Maßnahme Zahlung").split()
ACK = ["acknowledgement", "acknowledgment", "aknowledgement", "acknowlegement", "acknowledgemnt", "Acknowledgement"]
EVENTS = ["fatal error in worker", "kernel panic detected", "Error while reading config", "connection reset",
          "upstream timeout", "retrying request", "cache miss", "FATAL: disk full"]


def ip(r):
    return ".".join(str(r.choice([r.randint(0, 255), r.randint(0, 255), r.randint(256, 999)])) for _ in range(4))


def log_line(r):
    ts = f"2026-{r.randint(1, 12):02d}-{r.randint(1, 28):02d} {r.randint(0, 23):02d}:{r.randint(0, 59):02d}:{r.randint(0, 59):02d}"
    if r.random() < 0.15:
        return f"{ts} {r.choice(['WARN', 'ERROR'])} {r.choice(EVENTS)} after {r.randint(100, 3000)}ms on node {r.randint(1, 64)}"
    ms = int(r.lognormvariate(5.5, 0.8))
    return (f"{ts} {r.choice(LEVELS)} {r.choice(METHODS)} /api/{r.choice(RESOURCES)}/ATX-{r.randint(1, 400)} "
            f"{r.choice([200, 200, 200, 201, 404, 500])} in {ms} ms from {ip(r)}")


def invoice_line(r):
    amount = f"{r.randint(1, 9999)}.{r.randint(0, 99):02d}"
    disc = r.choice([f"{r.randint(0, 9)}.{r.randint(0, 9)}", str(r.randint(0, 15))])
    weight = r.choice([f"{r.randint(0, 3)}.{r.randint(0, 99):02d}", str(r.randint(1, 500))])
    return (f"Invoice ATX-{r.randint(1, 400)} for {r.choice(CUSTOMERS)}: total {amount} EUR, "
            f"discount {disc} %, qty {r.randint(1, 2000)}, weight {weight}kg")


def sensor_line(r):
    t = r.choice([str(r.randint(-30, 40)), f"{r.randint(-30, 40)}.{r.randint(0, 9)}"])
    return f"sensor S{r.randint(1, 99)} temp {t} C humidity {r.randint(10, 99)} % pressure {r.randint(950, 1050)} hPa"


def prose_line(r):
    words = [r.choice(WORDS) for _ in range(r.randint(8, 20))]
    if r.random() < 0.3:
        words.insert(r.randrange(len(words)), r.choice(ACK))
    if r.random() < 0.3:
        words.insert(r.randrange(len(words)), str(r.randint(1, 5000)))
    words[0] = words[0].capitalize()
    return " ".join(words) + r.choice([".", ".", "!", "?"])


GENERATORS = [log_line, log_line, log_line, invoice_line, sensor_line, prose_line, prose_line]


def generate(r, size):
    out, n = [], 0
    while n < size:
        line = r.choice(GENERATORS)(r) + "\n"
        out.append(line)
        n += len(line.encode("utf-8"))
    return "".join(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--size", type=float, default=10, help="size in MB (default 10)")
    ap.add_argument("--files", type=int, default=0, help="split into this many files in directory --out")
    ap.add_argument("--seed", type=int, default=42)
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    r = random.Random(a.seed)
    total = int(a.size * 1024 * 1024)
    if a.files <= 0:
        with open(a.out, "w", encoding="utf-8", newline="\n") as f:
            f.write(generate(r, total))
        return
    os.makedirs(a.out, exist_ok=True)
    for i in range(a.files):
        with open(os.path.join(a.out, f"part{i:05d}.txt"), "w", encoding="utf-8", newline="\n") as f:
            f.write(generate(r, total // a.files))


if __name__ == "__main__":
    main()
