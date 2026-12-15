const words={
  en:{simOnly:"SIMULATION ONLY",workspace:"LOCAL WORKSPACE",title:"Bench supply",subtitle:"Software simulator · no hardware connected",connecting:"Connecting to simulator…",outputVoltage:"OUTPUT VOLTAGE",outputCurrent:"OUTPUT CURRENT",outputPower:"OUTPUT POWER",setpoint:"Set",mode:"Mode",control:"CONTROL",outputControl:"Output control",voltageLimit:"Voltage · V",currentLimit:"Current · A",apply:"Apply setpoints",presets:"PRESETS",save:"Save",enableOutput:"Enable output",disableOutput:"Output OFF",autoOff:"Auto-off timer",minutes:"min",monitoring:"MONITORING",liveOutput:"Live output",voltage:"Voltage",recentSamples:"Recent samples",energy:"SESSION ENERGY",charge:"SESSION CHARGE",energyNote:"Sampled estimate; resets when page closes.",exportCsv:"Export CSV",diagnostics:"DIAGNOSTICS",sessionStatus:"Session status",simBadge:"SIMULATED",temperature:"Temperature",simulatedValue:"simulated value",fault:"Fault",sample:"Sample",sessionLog:"Session log",footer:"Local simulator interface. It cannot operate a physical supply.",localOnly:"No cloud connection",savePreset:"Save preset",presetName:"Preset name",cancel:"Cancel",connected:"Simulator online",offline:"Simulator offline",eventCount:"events",none:"None",updated:"Setpoints updated",turnedOn:"Simulated output enabled",turnedOff:"Simulated output disabled",faultEvent:"Simulated fault",connectionLost:"Connection lost",timerRunning:"remaining",badName:"Enter a preset name",restorePreset:"Use this preset?",chartLabel:"Simulated voltage, recent samples",automation:"AUTOMATION",sequenceTitle:"Two-step sequence",sequenceNote:"Simulator only · output turns OFF when the sequence completes, stops, or faults.",stepOne:"Step 1 · V / A / seconds",stepTwo:"Step 2 · V / A / seconds",startSequence:"Start sequence",pauseSequence:"Pause",resumeSequence:"Resume",stopSequence:"Stop sequence"},
  ar:{simOnly:"محاكاة فقط",workspace:"مساحة محلية",title:"مزود المختبر",subtitle:"محاكي برمجي · لا يوجد جهاز متصل",connecting:"جارٍ الاتصال بالمحاكي…",outputVoltage:"فولتية الخرج",outputCurrent:"تيار الخرج",outputPower:"قدرة الخرج",setpoint:"المطلوب",mode:"النمط",control:"التحكم",outputControl:"التحكم بالخرج",voltageLimit:"الفولتية · V",currentLimit:"التيار · A",apply:"تطبيق القيم",presets:"إعدادات محفوظة",save:"حفظ",enableOutput:"تشغيل الخرج",disableOutput:"إطفاء الخرج",autoOff:"إطفاء تلقائي",minutes:"دقيقة",monitoring:"المراقبة",liveOutput:"الخرج المباشر",voltage:"الفولتية",recentSamples:"آخر القراءات",energy:"طاقة الجلسة",charge:"شحنة الجلسة",energyNote:"تقدير من القراءات؛ يصفّر عند إغلاق الصفحة.",exportCsv:"تصدير CSV",diagnostics:"التشخيص",sessionStatus:"حالة الجلسة",simBadge:"محاكاة",temperature:"الحرارة",simulatedValue:"قيمة محاكاة",fault:"العطل",sample:"العينة",sessionLog:"سجل الجلسة",footer:"واجهة محاكي محلية. لا تتحكم بمزود حقيقي.",localOnly:"بدون اتصال سحابي",savePreset:"حفظ إعداد",presetName:"اسم الإعداد",cancel:"إلغاء",connected:"المحاكي متصل",offline:"المحاكي غير متصل",eventCount:"أحداث",none:"لا يوجد",updated:"تم تحديث القيم",turnedOn:"تم تشغيل الخرج في المحاكاة",turnedOff:"تم إطفاء الخرج في المحاكاة",faultEvent:"عطل محاكى",connectionLost:"انقطع الاتصال",timerRunning:"متبقٍ",badName:"أدخل اسماً للإعداد",restorePreset:"استخدام هذا الإعداد؟",chartLabel:"فولتية المحاكاة في آخر القراءات",automation:"الأتمتة",sequenceTitle:"تسلسل من خطوتين",sequenceNote:"محاكاة فقط · ينطفئ الخرج عند اكتمال التسلسل أو إيقافه أو حدوث عطل.",stepOne:"الخطوة ١ · فولت/أمبير/ثوانٍ",stepTwo:"الخطوة ٢ · فولت/أمبير/ثوانٍ",startSequence:"بدء التسلسل",pauseSequence:"إيقاف مؤقت",resumeSequence:"استئناف",stopSequence:"إيقاف التسلسل"}
};
const $=id=>document.getElementById(id), history=[], events=[];let lang=localStorage.getItem("sb-lang")||"en", sessionWh=0, sessionAh=0, lastAt=0, online=false;
const t=k=>words[lang][k]||k;
function log(message,kind="info"){events.unshift({at:new Date().toLocaleTimeString(),message,kind});events.length=Math.min(events.length,24);renderLog()}
function renderLog(){$("eventLog").replaceChildren(...events.slice(0,6).map(e=>{const row=document.createElement("div"),time=document.createElement("span"),msg=document.createElement("strong");row.className="event";time.textContent=e.at;msg.textContent=e.message;row.append(time,msg);return row}));$("logValue").textContent=`${events.length} ${t("eventCount")}`}
function setLanguage(){renderPlans();$("planMessage").textContent="";showPacks();showRecording(currentLog,canRecord);$("packMessage").textContent="";document.documentElement.lang=lang;document.documentElement.dir=lang==="ar"?"rtl":"ltr";document.querySelectorAll("[data-i18n]").forEach(el=>el.textContent=t(el.dataset.i18n));$("languageButton").textContent=lang==="en"?"عربي":"English";$("chart").setAttribute("aria-label",t("chartLabel"));renderLog()}
async function api(path,body){const response=await fetch(`/api/v1/${path}`,{method:body?"POST":"GET",headers:body?{"Content-Type":"application/json"}:{},body:body?JSON.stringify(body):undefined,cache:"no-store"});let data={};try{data=await response.json()}catch{}if(!response.ok)throw new Error(data.error||`HTTP ${response.status}`);if(data.simulation_only!==true)throw new Error("Simulator response identity missing");return data}
function updateChart(){const canvas=$("chart"),rect=canvas.getBoundingClientRect(),ratio=window.devicePixelRatio||1;if(!rect.width)return;canvas.width=rect.width*ratio;canvas.height=rect.height*ratio;const ctx=canvas.getContext("2d");ctx.scale(ratio,ratio);const w=rect.width,h=rect.height,pad=20;ctx.clearRect(0,0,w,h);ctx.strokeStyle=getComputedStyle(document.documentElement).getPropertyValue("--line");ctx.lineWidth=1;for(let i=0;i<4;i++){const y=pad+(h-pad*2)*i/3;ctx.beginPath();ctx.moveTo(0,y);ctx.lineTo(w,y);ctx.stroke()}if(history.length<2)return;const max=Math.max(1,...history.map(x=>x.v)),min=Math.min(0,...history.map(x=>x.v)),span=max-min||1;ctx.beginPath();history.forEach((item,i)=>{const x=i*(w/(history.length-1)),y=h-pad-(item.v-min)/span*(h-pad*2);i?ctx.lineTo(x,y):ctx.moveTo(x,y)});ctx.strokeStyle="#43d2b0";ctx.lineWidth=2.4;ctx.lineJoin="round";ctx.stroke();const last=history.at(-1);ctx.lineTo(w,h-pad);ctx.lineTo(w, h-pad-(last.v-min)/span*(h-pad*2));ctx.closePath();ctx.fillStyle="#43d2b018";ctx.fill();$("sampleCount").textContent=history.length}
function render(data){const left=data.auto_off_remaining_ms;
  $("timerStatus").textContent=Number.isFinite(left)?`${t("timerRunning")} ${Math.ceil(left/60000)}m`:"";
  const d=data.telemetry,previous=history.at(-1);$("voltageValue").textContent=d.voltage_v.toFixed(2);$("currentValue").textContent=d.current_a.toFixed(3);$("powerValue").textContent=d.power_w.toFixed(2);$("voltageSet").textContent=`${d.requested_voltage_v.toFixed(2)} V`;$("currentSet").textContent=`${d.requested_current_a.toFixed(2)} A`;$("modeValue").textContent=d.mode;$("temperatureValue").textContent=d.temperature_c.toFixed(1);$("faultValue").textContent=d.fault==="none"?t("none"):d.fault;const state=$("outputState");state.textContent=d.output;state.className=`state-pill${d.output==="ON"?" on":d.output==="TRIPPED"?" trip":""}`;$("sampleValue").textContent=d.sample_id;if(d.fault==="stale_data"){
    lastAt=0;
    clearReadings();
    return;
  }
  if(previous&&lastAt){const hours=(Date.now()-lastAt)/3600000;if(hours>0&&hours<.1){sessionWh+=(previous.w+d.power_w)/2*hours;sessionAh+=(previous.a+d.current_a)/2*hours}}lastAt=Date.now();history.push({v:d.voltage_v,a:d.current_a,w:d.power_w,at:new Date().toISOString()});if(history.length>90)history.shift();$("energyValue").textContent=sessionWh.toFixed(3);$("chargeValue").textContent=sessionAh.toFixed(3);updateChart()}
