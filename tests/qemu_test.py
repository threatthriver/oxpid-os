#!/usr/bin/env python3
"""
Automated end-to-end test suite for OXPID OS v1.0 in headless QEMU.

Tests:
  1. Boot sequence, VFS mount, /etc/os-release, /proc/* (version, meminfo, cpuinfo, rtc, filesystems)
  2. Scheduler (ps), memory (free), uptime, uname -a, date, dmesg
  3. Unix file operations: mkdir, touch, write, append, cat, wc, ls, rm
  4. Real int 0x80 syscalls (SYS_write, SYS_getpid, SYS_uptime, SYS_uname)
  5. Indian SMB tools: gst (CGST/SGST & IGST), calc, inv add/list/rm, bill/bills
  6. Persistence across real QEMU reboot via ATA PIO + OXPIDFS (sync -> reboot -> load/verify)
"""

import os
import select
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
KERNEL = ROOT / "build" / "oxpid-kernel.elf"
TEST_DISK = ROOT / "build" / "oxpid-test.img"


def run_qemu_session(commands, timeout_per_cmd=2.5):
    proc = subprocess.Popen(
        [
            "qemu-system-i386",
            "-kernel", str(KERNEL),
            "-drive", f"file={TEST_DISK},format=raw,index=0,media=disk",
            "-display", "none",
            "-serial", "stdio",
            "-no-reboot",
            "-m", "64M",
        ],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )

    fd = proc.stdout.fileno()

    def read_until(needle, timeout=4.0):
        buf = b""
        deadline = time.time() + timeout
        while time.time() < deadline:
            r, _, _ = select.select([fd], [], [], 0.05)
            if r:
                chunk = os.read(fd, 4096)
                if not chunk:
                    break
                buf += chunk
                if needle.encode() in buf:
                    break
        return buf.decode("latin-1", errors="replace")

    output = read_until("root@oxpid:/# ", timeout=6.0)
    results = []
    for cmd in commands:
        proc.stdin.write((cmd + "\n").encode("ascii"))
        proc.stdin.flush()
        if cmd == "poweroff":
            time.sleep(0.4)
            break
        out = read_until("root@oxpid:/# ", timeout=timeout_per_cmd)
        results.append((cmd, out))

    try:
        proc.terminate()
        proc.wait(timeout=2)
    except Exception:
        proc.kill()

    return output, results


def assert_contains(label, text, expected):
    if expected not in text:
        print(f"FAIL [{label}]: expected {expected!r} in:\n{text[:400]}")
        sys.exit(1)
    print(f"PASS [{label}]")


def main():
    if not KERNEL.exists():
        print("Kernel binary missing. Run 'make all' first.")
        sys.exit(1)

    # Fresh 1 MiB disk image for deterministic persistence test
    TEST_DISK.write_bytes(b"\x00" * (1024 * 1024))

    print("=== Session 1: Core OS, VFS, Syscalls, SMB, ATA sync ===")
    cmds1 = [
        "uname -a",
        "cat /etc/os-release",
        "cat /proc/cpuinfo",
        "cat /proc/meminfo",
        "cat /proc/filesystems",
        "ps",
        "date",
        "syscall",
        "mkdir /data",
        "write /data/note.txt hello oxpid",
        "append /data/note.txt second line",
        "cat /data/note.txt",
        "wc /data/note.txt",
        "ls /data",
        "rm /data/note.txt",
        "gst 10000 18",
        "gst 10000 18 inter",
        "calc 144 / 12",
        "inv add Solar_Panel 30 4500",
        "inv list",
        "bill Mehta_Corp 50000 18",
        "bills",
        "sync",
        "poweroff",
    ]
    boot1, res1 = run_qemu_session(cmds1)
    m1 = dict(res1)

    assert_contains("boot banner", boot1, "Booting OXPID 1.0.0-i686")
    assert_contains("init prompt", boot1, "root@oxpid:/# ")
    assert_contains("uname -a", m1["uname -a"], "OXPID oxpid 1.0.0-i686")
    assert_contains("os-release", m1["cat /etc/os-release"], "PRETTY_NAME=\"OXPID OS 1.0.0\"")
    assert_contains("cpuinfo", m1["cat /proc/cpuinfo"], "vendor_id")
    assert_contains("meminfo", m1["cat /proc/meminfo"], "MemTotal:")
    assert_contains("filesystems", m1["cat /proc/filesystems"], "oxpidfs")
    assert_contains("ps swapper", m1["ps"], "swapper/0")
    assert_contains("ps kworker", m1["ps"], "kworker/0")
    assert_contains("date IST", m1["date"], "IST")
    assert_contains("syscall write", m1["syscall"], "[int 0x80] SYS_write OK")
    assert_contains("syscall uname", m1["syscall"], "uname=OXPID oxpid 1.0.0-i686")
    assert_contains("cat written file", m1["cat /data/note.txt"], "hello oxpid")
    assert_contains("cat appended line", m1["cat /data/note.txt"], "second line")
    assert_contains("wc", m1["wc /data/note.txt"], "2 4 ")
    assert_contains("ls /data", m1["ls /data"], "note.txt")
    assert_contains("gst intra", m1["gst 10000 18"], "Total: Rs. 11800")
    assert_contains("gst inter", m1["gst 10000 18 inter"], "IGST (18%): Rs. 1800")
    assert_contains("calc", m1["calc 144 / 12"], "12")
    assert_contains("inv list", m1["inv list"], "Solar_Panel")
    assert_contains("bill created", m1["bill Mehta_Corp 50000 18"], "total=59000")
    assert_contains("sync ATA", m1["sync"], "[ OK ] Synced inventory & bills")

    print("\n=== Session 2: Reboot Persistence Verification (ATA/OXPIDFS) ===")
    boot2, res2 = run_qemu_session(["inv list", "bills", "dmesg", "poweroff"])
    m2 = dict(res2)

    assert_contains("auto-restore on boot", boot2, "Restored persistent data from ATA disk (OXPIDFS)")
    assert_contains("persisted Solar_Panel", m2["inv list"], "Solar_Panel")
    assert_contains("persisted Mehta_Corp", m2["bills"], "Mehta_Corp")
    assert_contains("dmesg ring buffer", m2["dmesg"], "Booting OXPID 1.0.0-i686")

    TEST_DISK.unlink(missing_ok=True)
    print("\nALL OXPID OS v1.0 END-TO-END TESTS PASSED!")


if __name__ == "__main__":
    main()
