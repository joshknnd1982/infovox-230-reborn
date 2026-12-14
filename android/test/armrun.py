#!/usr/bin/env python3
"""Run a static Linux program for 64-bit or 32-bit ARM on any computer.

    python armrun.py <program> [arguments ...]

The processor is emulated by Unicorn (pip install unicorn). This script plays the
part of Linux, as far as a program needs it that reads files and prints: memory,
open (to read), read, seek, close, write, exit. What the program prints goes to
standard output; the exit status is the program's (250 and up: this script's).

Used by android/test/arm_check.sh to try the speech engines on ARM without a phone.
With ARMRUN_TRACE=1 every system call is listed on standard error. The same file is
in both engines' repositories; edit it in infovox-230-reborn.
"""
import os
import struct
import sys

from unicorn import Uc, UcError, UC_ARCH_ARM, UC_ARCH_ARM64, UC_HOOK_INTR, UC_MODE_ARM, UC_PROT_ALL
from unicorn import arm64_const as A64
from unicorn import arm_const as A32

PAGE = 4096
ARENA = 768 << 20  # for the program's memory requests
TRACE = bool(os.environ.get("ARMRUN_TRACE"))
ENOENT, EBADF, ENOMEM, EINVAL, ENOTTY, ENOSYS = 2, 9, 12, 22, 25, 38


def up(n):
    return (n + PAGE - 1) & ~(PAGE - 1)


