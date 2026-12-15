"use strict";
const labels = {
  mqttTitle:["إعدادات MQTT","MQTT settings"],
  mqttHint:["كلمة السر مخفية. الاتصال بهذه الصفحة عبر HTTP داخل الشبكة.","Password is hidden. This page uses HTTP on the local network."],
  brokerLabel:["عنوان السيرفر","Broker address"],portLabel:["المنفذ","Port"],
  clockLabel:["سيرفر الساعة","Time server"],idLabel:["معرّف الجهاز","Device ID"],
  userLabel:["اسم حساب MQTT","MQTT username"],passLabel:["كلمة السر","Password"],
  caLabel:["شهادة CA (ملف PEM عند الحاجة)","CA certificate (PEM if needed)"],
  saveMqtt:["حفظ وربط","Save and connect"],
  imageLabel:["نسخة الإقلاع","Boot image"], settingsLabel:["إعدادات الجهاز","Device settings"],
  restartLabel:["مرات إعادة تشغيل اتصال الجهاز بالراوتر","Station mode restarts"],
  fallbackLabel:["الوقت المتبقي للشبكة المؤقتة","Temporary Wi-Fi remaining"],
  uptimeLabel:["مدة التشغيل","Uptime"], heapLabel:["الذاكرة المتاحة","Free heap"],
  minimumLabel:["أدنى ذاكرة متاحة","Minimum free heap"],
  title:["تشخيص النظام","System diagnostics"],
  note:["قراءة فقط · لم يُتحقق من حالة الخرج الفعلي","Read only · Physical output has not been verified"],
  volts:["الجهد","Voltage"], amps:["التيار","Current"], watts:["القدرة","Power"],
  source:["مصدر البيانات","Source"],network:["اتصال الجهاز","Device network"],
  policy:["حالة النظام","System state"],physical:["الخرج الفعلي","Physical output"],
  readback:["غير معروف","Unknown"],lang:["English","العربية"]
};
const states = {
  waiting_clock:["بانتظار ضبط الساعة","Waiting for clock"],
  profile_missing_or_invalid:["ملف MQTT مفقود أو غير صالح","Missing or invalid MQTT profile"],
  disabled:["غير مفعّل","Disabled"], connecting:["جارٍ الاتصال","Connecting"],
  publishing:["تم تأكيد النشر","Publish acknowledged"], retry:["بانتظار إعادة المحاولة","Waiting to retry"],
  factory:["قسم المصنع","Factory partition"], valid:["مؤكدة","Confirmed"],
  pending:["بانتظار التحقق","Pending verification"], unknown:["غير معروفة","Unknown"],
  default:["افتراضية","Defaults"], loaded:["تم تحميلها","Loaded"],
  rejected:["مرفوضة، استُخدمت القيم الافتراضية","Rejected, using defaults"],
  storage_error:["تعذرت القراءة","Storage read failed"],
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
  for (const id of ["image","settings","mqtt"]) {
    byId(id+"Row").hidden = !view[id];
    byId(id).textContent = states[view[id] || "missing"][language];
  }
  byId("fallbackRow").hidden = !view.fallback;
  byId("restartRow").hidden = view.restarts === undefined;
  for (const id of ["restarts","fallback","v","a","w","uptime","heap","minimum"]) byId(id).textContent = view[id] ?? "—";
}
function decode(data) {
  if (data.schema !== 1) return {};
  if (data.source === "development" && data.simulation_only === false &&
      ["offline","station","private_ap"].includes(data.network) && data.control_locked === true &&
      data.physical_output === null && data.telemetry === null) {
    const result = {badge:"locked", origin:"firmware", link:data.network, state:"locked"};
    const bytes = n => Number.isSafeInteger(n) && n>=0 && n<=0xffffffff;
    if (data.network !== "offline") {
      if (["factory","valid","pending","unknown"].includes(data.boot_image)) result.image = data.boot_image;
      if (["default","loaded","rejected","storage_error","unknown"].includes(data.settings)) result.settings = data.settings;
      if (bytes(data.station_restarts)) result.restarts = String(data.station_restarts);
      const left = data.fallback_remaining_s;
      const pad = n => String(n).padStart(2,"0");
      if (data.network === "private_ap" && Number.isInteger(left) && left > 0 && left <= 600)
        result.fallback = [Math.floor(left/60), left%60].map(pad).join(":");
      const seconds = data.uptime_s;
      if (Number.isSafeInteger(seconds) && seconds >= 0) {
        result.uptime = [Math.floor(seconds/3600), Math.floor(seconds/60)%60, seconds%60].map(pad).join(":");
      }
      if (bytes(data.free_heap_bytes) && bytes(data.min_heap_bytes) &&
          data.min_heap_bytes <= data.free_heap_bytes) {
        result.heap = (data.free_heap_bytes/1024).toFixed(1)+" KiB";
        result.minimum = (data.min_heap_bytes/1024).toFixed(1)+" KiB";
      }
    }
    return result;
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
    const next = r.ok ? decode(await r.json()) : {};
    if (next.origin === "firmware" && next.link === "station") {
      try {
        const check = await fetch("/api/v1/preflight", {cache:"no-store",redirect:"error",signal:abort.signal});
        const info = check.ok ? await check.json() : {};
        if (info.schema===1 && info.network==="station" && info.source==="development" &&
            info.control_locked===true && info.physical_output===null && info.ota_install===false &&
            ["disabled","offline","waiting_clock","connecting","publishing","retry","profile_missing_or_invalid"].includes(info.mqtt))
          next.mqtt = info.mqtt;
      } catch { /* Older firmware can omit the optional report. */ }
    }
    view = next;
  } catch { view = {}; }
  finally { clearTimeout(timeout); render(); setTimeout(refresh,1000); }
}
byId("lang").onclick = () => { language = 1-language; render(); };
render();
refresh();

const mqttForm=byId("mqttForm");
fetch("/api/v1/mqtt-settings",{cache:"no-store",redirect:"error"})
  .then(r=>r.ok ? r.json() : null)
  .then(data=>{
    if (!data || typeof data.configured!=="boolean") return;
    if (data.configured) for (const key of ["host","port","clock","id","user"])
      if (data[key] !== undefined) mqttForm.elements[key].value=data[key];
    byId("mqttSettings").hidden=false;
  })
  .catch(()=>{});
mqttForm.onsubmit=async event=>{
  event.preventDefault();
  const result=byId("saveResult"), button=byId("saveMqtt");
  const f=new FormData(mqttForm);
  button.disabled=true;
  result.textContent=language ? "Saving…" : "جارٍ الحفظ…";
  try {
    const file=f.get("ca");
    if (file.size>3072) throw new Error("size");
    const payload={host:f.get("host"),port:Number(f.get("port")),clock:f.get("clock"),
      id:f.get("id"),user:f.get("user"),password:f.get("password"),
      ca:file.size ? await file.text() : ""};
    const r=await fetch("/api/v1/mqtt-settings",{method:"POST",redirect:"error",
      headers:{"Content-Type":"application/json"},body:JSON.stringify(payload)});
    if (!r.ok || !(await r.json()).saved) throw new Error("save");
    mqttForm.elements.password.value="";
    mqttForm.elements.ca.value="";
    result.textContent=language ? "Saved. Connecting…" : "انحفظت الإعدادات، جارٍ الربط…";
  } catch {
    result.textContent=language ? "Could not save. Check fields and CA certificate." : "ما انحفظت. راجع الحقول وشهادة CA.";
  } finally { button.disabled=false; }
};
