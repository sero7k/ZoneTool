"""Builds Black Ops III Mod Tools sources (map, GDT, xmodel_bin, TIFF) from a T9 zone dumped with -source_export.

python t9_mod_tools.py <source_export folder> <entitylist .ents> <output folder> --name mp_standoff_rad --box=-2100,-2600,-900,-1400
"""
import argparse
import io
import json
import math
import os
import re
import struct
import sys
import zlib
from collections import Counter, defaultdict

import numpy as np
from PIL import Image

VERTEX = np.dtype([("position", "<f4", 3), ("normal", "<f4", 3), ("uv", "<f4", 2), ("color", "u1", 4)])
FLAG_ALPHA_TEST, FLAG_OPAQUE_DEPTH, FLAG_TWO_SIDED = 0x10, 0x10000, 0x800000
LIST_OPAQUE, LIST_DECAL, LIST_FORWARD, LIST_TRANS = 1, 2, 3, 4
SLOTS = {
    "color": "A0AB1041", "normal": "59D30D0F", "roughness": "E9817F0D", "ao": "07176BF2", "spec": "EC443804", "reveal": "34D849D5",
    "tint_mask": "199A03D3", "emissive": "34614347", "mix": "04429A80", "mix1": "8C95EAB1", "color2": "80951342", "color3": "80951343",
    "spec2": "4ED66430", "spec3": "4ED66431", "detail": "EB529B4D", "detail1": "55A604DC", "detail2": "55A604DF", "detail3": "55A604DE", "roughness2": "5031EE8E", "roughness3": "5031EE8F",
}
SURFACE_TYPES = ["<none>", "bark", "brick", "carpet", "cloth", "concrete", "dirt", "flesh", "foliage", "glass", "grass", "gravel", "ice", "metal", "mud", "paper",
    "plaster", "rock", "sand", "snow", "water", "wood", "asphalt", "ceramic", "plastic", "rubber", "cushion", "fruit", "paintedmetal"]
SPAWNS = [
    ("tdm", None, None, "mp_tdm_spawn"), ("ffa", None, None, "mp_dm_spawn"), ("domination", None, None, "mp_dom_spawn"),
    ("tdm", "tdm", "1", "mp_tdm_spawn_allies_start"), ("tdm", "tdm", "2", "mp_tdm_spawn_axis_start"),
    ("sd", "sd", "1", "mp_sd_spawn_attacker"), ("sd", "sd", "2", "mp_sd_spawn_defender"),
]
CONTENTS_SOLID, CONTENTS_PLAYER = 0x1, 0x10000
COLLISION_THICKNESS = 4.0
DXGI_SRGB_TO_UNORM = {72: 71, 75: 74, 78: 77, 99: 98}
MAX_VERTS = 0xFFFF
MAX_MATERIALS = 32


def srgb_to_linear(value):
    return np.where(value <= 0.04045, value / 12.92, ((value + 0.055) / 1.055) ** 2.4)


def linear_to_srgb(value):
    value = np.clip(value, 0.0, 1.0)
    return np.where(value <= 0.0031308, value * 12.92, 1.055 * value ** (1 / 2.4) - 0.055)


def pair(values):
    return (values[0], values[1] if len(values) > 1 else values[0])


class Material:
    def __init__(self, name, data):
        self.source = name
        self.name = "cw_" + short_name(name)
        self.list = data["list"]
        self.flags = data["techset_flags"]
        self.impostor = data["impostor"]
        surface_type = data["surface_type_bits"] >> 20 & 0x3F
        self.surface_type = SURFACE_TYPES[surface_type] if surface_type < len(SURFACE_TYPES) else "<none>"
        self.textures = {texture["slot"]: texture["image"] for texture in data["textures"]}
        self.constants = {}
        for key, value in data["constants"].items():
            self.constants.setdefault(key.rsplit(".", 1)[-1], value["values"])

    def image(self, kind):
        return self.textures.get(SLOTS[kind])

    def floats(self, name, default):
        values = self.constants.get(name)
        if not values:
            return default
        return list(struct.unpack(f"<{len(values)}f", struct.pack(f"<{len(values)}I", *values)))

    @property
    def layers(self):
        if not all(self.image(kind) for kind in ("mix", "color2", "detail2")):
            return 1
        return 3 if self.image("mix1") and self.image("color3") else 2

    @property
    def two_sided(self):
        return bool(self.flags & FLAG_TWO_SIDED)

    @property
    def alpha_test(self):
        return bool(self.flags & FLAG_ALPHA_TEST) and not self.flags & FLAG_OPAQUE_DEPTH


def short_name(name):
    return re.sub(r"[^a-z0-9_]", "_", name.lower()).replace("hash_", "")


def open_dds(path):
    with open(path, "rb") as file:
        data = bytearray(file.read())
    dxgi_format, = struct.unpack_from("<I", data, 128)
    struct.pack_into("<I", data, 128, DXGI_SRGB_TO_UNORM.get(dxgi_format, dxgi_format))
    return Image.open(io.BytesIO(data))


