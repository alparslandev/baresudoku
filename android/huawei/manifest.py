import sys
import xml.etree.ElementTree as ET
from xml.sax.saxutils import quoteattr

ANDROID = "http://schemas.android.com/apk/res/android"
TOOLS = "http://schemas.android.com/tools"
NAME = "{%s}name" % ANDROID
MIN_SDK = "{%s}minSdkVersion" % ANDROID


def tidy(element, package):
    for key in list(element.attrib):
        if key.startswith("{%s}" % TOOLS):
            del element.attrib[key]
        else:
            element.attrib[key] = element.attrib[key].replace("${applicationId}", package)
    if element.text is not None and not element.text.strip():
        element.text = None
    element.tail = None
    for child in element:
        tidy(child, package)
    return element


def flat(element):
    return ET.tostring(element, encoding="unicode").replace(' xmlns:android="%s"' % ANDROID, "").strip()


def attribute(key):
    return key.replace("{%s}" % ANDROID, "android:")


def meta(name, value):
    return "<meta-data android:name=%s android:value=%s />" % (quoteattr(name), quoteattr(value))


def main():
    app_path, out_path, app_id, iap_key = sys.argv[1:5]
    libraries = sys.argv[5:]
    ET.register_namespace("android", ANDROID)
    source = open(app_path, encoding="utf-8").read()
    app = ET.parse(app_path).getroot()
    package = app.get("package")
    application = app.find("application")
    min_sdk = int(app.find("uses-sdk").get(MIN_SDK))
    library_min_sdk = min_sdk
    present = {flat(tidy(element, package)) for element in app if element.tag != "application"}
    named = {child.get(NAME): flat(tidy(child, package)) for child in application}
    top, queries, added, children = [], [], {}, []
    for path in libraries:
        root = tidy(ET.parse(path).getroot(), package)
        for element in root:
            if element.tag == "uses-sdk":
                library_min_sdk = max(library_min_sdk, int(element.get(MIN_SDK, "1")))
            elif element.tag == "application":
                for key, value in element.attrib.items():
                    current = application.get(key, added.get(key))
                    if current is not None and current != value:
                        raise SystemExit("%s: %s=%s, uygulamada %s" % (path, attribute(key), value, current))
                    if application.get(key) is None:
                        added[key] = value
                for child in element:
                    text = flat(child)
                    name = child.get(NAME)
                    if name in named:
                        if named[name] != text:
                            raise SystemExit("%s: %s iki farkli tanim" % (path, name))
                        continue
                    named[name] = text
                    children.append(text)
            elif element.tag == "queries":
                for child in element:
                    text = flat(child)
                    if text not in queries:
                        queries.append(text)
            else:
                text = flat(element)
                if text not in present and text not in top:
                    top.append(text)
    if app_id:
        children.append(meta("com.huawei.hms.client.appid", "appid=" + app_id))
    if iap_key:
        children.append(meta("com.baresudoku.iapkey", iap_key))
    source = source.replace('android:minSdkVersion="%d"' % min_sdk, 'android:minSdkVersion="%d"' % library_min_sdk, 1)
    head = "".join("    %s\n" % text for text in top)
    if queries:
        head += "    <queries>\n" + "".join("        %s\n" % text for text in queries) + "    </queries>\n"
    start = source.index("    <application")
    source = source[:start] + head + source[start:]
    opening = source.index("<application") + len("<application")
    source = source[:opening] + "".join("\n        %s=%s" % (attribute(key), quoteattr(value)) for key, value in added.items()) + source[opening:]
    closing = source.index("    </application>")
    source = source[:closing] + "".join("        %s\n" % text for text in children) + source[closing:]
    open(out_path, "w", encoding="utf-8").write(source)


main()
