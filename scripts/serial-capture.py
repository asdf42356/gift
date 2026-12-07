#!/usr/bin/env python3
"""Capture serial output from the board, waiting for the port to appear.

Usage: python scripts/serial-capture.py COM36 -s 20 -w 120
"""
import argparse
import time

import serial
from serial.tools import list_ports


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("port")
    parser.add_argument("-b", "--baud", type=int, default=115200)
    parser.add_argument("-s", "--seconds", type=float, default=15)
    parser.add_argument("-w", "--wait", type=float, default=60)
    args = parser.parse_args()

    deadline = time.time() + args.wait
    while time.time() < deadline:
        if args.port in {p.device for p in list_ports.comports()}:
            break
        time.sleep(0.5)
    else:
        raise SystemExit(f"port {args.port} did not appear within {args.wait}s")

    ser = serial.Serial(args.port, args.baud, timeout=0.3)
    ser.dtr = False
    ser.rts = False
    end = time.time() + args.seconds
    try:
        while time.time() < end:
            data = ser.read(4096)
            if data:
                print(data.decode(errors="replace"), end="", flush=True)
    except KeyboardInterrupt:
        pass
    finally:
        ser.close()


if __name__ == "__main__":
    main()