class Textures:
    def __init__(self, folder, formats, output):
        self.folder, self.formats, self.output = folder, formats, output
        self.cache, self.written = {}, {}

    def load(self, name):
        if name not in self.cache:
            path = os.path.join(self.folder, name + ".dds")
            texels = None
            if name in self.formats and os.path.exists(path):
                try:
                    texels = np.asarray(open_dds(path).convert("RGBA"), np.float32) / 255.0
                except (OSError, NotImplementedError, ValueError) as error:
                    print(f"image {name}: {error}")
            if len(self.cache) > 24:
                self.cache.pop(next(iter(self.cache)))
            self.cache[name] = texels
        return self.cache[name]

    def write(self, name, values):
        values = np.clip(values, 0.0, 1.0)
        pixels = (values * 255.0 + 0.5).astype(np.uint8)
        if (pixels == pixels[:1, :1]).all():
            pixels = pixels[:4, :4]
        path = os.path.join(self.output, "texture_assets", "cw_standoff", name + ".tif")
        Image.fromarray(pixels[:, :, 0] if pixels.ndim == 3 and pixels.shape[2] == 1 else pixels).save(path)
        self.written[name] = pixels.shape


class Gdt:
    def __init__(self):
        self.entries = {}

    def add(self, name, kind, values):
        self.entries[name] = (kind, values)

    def save(self, path):
        with open(path, "w", newline="\r\n") as file:
            file.write("{\n")
            for name, (kind, values) in self.entries.items():
                file.write(f'\t"{name}" ( "{kind}.gdf" )\n\t{{\n')
                for key, value in values.items():
                    file.write(f'\t\t"{key}" "{value}"\n')
                file.write("\t}\n")
            file.write("}\n")


def encode_normal(texels):
    xy = texels[:, :, :2] * 2.0 - 1.0
    z = np.sqrt(np.clip(1.0 - (xy ** 2).sum(-1, keepdims=True), 0.0, 1.0))
    normal = np.concatenate([xy, z], -1)
    return normal / np.maximum(np.linalg.norm(normal, axis=-1, keepdims=True), 1e-6) * 0.5 + 0.5


def roughness_to_gloss(roughness):
    return np.clip(np.log2(np.maximum(2.0 / np.maximum(roughness, 1e-3) ** 4 - 2.0, 1.0)), 0.0, 17.0)


def remap_mix(values, levels):
    low, high, out_low, out_high = levels
    amount = np.clip((values - low) / (high - low), 0.0, 1.0) if high > low else (values > low).astype(np.float32)
    return out_low + amount * (out_high - out_low)


def resize(texels, shape):
    if texels.shape[:2] == shape:
        return texels
    return np.stack([np.asarray(Image.fromarray(texels[:, :, c]).resize((shape[1], shape[0]), Image.BILINEAR)) for c in range(texels.shape[2])], axis=-1)


class LayerFields:
    """Material fields of one layer, from the micro_tile techsetdefs of the Mod Tools"""
    def __init__(self, color, detail, gloss, spec, gloss_range, tint, spec_tint, scale, height, rotation):
        self.color, self.detail, self.gloss, self.spec, self.gloss_range = color, detail, gloss, spec, gloss_range
        self.tint, self.spec_tint, self.scale, self.height, self.rotation = tint, spec_tint, scale, height, rotation


LAYERS = [
    LayerFields("colorMap", "detailMap", "cosinePowerMap", "specColorMap", "", "colorTint", "specColorTint", "detailScale", "detailScaleHeight", "uvRotationRate"),
    LayerFields("colorMap01", "colorMap00", "colorMap02", "colorMap03", "2", "colorTint1", "specColorTint1", "detail1Scale", "detailScaleHeight1", "uvRotationRate1"),
    LayerFields("colorMap05", "colorMap04", "colorMap06", "colorMap07", "3", "colorTint2", "colorTint3", "detail2Scale", "detailScaleHeight2", "uvRotationRate2"),
]
IMAGE_KINDS = {
    "c": ("diffuseMap", "sRGB3chAlpha", "compressed high color"), "n": ("normalMap", "Normal", "compressed"), "g": ("glossMap", "Linear1ch", "compressed"),
    "s": ("specularMask", "Linear1ch", "compressed"), "o": ("occlusionMap", "Linear1ch", "compressed"), "r": ("revealMap", "Linear1ch", "compressed"),
    "m": ("multipleMask", "Linear4ch", "compressed"),
}


