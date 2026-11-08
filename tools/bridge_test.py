"""Talks to the LPD Bridge app on the tablet (UDP port 9750).

    python tools/bridge_test.py <tablet-ip> status            # 3 s of status: is everything connected?
    python tools/bridge_test.py <tablet-ip> nudge --on-site   # the go/no-go test: 30 cm right, then back

`nudge` moves the drone. Only run it with the drone already hovering (taken off with the remote),
at least 2 m from anything, with you holding the remote. It refuses to run without --on-site.
"""

import argparse
import json
import socket
import sys
import time

PORT = 9750
RATE_HZ = 20


class Bridge:
    def __init__(self, ip: str):
        self.addr = (ip, PORT)
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.settimeout(0.05)
        self.status: dict = {}

    def send(self, text: str):
        self.sock.sendto(text.encode(), self.addr)

    def poll(self):
        """Reads any status lines that arrived; keeps the newest."""
        while True:
            try:
                data, _ = self.sock.recvfrom(1024)
            except (socket.timeout, ConnectionResetError):
                return
            try:
                self.status = json.loads(data.decode())
            except json.JSONDecodeError:
                pass

    def hold(self, right: float, forward: float, up: float, yaw: float, seconds: float):
        """Sends one speed command 20 times per second for `seconds`."""
        end = time.time() + seconds
        while time.time() < end:
            self.send(f"v {right:.3f} {forward:.3f} {up:.3f} {yaw:.3f}")
            self.poll()
            time.sleep(1 / RATE_HZ)


def show(s: dict) -> str:
    if not s:
        return "no answer from the bridge"
    return (f"registered={s['registered']}  drone={s['product'] or '-'}  connected={s['connected']}  "
            f"virtual_stick={s['virtual_stick']}  flying={s['flying']}  battery={s['battery']}%"
            + (f"  ERROR: {s['error']}" if s.get("error") else "")
            + (f"\n  DJI warnings: {s['warnings']}" if s.get("warnings") else ""))


def status(bridge: Bridge):
    for _ in range(15):
        bridge.send("ping")
        time.sleep(0.2)
        bridge.poll()
        print(show(bridge.status), flush=True)


def ground(bridge: Bridge):
    """Virtual Stick on and off with the drone on the ground, sending only zero speed."""
    bridge.send("ping")
    time.sleep(0.5)
    bridge.poll()
    print(show(bridge.status))
    if not bridge.status.get("connected"):
        sys.exit("Stopped: the drone is not connected to the bridge.")
    if bridge.status.get("flying"):
        sys.exit("Stopped: the drone is flying. The ground test only runs with the drone on the ground.")
    try:
        print("Virtual Stick on, speed 0 for 3 s...")
        bridge.send("vs on")
        bridge.hold(0, 0, 0, 0, 3.0)
        bridge.poll()
        accepted = bridge.status.get("virtual_stick")
        print(show(bridge.status))
    finally:
        bridge.send("vs off")
        time.sleep(0.6)
        bridge.poll()
    print(show(bridge.status))
    if accepted:
        print("PASS: the Mini 2 accepted Virtual Stick from code.")
    else:
        print(f"FAIL: Virtual Stick was not accepted. {bridge.status.get('error', '')}")


def spin(bridge: Bridge):
    """Motors at idle for 3 s on the ground (the bridge switches them off itself)."""
    bridge.send("ping")
    time.sleep(0.5)
    bridge.poll()
    print(show(bridge.status))
    if not bridge.status.get("connected"):
        sys.exit("Stopped: the drone is not connected to the bridge.")
    if bridge.status.get("flying"):
        sys.exit("Stopped: the drone is flying.")
    print("Motors on at idle for 3 s...")
    bridge.send("motortest")
    try:
        for _ in range(20):
            time.sleep(0.25)
            bridge.send("ping")
            bridge.poll()
    finally:
        bridge.send("motorsoff")
    print(show(bridge.status))
    print("Done. The motors should have spun for about 3 s and stopped.")


def nudge(bridge: Bridge):
    bridge.send("ping")
    time.sleep(0.5)
    bridge.poll()
    s = bridge.status
    print(show(s))
    if not s.get("connected"):
        sys.exit("Stopped: the drone is not connected to the bridge.")
    if not s.get("flying"):
        sys.exit("Stopped: take off with the remote first and let it hover, then run this again.")

    print("Virtual Stick on. Hovering for 2 s...")
    bridge.send("vs on")
    bridge.hold(0, 0, 0, 0, 2.0)
    bridge.poll()
    if not bridge.status.get("virtual_stick"):
        bridge.send("stop")
        sys.exit(f"Stopped: Virtual Stick did not switch on. {bridge.status.get('error', '')}")

    print("Right at 0.15 m/s for 2 s (about 30 cm)...")
    bridge.hold(0.15, 0, 0, 0, 2.0)
    print("Hover 2 s...")
    bridge.hold(0, 0, 0, 0, 2.0)
    print("Left at 0.15 m/s for 2 s (back)...")
    bridge.hold(-0.15, 0, 0, 0, 2.0)
    print("Hover 1 s, then hand control back to the remote.")
    bridge.hold(0, 0, 0, 0, 1.0)
    bridge.send("vs off")
    time.sleep(0.5)
    bridge.poll()
    print(show(bridge.status))
    print("Done. Did it move right, then back? If it moved forward instead, pitch and roll are swapped.")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("ip", help="the tablet's address, shown on the bridge app's screen")
    parser.add_argument("action", choices=["status", "ground", "spin", "nudge"])
    parser.add_argument("--on-site", action="store_true", help="confirms you are next to the drone with the remote")
    args = parser.parse_args()

    bridge = Bridge(args.ip)
    if args.action == "status":
        status(bridge)
    elif args.action == "ground":
        ground(bridge)
    elif args.action == "spin":
        if not args.on_site:
            sys.exit("spin starts the motors. Add --on-site to confirm you are next to it and clear of the propellers.")
        spin(bridge)
    elif not args.on_site:
        sys.exit("nudge moves the drone. Add --on-site to confirm you are next to it, holding the remote.")
    else:
        try:
            nudge(bridge)
        except KeyboardInterrupt:
            bridge.send("stop")
            print("\nStopped: Virtual Stick off, the remote has control.")


if __name__ == "__main__":
    main()
