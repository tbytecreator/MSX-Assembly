import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile


PROJECT = Path(__file__).resolve().parents[1]
COM = PROJECT / ".dist/TBS.COM"
SYM = PROJECT / ".dist/TBS.sym"


def command(*args, **kwargs):
    return subprocess.run(args, check=True, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, **kwargs)


def put(path, data):
    path.write_bytes(data)


def u16(data, offset):
    return struct.unpack_from("<H", data, offset)[0]


def u32(data, offset):
    return struct.unpack_from("<I", data, offset)[0]


class Fat:
    def __init__(self, image, base=0):
        self.image = image
        self.base = base
        self.data = bytearray(image.read_bytes())
        self.boot = self.read(0)
        self.spc = self.boot[13]
        self.reserved = u16(self.boot, 14)
        self.fats = self.boot[16]
        self.root_entries = u16(self.boot, 17)
        self.fat_sectors = u16(self.boot, 22)
        self.root = self.reserved + self.fats * self.fat_sectors
        self.root_sectors = (self.root_entries * 32 + 511) // 512
        self.data_start = self.root + self.root_sectors
        self.fat16 = (u16(self.boot, 19) or u32(self.boot, 32)) - self.data_start
        self.fat16 = self.fat16 // self.spc >= 4085

    def read(self, sector):
        pos = self.base + sector * 512
        return bytes(self.data[pos:pos + 512])

    def write(self, sector, data):
        pos = self.base + sector * 512
        self.data[pos:pos + 512] = data

    def save(self):
        self.image.write_bytes(self.data)

    def cluster_sector(self, cluster):
        return self.data_start + (cluster - 2) * self.spc

    def next(self, cluster):
        if self.fat16:
            offset = cluster * 2
        else:
            offset = cluster + cluster // 2
        sector = self.reserved + offset // 512
        data = self.read(sector) + self.read(sector + 1)
        at = offset % 512
        if self.fat16:
            return u16(data, at)
        value = u16(data, at)
        return value >> 4 if cluster & 1 else value & 0xFFF

    def chain(self, start):
        result = []
        seen = set()
        while start:
            assert start not in seen
            seen.add(start)
            result.extend(range(self.cluster_sector(start),
                                self.cluster_sector(start) + self.spc))
            start = self.next(start)
            if start >= (0xFFF8 if self.fat16 else 0xFF8):
                break
        return result

    def entries(self, directory=0):
        sectors = list(range(self.root, self.root + self.root_sectors)) if not directory else self.chain(directory)
        data = b"".join(self.read(sector) for sector in sectors)
        if not directory:
            data = data[:self.root_entries * 32]
        return [data[i:i + 32] for i in range(0, len(data), 32)]

    def set_entries(self, entries, directory=0):
        sectors = list(range(self.root, self.root + self.root_sectors)) if not directory else self.chain(directory)
        data = b"".join(entries)
        for sector in sectors:
            block = data[:512]
            data = data[512:]
            if not block:
                break
            self.write(sector, block + self.read(sector)[len(block):])

    def short(self, entry):
        name = entry[:8].decode("latin1").rstrip()
        ext = entry[8:11].decode("latin1").rstrip()
        return name + ("." + ext if ext else "")

    def active(self, directory=0):
        return [self.short(entry) for entry in self.entries(directory)
                if entry[0] not in (0, 0xE5) and entry[11] not in (0x08, 0x0F)]

    def directory(self, name, parent=0):
        for entry in self.entries(parent):
            if entry[0] not in (0, 0xE5) and entry[11] & 0x10 and self.short(entry) == name:
                return u16(entry, 26)
        raise AssertionError(name)

    def file(self, name, directory=0):
        for entry in self.entries(directory):
            if entry[0] not in (0, 0xE5) and self.short(entry) == name:
                return entry
        raise AssertionError(name)

    def file_data(self, entry):
        data = b"".join(self.read(sector) for sector in self.chain(u16(entry, 26)))
        return data[:u32(entry, 28)]


