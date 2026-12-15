const { execFileSync } = require("node:child_process");
const assert = require("node:assert/strict");
const { chromium } = require("playwright");

async function main() {
  const browser = await chromium.launch({ headless: true });
  const context = await browser.newContext({
    viewport: { width: 1365, height: 900 },
    acceptDownloads: true,
  });
  const page = await context.newPage();
  const pageErrors = [];
  page.on("pageerror", error => pageErrors.push(String(error)));

  try {
    await page.goto("http://127.0.0.1:8765/", { waitUntil: "networkidle" });
    await page.getByText("Simulator online").waitFor({ timeout: 5000 });
    assert.equal(await page.title(), "SmartBenchPSU Simulator");
    await page.evaluate(async () => {
      const response = await fetch("/api/v1/load", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ resistance_ohm: 10 }),
      });
      if (!response.ok) throw new Error("simulator load setup failed");
    });

    await page.locator("#voltageInput").fill("5");
    await page.locator("#currentInput").fill("1");
    await page.getByRole("button", { name: "Apply setpoints" }).click();
    await page.getByRole("button", { name: "Enable output" }).click();
    await page.locator("#outputState").getByText("ON").waitFor({ timeout: 3000 });
    await page.waitForFunction(() => document.querySelector("#voltageValue").textContent === "5.00");
    assert.equal(await page.locator("#currentValue").textContent(), "0.500");
    assert.equal(await page.locator("#modeValue").textContent(), "CV");

    await page.locator("#timerStatus").getByText("remaining").waitFor({ timeout: 3000 });
    await page.locator("#packType").selectOption("LiFePO4");
    await page.locator("#packSeries").fill("4");
    await page.locator("#packAh").fill("12");
    await page.locator("#packBms").selectOption("absent");
    await page.locator("#savePack").click();
    await page.locator("#recordPack").click();
    await page.locator("#batteryState").getByText("Recording").waitFor({timeout:4000});
    await page.reload({ waitUntil: "domcontentloaded" });
    await page.locator("#batteryState").getByText("Recording").waitFor({timeout:4000});
    assert.match(await page.locator("#packLive").textContent(), /LiFePO4/);
    assert.equal(await page.locator("#savedPacks button").count(), 1);
    await page.locator("#timerStatus").getByText("remaining").waitFor({ timeout: 3000 });
    await page.locator("#outputState").getByText("ON").waitFor({ timeout: 3000 });

    const [download] = await Promise.all([
      page.waitForEvent("download"),
      page.getByRole("button", { name: "Export CSV" }).click(),
    ]);
    assert.equal(download.suggestedFilename(), "smartbenchpsu-simulator.csv");
    await page.getByRole("button", { name: "Output OFF" }).click();
    await page.locator("#outputState").getByText("OFF").waitFor({ timeout: 3000 });
    await page.waitForFunction(()=>document.querySelector("#packHistory").textContent.includes("Output off"));

    await page.locator("#step1S").fill("1");
    await page.locator("#step2S").fill("1");
    await page.locator("#planName").fill("اختبار");
    await page.locator("#timerInput").fill("21");
    await page.getByRole("button",{name:"Save sequence"}).click();
    await page.locator("#step1S").fill("7");
    await page.locator("#timerInput").fill("5");
    await page.getByRole("button",{name:"Load values"}).click();
    assert.equal(await page.locator("#step1S").inputValue(),"1");
    assert.equal(await page.locator("#timerInput").inputValue(),"21");
    assert.equal(await page.locator("#outputState").textContent(),"OFF");
    await page.getByRole("button", { name: "Start sequence" }).click();
    await page.locator("#sequenceState").getByText("RUNNING").waitFor({ timeout: 3000 });
    await page.locator("#sequenceState").getByText("COMPLETE").waitFor({ timeout: 5000 });
    await page.locator("#outputState").getByText("OFF").waitFor({ timeout: 3000 });

    assert.match(await page.locator("#sequenceProgress").textContent(), /^2 \/ 2/);
    await page.getByRole("button", { name: "عربي" }).click();
    assert.equal(await page.locator("html").getAttribute("lang"), "ar");
    assert.equal(await page.locator("html").getAttribute("dir"), "rtl");
    assert.equal(await page.locator("h1").textContent(), "مزود المختبر");
    await page.getByRole("button", { name: "English" }).click();
    assert.equal(await page.locator("html").getAttribute("dir"), "ltr");

    await page.getByRole("button", { name: "Toggle theme" }).click();
    assert.equal(await page.locator("html").evaluate(el => el.classList.contains("light")), true);
    await page.setViewportSize({ width: 390, height: 844 });
    const mobileWidth = await page.evaluate(() => ({
      viewport: document.documentElement.clientWidth,
      page: document.documentElement.scrollWidth,
    }));
    assert.ok(mobileWidth.page <= mobileWidth.viewport, `mobile horizontal overflow: ${JSON.stringify(mobileWidth)}`);
    await page.setViewportSize({ width: 1365, height: 900 });
    const desktopWidth = await page.evaluate(() => ({
      viewport: document.documentElement.clientWidth,
      page: document.documentElement.scrollWidth,
    }));
    assert.ok(desktopWidth.page <= desktopWidth.viewport, `desktop horizontal overflow: ${JSON.stringify(desktopWidth)}`);

    const diagnostics = await browser.newPage({viewport: {width: 375, height: 800}});
    diagnostics.on("pageerror", error => pageErrors.push(String(error)));
    const methods = [];
    diagnostics.on("request", r => methods.push(r.method()));
    await diagnostics.goto("http://127.0.0.1:8765/diagnostics");
    await diagnostics.getByText("محاكاة فقط", {exact:true}).first().waitFor({timeout:5000});
    assert.equal(await diagnostics.locator("#readback").textContent(), "غير معروف");
    assert.equal(await diagnostics.locator("#v").textContent(), "0.00");
    assert.ok(await diagnostics.evaluate(() => document.documentElement.scrollWidth <= innerWidth));
    await diagnostics.getByRole("button", {name:"English"}).click();
    assert.equal(await diagnostics.locator("html").getAttribute("dir"), "ltr");
    const fixture = JSON.parse(execFileSync("bash", ["firmware/scripts/test_diagnostics.sh"], {encoding:"utf8"}));
    await diagnostics.route("**/api/v1/preflight", route=>route.fulfill({json:{
      schema:1,network:"station",source:"development",control_locked:true,physical_output:null,
      ota_install:false,mqtt:"publishing"
    }}));
    let reply = fixture;
    await diagnostics.route("**/api/v1/diagnostics", route => route.fulfill({json:reply}));
    await diagnostics.locator("#state").getByText("Control locked").waitFor({timeout:5000});
    assert.equal(await diagnostics.locator("#v").textContent(), "—");
    assert.equal(await diagnostics.locator("#readback").textContent(), "Unknown");
    for (const [network, label] of [["station","Home Wi-Fi"],["private_ap","Private Wi-Fi"]]) {
      reply = {...fixture, network, boot_image:"pending", settings:"rejected", station_restarts:2, fallback_remaining_s:599, uptime_s:3661, free_heap_bytes:131072, min_heap_bytes:65536};
      await diagnostics.locator("#link").getByText(label).waitFor({timeout:5000});
      assert.equal(await diagnostics.locator("#mqtt").textContent(), network==="station" ? "Publish acknowledged" : "—");
      assert.equal(await diagnostics.locator("#fallbackRow").isVisible(), network === "private_ap");
      assert.equal(await diagnostics.locator("#fallback").textContent(), network === "private_ap" ? "09:59" : "—");
      assert.equal(await diagnostics.locator("#image").textContent(), "Pending verification");
      assert.equal(await diagnostics.locator("#settings").textContent(), "Rejected, using defaults");
      assert.equal(await diagnostics.locator("#restarts").textContent(), "2");
      assert.equal(await diagnostics.locator("#uptime").textContent(), "01:01:01");
      assert.equal(await diagnostics.locator("#heap").textContent(), "128.0 KiB");
      assert.equal(await diagnostics.locator("#minimum").textContent(), "64.0 KiB");
      assert.equal(await diagnostics.locator("#readback").textContent(), "Unknown");
      assert.equal(await diagnostics.locator("#v").textContent(), "—");
    }
    reply = {...fixture, network:"station", boot_image:"__proto__", settings:"on", uptime_s:-2, free_heap_bytes:1, min_heap_bytes:8};
    await diagnostics.locator("#link").getByText("Home Wi-Fi").waitFor({timeout:5000});
    assert.equal(await diagnostics.locator("#restartRow").isVisible(), false);
    for (const id of ["image","settings","restarts","fallback","uptime","heap","minimum"])
      assert.equal(await diagnostics.locator("#"+id).textContent(), "—");
    reply = {...fixture, physical_output:false};
    await diagnostics.getByText("Data unavailable").waitFor({timeout:5000});
    assert.equal(await diagnostics.locator("#readback").textContent(), "Unknown");
    reply = {schema:1,source:"simulator",simulation_only:true,physical_output:null,
             telemetry:{fault:"stale_data", voltage_v:12}};
    await diagnostics.getByText("Stale readings").waitFor({timeout:5000});
    assert.equal(await diagnostics.locator("#v").textContent(), "—");
    await diagnostics.context().setOffline(true);
    await diagnostics.unroute("**/api/v1/diagnostics");
    await diagnostics.getByText("Data unavailable").waitFor({timeout:5000});
    assert.ok(methods.length > 0 && methods.every(method => method === "GET"));
    await diagnostics.close();
    await page.evaluate(() => navigator.serviceWorker.ready);
    await context.setOffline(true);
    await page.reload({ waitUntil: "domcontentloaded" });
    await page.getByText("Simulator offline").waitFor({ timeout: 5000 });
    assert.equal(await page.title(), "SmartBenchPSU Simulator");
    assert.equal(await page.locator("#outputState").textContent(), "—");
    assert.equal(await page.locator("#voltageValue").textContent(), "—");
    assert.deepEqual(pageErrors, []);
    console.log("Browser E2E PASS: desktop/mobile, CV controls, sequence auto-off, CSV, Arabic RTL, theme, and offline shell");
  } finally {
    await browser.close();
  }
}

main().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