class MaterialWriter:
    def __init__(self, textures, gdt):
        self.textures, self.gdt = textures, gdt
        self.stats = Counter()

    def add_image(self, kind, sources, convert, key=""):
        """Writes one picture for each combination of source images, kind and settings"""
        name = "i_cw_" + "_".join(short_name(source)[:16] for source in sources) + (f"_{zlib.crc32(key.encode()):08x}" if key else "") + "_" + kind
        if name not in self.textures.written:
            texels = [self.textures.load(source) for source in sources]
            if any(values is None for values in texels):
                self.stats["missing image"] += 1
                return None
            self.textures.write(name, convert(*texels))
            semantic, core, compression = IMAGE_KINDS[kind]
            self.gdt.add(name, "image", {"imageType": "Texture", "type": "image", "baseImage": f"texture_assets\\\\cw_standoff\\\\{name}.tif",
                "semantic": semantic, "compressionMethod": compression, "coreSemantic": core, "streamable": "1"})
        return name

    def set_image(self, values, field, kind, source, convert, key=""):
        name = self.add_image(kind, [source], convert, key) if source else None
        if name:
            values[field] = name
        return bool(name)

    def add_color(self, values, material):
        tint = material.floats("colorTint", [1.0, 1.0, 1.0])[:3]
        mask = material.image("tint_mask")
        source = material.image("color")
        if not source:
            return
        if mask and max(abs(value - 1.0) for value in tint) > 1e-3:
            def convert(texels, amount):
                color = srgb_to_linear(texels[:, :, :3]) * (1.0 + resize(amount, texels.shape[:2])[:, :, :1] * (np.array(tint, np.float32) - 1.0))
                return np.concatenate([linear_to_srgb(color), texels[:, :, 3:]], -1)

            values["colorMap"] = self.add_image("c", [source, mask], convert, repr(tint))
        else:
            self.set_image(values, "colorMap", "c", source, lambda texels: texels)
            values["colorTint"] = color_text(tint)

    def add_gloss(self, values, material, layer, index):
        low, high = pair(material.floats("perceptualRoughnessRange" + (str(index + 1) if index else ""), [1.0, 1.0]))
        source = material.image("roughness" + (str(index + 1) if index else ""))
        minimum, maximum = "glossRangeMin" + layer.gloss_range, "glossRangeMax" + layer.gloss_range
        if self.set_image(values, layer.gloss, "g", source, lambda texels: roughness_to_gloss(low + texels[:, :, :1] * (high - low)) / 17.0, f"{low:.4f} {high:.4f}"):
            values[minimum], values[maximum] = "0", "17"
        else:
            values[minimum] = values[maximum] = number(float(roughness_to_gloss(np.float32(low))))

    def add_layers(self, values, material):
        for index, layer in enumerate(LAYERS[:material.layers]):
            suffix = str(index + 1)
            self.set_image(values, layer.color, "c", material.image("color" + (suffix if index else "")), lambda texels: texels)
            self.set_image(values, layer.detail, "n", material.image("detail" + suffix), encode_normal)
            self.add_gloss(values, material, layer, index)
            values[layer.tint] = color_text(material.floats("colorTint" + (str(index) if index else ""), [1.0] * 3))
            scale = pair(material.floats("detailScale" + suffix, [1.0, 1.0]))
            values[layer.scale + "X"], values[layer.scale + "Y"] = number(scale[0]), number(scale[1])
            values[layer.height] = number(material.floats("detailScaleHeight" + suffix, [1.0])[0])
            values[layer.rotation] = number(math.degrees(material.floats("rotateUVs" + suffix, [0.0])[0]))
            if self.has_spec:
                self.set_image(values, layer.spec, "s", material.image("spec" + (suffix if index else "")), lambda texels: texels[:, :, :1])
                values[layer.spec_tint] = color_text(material.floats("specColorTint" + (str(index) if index else ""), [1.0] * 3))

        no_levels = [0.0, 1.0, 0.0, 1.0]
        levels = [material.floats("mixLevelsControls" + name, no_levels) for name in ("", "1")]
        scale = pair(material.floats("mixScale", [1.0, 1.0]))
        values["uScale"], values["vScale"] = number(scale[0]), number(scale[1])
        if material.layers == 2:
            self.set_image(values, "alphaRevealMap", "r", material.image("mix"), lambda texels: remap_mix(texels[:, :, :1], levels[0]), repr(levels[0]))
            return

        def convert(first, second):
            second = resize(second, first.shape[:2])
            empty = np.zeros_like(first[:, :, :1])
            return np.concatenate([remap_mix(first[:, :, :1], levels[0]), remap_mix(second[:, :, :1], levels[1]), empty, empty + 1.0], -1)

        name = self.add_image("m", [material.image("mix"), material.image("mix1")], convert, repr(levels))
        if name:
            values["alphaRevealMap"] = name

    def get_type(self, material):
        cull = "_nocull" if material.two_sided else ""
        plus = "_advanced" if self.has_spec else "_plus"
        category = "Geometry Advanced" if self.has_spec else "Geometry Plus"
        detail = "_detail" if material.image("detail") else ""
        if material.list == LIST_DECAL:
            return "lit" + detail + "_decal" + ("_reveal" if material.image("reveal") else "") + plus, "Decal"
        if material.list == LIST_TRANS:
            return "lit" + detail + "_transparent" + plus, category
        if material.list == LIST_FORWARD and material.image("emissive"):
            return "lit_emissive" + plus, category
        if material.alpha_test:
            return "lit_alphatest" + cull + plus, category
        if material.layers == 3:
            return "lit_micro_tile_triple_mix_advanced", "Geometry Advanced"
        if material.layers == 2:
            return "lit_micro_tile_blend" + plus, category
        return "lit" + detail + cull + plus, category

    def add(self, material):
        self.has_spec = bool(material.image("spec")) and not material.impostor
        values = {"template": "material.template", "usage": "<not in editor>", "surfaceType": material.surface_type, "glossSurfaceType": "<custom>"}
        values["materialType"], values["materialCategory"] = self.get_type(material)
        self.set_image(values, "normalMap", "n", material.image("normal"), encode_normal)
        values["normalHeightScale"] = number(material.floats("baseNormalHeight", [1.0])[0])
        self.set_image(values, "occMap", "o", material.image("ao"), lambda texels: texels[:, :, :1])
        if "micro_tile" in values["materialType"]:
            self.add_layers(values, material)
        else:
            self.add_color(values, material)
            self.add_gloss(values, material, LAYERS[0], 0)
            if self.has_spec:
                self.set_image(values, "specColorMap", "s", material.image("spec"), lambda texels: texels[:, :, :1])
                values["specColorTint"] = color_text(material.floats("specColorTint", [1.0] * 3))
            if "_detail" in values["materialType"]:
                self.set_image(values, "detailMap", "n", material.image("detail"), encode_normal)
                scale = pair(material.floats("detailScale", [1.0, 1.0]))
                values["detailScaleX"], values["detailScaleY"] = number(scale[0]), number(scale[1])
                values["detailScaleHeight"] = number(material.floats("detailScaleHeight", [1.0])[0])
            if "_reveal" in values["materialType"]:
                self.set_image(values, "alphaRevealMap", "r", material.image("reveal"), lambda texels: texels[:, :, :1])
                scale = pair(material.floats("revealScale", [1.0, 1.0]))
                values["revealScaleX"], values["revealScaleY"] = number(scale[0]), number(scale[1])
                values["alphaRevealSoftEdge"] = number(material.floats("alphaRevealSoftEdge", [0.01])[0])
                values["alphaRevealRamp"] = number(material.floats("alphaRevealRamp", [0.5])[0])
            if "_emissive" in values["materialType"]:
                self.set_image(values, "colorMap00", "c", material.image("emissive"), lambda texels: texels)

        self.stats[values["materialType"]] += 1
        self.gdt.add(material.name, "material", values)


