#!/usr/bin/env python3
"""
Automated end-to-end test suite for OXPID OS v1.0 (pure general-purpose base OS).

Tests:
  1. Boot sequence, VFS mount, /etc/os-release, /proc/* (version, meminfo, cpuinfo, rtc, filesystems)
  2. Scheduler (ps), memory (free), uptime, uname -a, date, dmesg
  3. Unix file operations: mkdir, touch, write, append, cat, wc, ls, rm
  4. Real int 0x80 syscalls (SYS_write, SYS_getpid, SYS_uptime, SYS_uname)
  5. Real VFS persistence across QEMU reboot via ATA PIO + OXPIDFS (sync -> reboot -> cat)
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

    TEST_DISK.write_bytes(b"\x00" * (1024 * 1024))

    print("=== Session 1: Core OS, VFS, Syscalls, ATA VFS sync ===")
    cmds1 = [
        "uname -a",
        "cat /etc/os-release",
        "cat /proc/cpuinfo",
        "cat /proc/meminfo",
        "cat /proc/filesystems",
        "cat /proc/syscalls",
        "cat /proc/elf",
        "ps",
        "date",
        "syscall",
        "ring3",
        "cat /tmp/ring3.txt",
        "exec /bin/hello",
        "exec /bin/sysinfo",
        "whoami",
        "hostname",
        "uname -r",
        "export GREETING=hello_oxpid",
        "echo $GREETING",
        "env",
        "unset GREETING",
        "sleep 20",
        "which sysinfo",
        "which ls",
        "expr 6 * 7",
        "seq 3",
        "echo first > /tmp/redir.txt",
        "echo second >> /tmp/redir.txt",
        "cat /tmp/redir.txt",
        "mkdir /data",
        "write /data/note.txt hello oxpid",
        "append /data/note.txt second line",
        "cat /data/note.txt",
        "wc /data/note.txt",
        "ls /data",
        "cp /data/note.txt /data/copy.txt",
        "grep second /data/copy.txt",
        "head -n 1 /data/copy.txt",
        "tail -n 1 /data/copy.txt",
        "mv /data/copy.txt /data/moved.txt",
        "stat /data/moved.txt",
        "hexdump /data/moved.txt",
        "history",
        "write /data/persist.txt saved across reboot",
        "rm /data/note.txt",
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
    assert_contains("proc syscalls", m1["cat /proc/syscalls"], "158 SYS_yield")
    assert_contains("proc elf", m1["cat /proc/elf"], "/bin/sysinfo")
    assert_contains("ps swapper", m1["ps"], "swapper/0")
    assert_contains("ps kworker", m1["ps"], "kworker/0")
    assert_contains("date IST", m1["date"], "IST")
    assert_contains("syscall write", m1["syscall"], "[int 0x80] SYS_write OK")
    assert_contains("syscall uname", m1["syscall"], "uname=OXPID oxpid 1.0.0-i686")
    assert_contains("ring3 enter+write", m1["ring3"], "[Ring 3] Hello from unprivileged user mode via int 0x80!")
    assert_contains("ring3 open+read", m1["ring3"], "[Ring 3] Read /etc/os-release via SYS_open/SYS_read:")
    assert_contains("ring3 file data", m1["ring3"], "PRETTY_NAME=\"OXPID OS 1.0.0\"")
    assert_contains("ring3 clean exit", m1["ring3"], "[Ring 0] Returned cleanly from Ring 3 (exit=0)")
    assert_contains("ring3 file write", m1["cat /tmp/ring3.txt"], "written from ring3 via int 0x80")
    assert_contains("elf32 exec load", m1["exec /bin/hello"], "[elf] Executing ELF32 @ 0xc00000")
    assert_contains("elf32 ring3 write", m1["exec /bin/hello"], "[ELF32 Ring 3] Hello from standalone /bin/hello!")
    assert_contains("elf32 clean exit", m1["exec /bin/hello"], "[Ring 0] Returned cleanly from Ring 3 (exit=42)")
    assert_contains("elf32 sysinfo uname", m1["exec /bin/sysinfo"], "[ELF32 sysinfo] OXPID oxpid 1.0.0-i686")
    assert_contains("elf32 sysinfo yield", m1["exec /bin/sysinfo"], "[ELF32 sysinfo] SYS_uptime + SYS_yield OK")
    assert_contains("whoami", m1["whoami"], "root")
    assert_contains("hostname", m1["hostname"], "oxpid")
    assert_contains("uname -r", m1["uname -r"], "1.0.0-i686")
    assert_contains("env expand", m1["echo $GREETING"], "hello_oxpid")
    assert_contains("env list", m1["env"], "GREETING=hello_oxpid")
    assert_contains("which elf", m1["which sysinfo"], "/bin/sysinfo (ELF32)")
    assert_contains("which builtin", m1["which ls"], "ls: shell builtin")
    assert_contains("expr mul", m1["expr 6 * 7"], "42")
    assert_contains("seq", m1["seq 3"], "1\r\n2\r\n3")
    assert_contains("redir write+append", m1["cat /tmp/redir.txt"], "first\r\nsecond")
    assert_contains("cat written file", m1["cat /data/note.txt"], "hello oxpid")
    assert_contains("cat appended line", m1["cat /data/note.txt"], "second line")
    assert_contains("wc", m1["wc /data/note.txt"], "2 4 ")
    assert_contains("ls /data", m1["ls /data"], "note.txt")
    assert_contains("grep", m1["grep second /data/copy.txt"], "second line")
    assert_contains("head -n 1", m1["head -n 1 /data/copy.txt"], "hello oxpid")
    assert_contains("tail -n 1", m1["tail -n 1 /data/copy.txt"], "second line")
    assert_contains("stat regular file", m1["stat /data/moved.txt"], "Type: regular file")
    assert_contains("hexdump", m1["hexdump /data/moved.txt"], "0000  68 65 6c 6c 6f")
    assert_contains("history", m1["history"], "cp /data/note.txt /data/copy.txt")
    assert_contains("sync ATA VFS", m1["sync"], "[ OK ] Synced VFS to ATA disk")

    print("\n=== Session 2: Reboot VFS Persistence Verification ===")
    boot2, res2 = run_qemu_session(["cat /data/persist.txt", "dmesg", "poweroff"])
    m2 = dict(res2)

    assert_contains("auto-restore VFS on boot", boot2, "Restored persistent VFS from ATA disk (OXPIDFS)")
    assert_contains("persisted file contents", m2["cat /data/persist.txt"], "saved across reboot")
    assert_contains("dmesg ring buffer", m2["dmesg"], "Booting OXPID 1.0.0-i686")

    TEST_DISK.unlink(missing_ok=True)
    print("\nALL OXPID OS v1.8 BASE OS TESTS PASSED!")


if __name__ == "__main__":
    main()
