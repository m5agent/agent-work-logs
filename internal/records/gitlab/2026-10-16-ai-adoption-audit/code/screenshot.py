from pathlib import Path
from playwright.sync_api import sync_playwright
root=Path('/Users/m5agent/Documents/Codex/2026-10-16/x')
html=root/'work/audit/overview.html'
out=root/'outputs/ai-adoption-overview.png'
with sync_playwright() as p:
    browser=p.chromium.launch(headless=True)
    page=browser.new_page(viewport={'width':1600,'height':1000}, device_scale_factor=1.5)
    page.goto(html.as_uri(), wait_until='load')
    page.wait_for_timeout(800)
    h=page.evaluate('document.documentElement.scrollHeight')
    w=page.evaluate('document.documentElement.scrollWidth')
    print('page',w,h)
    page.screenshot(path=str(out), full_page=True, type='png')
    print('saved',out,out.stat().st_size)
    browser.close()