async function refreshSequence(){try{const {sequence:s}=await api("sequence");$("sequenceState").textContent=s.status;$("sequenceState").className=`state-pill${s.status==="RUNNING"?" on":s.status==="FAULT"?" trip":""}`;$("sequenceProgress").textContent=`${s.step_count?`${Math.min(s.step_index+1,s.step_count)} / ${s.step_count}`:"—"} · ${s.elapsed_ms} ms` }catch{}}
function clearReadings(){
  for(const id of ["voltageValue","currentValue","powerValue","temperatureValue","modeValue"]){
    $(id).textContent="—";
  }
}
async function refresh(){try{const data=await api("telemetry");render(data);showRecording(data.battery,data.telemetry.output==="ON"&&data.telemetry.fault==="none");await refreshSequence();if(!online){online=true;$("connectionText").textContent=t("connected");$("connectionDot").className="dot online"}}catch(error){if(online)log(t("connectionLost"),"error");online=false;lastAt=0;clearReadings();showRecording(null,false);
  $("sequenceState").textContent="—";
  $("sequenceProgress").textContent="—";
  $("sequenceState").className="state-pill";
  $("timerStatus").textContent="—";$("outputState").textContent="—";$("outputState").className="state-pill";$("connectionText").textContent=t("offline");$("connectionDot").className="dot offline"}}