def write_lz4(path, data):
    count = len(data) - 15
    extra, rest = b"", count
    while rest >= 255:
        extra += b"\xff" * min(rest // 255, 1 << 20)
        rest -= 255 * min(rest // 255, 1 << 20)
    with open(path, "wb") as file:
        file.write(b"*LZ4*" + struct.pack("<I", len(data)) + b"\xf0" + extra + bytes([rest]) + data)


def padded(text):
    raw = text.encode() + b"\0"
    return raw + b"\0" * (-len(raw) % 4)


def write_xmodel_bin(path, surfaces):
    """surfaces: [(material name, vertices, triangles)], block ids and order from PyCoD xbin.py, version 7"""
    vertices = np.concatenate([surface[1] for surface in surfaces])
    wide = len(vertices) > MAX_VERTS
    out = [struct.pack("<Hxx", 0x46C8), struct.pack("<Hh", 0x24D1, 7), struct.pack("<Hh", 0x76BA, 1),
        struct.pack("<Hxxii", 0xF099, 0, -1) + padded("tag_origin"), struct.pack("<Hh", 0xDD9A, 0), struct.pack("<Hxxfff", 0x9383, 0, 0, 0),
        struct.pack("<Hhhh", 0xDCFD, 32767, 0, 0), struct.pack("<Hhhh", 0xCCDC, 0, 32767, 0), struct.pack("<Hhhh", 0xFCBF, 0, 0, 32767)]
    index = [("index_id", "<u2"), ("pad0", "<u2"), ("index", "<u4")] if wide else [("index_id", "<u2"), ("index", "<u2")]
    index_id = 0xB097 if wide else 0x8F03
    out.append(struct.pack("<HxxI", 0x2AEC, len(vertices)) if wide else struct.pack("<HH", 0x950D, len(vertices)))

    records = np.zeros(len(vertices), index + [("offset_id", "<u2"), ("pad1", "<u2"), ("offset", "<f4", 3), ("count_id", "<u2"), ("count", "<i2"),
        ("weight_id", "<u2"), ("bone", "<i2"), ("weight", "<f4")])
    records["index_id"], records["index"] = index_id, np.arange(len(vertices))
    records["offset_id"], records["offset"] = 0x9383, vertices["position"]
    records["count_id"], records["count"], records["weight_id"], records["weight"] = 0xEA46, 1, 0xF1AB, 1.0
    out.append(records.tobytes())

    corner = np.dtype(index + [("normal_id", "<u2"), ("normal", "<i2", 3), ("color_id", "<u2"), ("pad2", "<u2"), ("color", "u1", 4), ("uv_id", "<u2"),
        ("layer", "<i2"), ("uv", "<f4", 2)])
    face = np.dtype([("face_id", "<u2"), ("mesh", "u1"), ("material", "u1"), ("corners", corner, 3)])
    out.append(struct.pack("<HxxI", 0xBE92, sum(len(surface[2]) for surface in surfaces)))
    names = list(dict.fromkeys(surface[0] for surface in surfaces))
    base = 0
    for mesh, (name, source, triangles) in enumerate(surfaces):
        normals = source["normal"] / np.maximum(np.linalg.norm(source["normal"], axis=1, keepdims=True), 1e-6)
        faces = np.zeros(len(triangles), face)
        faces["face_id"], faces["mesh"], faces["material"] = 0x562F, mesh, names.index(name)
        corners = faces["corners"]
        corners["index_id"], corners["index"] = index_id, triangles + base
        corners["normal_id"], corners["normal"] = 0x89EC, (normals[triangles] * 32767).astype(np.int16)
        corners["color_id"], corners["color"] = 0x6DD8, source["color"][triangles]
        corners["uv_id"], corners["layer"], corners["uv"] = 0x1AD4, 1, source["uv"][triangles]
        out.append(faces.tobytes())
        base += len(source)

    out.append(struct.pack("<Hh", 0x62AF, len(surfaces)))
    out += [struct.pack("<Hh", 0x87D4, mesh) + padded(f"mesh_{mesh}") for mesh in range(len(surfaces))]
    out.append(struct.pack("<Hh", 0xA1B2, len(names)))
    for number, name in enumerate(names):
        out.append(struct.pack("<Hh", 0xA700, number) + padded(name) + padded("Phong") + padded("color:$none.tga"))
        out.append(struct.pack("<HxxBBBB", 0x6DD8, 0, 0, 0, 255))
        for block, values in ((0x6DAB, (0, 0, 0, 1)), (0x37FF, (0, 0, 0, 1)), (0x4265, (0, 0, 0, 1)), (0xC835, (0.8, 0)), (0xFE0C, (0, 0)), (0x7E24, (6, 1)),
            (0x317C, (-1, -1, -1, 1)), (0xE593, (-1, -1, -1, 1)), (0x7D76, (-1, -1)), (0x83C7, (-1, -1)), (0x5CD2, (-1,))):
            out.append(struct.pack(f"<Hxx{len(values)}f", block, *values))
    write_lz4(path, b"".join(out))


def compact(vertices, triangles):
    used, inverse = np.unique(triangles, return_inverse=True)
    return vertices[used], inverse.reshape(-1, 3)


def drop_degenerate(vertices, triangles):
    points = vertices["position"][triangles]
    area = np.linalg.norm(np.cross(points[:, 1] - points[:, 0], points[:, 2] - points[:, 0]), axis=1)
    return triangles[area > 1e-6]


def split_surfaces(surfaces):
    groups, current, verts, names = [], [], 0, set()
    for name, vertices, triangles in surfaces:
        if current and (verts + len(vertices) > MAX_VERTS or len(names | {name}) > MAX_MATERIALS or len(current) >= 255):
            groups.append(current)
            current, verts, names = [], 0, set()
        current.append((name, vertices, triangles))
        verts += len(vertices)
        names.add(name)
    return groups + [current] if current else groups


def quat_to_matrix(q):
    x, y, z, w = np.array(q) / np.linalg.norm(q)
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
        [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def matrix_to_angles(m):
    forward, left, up = m[:, 0], m[:, 1], m[:, 2]
    pitch = -math.degrees(math.asin(max(-1.0, min(1.0, forward[2]))))
    if abs(forward[2]) > 0.99999:
        return pitch, math.degrees(math.atan2(-left[0], left[1])), 0.0
    return pitch, math.degrees(math.atan2(forward[1], forward[0])), math.degrees(math.atan2(left[2], up[2]))


def angles_to_matrix(angles):
    pitch, yaw, roll = (math.radians(angle) for angle in angles)
    sp, cp, sy, cy, sr, cr = math.sin(pitch), math.cos(pitch), math.sin(yaw), math.cos(yaw), math.sin(roll), math.cos(roll)
    return np.array([[cp * cy, sr * sp * cy - cr * sy, cr * sp * cy + sr * sy], [cp * sy, sr * sp * sy + cr * cy, cr * sp * sy - sr * cy], [-sp, sr * cp, cr * cp]])


def number(value):
    text = f"{value:.6g}" if abs(value) < 1e5 else f"{value:.2f}"
    return "0" if text == "-0" else text


def vector(values):
    return " ".join(number(float(value)) for value in values)


def color_text(values):
    return vector(linear_to_srgb(np.array(values[:3], np.float64))) + " 1"


class Map:
    def __init__(self):
        self.brushes, self.entities = [], []

    def add_entity(self, keys, brushes=()):
        self.entities.append((keys, list(brushes)))

    def save(self, path, world):
        with open(path, "w", newline="\r\n") as file:
            file.write('iwmap 4\n"script_startingnumber" 0\n"000_Global" flags expanded  active\n"The Map" flags expanded \n')
            for index, (keys, brushes) in enumerate([(world, self.brushes)] + self.entities):
                file.write(f"// entity {index}\n{{\n")
                for key, value in keys.items():
                    file.write(f'"{key}" "{value}"\n')
                for number_, brush in enumerate(brushes):
                    file.write(f"// brush {number_}\n{brush}")
                file.write("}\n")


def face_line(points, material):
    return "".join(f"( {vector(point)} ) " for point in points) + f"{material} 128 128 0 0 0 0 lightmap_gray 16384 16384 0 0 0 0\n"


def make_brush(planes, points, material):
    """A face winds clockwise seen from outside, as in t7_companion test_claude.map"""
    points = np.array(points, float)
    lines = []
    for plane in planes:
        normal, distance = np.array(plane[:3]), plane[3]
        on_plane = points[np.abs(points @ normal - distance) < 0.05 + np.ptp(points, axis=0).max() * 1e-4]
        if len(on_plane) < 3:
            return None
        best = max(((i, j, k) for i in range(len(on_plane)) for j in range(i + 1, len(on_plane)) for k in range(j + 1, len(on_plane))),
            key=lambda t: np.linalg.norm(np.cross(on_plane[t[1]] - on_plane[t[0]], on_plane[t[2]] - on_plane[t[0]])))
        a, b, c = on_plane[list(best)]
        if np.dot(np.cross(b - a, c - a), normal) > 0:
            b, c = c, b
        lines.append(face_line((a, b, c), material))
    return "{\n" + "".join(lines) + "}\n"


def make_box(mins, maxs, material):
    corners = [[(mins, maxs)[x][0], (mins, maxs)[y][1], (mins, maxs)[z][2]] for x in (0, 1) for y in (0, 1) for z in (0, 1)]
    planes = []
    for axis in range(3):
        for sign, value in ((-1, mins), (1, maxs)):
            normal = [0.0, 0.0, 0.0]
            normal[axis] = float(sign)
            planes.append(normal + [sign * float(value[axis])])
    return make_brush(planes, corners, material)


def make_shell(mins, maxs, thickness, material):
    boxes = []
    for axis in range(3):
        for side in (0, 1):
            low = [value - thickness for value in mins]
            high = [value + thickness for value in maxs]
            for previous in range(axis):
                low[previous], high[previous] = mins[previous], maxs[previous]
            (low if side else high)[axis] = maxs[axis] if side else mins[axis]
            boxes.append(make_box(low, high, material))
    return boxes


def make_patches(positions, area, material, size=17):
    """Splits a height tile into terrain patches (brush kind "mesh", as Corvid writes it)"""
    width = int(np.argmax(positions[:, 1] != positions[0, 1])) or len(positions)
    grid = positions.reshape(-1, width, 3)
    patches = []
    for row in range(0, len(grid) - 1, size - 1):
        for column in range(0, width - 1, size - 1):
            part = grid[row:row + size, column:column + size]
            center = part.reshape(-1, 3).mean(axis=0)
            if not (area[0] <= center[0] < area[2] and area[1] <= center[1] < area[3]):
                continue
            lines = "".join("(\n" + "".join(f"v {vector(point)} t {number(point[0] / 128)} {number(-point[1] / 128)}\n" for point in line) + ")\n" for line in part)
            patches.append(f"{{\nmesh\n{{\n{material}\nlightmap_gray\n{part.shape[0]} {part.shape[1]} 16 8\n{lines}}}\n}}\n")
    return patches


def get_clip_material(contents):
    if contents & CONTENTS_SOLID:
        return "clip"
    return "clip_player" if contents & CONTENTS_PLAYER else None


def simplify(polygon):
    points = []
    for index, point in enumerate(polygon):
        before, after = polygon[index - 1], polygon[(index + 1) % len(polygon)]
        if np.linalg.norm(np.cross(point - before, after - point)) > 1e-3 * np.linalg.norm(after - before):
            points.append(point)
    return points


def is_convex(polygon, normal):
    return all(np.dot(np.cross(point - polygon[index - 1], polygon[(index + 1) % len(polygon)] - point), normal) > -1e-2 for index, point in enumerate(polygon))


def merge_triangles(triangles):
    """Joins coplanar neighbours to convex polygons of up to 8 corners"""
    keys = [[tuple(np.round(point, 2)) for point in triangle] for triangle in triangles]
    edges = {}
    for index, key in enumerate(keys):
        for corner in range(3):
            edges.setdefault((key[corner], key[(corner + 1) % 3]), []).append(index)
    used, polygons = set(), []
    for index, key in enumerate(keys):
        if index in used:
            continue
        used.add(index)
        normal = np.cross(np.subtract(key[1], key[0]), np.subtract(key[2], key[0]))
        length = np.linalg.norm(normal)
        if length < 0.5:
            continue
        normal = normal / length
        distance = np.dot(normal, key[0])
        polygon, grown = [np.array(point) for point in key], True
        while grown and len(polygon) < 8:
            grown = False
            for corner in range(len(polygon)):
                a, b = tuple(polygon[corner]), tuple(polygon[(corner + 1) % len(polygon)])
                for other in edges.get((b, a), []):
                    apex = next((np.array(point) for point in keys[other] if point not in (a, b)), None)
                    if other in used or apex is None or abs(np.dot(normal, apex) - distance) > 0.05:
                        continue
                    candidate = polygon[:corner + 1] + [apex] + polygon[corner + 1:]
                    if is_convex(candidate, normal):
                        polygon, grown = simplify(candidate), True
                        used.add(other)
                        break
                if grown:
                    break
        if len(polygon) >= 3:
            polygons.append((polygon, normal))
    return polygons


def make_slab(polygon, normal, material):
    planes = [[*normal, np.dot(normal, polygon[0])], [*-normal, COLLISION_THICKNESS - np.dot(normal, polygon[0])]]
    for index, point in enumerate(polygon):
        side = np.cross(polygon[(index + 1) % len(polygon)] - point, normal)
        side /= np.linalg.norm(side)
        planes.append([*side, np.dot(side, point)])
    return make_brush(planes, polygon + [point - normal * COLLISION_THICKNESS for point in polygon], material)


def read_entities(path):
    with open(path, encoding="utf-8", errors="replace") as file:
        return [dict(re.findall(r'"([^"]*)" "([^"]*)"', block)) for block in re.findall(r"\{(.*?)\}", file.read(), re.S)]


def write_usermap(folder, template, name):
    """Copies the MP level template of the Mod Tools, as the launcher's Add Map does"""
    if not os.path.isdir(template):
        print(f"no level template in {template}, the usermap folder is not written")
        return
    for path, _, files in os.walk(template):
        for file_name in files:
            target = os.path.join(folder, os.path.relpath(path, template), file_name.replace("template", name))
            os.makedirs(os.path.dirname(target), exist_ok=True)
            with open(os.path.join(path, file_name), "rb") as file:
                data = file.read()
            with open(target, "wb") as file:
                file.write(data if file_name.endswith(".png") else data.replace(b"template", name.encode()))


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser()
    parser.add_argument("source")
    parser.add_argument("entities")
    parser.add_argument("output")
    parser.add_argument("--name", default="mp_standoff_rad")
    parser.add_argument("--box", required=True)
    parser.add_argument("--max_size", type=float, default=1500.0)
    parser.add_argument("--cell", type=float, default=512.0)
    options = parser.parse_args()
    x0, y0, x1, y1 = (float(value) for value in options.box.split(","))

    scene_file = next(name for name in os.listdir(options.source) if name.endswith(".json"))
    with open(os.path.join(options.source, scene_file), encoding="utf-8") as file:
        scene = json.load(file)
    with open(os.path.join(options.source, scene_file[:-5] + ".bin"), "rb") as file:
        geometry = file.read()

    for folder in ("map_source/mp", "model_export/cw_standoff", "source_data", "texture_assets/cw_standoff"):
        os.makedirs(os.path.join(options.output, folder), exist_ok=True)

    materials = {name: Material(name, data) for name, data in scene["materials"].items()}
    gdt, level, used = Gdt(), Map(), {}
    report = Counter()
    preview = []

    def read_surface(surface):
        vertices = np.frombuffer(geometry, VERTEX, surface["vertex_count"], surface["vertex_offset"])
        triangles = np.frombuffer(geometry, "<u4", surface["index_count"], surface["index_offset"]).reshape(-1, 3).astype(np.int64)
        return vertices, triangles

    def use_material(name):
        material = materials[name]
        used[name] = material
        return material.name

    def add_model(name, surfaces):
        write_xmodel_bin(os.path.join(options.output, "model_export", "cw_standoff", name + ".xmodel_bin"), surfaces)
        gdt.add(name, "xmodel", {"filename": f"cw_standoff\\\\{name}.xmodel_bin", "type": "rigid", "BulletCollisionLOD": "High"})
        report["models"] += 1
        report["model verts"] += sum(len(surface[1]) for surface in surfaces)
        report["model tris"] += sum(len(surface[2]) for surface in surfaces)

    cells = defaultdict(list)
    world_mins, world_maxs = np.full(3, np.inf), np.full(3, -np.inf)
    for surface in scene["world"] + scene["terrain"]:
        vertices, triangles = read_surface(surface)
        triangles = drop_degenerate(vertices, triangles)
        centers = vertices["position"][triangles].mean(axis=1)
        inside = (centers[:, 0] >= x0) & (centers[:, 0] < x1) & (centers[:, 1] >= y0) & (centers[:, 1] < y1)
        triangles, centers = triangles[inside], centers[inside]
        if not len(triangles) or materials[surface["material"]].impostor:
            continue
        keys = np.floor(centers[:, :2] / options.cell).astype(int)
        for key in np.unique(keys, axis=0):
            part_vertices, part_triangles = compact(vertices, triangles[(keys == key).all(axis=1)])
            cells[tuple(key)].append((use_material(surface["material"]), part_vertices, part_triangles))
            report["world tris"] += len(part_triangles)
            world_mins = np.minimum(world_mins, part_vertices["position"].min(axis=0))
            world_maxs = np.maximum(world_maxs, part_vertices["position"].max(axis=0))

    for key, surfaces in sorted(cells.items()):
        for index, group in enumerate(split_surfaces(surfaces)):
            low = np.min([surface[1]["position"].min(axis=0) for surface in group], axis=0)
            high = np.max([surface[1]["position"].max(axis=0) for surface in group], axis=0)
            origin = np.round((low + high) / 2)
            shifted = []
            for name, vertices, triangles in group:
                vertices = vertices.copy()
                vertices["position"] -= origin.astype(np.float32)
                shifted.append((name, vertices, triangles))
            name = f"cw_world_{key[0] + 50:02d}_{key[1] + 50:02d}_{index}"
            add_model(name, shifted)
            level.add_entity({"classname": "misc_model", "model": name, "origin": vector(origin), "angles": "0 0 0"})
            preview.append((shifted, np.eye(3), origin, 1.0))
            report["world models"] += 1

    exported = {}
    for placement in scene["placements"]:
        mins, maxs = np.array(placement["mins"]), np.array(placement["maxs"])
        center = (mins + maxs) / 2
        if not (x0 <= center[0] < x1 and y0 <= center[1] < y1) or np.max(maxs - mins) > options.max_size:
            continue
        name = placement["model"]
        if name not in exported:
            surfaces = []
            for surface in scene["models"][name]:
                if materials[surface["material"]].impostor:
                    continue
                vertices, triangles = read_surface(surface)
                triangles = drop_degenerate(vertices, triangles)
                if len(triangles):
                    vertices, triangles = compact(vertices, triangles)
                    surfaces.append((use_material(surface["material"]), vertices, triangles))
            groups = split_surfaces(surfaces)
            exported[name] = [(f"cw_{short_name(name)}" + (f"_{index}" if index else ""), group) for index, group in enumerate(groups)]
            for model_name, group in exported[name]:
                add_model(model_name, group)
            report["prop models"] += 1 if groups else 0
        if not exported[name]:
            report["placements with no mesh"] += 1
            continue

        rotation = quat_to_matrix(placement["quat"])
        angles = matrix_to_angles(rotation)
        report["worst angle error x1e6"] = max(report["worst angle error x1e6"], int(np.abs(angles_to_matrix(angles) - rotation).max() * 1e6))
        points = np.concatenate([surface[1]["position"] for _, group in exported[name] for surface in group]) @ rotation.T * placement["scale"] + placement["origin"]
        error = max(np.abs(points.min(axis=0) - mins).max(), np.abs(points.max(axis=0) - maxs).max())
        report["bounds match" if error < 2.0 else "deformed bounds differ" if placement["deformed"] else "bounds differ"] += 1
        for model_name, group in exported[name]:
            keys = {"classname": "misc_model", "model": model_name, "origin": vector(placement["origin"]), "angles": vector(angles)}
            if abs(placement["scale"] - 1.0) > 1e-4:
                keys["modelscale"] = number(placement["scale"])
            level.add_entity(keys)
            preview.append((group, rotation, np.array(placement["origin"]), placement["scale"]))
        report["placements"] += 1
        report["deformed placements"] += placement["deformed"]

    for brush in scene["brushes"]:
        points = np.array(brush["points"])
        center = (points.min(axis=0) + points.max(axis=0)) / 2
        if not (x0 <= center[0] < x1 and y0 <= center[1] < y1) or np.ptp(points[:, :2], axis=0).max() > 4096:
            continue
        clip = get_clip_material(brush["contents"])
        text = make_brush(brush["planes"], points, clip) if clip else None
        report[f"brush {clip}" if text else "brush left out"] += 1
        if text:
            level.brushes.append(text)

    for surface in scene["terrain"]:
        patches = make_patches(read_surface(surface)[0]["position"].astype(float), (x0, y0, x1, y1), "clip")
        level.brushes += patches
        report["terrain clip patches"] += len(patches)

    groups = defaultdict(list)
    for triangle in scene.get("collision_triangles", []):
        center = np.mean(triangle["points"], axis=0)
        clip = get_clip_material(triangle["contents"])
        if clip and x0 <= center[0] < x1 and y0 <= center[1] < y1:
            groups[clip].append(triangle["points"])
    for clip, triangles in groups.items():
        report["collision triangles"] += len(triangles)
        for polygon, normal in merge_triangles(triangles):
            text = make_slab(polygon, normal, clip)
            report[f"slab {clip}" if text else "slab left out"] += 1
            if text:
                level.brushes.append(text)

    for entity in read_entities(options.entities):
        if entity.get("classname") != "mp_spawn_point" or "origin" not in entity:
            continue
        origin = [float(value) for value in entity["origin"].split()]
        if not (x0 <= origin[0] < x1 and y0 <= origin[1] < y1):
            continue
        modes = entity.get("script_gameobjectname", "").split()
        for key, mode, group, classname in SPAWNS:
            if entity.get(key) != "1" or (mode is None) == bool(modes) or (mode and mode not in modes) or (group and entity.get("group_index") != group):
                continue
            level.add_entity({"classname": classname, "origin": entity["origin"], "angles": entity.get("angles", "0 0 0")})
            report[classname] += 1

    low, high = np.floor(world_mins / 64) * 64 - 256, np.ceil(world_maxs / 64) * 64 + 512
    middle = (low + high) / 2
    level.brushes += make_shell(low, high, 16.0, "sky")
    level.add_entity({"classname": "volume_sun", "ssi": f"{options.name}_ssi", "ssi1": f"{options.name}_ssi", "grid_density": "32", "shadowBiasScale": "1",
        "shadowSplitDistance": "1000", "streamLighting": "1"}, [make_box(low, high, "sun_volume")])
    level.add_entity({"classname": "umbra_volume"}, [make_box(low, high, "umbra_volume")])
    level.add_entity({"classname": "reflection_probe", "origin": vector((middle[0], middle[1], world_mins[2] + 160)),
        "size_min": vector((middle - low)), "size_max": vector((high - middle))})
    level.add_entity({"classname": "mp_global_intermission", "origin": vector((middle[0], middle[1], world_mins[2] + 400)), "angles": "30 45 0"})
    level.save(os.path.join(options.output, "map_source", "mp", options.name + ".map"), {"classname": "worldspawn", "fsi": "default", "gravity": "800",
        "lodbias": "default", "skyboxmodel": "skybox_default_day", "lutmaterial": "luts_t7_default", "numOmniShadowSlices": "24", "numSpotShadowSlices": "64", "sky_intensity_factor0": "1",
        "sky_intensity_factor1": "1", "ssi": "default_day", "wsi": "default_day", "state_alias_1": "State 1", "state_alias_2": "State 2",
        "state_alias_3": "State 3", "state_alias_4": "State 4"})

    textures = Textures(os.path.join(options.source, "images"), scene["images"], options.output)
    writer = MaterialWriter(textures, gdt)
    for material in used.values():
        writer.add(material)

    gdt.add(f"{options.name}_ssi", "ssi", {"type": "ssi", "enablesun": "1", "dynamicShadow": "1", "colorSRGB": "1 1 1 1", "pitch": "32", "yaw": "323", "stops": "14",
        "ev": "13", "evmin": "12.5", "evmax": "13.5", "evcmp": "0", "bounceCount": "4", "penumbra_inches": "1.5", "skyboxmodel": "skybox_default_day"})
    gdt.save(os.path.join(options.output, "source_data", f"{options.name}.gdt"))
    write_usermap(os.path.join(options.output, "usermaps", options.name), os.path.join(options.output, "rex", "templates", "MP Mod Level", "usermaps", "template"), options.name)
    report.update({"materials": len(used), "images": len(textures.written)})
    result = {"box": options.box, "mins": world_mins.tolist(), "maxs": world_maxs.tolist(), "counts": report, "material types": writer.stats}
    with open(os.path.join(options.output, "source_data", f"{options.name}_report.json"), "w") as file:
        json.dump(result, file, indent=1)
    print(json.dumps(result, indent=1))


if __name__ == "__main__":
    main()
