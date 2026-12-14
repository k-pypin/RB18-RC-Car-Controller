"""USB Serial/JTAG client. Default action only reads STATUS."""
import argparse
import time
import serial
from serial.tools import list_ports


def request(port, line, expected=None):
    port.write((line + "\n").encode("ascii"))
    result = port.readline().decode("ascii", "replace").strip()
    if not result or (expected is not None and result != expected):
        raise RuntimeError(f"{line}: {result or 'no response'}")
    return result


def keyboard(port, band):
    import tkinter as tk
    root = tk.Tk()
    root.title("Rastar RB18")
    root.configure(bg="#121c31")
    info = tk.StringVar(value="Hold WASD or the arrow keys")
    tk.Label(root, text=f"RB18   /   {band} MHz", font=("Segoe UI", 18, "bold"),
             fg="#ffffff", bg="#121c31", pady=16).pack()
    tk.Label(root, textvariable=info, bg="#121c31", fg="#ffce32",
             font=("Segoe UI", 14), width=39).pack()
    tk.Label(root, text="Press Space or Esc to stop and exit",
             bg="#121c31", fg="#c1ccde", pady=16).pack()
    keys = {"w": 1, "up": 1, "s": 2, "down": 2,
            "a": 4, "left": 4, "d": 8, "right": 8}
    held = set()
    errors = []

    def press(event):
        key = event.keysym.lower()
        if key in ("escape", "space"):
            root.quit()
        elif key in keys:
            held.add(key)

    def update():
        mask = 0
        for key in held:
            mask |= keys[key]
        if mask & 3 == 3 or mask & 12 == 12:
            mask = 0
        try:
            request(port, f"GO {mask}", "OK GO")
        except Exception as exc:
            errors.append(exc)
            root.quit()
            return
        info.set("  ".join(k for i, k in enumerate(("Forward", "Reverse", "Left", "Right"))
                           if mask & (1 << i)) or "Neutral")
        root.after(50, update)

    root.bind("<KeyPress>", press)
    root.bind("<KeyRelease>", lambda e: held.discard(e.keysym.lower()))
    root.bind("<FocusOut>", lambda e: root.quit())
    root.protocol("WM_DELETE_WINDOW", root.quit)
    root.update()
    request(port, f"ARM {band}", "OK ARM")
    port.timeout = .12
    root.after(0, update)
    root.mainloop()
    root.destroy()
    if errors:
        raise errors[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default="COM3")
    parser.add_argument("--band", type=int, choices=(2446, 2426), default=2446)
    parser.add_argument("--enable-rf", action="store_true", help="allow experimental RF")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--test", action="store_true", help="one neutral frame")
    mode.add_argument("--keyboard", action="store_true")
    mode.add_argument("--mask", type=int, choices=(0, 1, 2, 4, 5, 6, 8, 9, 10))
    mode.add_argument("--usb-check", action="store_true", help="test disarmed command rejection")
    parser.add_argument("--ms", type=int, default=250, help="duration for --mask (1..2000)")
    args = parser.parse_args()
    rf = args.test or args.keyboard or args.mask is not None
    if rf != args.enable_rf or not 1 <= args.ms <= 2000:
        parser.error("RF mode requires --enable-rf and --ms in 1..2000")
    if not any(p.device.upper() == args.port.upper() and
               (p.vid, p.pid) == (0x303a, 0x1001) for p in list_ports.comports()):
        parser.error("expected Espressif USB Serial/JTAG")
    with serial.Serial(args.port, 115200, timeout=1, write_timeout=.2) as port:
        port.reset_input_buffer()
        status = request(port, "STATUS")
        print(status)
        if args.usb_check:
            if status != "SAFE":
                raise RuntimeError("expected SAFE")
            request(port, "GO 0", "ERR")
            request(port, "STOP", "OK STOP")
            request(port, "STATUS", "SAFE")
            print("PASS: disarmed, GO 0 rejected, STOP acknowledged, SAFE")
        if not rf:
            return
        if status != "SAFE":
            raise RuntimeError("device not ready")
        port.timeout = 4
        try:
            if args.test:
                print(request(port, f"TEST {args.band}", "OK TEST"))
                time.sleep(.1)
                print(request(port, "STATUS", "SAFE"))
            elif args.keyboard:
                keyboard(port, args.band)
            else:
                request(port, f"ARM {args.band}", "OK ARM")
                port.timeout = .12
                end = time.monotonic() + args.ms / 1000
                while time.monotonic() < end:
                    request(port, f"GO {args.mask}", "OK GO")
                    time.sleep(max(0, min(.05, end - time.monotonic())))
        finally:
            port.write(b"STOP\n")


if __name__ == "__main__":
    main()
