import base64
import hashlib
import io
import os
import struct
import sys
import time
import zipfile
import zlib
from xml.sax.saxutils import quoteattr

BLOCK_SIZE = 65536
ZIP64_VERSION = 45
DATA_DESCRIPTOR_FLAG = 0x0008
DEFLATE = 8
STORE = 0
MANIFEST = "AppxManifest.xml"
BLOCK_MAP = "AppxBlockMap.xml"
CONTENT_TYPES = "[Content_Types].xml"
MANIFEST_TYPE = "application/vnd.ms-appx.manifest+xml"
BLOCK_MAP_TYPE = "application/vnd.ms-appx.blockmap+xml"
PAYLOAD_TYPES = {
    "exe": ("application/x-msdownload", True),
    "dll": ("application/x-msdownload", True),
    "png": ("image/png", False),
    "jpg": ("image/jpeg", False),
    "ico": ("image/vnd.microsoft.icon", True),
    "xml": ("text/xml", True),
    "txt": ("text/plain", True),
    "json": ("application/json", True),
}
DEFAULT_TYPE = ("application/octet-stream", True)


def dos_stamp(moment):
    local = time.localtime(moment)
    date = ((local.tm_year - 1980) << 9) | (local.tm_mon << 5) | local.tm_mday
    clock = (local.tm_hour << 11) | (local.tm_min << 5) | (local.tm_sec // 2)
    return clock, date


class ContentTypes:
    def __init__(self):
        self.defaults = {}
        self.entries = []

    def add(self, name, content_type):
        leaf = name.rsplit("/", 1)[-1]
        if "." not in leaf:
            self.entries.append('<Override ContentType=%s PartName=%s/>' % (quoteattr(content_type), quoteattr("/" + name)))
            return
        extension = leaf.rsplit(".", 1)[1]
        known = self.defaults.get(extension.lower())
        if known is None:
            self.defaults[extension.lower()] = content_type
            self.entries.append('<Default ContentType=%s Extension=%s/>' % (quoteattr(content_type), quoteattr(extension)))
        elif known != content_type:
            self.entries.append('<Override ContentType=%s PartName=%s/>' % (quoteattr(content_type), quoteattr("/" + name)))

    def xml(self):
        body = "".join(self.entries)
        return ('<?xml version="1.0" encoding="UTF-8"?>'
                '<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">%s</Types>' % body).encode("utf-8")


class PackageWriter:
    def __init__(self, stream, moment):
        self.stream = stream
        self.clock, self.date = dos_stamp(moment)
        self.central = []
        self.block_map = []
        self.content_types = ContentTypes()

    def add(self, name, data, compress, content_type, in_block_map):
        encoded = name.encode("ascii")
        offset = self.stream.tell()
        method = DEFLATE if compress else STORE
        header = struct.pack("<IHHHHHIIIHH", 0x04034B50, ZIP64_VERSION, DATA_DESCRIPTOR_FLAG, method, self.clock, self.date,
                             0, 0, 0, len(encoded), 0) + encoded
        self.stream.write(header)
        if content_type is not None:
            self.content_types.add(name, content_type)
        blocks = []
        written = 0
        packer = zlib.compressobj(9, zlib.DEFLATED, -15, 9) if compress else None
        for start in range(0, len(data), BLOCK_SIZE):
            block = data[start:start + BLOCK_SIZE]
            chunk = packer.compress(block) + packer.flush(zlib.Z_FULL_FLUSH) if compress else block
            self.stream.write(chunk)
            written += len(chunk)
            digest = base64.b64encode(hashlib.sha256(block).digest()).decode("ascii")
            blocks.append((digest, len(chunk) if compress else None))
        if compress:
            tail = packer.flush(zlib.Z_FINISH)
            self.stream.write(tail)
            written += len(tail)
        crc = zlib.crc32(data) & 0xFFFFFFFF
        self.stream.write(struct.pack("<IIQQ", 0x08074B50, crc, written, len(data)))
        if written >= 0xFFFFFFFF or len(data) >= 0xFFFFFFFF or offset >= 0xFFFFFFFF:
            raise SystemExit("%s: 4 GB sinirini asti" % name)
        self.central.append(struct.pack("<IHHHHHHIIIHHHHHII", 0x02014B50, ZIP64_VERSION, ZIP64_VERSION, DATA_DESCRIPTOR_FLAG, method,
                                         self.clock, self.date, crc, written, len(data), len(encoded), 0, 0, 0, 0, 0, offset) + encoded)
        if in_block_map:
            self.block_map.append((name.replace("/", "\\"), len(data), len(header), blocks))

    def block_map_xml(self):
        files = []
        for name, size, lfh_size, blocks in self.block_map:
            parts = ['<File Name=%s Size="%d" LfhSize="%d">' % (quoteattr(name), size, lfh_size)]
            for digest, compressed in blocks:
                if compressed is None:
                    parts.append('<Block Hash="%s"/>' % digest)
                else:
                    parts.append('<Block Hash="%s" Size="%d"/>' % (digest, compressed))
            parts.append("</File>")
            files.append("".join(parts))
        return ('<?xml version="1.0" encoding="UTF-8"?>'
                '<BlockMap xmlns="http://schemas.microsoft.com/appx/2010/blockmap" HashMethod="http://www.w3.org/2001/04/xmlenc#sha256">'
                '%s</BlockMap>' % "".join(files)).encode("utf-8")

    def close(self):
        start = self.stream.tell()
        for record in self.central:
            self.stream.write(record)
        size = self.stream.tell() - start
        zip64_end = self.stream.tell()
        count = len(self.central)
        self.stream.write(struct.pack("<IQHHIIQQQQ", 0x06064B50, 44, ZIP64_VERSION, ZIP64_VERSION, 0, 0, count, count, size, start))
        self.stream.write(struct.pack("<IIQI", 0x07064B50, 0, zip64_end, 1))
        self.stream.write(struct.pack("<IHHHHIIH", 0x06054B50, 0, 0, 0xFFFF, 0xFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0))


def payload_files(root):
    found = []
    for folder, _, names in os.walk(root):
        for leaf in names:
            path = os.path.join(folder, leaf)
            name = os.path.relpath(path, root).replace(os.sep, "/")
            if name in (MANIFEST, BLOCK_MAP, CONTENT_TYPES) or name.startswith("AppxMetadata/") or leaf.startswith("."):
                continue
            found.append(name)
    return sorted(found)


def pack(root, target, moment):
    buffer = io.BytesIO()
    writer = PackageWriter(buffer, moment)
    for name in payload_files(root):
        extension = name.rsplit(".", 1)[-1].lower() if "." in name.rsplit("/", 1)[-1] else ""
        content_type, compress = PAYLOAD_TYPES.get(extension, DEFAULT_TYPE)
        writer.add(name, open(os.path.join(root, name), "rb").read(), compress, content_type, True)
    writer.add(MANIFEST, open(os.path.join(root, MANIFEST), "rb").read(), True, MANIFEST_TYPE, True)
    writer.add(BLOCK_MAP, writer.block_map_xml(), True, BLOCK_MAP_TYPE, False)
    writer.add(CONTENT_TYPES, writer.content_types.xml(), True, None, False)
    writer.close()
    data = buffer.getvalue()
    verify(data, writer.block_map)
    with open(target, "wb") as output:
        output.write(data)
    return len(data)


def verify(data, block_map):
    archive = zipfile.ZipFile(io.BytesIO(data))
    broken = archive.testzip()
    if broken:
        raise SystemExit("bozuk girdi: %s" % broken)
    infos = {info.filename: info for info in archive.infolist()}
    for name, size, lfh_size, blocks in block_map:
        info = infos[name.replace("\\", "/")]
        content = archive.read(info)
        if len(content) != size or lfh_size != 30 + len(info.filename.encode("ascii")):
            raise SystemExit("%s: boyut tutmuyor" % name)
        position = info.header_offset + lfh_size
        for index, (digest, compressed) in enumerate(blocks):
            original = content[index * BLOCK_SIZE:(index + 1) * BLOCK_SIZE]
            if compressed is not None:
                piece = data[position:position + compressed]
                if zlib.decompressobj(-15).decompress(piece) != original:
                    raise SystemExit("%s: blok %d tek basina acilmiyor" % (name, index))
                position += compressed
            else:
                position += len(original)
            if base64.b64encode(hashlib.sha256(original).digest()).decode("ascii") != digest:
                raise SystemExit("%s: blok %d ozeti tutmuyor" % (name, index))


def main():
    if len(sys.argv) != 3:
        raise SystemExit("kullanim: msix.py <klasor> <cikti.msix>")
    moment = int(os.environ.get("SOURCE_DATE_EPOCH", time.time()))
    size = pack(sys.argv[1], sys.argv[2], moment)
    print("msix: %d bayt" % size)


main()
