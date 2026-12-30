import json
import os
import plistlib
import sys
import unicodedata
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = os.path.join(ROOT, "i18n", "texts.json")
JAVA = os.path.join(ROOT, "android", "src", "com", "baresudoku", "Texts.java")
HEADER = os.path.join(ROOT, "ios", "Texts.h")
SUPPORT = os.path.join(ROOT, "android", "support", "src", "com", "baresudoku", "SupportTexts.java")
SUPPORT_KEYS = ["become", "tip", "restore", "thanks", "storeFail", "nothing", "storeWaitAny", "storeOffAny", "supportPerks"]
PLISTS = [os.path.join(ROOT, "ios", "Info.plist"), os.path.join(ROOT, "ios", "Info-tv.plist")]
ANDROID_LAST = "resume"
ANDROID_TAIL = ["settings", "navy", "olive", "pink", "finish", "redo", "leaderboard", "prevDay", "nextDay", "variants", "diag", "reveal", "cage", "moreGames"]
BLOCK = "\x1e"
BUNDLE_CODES = {"tl": "fil"}
WEB = os.environ.get("WEB", os.path.join(ROOT, "..", "baresudoku-web"))
EXPLAIN = os.path.join(WEB, "i18n", "explain.json")
EXPLAIN_HEADER = os.path.join(ROOT, "ios", "ExplainTexts.h")
EXPLAIN_JAVA = os.path.join(ROOT, "android", "src", "com", "baresudoku", "ExplainTexts.java")
CAPS = "\x1f"


def load(path):
    data = json.load(open(path, encoding="utf-8"))
    keys = data["keys"]
    languages = data["languages"]
    english = languages["en"]
    problems = []
    for code, row in languages.items():
        if len(row) != len(keys):
            problems.append("%s: %d metin, %d olmali" % (code, len(row), len(keys)))
            continue
        for key, value, source in zip(keys, row, english):
            if not value.strip() or value != value.strip():
                problems.append("%s.%s: bos ya da kenarinda bosluk" % (code, key))
            if "\n" in value or BLOCK in value:
                problems.append("%s.%s: satir sonu" % (code, key))
            if value.count("#") != source.count("#"):
                problems.append("%s.%s: # sayisi" % (code, key))
            if "\u2014" in value or "\u2013" in value:
                problems.append("%s.%s: uzun cizgi" % (code, key))
    if problems:
        raise SystemExit("\n".join(problems))
    return keys, languages


def java_literal(text):
    return '"' + text.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n") + '"'


def write_java(keys, languages):
    picked = list(range(keys.index(ANDROID_LAST) + 1)) + [keys.index(key) for key in ANDROID_TAIL]
    count = len(picked)
    codes = [code for code in languages if code != "en"]
    lines = ["package com.baresudoku;", "", "final class Texts {", "    static final int KEYS = %d;" % count,
             "    static final String[] CODES = {%s};" % ", ".join(java_literal(code) for code in codes),
             "    static final String[] PACKS = {"]
    lines += ["        %s," % java_literal("\n".join(languages[code][i] for i in picked)) for code in codes]
    lines += ["    };", "}", ""]
    open(JAVA, "w", encoding="utf-8").write("\n".join(lines))
    return count, len(codes)


def write_support(keys, languages):
    codes = [code for code in languages if code != "en"]
    picked = [keys.index(key) for key in SUPPORT_KEYS]
    lines = ["package com.baresudoku;", "", "final class SupportTexts {",
             "    static final String EN = %s;" % java_literal("\n".join(languages["en"][i] for i in picked)),
             "    static final String[] PACKS = {"]
    lines += ["        %s," % java_literal("\n".join(languages[code][i] for i in picked)) for code in codes]
    lines += ["    };", "}", ""]
    os.makedirs(os.path.dirname(SUPPORT), exist_ok=True)
    open(SUPPORT, "w", encoding="utf-8").write("\n".join(lines))
    return len(picked)


def write_header(keys, languages):
    codes = [code for code in languages if code != "en"]
    raw = "".join(BLOCK + code + "\n" + "\n".join(languages[code]) + "\n" for code in codes).encode("utf-8")
    packer = zlib.compressobj(9, zlib.DEFLATED, -15)
    packed = packer.compress(raw) + packer.flush()
    rows = [", ".join(str(byte) for byte in packed[start:start + 32]) for start in range(0, len(packed), 32)]
    lines = ["enum { TEXT_KEYS = %d, TEXT_RAW = %d };" % (len(keys), len(raw)), "static const unsigned char TEXT_PACK[%d] = {" % len(packed)]
    lines += ["    %s," % row for row in rows]
    lines += ["};", ""]
    open(HEADER, "w", encoding="utf-8").write("\n".join(lines))
    return len(raw), len(packed)