async function post(path,body,success){try{await api(path,body);if(success)log(t(success));await refresh();return true}catch(e){log(e.message,"error");return false}}
function readPresets(){try{return JSON.parse(localStorage.getItem("sb-presets")||"[]").filter(p=>typeof p.name==="string"&&Number.isFinite(p.v)&&Number.isFinite(p.a))}catch{return []}}
function renderPresets(){const list=$("presetList");list.replaceChildren(...readPresets().map(p=>{const b=document.createElement("button");b.className="preset-chip";b.type="button";b.textContent=`${p.name} · ${p.v}V/${p.a}A`;b.addEventListener("click",()=>{if(confirm(t("restorePreset"))){$("voltageInput").value=p.v;$("currentInput").value=p.a;$("setpointForm").requestSubmit()}});return b}))}
function setTheme(){const light=localStorage.getItem("sb-theme")==="light";document.documentElement.classList.toggle("light",light)}
$("setpointForm").addEventListener("submit",e=>{e.preventDefault();post("setpoints",{voltage_v:Number($("voltageInput").value),current_a:Number($("currentInput").value)},"updated")});
$("outputOn").addEventListener("click",()=>{
  const input=$("timerInput");
  if(!input.reportValidity())return;
  post("output",{enabled:true,auto_off_ms:input.valueAsNumber*60000},"turnedOn");
});
$("outputOff").addEventListener("click",()=>post("output",{enabled:false},"turnedOff"));
$("sequenceStart").addEventListener("click",()=>{const steps=[1,2].map(i=>({voltage_v:Number($(`step${i}V`).value),current_a:Number($(`step${i}A`).value),duration_ms:Math.round(Number($(`step${i}S`).value)*1000)}));post("sequence/start",{steps}).then(ok=>{if(ok)log(t("startSequence"))})});
$("sequencePause").addEventListener("click",()=>post("sequence/pause",{}));
$("sequenceResume").addEventListener("click",()=>post("sequence/resume",{}));
$("sequenceStop").addEventListener("click",()=>post("sequence/stop",{}));
$("savePreset").addEventListener("click",()=>$("presetDialog").showModal());
$("presetForm").addEventListener("submit",e=>{if(e.submitter?.id!=="confirmPreset")return;e.preventDefault();const name=$("presetNameInput").value.trim();if(!name){alert(t("badName"));return}const next=readPresets().filter(p=>p.name!==name);next.push({name,v:Number($("voltageInput").value),a:Number($("currentInput").value)});localStorage.setItem("sb-presets",JSON.stringify(next.slice(-12)));$("presetDialog").close();$("presetNameInput").value="";renderPresets()});
$("languageButton").addEventListener("click",()=>{lang=lang==="en"?"ar":"en";localStorage.setItem("sb-lang",lang);setLanguage()});
$("themeButton").addEventListener("click",()=>{localStorage.setItem("sb-theme",document.documentElement.classList.contains("light")?"dark":"light");setTheme()});
$("exportCsv").addEventListener("click",()=>{const rows=[["time","voltage_v","current_a","power_w"],...history.map(x=>[x.at,x.v,x.a,x.w])];const blob=new Blob([rows.map(row=>row.join(",")).join("\n")],{type:"text/csv"}),url=URL.createObjectURL(blob),a=document.createElement("a");a.href=url;a.download="smartbenchpsu-simulator.csv";a.click();URL.revokeObjectURL(url)});
Object.assign(words.en,{
  batteryMode:"SIMULATOR LOG",batteryTitle:"Battery sessions",
  batteryHint:"Record simulated supply readings while output is ON. A profile never changes settings or verifies protection. Temperature is simulated supply temperature.",
  chemistry:"Chemistry",series:"Series cells (S)",capacity:"Capacity (Ah)",unknown:"Unknown",present:"Present",absent:"Absent",
  savePack:"Save profile",recordPack:"Record running output",stopPack:"Stop recording",pastPacks:"Recent recordings · cleared on server restart",
  idle:"Idle",recording:"Recording",output_off:"Output off",gap:"Sample gap",manual:"Stopped manually",
  packError:"Check the connection and simulated output state.",profileSaved:"Saved in this browser.",noProtection:"No confirmed BMS. Physical charging is disabled."
});
Object.assign(words.ar,{
  batteryMode:"سجل المحاكي",batteryTitle:"جلسات البطارية",
  batteryHint:"سجّل قراءات المزوّد المحاكى أثناء التشغيل. الملف لا يغيّر الإعدادات ولا يتحقق من الحماية. الحرارة المعروضة تخص المزوّد المحاكى.",
  chemistry:"نوع البطارية",series:"الخلايا على التوالي (S)",capacity:"السعة (Ah)",unknown:"غير معروف",present:"موجود",absent:"بدون",
  savePack:"حفظ الملف",recordPack:"تسجيل الخرج العامل",stopPack:"إنهاء التسجيل",pastPacks:"آخر التسجيلات · تُمسح عند إعادة تشغيل الخادم",
  idle:"متوقف",recording:"جارٍ التسجيل",output_off:"انطفأ الخرج",gap:"انقطاع القراءات",manual:"إيقاف يدوي",
  packError:"تحقق من الاتصال وحالة الخرج بالمحاكي.",profileSaved:"انحفظ بهذا المتصفح.",noProtection:"لم يتم تأكيد الحماية. الشحن الفعلي معطّل."
});
let currentLog=null, recordingId=null, canRecord=false;
const packFields=["packType","packSeries","packAh","packBms"];
function packData(){
  return {chemistry:$("packType").value,series:Number($("packSeries").value),
    capacity_ah:Number($("packAh").value),bms:$("packBms").value};
}
function packLabel(p){return [p.chemistry,p.series+"S",p.capacity_ah+" Ah","BMS "+t(p.bms)].join(" · ")}
function fillPack(p){
  $("packType").value=p.chemistry;$("packSeries").value=p.series;
  $("packAh").value=p.capacity_ah;$("packBms").value=p.bms;
  $("packMessage").textContent=p.bms==="present"?"":t("noProtection");
}
function saved(){
  try{
    const entries=JSON.parse(localStorage.getItem("sb-battery-v1")||"[]");
    return entries.filter(p=>p && ["Li-ion","LiFePO4"].includes(p.chemistry)&&
      ["unknown","present","absent"].includes(p.bms)&&Number.isInteger(p.series)&&Number.isFinite(p.capacity_ah)).slice(-12);
  }catch{return []}
}
function showPacks(){
  $("savedPacks").replaceChildren(...saved().map(p=>{
    const button=document.createElement("button");
    button.type="button";button.className="small-button";button.textContent=packLabel(p);
    button.disabled=!!recordingId;button.onclick=()=>fillPack(p);return button;
  }));
}
function summaryLine(row){
  return [packLabel(row.profile),Math.floor(row.elapsed_ms/1000)+" s",row.wh.toFixed(5)+" Wh",
    row.ah.toFixed(5)+" Ah",row.peak_c.toFixed(1)+" °C",t(row.reason)].join(" · ");
}
function showRecording(info,permitted){
  currentLog=info;canRecord=permitted;
  const row=info?.active;
  const changed=recordingId!==(row?.id??null);
  recordingId=row?.id??null;
  if(changed&&row)fillPack(row.profile);
  if(changed)showPacks();
  for(const id of [...packFields,"savePack"])$(id).disabled=!!row;
  $("recordPack").disabled=!!row||!permitted;
  $("stopPack").disabled=!row;
  $("batteryState").textContent=info?t(row?"recording":"idle"):"—";
  $("packLive").textContent=row?summaryLine(row):"";
  $("packHistory").replaceChildren(...(info?.history||[]).map(entry=>{
    const li=document.createElement("li");li.textContent=summaryLine(entry);return li;
  }));
}
$("packBms").onchange=()=>fillPack(packData());
$("batteryForm").onsubmit=async e=>{
  e.preventDefault();
  const p=packData();
  try{
    if(e.submitter?.id==="recordPack"){
      if(!canRecord||recordingId)return;
      $("recordPack").disabled=true;
      showRecording(await api("battery/start",p),false);
    }else{
      const entries=saved().filter(item=>JSON.stringify(item)!==JSON.stringify(p));
      localStorage.setItem("sb-battery-v1",JSON.stringify([...entries,p].slice(-12)));
      showPacks();$("packMessage").textContent=t("profileSaved");
    }
  }catch{$("packMessage").textContent=t("packError")}
};
$("stopPack").onclick=async()=>{
  if(!recordingId)return;
  try{showRecording(await api("battery/stop",{id:recordingId}),false)}
  catch{$("packMessage").textContent=t("packError")}
};
Object.assign(words.en,{
  savePlan:"Save sequence",loadPlan:"Load values",forgetPlan:"Delete",
  planName:"Sequence name",planSaved:"Saved in this browser",planLoaded:"Values loaded. Output unchanged.",
  invalidPlan:"Check every value and keep the sequence within one hour.",
  planNote:"Saves both steps and the standalone timer. Loading changes input fields only."
});
Object.assign(words.ar,{
  savePlan:"حفظ التسلسل",loadPlan:"تحميل القيم",forgetPlan:"حذف",
  planName:"اسم التسلسل",planSaved:"انحفظ بهذا المتصفح",planLoaded:"تم تحميل القيم من دون تغيير الخرج.",
  invalidPlan:"راجع القيم وتأكد أن مدة التسلسل لا تتجاوز ساعة.",
  planNote:"يحفظ الخطوتين ومؤقت التشغيل المنفصل. التحميل يعبّي الحقول فقط."
});
const planFields=["step1V","step1A","step1S","step2V","step2A","step2S","timerInput"];
function validPlan(values){
  return Array.isArray(values)&&values.length===7&&values.every((value,index)=>{
    if(!Number.isFinite(value))return false;
    const input=$(planFields[index]).cloneNode();
    input.value=String(value);
    return input.checkValidity();
  })&&Math.round(values[2]*1000)+Math.round(values[5]*1000)<=3600000;
}
function plans(){
  try{
    return JSON.parse(localStorage.getItem("sb-plans-v1")||"[]").filter(p=>
      typeof p?.name==="string"&&p.name.trim()&&p.name.length<=32&&validPlan(p.values)).slice(-12);
  }catch{return []}
}
function writePlans(rows){
  try{localStorage.setItem("sb-plans-v1",JSON.stringify(rows.slice(-12)));renderPlans();return true}
  catch{$("planMessage").textContent=t("invalidPlan");return false}
}
function renderPlans(){
  $("planList").replaceChildren(...plans().map(({name,values})=>{
    const row=document.createElement("div"),title=document.createElement("b");
    row.className="pack-actions";title.dir="auto";
    title.textContent=name+" · "+((values[2]+values[5]).toFixed(1))+" s";
    row.append(title);
    for(const action of ["loadPlan","forgetPlan"]){
      const button=document.createElement("button");
      button.type="button";button.className="small-button";button.textContent=t(action);
      button.onclick=()=>{
        if(action==="forgetPlan"){
          if(writePlans(plans().filter(p=>p.name!==name)))$("planMessage").textContent="";
          return;
        }
        planFields.forEach((id,i)=>$(id).value=values[i]);
        $("planName").value=name;
        $("planMessage").textContent=t("planLoaded");
      };
      row.append(button);
    }
    return row;
  }));
}
$("planForm").onsubmit=e=>{
  e.preventDefault();
  const name=$("planName").value.trim(),values=planFields.map(id=>$(id).valueAsNumber);
  if(!name||!validPlan(values)){$("planMessage").textContent=t("invalidPlan");return}
  const rows=plans().filter(p=>p.name!==name);
  if(writePlans([...rows,{name,values}]))$("planMessage").textContent=t("planSaved");
};
setLanguage();setTheme();renderPresets();refresh();setInterval(refresh,1000);window.addEventListener("resize",updateChart);if("serviceWorker"in navigator)navigator.serviceWorker.register("/service-worker.js").catch(()=>{});
