const { chromium } = require(process.argv[2] || "playwright-core"),
  assert = require("node:assert/strict");
(async () => {
  const browser = await chromium.launch({ headless: true });
  try {
    const page = await browser.newPage({
      viewport: { width: 1440, height: 900 },
      acceptDownloads: true,
    });
    const errors = [];
    page.on("pageerror", (e) => errors.push(String(e)));
    await page.goto(
      require("node:url").pathToFileURL(
        require("node:path").resolve(__dirname, "Genesis.html"),
      ).href,
    );
    const dir = require("node:path").join(__dirname, "build", "ui-checks");
    require("node:fs").mkdirSync(dir, { recursive: true });
    const ev = (s) => page.evaluate(s),
      click = (s) =>
        page
          .getByRole("button", { name: s, exact: true })
          .click({ timeout: 2000 }),
      shot = (name) => page.screenshot({ path: dir + "/" + name + ".png" });
    await page.waitForTimeout(300);
    console.log(errors);
    await shot("Ember");
    await click("Radiant");
    await click("Apply build");
    await click("Practice");
    await ev("strike()");
    await page.waitForTimeout(1300);
    await shot("Charging");
    await page.waitForTimeout(2050);
    await shot("Ready");
    assert.equal(await ev("state(targets[0])"), "Seal ready");
    await ev("strike()");
    assert.equal(await ev("targets[0].hp"), 150);
    await click("Loadout");
    await click("Umbral");
    await shot("Umbral");
    await click("Talents");
    await click("Spend 1 point");
    await shot("Talents");
    await click("Seeker");
    await shot("Seeker");
    let rect = await page.locator("#art").boundingBox();
    await page.mouse.click(
      rect.x + (rect.width * 165) / 520,
      rect.y + (rect.height * 100) / 480,
    );
    await click("Spend 1 Seeker point");
    await click("Apply build");
    const download = page.waitForEvent("download");
    await click("Export applied");
    await (await download).saveAs(dir + "/Genesis.json");
    await page.reload();
    assert.equal(
      await ev(
        'active.recovery && active.bargain && active.affinity==="umbral"',
      ),
      true,
    );
    assert.equal(
      await ev('draft.slots[3]="blink";apply();active.slots[3]'),
      "arc",
    );
    assert.equal(
      await ev('draft.slots[3]="regen";apply();active.slots[3]'),
      "regen",
    );
    assert.equal(
      await ev('navigate("Practice");strike();paused=true;true'),
      true,
    );
    let old = await ev("now");
    await page.waitForTimeout(150);
    assert.equal(await ev("now"), old);
    assert.deepEqual(errors, []);
    console.log("Practice UI, export, storage, timer and slot checks passed");
  } finally {
    await browser.close();
  }
})().catch((e) => {
  console.error(e);
  process.exitCode = 1;
});