def upper_first(code, ch):
    if ch == "i" and code in ("tr", "az"):
        return "\u0130"
    if code == "el":
        return unicodedata.normalize("NFC", "".join(m for m in unicodedata.normalize("NFD", ch.upper()) if m != "\u0301"))
    return ch.upper()


def explain_rows(code, texts, keys):
    rows = []
    firsts = []
    for key in keys:
        value = texts[key]
        for text in value if isinstance(value, list) else [value]:
            if not text or text != text.strip() or "\n" in text or BLOCK in text or CAPS in text:
                raise SystemExit("explain.json %s.%s: bos, kenarda bosluk ya da satir sonu" % (code, key))
            rows.append(text)
            if text[0] not in firsts:
                firsts.append(text[0])
    caps = "".join(ch + CAPS + upper_first(code, ch) + CAPS for ch in firsts if ord(ch) < 0x10000 and upper_first(code, ch) != ch)
    return rows + [caps]


def explain_names(texts, keys):
    names = []
    for key in keys:
        names.append(key)
        if isinstance(texts[key], list):
            names += [""] * (len(texts[key]) - 1)
    return names


def write_explain():
    if not os.path.exists(EXPLAIN):
        return None
    languages = json.load(open(EXPLAIN, encoding="utf-8"))["languages"]
    english = languages["en"]
    keys = list(english)
    for code, texts in languages.items():
        if list(texts) != keys:
            raise SystemExit("explain.json %s: anahtarlar en ile ayni sirada degil" % code)
    names = explain_names(english, keys)
    blocks = {code: explain_rows(code, texts, keys) for code, texts in languages.items()}
    enums = []
    for index, name in enumerate(names):
        if name:
            enums.append("X_%s = %d" % (name, index))
    enums.append("X_caps = %d" % len(names))
    raw = "".join(BLOCK + code + "\n" + "\n".join(rows) + "\n" for code, rows in blocks.items()).encode("utf-8")
    packer = zlib.compressobj(9, zlib.DEFLATED, -15)
    packed = packer.compress(raw) + packer.flush()
    rows = [", ".join(str(byte) for byte in packed[start:start + 32]) for start in range(0, len(packed), 32)]
    lines = ["enum { %s };" % ", ".join(enums), "enum { EXPLAIN_KEYS = %d, EXPLAIN_RAW = %d };" % (len(names) + 1, len(raw)),
             "static const unsigned char EXPLAIN_PACK[%d] = {" % len(packed)]
    lines += ["    %s," % row for row in rows]
    lines += ["};", ""]
    open(EXPLAIN_HEADER, "w", encoding="utf-8").write("\n".join(lines))
    java = ["package com.baresudoku;", "", "final class ExplainTexts {"]
    java += ["    static final int %s;" % enum for enum in enums]
    java += ["    static final int KEYS = %d;" % (len(names) + 1),
             "    static final String[] CODES = {%s};" % ", ".join(java_literal(code) for code in blocks),
             "    static final String[] PACKS = {"]
    for code, block in blocks.items():
        text = "\n".join(block)
        if len(text.encode("utf-8")) > 60000:
            raise SystemExit("explain %s: Java sabiti fazla uzun" % code)
        java.append("        %s," % java_literal(text))
    java += ["    };", "}", ""]
    open(EXPLAIN_JAVA, "w", encoding="utf-8").write("\n".join(java))
    return len(blocks), len(raw), len(packed)


def check_plists(languages):
    wanted = [BUNDLE_CODES.get(code, code) for code in languages]
    for path in PLISTS:
        listed = plistlib.load(open(path, "rb")).get("CFBundleLocalizations", [])
        if listed != wanted:
            raise SystemExit("%s: CFBundleLocalizations dil listesiyle ayni degil (--plist ile yaz)" % os.path.basename(path))


def write_plists(languages):
    wanted = [BUNDLE_CODES.get(code, code) for code in languages]
    for path in PLISTS:
        data = plistlib.load(open(path, "rb"))
        data["CFBundleLocalizations"] = wanted
        plistlib.dump(data, open(path, "wb"), sort_keys=False)


def main():
    arguments = sys.argv[1:]
    source = SOURCE
    if "--texts" in arguments:
        source = arguments[arguments.index("--texts") + 1]
    keys, languages = load(source)
    if "--plist" in arguments:
        write_plists(languages)
    if "--no-plist-check" not in arguments:
        check_plists(languages)
    android_keys, android_languages = write_java(keys, languages)
    support_keys = write_support(keys, languages)
    raw, packed = write_header(keys, languages)
    explained = write_explain()
    if explained:
        print("Aciklama: %d dil, ham %d bayt, sikismis %d bayt" % explained)
    else:
        print("Aciklama: %s yok, atlandi" % EXPLAIN)
    print("Android: %d dil, %d metin (destek ekranı %d); iOS: %d metin, ham %d bayt, sikismis %d bayt" % (android_languages, android_keys, support_keys, len(keys), raw, packed))


main()
