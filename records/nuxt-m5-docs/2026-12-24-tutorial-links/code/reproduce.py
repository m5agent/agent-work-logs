"""Capture public documentation routes in mobile Chrome. Outputs summaries, no originals."""

import json
import sys
from datetime import datetime, timezone
from hashlib import sha256
from io import BytesIO
from pathlib import Path
from urllib.parse import urlsplit

from playwright.sync_api import sync_playwright
from pypdf import PdfReader

SITE = "https://docs.m5stack.com"
CDN = "https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/"
LANGUAGES = ("zh_CN", "en", "ja")


def now():
    return datetime.now(timezone.utc).isoformat(timespec="seconds")


def follow(context, anchor):
    href = anchor.get_attribute("href")
    if not href.startswith("/") or href.startswith("//"):
        raise ValueError("Expected a documentation route")
    if anchor.get_attribute("target") == "_blank":
        with context.expect_page() as popup:
            anchor.click()
        return popup.value
    anchor.click()
    return anchor.page


def route(page):
    url = urlsplit(page.url)
    if url.netloc != "docs.m5stack.com":
        raise ValueError("Unexpected navigation")
    return url.path


def read_pdf(context, page, out):
    a = page.locator('a[href$=".pdf"]').filter(has_text="ESP32-C5", visible=True).last
    out["label"] = a.inner_text()
    href = a.get_attribute("href")
    if not href.startswith(CDN) or not href.endswith(".pdf") or "?" in href:
        raise ValueError("Check the current PDF host and path")
    with context.expect_event("response", predicate=lambda r: r.url == href) as event:
        a.click()
    response = event.value
    out["clicked"] = href
    out["click_status"] = response.status
    out["mime"] = response.headers.get("content-type")
    # The PDF viewer may consume the response body. Read the exact URL separately.
    downloaded = context.request.get(response.url, max_redirects=0)
    out["get_status"] = downloaded.status
    data = downloaded.body()
    if not data.startswith(b"%PDF"):
        raise ValueError("Expected a PDF")
    out["sha256"] = sha256(data).hexdigest()
    out["bytes"] = len(data)
    reader = PdfReader(BytesIO(data))
    out["pages"] = len(reader.pages)
    cover = reader.pages[0].extract_text()
    out["page1_markers"] = [
        s
        for s in ("ESP32-D0WD-V3", "4.9", "ESP32-C5", "ESP32-C5HR8", "1.3")
        if s in cover
    ]


def read_guide(context, page, out, target):
    anchor = page.locator('a[href$="' + target + '"]').filter(visible=True).last
    out["link"] = anchor.inner_text()
    page = follow(context, anchor)
    page.wait_for_url("**" + target, wait_until="domcontentloaded")
    out["guide"] = route(page)
    article = page.locator(".guide.markdown")
    is_pins = target.endswith("pins_change")
    article.locator("table" if is_pins else "pre").first.wait_for()
    out["h1"] = article.locator("h1").inner_text()
    if is_pins:
        text = article.inner_text()
        out["labels"] = [
            s
            for s in (
                "LoRa868 v1.2",
                "NSS",
                "BUSY",
                "RST",
                "IRQ",
                "four functional pins",
                "三个功能引脚",
                "TXD",
                "RXD",
                "PPS",
            )
            if s in text
        ]
        out["table_header"] = article.locator("table tr").first.inner_text().split()
        return
    code = " ".join(article.locator("pre").all_inner_texts())
    out["code_markers"] = [
        s
        for s in (
            "face.FINGER",
            "faces_finger.addUser",
            "faces_finger.removeUser",
            "faces_finger.removeAllUser",
            "face.JOYSTICK",
            "faces_joystick.X",
            "faces_joystick.Y",
            "faces_joystick.Press",
            "hat.ROVERC",
            "SetSpeed",
            "hat.get(hat.DAC)",
            "hat.get(hat.DAC2)",
            "hat.SERVOS",
            "unit.BPS_QMP",
            "bpsv11_0.pressure",
            "bpsv11_0.temperature",
            "humidity",
            "module.GPSV2",
        )
        if s in code
    ]
    if target.endswith("face_joystick"):
        out["image_references"] = {
            folder: article.locator('img[src*="/modules/' + folder + '/"]').count()
            for folder in ("face_finger", "face_joystick")
        }
        return
    if target.endswith("bps_v1.1"):
        out["mentions_humidity"] = "湿度" in article.inner_text()
        out["humidity_in_code"] = "humidity" in code.lower()
    links = article.locator("h1 a")
    out["heading_links"] = links.count()
    if links.count():
        dest = follow(context, links.first)
        dest.wait_for_url(lambda url: target not in url, wait_until="domcontentloaded")
        dest.locator("h1").first.wait_for()
        out["heading_destination"] = route(dest)
        out["destination_h1"] = dest.locator("h1").first.inner_text().splitlines()[0]
        if target.endswith("8servo_v1.1"):
            out["destination_sku"] = dest.locator(".product-sku").first.inner_text()
    if target.endswith("gps_v2"):
        control = context.new_page()
        control.goto(
            SITE + "/zh_CN/module/Module_GPS_v2.0", wait_until="domcontentloaded"
        )
        out["control_sku"] = control.locator(".product-sku").first.inner_text()
        out["control_route"] = route(control)


def cases():
    for lang in LANGUAGES:
        yield (
            "joystick",
            lang,
            "faces/Faces_Joystick",
            "uiflow/blockly/module/face_joystick",
        )
        yield "gps", lang, "guide/overview", "guide/module_gps_v2/pins_change"
        yield "powerc", lang, "hat/Hat_PowerC", "uiflow/blockly/hat/roverc"
        yield "toughc5", lang, "core/ToughC5", None
    yield "toughc5", "zh_CN", "core/Stamp-C5", None
    yield "gps", "zh_CN", "uiflow/blockly/module/gps", "uiflow/blockly/module/gps_v2"
    yield "bps", "zh_CN", "unit/Unit_Mini_BPS_v1.1", "uiflow/blockly/unit/bps_v1.1"
    for product, guide in (
        ("Hat_DAC", "dac"),
        ("Hat_DAC2", "dac2"),
        ("Hat_8Servos_v1.1", "8servo_v1.1"),
    ):
        yield "ja-hat", "ja", "hat/" + product, "uiflow/blockly/hat/" + guide


def main(output):
    with sync_playwright() as pw:
        browser = pw.chromium.launch(channel="chrome", headless=True)
        profile = pw.devices["Pixel 7"]
        report = {
            "started": now(),
            "site": SITE,
            "chrome": browser.version,
            "emulation": "Pixel 7",
            "viewport": profile["viewport"],
            "observations": [],
        }
        for group, locale, source, target in cases():
            context = browser.new_context(**profile)
            context.set_default_timeout(20000)
            try:
                page = context.new_page()
                start = f"/{locale}/{source}"
                print(start, flush=True)
                response = page.goto(SITE + start, wait_until="domcontentloaded")
                out = {"group": group, "source": route(page), "status": response.status}
                if source.endswith("Hat_8Servos_v1.1"):
                    out["source_sku"] = page.locator(".product-sku").first.inner_text()
                if target is None:
                    read_pdf(context, page, out)
                else:
                    read_guide(context, page, out, f"/{locale}/{target}")
                report["observations"].append(out)
            finally:
                context.close()
        browser.close()
        report["finished"] = now()
        with Path(output).open("x", encoding="utf-8") as stream:
            json.dump(report, stream, ensure_ascii=False, indent=2)
            stream.write("\n")


if __name__ == "__main__":
    main(sys.argv[1])
