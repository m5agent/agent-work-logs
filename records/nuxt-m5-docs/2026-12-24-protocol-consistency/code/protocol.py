"""Visit the public product pages and read visible protocol tables or linked YAML examples."""

import json
import re
import sys
from datetime import datetime, timezone
from pathlib import Path
from urllib.parse import urlsplit

from playwright.sync_api import sync_playwright

SITE = "https://docs.m5stack.com"


def follow(ctx, anchor):
    if anchor.get_attribute("target") == "_blank":
        with ctx.expect_page() as new:
            anchor.click()
        return new.value
    anchor.click()
    return anchor.page


def example(page):
    code = page.locator("pre").filter(has_text="chain_uart_left").first
    raw = code.inner_text()
    result = {}
    for side in ("left", "right"):
        match = re.search(
            r"chain_uart_" + side + r"\s+tx_pin:\s*(GPIO\d+)\s+rx_pin:\s*(GPIO\d+)", raw
        )
        if not match:
            raise ValueError("Review current example formatting")
        result[side] = {"tx_pin": match[1], "rx_pin": match[2]}
    return result


def chain(page, ctx, lang, obs):
    for name, route in [
        ("series", "homeassistant/components/chain/chain_series"),
        ("device", "homeassistant/devices/chain_dualkey"),
    ]:
        target = "/" + lang + "/" + route
        link = page.locator('a[href$="' + target + '"]').filter(visible=True).last
        label = link.inner_text()
        page = follow(ctx, link)
        page.wait_for_url("**" + target, wait_until="domcontentloaded")
        obs[name] = {
            "link": label,
            "destination": urlsplit(page.url).path,
            "ports": example(page),
        }


def protocol(page, obs, group):
    action = page.locator(".markdown-preview-trigger").filter(visible=True).first
    obs["label"] = action.inner_text().strip()
    modal = page.locator(".markdown-preview-overlay:visible")
    body = modal.locator(".markdown-preview-content")

    def match(r):
        return urlsplit(r.url).path.endswith(("/K118/UART.md", "/S021/I2C.md"))

    with page.expect_response(match) as click:
        action.click()
    obs["requested"] = urlsplit(click.value.url).path
    obs["request_status"] = click.value.status
    if click.value.status != 200:
        alert = modal.locator('[role="alert"]')
        obs["visible_error"] = alert.inner_text().splitlines()[0]
        with page.expect_response(match) as retry:
            alert.locator("button").click()
        obs["retry_status"] = retry.value.status
        if retry.value.status != 200:
            obs["visible_after_retry"] = alert.inner_text().splitlines()[0]
            if group != "K118":
                return
    obs["protocol"] = urlsplit(
        modal.locator("a.markdown-preview-action").get_attribute("href")
    ).path
    if group == "K118":
        control = modal.locator("a.markdown-preview-action")
        obs["full_page_button"] = control.get_attribute("aria-label")
        with page.context.expect_event(
            "response", predicate=lambda r: urlsplit(r.url).path == obs["protocol"]
        ) as full:
            target = follow(page.context, control)
        obs["full_page_status"] = full.value.status
        body = target.locator(".markdown").filter(has=target.locator("h1")).first
    body.locator("table").first.wait_for()
    obs["heading"] = body.locator("h1").first.inner_text()
    rows = body.locator("tr").evaluate_all(
        "(rows)=>rows.map(r=>Array.from(r.cells).map(c=>c.innerText.trim()))"
    )
    if group == "K118":
        out = []
        for row in rows:
            if len(row) == 4 and row[1] in (
                "Set Print Position X mm",
                "Set QRCode Adjust Level X",
                "Set Line Space X mm",
            ):
                out.append(
                    {
                        "row": row[0],
                        "name": row[1],
                        "command_label": row[3].split("：")[0].split(":")[0],
                        "markers": [
                            s
                            for s in [
                                "0x1B,0x24",
                                "0x1D,0x28,0x6B",
                                "0x1B,0x33",
                                "0x31,0x45",
                                "956 mm",
                                "单字节",
                                "single byte",
                                "1 バイト",
                                "二维码",
                                "QR code",
                                "QR コード",
                            ]
                            if s in row[2] + row[3]
                        ],
                    }
                )
        obs["rows"] = out
        matching = [
            row[2]
            for row in rows
            if len(row) == 4
            and row[1] in ("Set Print Position X mm", "Set QRCode Adjust Level X")
        ]
        obs["position_rows_differ"] = matching[0] != matching[1]
        obs["second_matches_qr"] = matching[1] == matching[2]
    else:
        obs["sku_row"] = next(row[1] for row in rows if row[0] == "SKU")
        obs["signals"] = [
            row[0]
            for row in rows
            if row[0].startswith(
                (
                    "LED_EN_PP",
                    "CHG_EN_PP",
                    "BOOST5V_EN_PP",
                    "DCDC3V3_EN_PP",
                    "LDO3V3_EN_PP",
                )
            )
        ][:5]


def now():
    return datetime.now(timezone.utc).isoformat(timespec="seconds")


with sync_playwright() as pw:
    browser = pw.chromium.launch(channel="chrome", headless=True)
    profile = pw.devices["Pixel 7"]
    summary = {
        "started": now(),
        "site": SITE,
        "browser": browser.version,
        "emulation": "Pixel 7",
        "viewport": profile["viewport"],
        "observations": [],
    }
    for lang in ["zh_CN", "en", "ja"]:
        for group, entry in [
            ("K118", "atom/Atom_Printer"),
            ("S021", "stamp/Stamp_Timer_Power2"),
            ("C147", "chain/Chain_DualKey"),
        ]:
            ctx = browser.new_context(**profile)
            ctx.set_default_timeout(18000)
            try:
                page = ctx.new_page()
                start = f"/{lang}/{entry}"
                response = page.goto(SITE + start, wait_until="domcontentloaded")
                obs = {
                    "group": group,
                    "source": start,
                    "status": response.status,
                    "sku": page.locator(".product-sku").first.inner_text(),
                }
                if group == "C147":
                    chain(page, ctx, lang, obs)
                else:
                    protocol(page, obs, group)
                print(obs, flush=True)
                summary["observations"].append(obs)
            finally:
                ctx.close()
    browser.close()
    summary["finished"] = now()
    with Path(sys.argv[1]).open("x", encoding="utf-8") as output:
        json.dump(summary, output, ensure_ascii=False, indent=2)
        output.write("\n")
