"use strict";
const labels = {
  title:["تشخيص النظام","System diagnostics"],
  note:["قراءة فقط · لم يُتحقق من حالة الخرج الفعلي","Read only · Physical output has not been verified"],
  volts:["الجهد","Voltage"], amps:["التيار","Current"], watts:["القدرة","Power"],
  source:["مصدر البيانات","Source"],network:["اتصال الجهاز","Device network"],
  policy:["حالة النظام","System state"],physical:["الخرج الفعلي","Physical output"],
  readback:["غير معروف","Unknown"],lang:["English","العربية"]
};
const states = {
  station:["شبكة المنزل","Home Wi-Fi"], private_ap:["شبكة الجهاز الخاصة","Private Wi-Fi"],
  offline:["غير متصل","Offline"], unavailable:["البيانات غير متاحة","Data unavailable"],
  simulated:["محاكاة فقط","Simulation only"], locked:["التحكم مقفل","Control locked"],
  firmware:["برنامج تطوير","Development firmware"], tripped:["عطل محاكى","Simulated trip"],
  stale:["قراءات قديمة","Stale readings"], on:["تشغيل محاكى","Simulated ON"],
  off:["إطفاء محاكى","Simulated OFF"], missing:["—","—"]
};
const byId = id => document.getElementById(id);
let language = 0;
let view = {};
function render() {
  document.documentElement.lang = language ? "en" : "ar";
  document.documentElement.dir = language ? "ltr" : "rtl";
  for (const [id, text] of Object.entries(labels)) byId(id).textContent = text[language];
  byId("badge").textContent = states[view.badge || "unavailable"][language];
  for (const id of ["origin","link","state"]) {
    byId(id).textContent = states[view[id] || "missing"][language];
  }
  for (const id of ["v","a","w"]) byId(id).textContent = view[id] ?? "—";
}
function decode(data) {
  if (data.schema !== 1) return {};
  if (data.source === "development" && data.simulation_only === false &&
      ["offline","station","private_ap"].includes(data.network) && data.control_locked === true &&
      data.physical_output === null && data.telemetry === null) {
    return {badge:"locked", origin:"firmware", link:data.network, state:"locked"};
  }
  if (data.source !== "simulator" || data.simulation_only !== true ||
      data.physical_output !== null) return {};
  const t = data.telemetry;
  if (t.fault === "stale_data") return {origin:"simulated",badge:"stale"};
  if (t.output === "TRIPPED") return {origin:"simulated",badge:"simulated",state:"tripped"};
  if (!["ON","OFF"].includes(t.output) || t.fault !== "none" ||
      ![t.voltage_v,t.current_a,t.power_w].every(x=>Number.isFinite(x) && x>=0 && x<=9999)) return {};
  return {badge:"simulated",origin:"simulated",state:t.output.toLowerCase(),
    v:t.voltage_v.toFixed(2),a:t.current_a.toFixed(3),w:t.power_w.toFixed(2)};
}
async function refresh() {
  const abort = new AbortController();
  const timeout = setTimeout(()=>abort.abort(), 2500);
  try {
    const r = await fetch("/api/v1/diagnostics", {cache:"no-store",redirect:"error",signal:abort.signal});
    view = r.ok ? decode(await r.json()) : {};
  } catch { view = {}; }
  finally { clearTimeout(timeout); render(); setTimeout(refresh,1000); }
}
byId("lang").onclick = () => { language = 1-language; render(); };
render();
refresh();