class Linux:
    def __init__(self, path, args):
        with open(path, "rb") as f:
            image = f.read()
        if image[:4] != b"\x7fELF":
            raise SystemExit("%s is not an ELF program" % path)
        self.is64 = image[4] == 2
        machine = struct.unpack_from("<H", image, 18)[0]
        if (self.is64, machine) not in ((True, 183), (False, 40)):
            raise SystemExit("%s is not an ARM program" % path)
        if self.is64:
            self.entry, phoff = struct.unpack_from("<QQ", image, 24)
            phentsize, phnum = struct.unpack_from("<HH", image, 54)
        else:
            self.entry, phoff = struct.unpack_from("<II", image, 24)
            phentsize, phnum = struct.unpack_from("<HH", image, 42)
        self.uc = uc = Uc(UC_ARCH_ARM64 if self.is64 else UC_ARCH_ARM, UC_MODE_ARM)
        self.mask = (1 << 64) - 1 if self.is64 else (1 << 32) - 1
        self.status = None
        self.files = {}
        self.next_fd = 3
        self.out = sys.stdout.buffer

        # the program's segments
        end = 0
        phdr = 0
        for i in range(phnum):
            at = phoff + i * phentsize
            if self.is64:
                kind, _flags, offset, vaddr, _p, filesz, memsz, _align = struct.unpack_from("<IIQQQQQQ", image, at)
            else:
                kind, offset, vaddr, _p, filesz, memsz, _flags, _align = struct.unpack_from("<IIIIIIII", image, at)
            if kind != 1:  # PT_LOAD
                continue
            lo, hi = vaddr & ~(PAGE - 1), up(vaddr + memsz)
            self.map(lo, hi - lo)
            uc.mem_write(vaddr, image[offset : offset + filesz])
            end = max(end, hi)
            if offset <= phoff < offset + filesz:
                phdr = vaddr + phoff - offset
        self.brk = self.brk_start = end
        # Memory the program asks for comes out of one area that is mapped once; this
        # script keeps the list of its free pages. So the emulator's memory map never
        # changes while the program runs.
        self.arena = 0x7000000000 if self.is64 else 0x60000000
        self.map(self.arena, ARENA)
        self.free = [(0, ARENA // PAGE)]  # runs of free pages: (first page, pages), in order
        self.used_top = 0  # pages below this were handed out before and may hold old data

        # the stack: arguments and what the C library asks the system about
        size = 8 << 20
        top = 0x7FF0000000 if self.is64 else 0xBF000000
        self.map(top - size, size)
        sp = top - 256
        strings = []
        for s in [path] + list(args):
            data = os.fsencode(s) + b"\0"
            sp -= len(data)
            uc.mem_write(sp, data)
            strings.append(sp)
        sp -= 16
        random = sp
        uc.mem_write(random, bytes(range(16, 32)))
        hwcap = 0 if self.is64 else (1 << 15) | (1 << 13) | (1 << 12) | (1 << 6) | (1 << 2)  # TLS, VFPv3, NEON, VFP, THUMB
        aux = [(3, phdr), (4, phentsize), (5, phnum), (6, PAGE), (9, self.entry), (16, hwcap), (11, 0), (12, 0),
               (13, 0), (14, 0), (23, 0), (25, random), (0, 0)]
        words = [len(strings)] + strings + [0, 0] + [v for pair in aux for v in pair]
        fmt = "<Q" if self.is64 else "<I"
        width = 8 if self.is64 else 4
        sp = (sp - len(words) * width) & ~15
        uc.mem_write(sp, b"".join(struct.pack(fmt, w) for w in words))

        if self.is64:
            uc.reg_write(A64.UC_ARM64_REG_CPACR_EL1, 3 << 20)  # floating point allowed
            uc.reg_write(A64.UC_ARM64_REG_SP, sp)
        else:
            uc.reg_write(A32.UC_ARM_REG_C1_C0_2, uc.reg_read(A32.UC_ARM_REG_C1_C0_2) | (0xF << 20))
            uc.reg_write(A32.UC_ARM_REG_FPEXC, 0x40000000)
            uc.reg_write(A32.UC_ARM_REG_SP, sp)
        uc.hook_add(UC_HOOK_INTR, self.interrupt)

    def map(self, address, size):
        self.uc.mem_map(address, size, UC_PROT_ALL)

    # ---- helpers ------------------------------------------------------------------------------

    def text(self, address):
        out = bytearray()
        while True:
            chunk = self.uc.mem_read(address + len(out), 64)
            zero = chunk.find(b"\0")
            if zero >= 0:
                return os.fsdecode(bytes(out + chunk[:zero]))
            out += chunk

    def write_out(self, fd, data):
        if fd in (1, 2):
            self.out.write(data)
            self.out.flush()
            self.uc.emu_stop()  # run() clears the emulator's code cache and goes on
            return len(data)
        return -EBADF

    def vectors(self, address, count):
        fmt, width = ("<QQ", 16) if self.is64 else ("<II", 8)
        return [struct.unpack(fmt, self.uc.mem_read(address + i * width, width)) for i in range(count)]

    # ---- the system calls ---------------------------------------------------------------------

    def interrupt(self, uc, number, _user):
        if number != 2:  # 2: the supervisor call
            pc = uc.reg_read(A64.UC_ARM64_REG_PC if self.is64 else A32.UC_ARM_REG_PC)
            sys.stderr.write("armrun: processor exception %d at %#x\n" % (number, pc))
            self.status = 250
            uc.emu_stop()
            return
        if self.is64:
            call = uc.reg_read(A64.UC_ARM64_REG_X8)
            a = [uc.reg_read(A64.UC_ARM64_REG_X0 + i) for i in range(6)]
            name = CALLS64.get(call)
        else:
            call = uc.reg_read(A32.UC_ARM_REG_R7)
            a = [uc.reg_read(A32.UC_ARM_REG_R0 + i) for i in range(6)]
            name = CALLS32.get(call)
        handler = getattr(self, "sys_" + name, None) if name else None
        if handler is None:
            if name is None:
                sys.stderr.write("armrun: system call %d is not provided\n" % call)
            result = -ENOSYS
        else:
            result = handler(*a)
        if TRACE:
            sys.stderr.write("armrun: %s(%s) = %s\n" % (name or call, ", ".join("%#x" % v for v in a[:4]), result))
        if result is None:
            return
        uc.reg_write(A64.UC_ARM64_REG_X0 if self.is64 else A32.UC_ARM_REG_R0, result & self.mask)

    def sys_exit(self, code, *_):
        self.status = code & 0xFF
        self.uc.emu_stop()

    def sys_zero(self, *_):
        return 0

    def sys_none(self, *_):  # asked for by the C library's start, which copes without
        return -ENOSYS

    def sys_set_tid_address(self, *_):
        return 1000

    def sys_set_tls(self, value, *_):
        self.uc.reg_write(A32.UC_ARM_REG_C13_C0_3, value)
        return 0

    def sys_ioctl(self, *_):
        return -ENOTTY

    def sys_brk(self, address, *_):
        if address > self.brk:
            new = up(address)
            if new > up(self.brk):
                self.map(up(self.brk), new - up(self.brk))
            self.brk = address
        return self.brk  # a smaller address: the memory is kept

    def sys_mmap(self, _address, length, _prot, flags, _fd, _offset):
        if not flags & 0x20 or length == 0:  # only memory, no files
            return -EINVAL
        pages = up(length) // PAGE
        for i, (first, count) in enumerate(self.free):
            if count >= pages:
                if count == pages:
                    del self.free[i]
                else:
                    self.free[i] = (first + pages, count - pages)
                old = min(first + pages, self.used_top) - first
                if old > 0:  # new memory is zero, as from Linux
                    self.uc.mem_write(self.arena + first * PAGE, bytes(old * PAGE))
                self.used_top = max(self.used_top, first + pages)
                return self.arena + first * PAGE
        return -ENOMEM

    def sys_munmap(self, address, length, *_):
        first = (address - self.arena) // PAGE
        pages = up(length) // PAGE
        if address & (PAGE - 1) or first < 0 or first + pages > ARENA // PAGE:
            return -EINVAL
        runs = []
        for start, count in sorted(self.free + [(first, pages)]):
            if runs and start <= runs[-1][0] + runs[-1][1]:
                last = runs[-1]
                runs[-1] = (last[0], max(last[1], start + count - last[0]))
            else:
                runs.append((start, count))
        self.free = runs
        return 0

    def sys_mremap(self, *_):
        return -ENOMEM

    def sys_open(self, path, flags, *_):
        return self.open(self.text(path), flags)

    def sys_openat(self, _dirfd, path, flags, *_):
        return self.open(self.text(path), flags)

    def open(self, name, flags):
        if flags & 3 or not os.path.isfile(name):
            return -ENOENT
        fd = self.next_fd
        self.next_fd += 1
        self.files[fd] = open(name, "rb")
        return fd

    def sys_close(self, fd, *_):
        f = self.files.pop(fd, None)
        if f:
            f.close()
        return 0

    def sys_read(self, fd, buffer, count, *_):
        f = self.files.get(fd)
        if f is None:
            return 0 if fd == 0 else -EBADF
        data = f.read(count)
        self.uc.mem_write(buffer, data)
        return len(data)

    def sys_readv(self, fd, vector, count, *_):
        f = self.files.get(fd)
        if f is None:
            return 0 if fd == 0 else -EBADF
        total = 0
        for base, length in self.vectors(vector, count):
            data = f.read(length)
            self.uc.mem_write(base, data)
            total += len(data)
            if len(data) < length:
                break
        return total

    def sys_write(self, fd, buffer, count, *_):
        return self.write_out(fd, bytes(self.uc.mem_read(buffer, count)))

    def sys_writev(self, fd, vector, count, *_):
        data = b"".join(bytes(self.uc.mem_read(base, length)) for base, length in self.vectors(vector, count) if length)
        return self.write_out(fd, data)

    def sys_lseek(self, fd, offset, whence, *_):
        f = self.files.get(fd)
        if f is None:
            return -EBADF
        if offset & (1 << (63 if self.is64 else 31)):
            offset -= self.mask + 1
        return f.seek(offset, whence)

    def sys_llseek(self, fd, high, low, result, whence, *_):
        f = self.files.get(fd)
        if f is None:
            return -EBADF
        offset = (high << 32) | low
        if offset & (1 << 63):
            offset -= 1 << 64
        self.uc.mem_write(result, struct.pack("<q", f.seek(offset, whence)))
        return 0

    def sys_fstat(self, *_):
        return -ENOSYS

    def pc(self):
        if self.is64:
            return self.uc.reg_read(A64.UC_ARM64_REG_PC)
        thumb = (self.uc.reg_read(A32.UC_ARM_REG_CPSR) >> 5) & 1
        return self.uc.reg_read(A32.UC_ARM_REG_PC) | thumb

    def run(self):
        # The emulation is stopped and started again whenever the program has printed
        # something, and the cache of translated code is emptied in between: Unicorn
        # 2.1 on Windows crashes when that cache has grown for a few minutes.
        at = self.entry
        while self.status is None:
            try:
                self.uc.emu_start(at, 0)
            except UcError as e:
                sys.stderr.write("armrun: the processor stopped at %#x: %s\n" % (self.pc(), e))
                return 251
            at = self.pc()
            self.uc.ctl_flush_tb()
        return self.status


CALLS64 = {
    29: "ioctl", 56: "openat", 57: "close", 62: "lseek", 63: "read", 64: "write", 65: "readv", 66: "writev",
    79: "fstat", 80: "fstat", 93: "exit", 94: "exit", 96: "set_tid_address", 123: "none", 134: "zero", 135: "zero",
    214: "brk", 215: "munmap", 216: "mremap", 222: "mmap", 226: "zero", 233: "zero",
}
CALLS32 = {
    1: "exit", 3: "read", 4: "write", 5: "open", 6: "close", 19: "lseek", 45: "brk", 54: "ioctl", 91: "munmap",
    125: "zero", 140: "llseek", 145: "readv", 146: "writev", 163: "mremap", 174: "zero", 175: "zero",
    192: "mmap", 197: "fstat", 220: "zero", 242: "none", 248: "exit", 256: "set_tid_address", 322: "openat",
    327: "fstat",
    0xF0005: "set_tls",
}

if __name__ == "__main__":
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    sys.exit(Linux(sys.argv[1], sys.argv[2:]).run())