def add_lfn(fat, directory, short, long):
    entries = fat.entries(directory)
    index = next(i for i, entry in enumerate(entries) if fat.short(entry) == short)
    alias = entries[index]
    checksum = 0
    for byte in alias[:11]:
        checksum = (((checksum & 1) << 7) + (checksum >> 1) + byte) & 255
    encoded = (long + "\0").encode("utf-16le")
    encoded += b"\xff\xff" * ((-len(encoded) % 26) // 2)
    chunks = [encoded[i:i + 26] for i in range(0, len(encoded), 26)]
    chunks = [chunk for chunk in chunks if any(chunk)]
    for position, chunk in enumerate(chunks):
        item = bytearray(32)
        item[0] = (0x40 if position == len(chunks) - 1 else 0) | (position + 1)
        item[11] = 0x0F
        item[13] = checksum
        item[1:11] = chunk[:10]
        item[14:26] = chunk[10:22]
        item[28:32] = chunk[22:26]
        entries.insert(index, bytes(item))
    entries = entries[:len(fat.entries(directory))]
    fat.set_entries(entries, directory)


def setup(system, directory):
    image = directory / ("disk.dsk" if system == "dos2" else "disk.img")
    if system == "dos2":
        command("flatpak", "run", "--command=openmsx", "org.openmsx.openMSX",
                "-machine", "Panasonic_FS-A1ST", "-command",
                f"diskmanipulator create {image} -dos2 720; quit")
        source = Path(os.environ["TBS_DOS2_DIR"])
        boot = "MSXDOS2.SYS"
        image_arg = str(image)
        base = 0
    else:
        command("truncate", "-s", "16M", str(image))
        command("sfdisk", "-q", str(image), input=b"label: dos\nstart=2048, type=6, bootable\n")
        image_arg = str(image) + "@@1M"
        command("mformat", "-i", image_arg, "-c", "4", "-h", "16", "-s", "63", "-H", "2048",
                "-T", str(15 * 2048), "::")
        source = Path(os.environ.get("TBS_NEXTOR_DIR", PROJECT.parent / "TBC/DOS/A2"))
        boot = "NEXTOR.SYS"
        base = 1024 * 1024
    for name in (boot, "COMMAND2.COM"):
        command("mcopy", "-i", image_arg, str(source / name), "::")
    command("mcopy", "-i", image_arg, str(COM), "::")
    batch = directory / "AUTOEXEC.BAT"
    batch.write_bytes(b"TBS A:\r\n")
    command("mcopy", "-i", image_arg, str(batch), "::")
    payload = directory / "payload"
    payload.write_bytes(b"payload bytes\x00\xff\n")
    def copy(name):
        command("mcopy", "-i", image_arg, str(payload), "::/" + name)
    for name in ("Z.TXT", "A.TXT", "M.TXT", "DELETE.TXT", "LONGFI~1.TXT", "0~1.TXT"):
        copy(name)
    command("mmd", "-i", image_arg, "::/SUB")
    command("mmd", "-i", image_arg, "::/SUB/DEEP")
    command("mmd", "-i", image_arg, "::/EMPTY")
    for name in ("SUB/Z.TXT", "SUB/A.TXT", "SUB/DEEP/Z.TXT", "SUB/DEEP/A.TXT"):
        copy(name)
    # Force a FAT chain and a directory entry crossing a sector boundary.
    for index in range(20, 280):
        copy(f"SUB/F{index:02}.TXT")
    # A directory in the last sector must move ahead of all the files.
    command("mmd", "-i", image_arg, "::/SUB/ZDIR")
    copy("SUB/ZDIR/KEEP.TXT")
    command("mdel", "-i", image_arg, "::/DELETE.TXT")
    fat = Fat(image, base)
    assert fat.fat16 == (system == "nextor")
    add_lfn(fat, 0, "LONGFI~1.TXT", "Long Filename.txt")
    add_lfn(fat, 0, "0~1.TXT", "000 Long.txt")
    fat.save()
    return image, image_arg, base


def autoexec(image_arg, directory, command_line):
    file = directory / "AUTOEXEC.BAT"
    file.write_bytes((command_line + "\r\n").encode())
    command("mcopy", "-o", "-i", image_arg, str(file), "::/AUTOEXEC.BAT")


def run(system, image, directory, cmd, expected):
    env = dict(os.environ, TBS_TEST_DIR=str(directory), TBS_SYM=str(SYM),
               TBS_COM=str(COM), TBS_SYSTEM=system)
    result = directory / "result.txt"
    result.unlink(missing_ok=True)
    if system == "dos2":
        args = ["-machine", "Panasonic_FS-A1ST", "-diska", str(image)]
    elif system == "floppy":
        extension = os.path.relpath(PROJECT / "DOS/nextor-floppy",
                                    Path.home() / ".openMSX/share/extensions")
        args = ["-machine", "Panasonic_FS-A1ST", "-ext",
                extension, "-ext", "Mitsubishi_ML-30DC_ML-30FD",
                "-diskb", str(directory / "boot"), "-diska", str(image)]
    else:
        args = ["-machine", "Gradiente_Expert_GPC-1", "-ext",
                os.environ.get("TBS_NEXTOR_EXT", "nextor-ide"), "-ext", "ram512k",
                "-command", f"hda {{{image}}}"]
    try:
        proc = subprocess.run(["flatpak", "run", f"--env=TBS_TEST_DIR={directory}",
                                   f"--env=TBS_SYM={SYM}", f"--env=TBS_COM={COM}",
                                   f"--env=TBS_SYSTEM={system}",
                                   "--command=openmsx", "org.openmsx.openMSX",
                                   *args, "-command", "set pause off; set throttle off; set renderer none",
                                   "-script", str(PROJECT / "tests/run.tcl")],
                              env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                              timeout=120)
    except subprocess.TimeoutExpired as error:
        raise AssertionError(f"{directory}: {error.stdout!r}") from error
    if not result.exists():
        raise AssertionError(proc.stdout.decode(errors="replace"))
    output = result.read_text()
    if f"status={expected}" not in output:
        raise AssertionError(f"{system} {cmd}: {output}\n{proc.stdout.decode(errors='replace')}")


def check_sorted(fat):
    for directory in (0, fat.directory("SUB"), fat.directory("DEEP", fat.directory("SUB"))):
        active = [entry for entry in fat.entries(directory)
                  if entry[0] not in (0, 0xE5) and entry[11] not in (0x08, 0x0F)]
        if directory:
            assert fat.active(directory)[:2] == [".", ".."], fat.active(directory)
            active = active[2:]
        keys = [(not entry[11] & 0x10, entry[:11].upper()) for entry in active]
        assert keys == sorted(keys), fat.active(directory)
    sub = fat.directory("SUB")
    assert fat.active(sub)[2:5] == ["DEEP", "ZDIR", "A.TXT"], fat.active(sub)
    assert fat.file_data(fat.file("KEEP.TXT", fat.directory("ZDIR", sub))) == b"payload bytes\x00\xff\n"
    entries = fat.entries()
    short = next(i for i, entry in enumerate(entries) if fat.short(entry) == "LONGFI~1.TXT")
    assert short >= 2
    assert entries[short - 1][11] == 0x0F
    assert entries[short - 2][11] == 0x0F
    assert entries[short - 2][0] & 0x40
    assert fat.file_data(fat.file("Z.TXT")) == b"payload bytes\x00\xff\n"
    assert fat.file_data(fat.file("A.TXT", fat.directory("SUB"))) == b"payload bytes\x00\xff\n"
    assert any(entry[0] == 0xE5 and entry[1:8] == b"ELETE  " for entry in entries)
    assert fat.active(fat.directory("EMPTY")) == [".", ".."]
    assert entries[short - 1][0] == 1
    assert entries[short - 2][0] == 0x42
    checksum = 0
    for byte in entries[short][:11]:
        checksum = (((checksum & 1) << 7) + (checksum >> 1) + byte) & 255
    assert entries[short - 1][13] == entries[short - 2][13] == checksum
    first_alias = next(i for i, entry in enumerate(entries) if fat.short(entry) == "0~1.TXT")
    # EMPTY and SUB come first, then the long name of 0~1.TXT.
    assert first_alias == 3 and entries[2][11] == 0x0F and entries[2][0] == 0x41


def main():
    assert COM.exists(), "run make first"
    if os.environ.get("TBS_ONLY_FLOPPY"):
        floppy_case()
        return
    for system in ("dos2", "nextor"):
        if system == "dos2" and not os.environ.get("TBS_DOS2_DIR"):
            print("SKIP DOS2: defina TBS_DOS2_DIR")
            continue
        if system == "nextor" and not (Path(os.environ.get("TBS_NEXTOR_DIR",
                PROJECT.parent / "TBC/DOS/A2")) / "NEXTOR.SYS").exists():
            print("SKIP Nextor: defina TBS_NEXTOR_DIR")
            continue
        directory = Path(tempfile.mkdtemp(dir=PROJECT / ".dist"))
        try:
            image, image_arg, base = setup(system, directory)
            autoexec(image_arg, directory, "TBS")
            run(system, image, directory, "TBS", 0xF5)
            autoexec(image_arg, directory, "TBS Z:")
            run(system, image, directory, "TBS Z:", 0xF5)
            autoexec(image_arg, directory, "TBS A:")
            run(system, image, directory, "TBS A:", 0)
            fat = Fat(image, base)
            check_sorted(fat)
            before = bytes(fat.data)
            run(system, image, directory, "TBS A:", 0)
            fat = Fat(image, base)
            assert before == bytes(fat.data)
            print(f"OK {system}")
        finally:
            if os.environ.get("TBS_KEEP"):
                print(directory)
            else:
                shutil.rmtree(directory)
    floppy_case()


def floppy_case():
    if (PROJECT / "DOS/nextor-floppy.xml").exists():
        directory = Path(tempfile.mkdtemp(dir=PROJECT / ".dist"))
        try:
            boot = directory / "boot"
            disk = directory / "disk"
            boot.mkdir()
            disk.mkdir()
            source = Path(os.environ.get("TBS_NEXTOR_DIR", PROJECT.parent / "TBC/DOS/A2"))
            for name in ("NEXTOR.SYS", "COMMAND2.COM"):
                shutil.copy(source / name, boot)
            shutil.copy(COM, boot)
            (disk / ".gitkeep").touch()
            (disk / "z.txt").write_bytes(b"Z payload")
            (disk / "b.txt").write_bytes(b"B payload")
            (disk / "dir").mkdir()
            (disk / "dir/z.txt").write_bytes(b"nested Z")
            (disk / "dir/b.txt").write_bytes(b"nested B")
            (boot / "AUTOEXEC.BAT").write_bytes(b"TBS B:\r\n")
            run("floppy", disk, directory, "TBS B:", 0)
            entries = sorted(path.name.lower() for path in disk.iterdir() if path.name.lower() != ".gitkeep")
            assert entries == ["b.txt", "dir", "z.txt"], entries
            assert (disk / "b.txt").read_bytes() == b"B payload"
            assert (disk / "z.txt").read_bytes() == b"Z payload"
            assert (disk / "dir/b.txt").read_bytes() == b"nested B"
            assert (disk / "dir/z.txt").read_bytes() == b"nested Z"
            print("OK nextor floppy B:")
        finally:
            if os.environ.get("TBS_KEEP"):
                print(directory)
            else:
                shutil.rmtree(directory)


if __name__ == "__main__":
    main()
