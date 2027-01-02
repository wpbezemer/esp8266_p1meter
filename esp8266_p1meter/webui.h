#pragma once
// **********************************
// * Web interface (single page)    *
// **********************************
// Eén HTML pagina in PROGMEM (flash, geen RAM) voor /, /info, /settings, /files en /update.
// De pagina haalt zelf data op via /api/*; de ESP hoeft dus niets te renderen.

const char WEBUI_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="nl"><head><meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>P1 Meter</title>
<style>
:root{--bg:#f0f2f5;--card:#fff;--fg:#1d2330;--mut:#6b7280;--line:#e5e7eb;--acc:#2563eb;--ok:#16a34a;--bad:#dc2626;--warn:#d97706;--use:#ea580c;--gas:#0891b2;--ret:#16a34a}
@media(prefers-color-scheme:dark){:root{--bg:#0f1115;--card:#1a1d24;--fg:#e5e7eb;--mut:#9ca3af;--line:#2a2f3a;--acc:#60a5fa;--use:#fb923c;--gas:#22d3ee;--ret:#4ade80}}
*{box-sizing:border-box}
body{margin:0;font:14px/1.45 -apple-system,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--fg)}
header{background:var(--card);border-bottom:1px solid var(--line);position:sticky;top:0;z-index:2}
.hw{max-width:900px;margin:0 auto;padding:10px 16px;display:flex;align-items:center;gap:12px;flex-wrap:wrap}
.brand{font-weight:700;font-size:16px;margin-right:auto}.brand small{font-weight:400;color:var(--mut);font-size:12px}
nav{display:flex;gap:4px;flex-wrap:wrap}
nav a{padding:6px 10px;border-radius:8px;color:var(--mut);text-decoration:none;font-weight:500}
nav a.on{background:var(--acc);color:#fff}
main{max-width:900px;margin:0 auto;padding:16px}
.grid{display:grid;gap:12px;grid-template-columns:repeat(auto-fit,minmax(240px,1fr))}
.grid>*{min-width:0}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:14px 16px;margin-bottom:12px}
.card h2{font-size:13px;font-weight:600;margin:0 0 10px;color:var(--mut);text-transform:uppercase;letter-spacing:.04em}
.big{font-size:30px;font-weight:700;font-variant-numeric:tabular-nums}.big small{font-size:14px;color:var(--mut);font-weight:500}
.use{color:var(--use)}.ret{color:var(--ret)}
table{width:100%;border-collapse:collapse;font-variant-numeric:tabular-nums}
td,th{padding:6px 4px;border-bottom:1px solid var(--line);text-align:left;overflow-wrap:anywhere}
th{color:var(--mut);font-weight:500;font-size:12px}
td.r,th.r{text-align:right}
tr:last-child td{border-bottom:0}
.st{display:flex;gap:14px;flex-wrap:wrap;font-size:12px;color:var(--mut)}
.dot{display:inline-block;width:8px;height:8px;border-radius:50%;margin-right:5px;background:var(--mut)}
.dot.ok{background:var(--ok)}.dot.bad{background:var(--bad)}.dot.warn{background:var(--warn)}
label{display:block;font-size:12px;font-weight:500;margin:10px 0 4px}
input[type=text],input[type=number],input[type=password]{width:100%;padding:8px 10px;border:1px solid var(--line);border-radius:8px;background:var(--bg);color:var(--fg);font:inherit}
.row{display:flex;align-items:center;justify-content:space-between;gap:10px;padding:8px 0}
.row .t{font-weight:500}.row .s{font-size:12px;color:var(--mut)}
button,.btn{display:inline-block;padding:8px 14px;border:0;border-radius:8px;background:var(--acc);color:#fff;font:inherit;font-weight:500;cursor:pointer;text-decoration:none}
button.sec,.btn.sec{background:transparent;color:var(--fg);border:1px solid var(--line)}
button.danger{background:var(--bad)}
button:disabled{opacity:.5;cursor:default}
.actions{display:flex;gap:8px;flex-wrap:wrap;margin-top:12px}
.bar{height:8px;background:var(--line);border-radius:4px;overflow:hidden}.bar>div{height:100%;background:var(--acc);width:0;transition:width .3s}
.msg{padding:9px 12px;border-radius:8px;margin:10px 0;font-size:13px;border-left:4px solid var(--acc);background:var(--bg)}
.msg.ok{border-color:var(--ok)}.msg.bad{border-color:var(--bad)}
.mut{color:var(--mut)}.mono{font-family:ui-monospace,Menlo,monospace;font-size:12px;word-break:break-all}
svg.spark{width:100%;height:60px;display:block}
.hchart{width:100%;height:auto;display:block}
@media(max-width:600px){.hchart text{font-size:20px}}
.legend{display:flex;flex-wrap:wrap;gap:14px;font-size:12px;color:var(--mut);margin-top:6px}
.legend .csv{margin-left:auto;color:var(--mut)}
.alarm{border-left:4px solid var(--bad);color:var(--bad);font-weight:600}.alarm div+div{margin-top:4px}
.lb{display:inline-block;width:56px;height:8px;border-radius:4px;background:var(--line);overflow:hidden;vertical-align:middle}.lb i{display:block;height:100%}
.hhead{display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;gap:8px;margin-bottom:6px}.hhead h2{margin:0}
.seg{display:inline-flex;border:1px solid var(--line);border-radius:8px;overflow:hidden}
.seg button{border:0;background:transparent;color:var(--mut);font:inherit;font-size:12px;padding:5px 10px;cursor:pointer}
.seg button.on{background:var(--acc);color:#fff}.legend i{display:inline-block;width:10px;height:10px;border-radius:2px;margin-right:5px;vertical-align:-1px}
.hide{display:none}
pre{background:var(--bg);border:1px solid var(--line);border-radius:8px;padding:10px;overflow:auto;max-height:420px;font:12px/1.4 ui-monospace,Menlo,monospace;margin:10px 0 0;white-space:pre}
</style></head><body>
<header><div class="hw"><div class="brand">P1 Meter <small id="ver"></small></div>
<nav><a href="/" data-v="dash">Dashboard</a><a href="/info" data-v="info">Info</a><a href="/settings" data-v="settings">Instellingen</a><a href="/files" data-v="files">Bestanden</a><a href="/update" data-v="update">Update</a><button class="sec" id="lang" style="padding:6px 10px" onclick="setLang(LANG=='en'?'nl':'en')">NL / EN</button></nav></div></header>
<div id="noauth" class="hide" style="background:var(--warn);color:#fff;text-align:center;padding:8px 16px;font-weight:500">Geen wachtwoord ingesteld: iedereen in je netwerk kan de P1 meter aanpassen. <a href="/settings" style="color:#fff">Stel een wachtwoord in</a></div>
<div id="upd" class="hide" style="background:var(--acc);color:#fff;text-align:center;padding:8px 16px;font-weight:500">Nieuwe firmware <span id="updv"></span> beschikbaar. <a href="/update" style="color:#fff">Bekijk en installeer</a></div>
<div id="safe" class="hide" style="background:var(--bad);color:#fff;text-align:center;padding:8px 16px;font-weight:500">Veilige modus — na herhaalde crashes staan P1 uitlezing en MQTT data uit. <a href="/info" style="color:#fff">Details</a></div>
<main id="app"></main>
<script>

/* ---------- Taal: NL of EN (standaard volgens de browser) ---------- */
let LANG=(()=>{try{const s=localStorage.getItem('p1lang');if(s)return s}catch(e){}return (navigator.language||'').toLowerCase().indexOf('nl')==0?'nl':'en'})();
document.documentElement.lang=LANG;
const EN={"Dashboard":"Dashboard","Info":"Info","Instellingen":"Settings","Bestanden":"Files","Update":"Update","Laden...":"Loading...","Opslaan":"Save","Opslaan en herstarten":"Save and restart","Details":"Details","Geen wachtwoord ingesteld: iedereen in je netwerk kan de P1 meter aanpassen.":"No password set: anyone on your network can change the P1 meter.","Stel een wachtwoord in":"Set a password","Nieuwe firmware":"New firmware","beschikbaar.":"available.","Bekijk en installeer":"View and install","Veilige modus — na herhaalde crashes staan P1 uitlezing en MQTT data uit.":"Safe mode: after repeated crashes, P1 reading and MQTT data are off.","Verbruik nu":"Power usage now","Teruglevering nu":"Power return now","Tarief":"Tariff","Laag":"Low","Normaal":"Normal","Netto vermogen (laatste minuten)":"Net power (last minutes)","Per fase":"Per phase","Verbruik":"Usage","Terug":"Return","Stroom":"Current","Spanning":"Voltage","Meterstanden":"Meter readings","Netkwaliteit":"Grid quality","Verbruik T1 (laag)":"Usage T1 (low)","Verbruik T2 (normaal)":"Usage T2 (normal)","Teruglevering T1":"Return T1","Teruglevering T2":"Return T2","Gas":"Gas","Korte onderbrekingen":"Short outages","Lange onderbrekingen":"Long outages","Spanningsdips L1":"Voltage sags L1","Spanningspieken L1":"Voltage swells L1","Capaciteitstarief":"Capacity tariff","Kwartiergemiddelde nu":"Quarter-hour average now","Hoogste kwartier deze maand":"Highest quarter this month","Stabiliteit":"Stability","Modus":"Mode","normaal":"normal","veilige modus":"safe mode","Reden laatste start":"Last start reason","Crashes na elkaar":"Consecutive crashes","Laatste crash":"Last crash","geen":"none","Uptime bij crash":"Uptime at crash","Vrij heap bij crash":"Free heap at crash","Systeem":"System","Chip":"Chip","Firmware":"Firmware","Hostname":"Hostname","HA apparaat-ID":"HA device ID","Laatste reset":"Last reset","Langste loop (10 s)":"Longest loop (10 s)","Geheugen":"Memory","Vrij heap":"Free heap","Grootste blok":"Largest block","Fragmentatie":"Fragmentation","Flash":"Flash","Sketch":"Sketch","Vrij voor OTA":"Free for OTA","Bestandssysteem":"File system","Signaal":"Signal","Kanaal":"Channel","Reconnects":"Reconnects","Status":"Status","verbonden":"connected","niet verbonden":"not connected","Root topic":"Root topic","Laatste publicatie":"Last publish","Berichten verstuurd":"Messages sent","Mislukt":"Failed","Verbindingen":"Connections","aan":"on","uit":"off","DSMR poort":"DSMR port","Vandaag":"Today","Gisteren":"Yesterday","Afgelopen 24 uur":"Last 24 hours","Back-up en reset":"Backup and reset","Instellingen importeren? De ESP herstart als MQTT of de naam verandert. Wachtwoorden blijven ongewijzigd.":"Import settings? The ESP restarts when MQTT or the name changes. Passwords stay unchanged.","Alle instellingen wissen? WiFi en geschiedenis blijven. De ESP herstart.":"Erase all settings? WiFi and history are kept. The ESP restarts.","ALLES wissen, ook WiFi en geschiedenis? Daarna moet je de P1 meter ter plekke opnieuw instellen via zijn eigen WiFi-netwerk.":"Erase EVERYTHING, including WiFi and history? You then have to set up the P1 meter on site via its own WiFi network.","Zeker weten? Dit kan niet ongedaan worden gemaakt.":"Are you sure? This cannot be undone.","Sla de instellingen op als bestand, bijvoorbeeld voor een nieuw bordje. Wachtwoorden en WiFi worden niet opgeslagen.":"Save the settings to a file, for example for a new board. Passwords and WiFi are not included.","Instellingen exporteren":"Export settings","Instellingen importeren (.json)":"Import settings (.json)","Apparaatnaam ook overnemen":"Also take over the device name","Alleen als dit bordje het oude vervangt. Twee P1 meters met dezelfde naam werken niet naast elkaar.":"Only when this board replaces the old one. Two P1 meters with the same name cannot run side by side.","Importeren":"Import","Fabrieksinstellingen":"Factory reset","Instellingen wissen: MQTT, waarschuwingen, wachtwoord en opties terug naar standaard. WiFi en geschiedenis blijven, de P1 meter blijft bereikbaar op hetzelfde adres.":"Erase settings: MQTT, warnings, password and options back to default. WiFi and history are kept, the P1 meter stays reachable at the same address.","Alles wissen: ook WiFi, geschiedenis en bestanden. Daarna start de P1 meter een eigen WiFi-netwerk om opnieuw in te stellen, dus je moet in de buurt zijn.":"Erase everything: also WiFi, history and files. The P1 meter then starts its own WiFi network for setup, so you need to be nearby.","De apparaatnaam en het Home Assistant apparaat-ID blijven in beide gevallen bewaard.":"The device name and the Home Assistant device ID are kept in both cases.","Instellingen wissen":"Erase settings","Alles wissen":"Erase everything","Geëxporteerd.":"Exported.","Kies eerst een bestand.":"Choose a file first.","Geen geldig P1 meter instellingenbestand.":"Not a valid P1 meter settings file.","Geïmporteerd.":"Imported.","Gewist. De P1 meter start nu een eigen WiFi-netwerk om opnieuw in te stellen.":"Erased. The P1 meter now starts its own WiFi network for setup.","Stroomstoringen (lang)":"Power failures (long)","Geen":"None","mode moet settings of all zijn":"mode must be settings or all","Belasting":"Load","Waarschuwingen":"Warnings","Max. stroom per fase (A, 0 = uit)":"Max. current per phase (A, 0 = off)","Bijvoorbeeld 25 bij een 3×25 A aansluiting. Aan als een fase 10 seconden boven de grens zit, uit na 30 seconden minstens 1 A eronder. Home Assistant: binary sensor \"Overload\".":"For example 25 for a 3×25 A connection. On when a phase stays above the limit for 10 seconds, off after 30 seconds at least 1 A below it. Home Assistant: binary sensor \"Overload\".","Capaciteitstarief: max. kwartiergemiddelde (kW, 0 = uit)":"Capacity tariff: max. quarter-hour average (kW, 0 = off)","Alleen voor Belgische meters; nog niet getest op een echte meter. Home Assistant: binary sensor \"Capacity Warning\".":"Belgian meters only; not yet tested on a real meter. Home Assistant: binary sensor \"Capacity Warning\".","Ongeldige waarde.":"Invalid value.","Waarschuwingsgrens":"Warning limit","Overbelasting":"Overload","Aantal keer overbelast":"Times overloaded","Aantal keer boven grens":"Times above limit","actief":"active","max. stroom moet 0-100 A zijn":"max. current must be 0-100 A","grens moet 0-50 kW zijn":"limit must be 0-50 kW","Deze maand":"This month","Geschiedenis":"History","24 uur":"24 hours","30 dagen":"30 days","12 maanden":"12 months","Teruglevering":"Return","Netto":"Net","Nog geen gegevens":"No data yet","HomeWizard-compatibele API":"HomeWizard-compatible API","Lokale API op /api/v1/data voor evcc, laadpalen, omvormers en de HomeWizard integratie":"Local API at /api/v1/data for evcc, EV chargers, inverters and the HomeWizard integration","Alle waarden in één MQTT bericht, voor Node-RED, InfluxDB en Telegraf":"All values in one MQTT message, for Node-RED, InfluxDB and Telegraf","P1 meter":"P1 meter","Meter tijd":"Meter time","Laatste telegram":"Last telegram","Geldige telegrammen":"Valid telegrams","CRC fouten":"CRC errors","Telegrammen begonnen / afgesloten":"Telegrams started / ended","Gemiste seconden (metertijd)":"Skipped seconds (meter time)","DSMR versie":"DSMR version","Meter ID":"Meter ID","Gasmeter ID":"Gas meter ID","Acties":"Actions","Herstarten":"Restart","Herstart in veilige modus":"Restart in safe mode","Debug: ruw telegram":"Debug: raw telegram","Vangt het eerstvolgende geldige telegram op zoals de meter het stuurt. Gebruikt alleen tijdens debuggen 2 KB geheugen.":"Captures the next valid telegram exactly as the meter sends it. Uses 2 KB of memory only while debugging.","Ruw telegram ophalen":"Fetch raw telegram","Kopiëren":"Copy","Geheugen vrijgeven":"Free memory","nu":"now","nooit":"never","Wachten op volgend telegram...":"Waiting for the next telegram...","Geen geldig telegram ontvangen binnen 30 s.":"No valid telegram received within 30 s.","Gekopieerd.":"Copied.","Vrijgegeven.":"Freed.","Wachten tot de ESP opnieuw opstart...":"Waiting for the ESP to restart...","ESP reageert niet. Herlaad de pagina handmatig.":"The ESP does not respond. Reload the page manually.","ESP herstarten? (Start in normale modus, ook vanuit veilige modus.)":"Restart the ESP? (Starts in normal mode, also from safe mode.)","Herstarten in veilige modus? P1 uitlezing en MQTT data staan dan uit tot een normale herstart.":"Restart in safe mode? P1 reading and MQTT data stay off until a normal restart.","(zomertijd)":"(summer time)","(wintertijd)":"(winter time)","Algemeen":"General","MQTT update interval (seconden, 1–3600)":"MQTT update interval (seconds, 1–3600)","Home Assistant discovery":"Home Assistant discovery","Sensors automatisch aanmaken in Home Assistant":"Create sensors in Home Assistant automatically","DSMR netwerkpoort":"DSMR network port","Ruwe telegrammen voor de DSMR integratie van Home Assistant":"Raw telegrams for the Home Assistant DSMR integration","Wordt direct actief, geen herstart nodig.":"Takes effect immediately, no restart needed.","MQTT broker":"MQTT broker","Host":"Host","Poort":"Port","Gebruiker":"User","Wachtwoord":"Password","leeg = ongewijzigd":"empty = unchanged","•••••• (leeg = ongewijzigd)":"•••••• (empty = unchanged)","Apparaat":"Device","Apparaatnaam (hostname, 3–31 tekens: a-z, 0-9, -)":"Device name (hostname, 3–31 characters: a-z, 0-9, -)","Bereikbaar als":"Reachable at",". Ook de naam voor MQTT en Arduino OTA. Elke P1 meter in je netwerk moet een eigen naam hebben.":". Also the name for MQTT and Arduino OTA. Every P1 meter on your network needs its own name.","Beveiliging":"Security","Nieuw wachtwoord (8–32 tekens)":"New password (8–32 characters)","Herhaal wachtwoord":"Repeat password","Wachtwoord opslaan":"Save password","Wachtwoord verwijderen":"Remove password","Geldt voor deze webinterface, de API en (na een herstart) Arduino OTA. Vergeten? Dan kun je de P1 meter alleen via USB opnieuw installeren met \"wissen\".":"Applies to this web interface, the API and (after a restart) Arduino OTA. Forgotten? Then the only way back is reinstalling over USB with \"erase\".","Er is een wachtwoord ingesteld (gebruiker:":"A password is set (user:","Geen wachtwoord ingesteld.":"No password set.","Iedereen in je netwerk kan de P1 meter aanpassen of nieuwe firmware installeren.":"Anyone on your network can change the P1 meter or install new firmware.","Opgeslagen.":"Saved.","Niets gewijzigd.":"Nothing changed.","Verwijderd.":"Removed.","Minimaal 8 tekens.":"At least 8 characters.","De wachtwoorden zijn niet gelijk.":"The passwords do not match.","Opgeslagen. Je browser vraagt nu om in te loggen (gebruiker: admin).":"Saved. Your browser will now ask you to log in (user: admin).","Gebruik 3–31 tekens: a-z, 0-9 en -, niet beginnen of eindigen met -.":"Use 3–31 characters: a-z, 0-9 and -, not starting or ending with -.","Wachtwoord verwijderen? Dan kan iedereen in je netwerk de P1 meter weer aanpassen.":"Remove the password? Anyone on your network can then change the P1 meter again.","MQTT instellingen opslaan? De ESP herstart bij wijzigingen.":"Save MQTT settings? The ESP restarts if anything changed.","Bestandssysteem (LittleFS)":"File system (LittleFS)","Naam":"Name","Grootte":"Size","Uploaden":"Upload","Upload":"Upload","Max. 31 tekens per bestandsnaam (inclusief /).":"Max. 31 characters per file name (including /).","Geen bestanden":"No files","Bestandsnaam te lang.":"File name too long.","De versiecheck doet je browser rechtstreeks bij GitHub, of Home Assistant via MQTT; de ESP zelf maakt geen verbinding met internet.":"The version check is done by your browser directly at GitHub, or by Home Assistant over MQTT; the ESP itself never connects to the internet.","Update via .bin bestand":"Update with a .bin file","Upload en installeer":"Upload and install","Huidige versie:":"Current version:","Nieuwe versie beschikbaar:":"New version available:","Volgens Home Assistant: nieuwe versie":"According to Home Assistant: new version","Download het bestand en upload het hieronder.":"Download the file and upload it below.","Release notes":"Release notes","Kon GitHub niet bereiken (of er is nog geen release).":"Could not reach GitHub (or there is no release yet).","interval moet 1-3600 zijn":"interval must be 1-3600","MQTT host mag niet leeg zijn":"MQTT host must not be empty","MQTT poort moet 1-65535 zijn":"MQTT port must be 1-65535","Ongeldig root topic (leeg, eindigt op / of bevat # of +)":"Invalid root topic (empty, ends with / or contains # or +)","naam: 3-31 tekens, alleen a-z, 0-9 en -":"name: 3-31 characters, only a-z, 0-9 and -","wachtwoord moet 8-32 tekens zijn":"password must be 8-32 characters","upload mislukt (naam te lang of geen ruimte?)":"upload failed (name too long or no space left?)","bestand niet gevonden":"file not found","Geweigerd: header X-P1-Request ontbreekt (bescherming tegen aanvallen via andere websites).":"Refused: header X-P1-Request missing (protection against attacks via other websites).","Update geslaagd! De ESP herstart nu met de nieuwe firmware.":"Update successful! The ESP now restarts with the new firmware."};
const ENR=[
[/^Overbelasting op (L\d): (.+) \(grens (.+)\)$/,'Overload on $1: $2 (limit $3)'],[/^Capaciteitstarief: kwartiergemiddelde (.+), grens (.+)$/,'Capacity tariff: quarter-hour average $1, limit $2'],
[/^(.+) · grens (.+)$/,(m,a,b)=>tr(a)+' · limit '+b],[/^(\d+), laatst: (.+)$/,'$1, last: $2'],
[/^(\d+) s geleden$/,'$1 s ago'],[/^(\d+) min geleden$/,'$1 min ago'],
[/^(.+) \((\d+) topics\)$/,(m,a,b)=>tr(a)+' ('+b+' topics)'],
[/^Telegram: (.+)$/,(m,a)=>'Telegram: '+tr(a)],[/^MQTT (.+)$/,(m,a)=>'MQTT '+tr(a)],
[/^Telegrammen: (\S+) · CRC fouten: (\S+)$/,'Telegrams: $1 · CRC errors: $2'],[/^Meter tijd: (.*)$/,'Meter time: $1'],
[/^niet verbonden \(rc=(-?\d+)\)$/,'not connected (rc=$1)'],[/^aan, poort (\d+) \((\d+) verbonden\)$/,'on, port $1 ($2 connected)'],
[/^(-?\d+) dBm \((goed|redelijk|zwak)\)$/,(m,a,b)=>a+' dBm ('+{goed:'good',redelijk:'fair',zwak:'weak'}[b]+')'],
[/^→ v(\S+) beschikbaar$/,'→ v$1 available'],[/^Up-to-date \(laatste release: v(\S+)\)$/,'Up to date (latest release: v$1)'],
[/^Volgens Home Assistant: up-to-date \(v(\S+)\)$/,'According to Home Assistant: up to date (v$1)'],
[/^(.+) van (.+) gebruikt$/,'$1 of $2 used'],[/^Geüpload: (.*)$/,'Uploaded: $1'],[/^Verwijder (.+)\?$/,'Delete $1?'],
[/^Firmware (.+) installeren\?$/,'Install firmware $1?'],[/^Apparaatnaam wijzigen naar (.+)\? De P1 meter herstart\.$/,'Change device name to $1? The P1 meter restarts.'],
[/^Terug online met v(\S+)\. Pagina wordt herladen\.\.\.$/,'Back online with v$1. Reloading page...'],
[/^Ruwe telegrammen op poort (\d+) voor de DSMR integratie van Home Assistant \(verbinding: netwerk\)$/,'Raw telegrams on port $1 for the Home Assistant DSMR integration (connection: network)'],
[/^Update mislukt: fout (\d+)$/,'Update failed: error $1'],[/^(.+) te lang$/,'$1 too long'],[/^sinds (.+)$/,'since $1'],[/^Alle waarden in één MQTT bericht op (\S+), voor Node-RED, InfluxDB en Telegraf$/,'All values in one MQTT message on $1, for Node-RED, InfluxDB and Telegraf']
];
function tr(s){if(LANG!='en'||!s)return s;const m=String(s).match(/^(\s*)([\s\S]*?)(\s*)$/),c=m[2];if(!c)return s;let o=EN[c];
if(o===undefined)for(const r of ENR){if(r[0].test(c)){o=c.replace(r[0],r[1]);break}}return o===undefined?s:m[1]+o+m[3]}
function trNode(n){if(n.nodeType==3){const v=tr(n.nodeValue);if(v!==n.nodeValue)n.nodeValue=v}else if(n.nodeType==1){if(n.placeholder)n.placeholder=tr(n.placeholder);n.childNodes.forEach(trNode)}}
if(LANG=='en'){new MutationObserver(ms=>{for(const m of ms){if(m.type=='characterData')trNode(m.target);else m.addedNodes.forEach(trNode)}}).observe(document.body,{subtree:true,childList:true,characterData:true});
const c0=window.confirm.bind(window);window.confirm=q=>c0(tr(q));}
function setLang(l){try{localStorage.setItem('p1lang',l)}catch(e){}location.reload()}
const $=s=>document.querySelector(s);
const app=$('#app');
let timer=null,busy=false;
function api(u,o){o=o||{};if(o.method&&o.method!='GET')o.headers=Object.assign({'X-P1-Request':'1'},o.headers||{});return fetch(u,o).then(r=>{const j=(r.headers.get('content-type')||'').indexOf('json')>=0;return(j?r.json():r.text()).then(d=>{if(!r.ok)throw new Error(d&&d.error?d.error:(typeof d=='string'&&d?d:'HTTP '+r.status));return d})})}
function post(u,data){return api(u,{method:'POST',body:new URLSearchParams(data)})}
const esc=s=>String(s==null?'':s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const n=(v,d)=>Number(v).toLocaleString(LANG=='en'?'en-GB':'nl-NL',{minimumFractionDigits:d,maximumFractionDigits:d});
function bytes(b){if(b<1024)return b+' B';if(b<1048576)return n(b/1024,1)+' KB';return n(b/1048576,2)+' MB'}
function dur(s){const d=Math.floor(s/86400),h=Math.floor(s%86400/3600),m=Math.floor(s%3600/60);return(d?d+'d ':'')+h+(LANG=='en'?'h ':'u ')+m+'m '+(s%60)+'s'}
function mtime(t){t=String(t||'');if(!/^\d{12}[SW]?$/.test(t))return esc(t)||'–';return t.slice(4,6)+'-'+t.slice(2,4)+'-20'+t.slice(0,2)+' '+t.slice(6,8)+':'+t.slice(8,10)+':'+t.slice(10,12)+(t[12]?' <span class="mut">('+(t[12]=='S'?'zomertijd':'wintertijd')+')</span>':'')}
function dur(s){const u=LANG=='en'?'h':'u';return s<60?s+' s':s<3600?Math.floor(s/60)+' min '+(s%60)+' s':s<86400?Math.floor(s/3600)+' '+u+' '+Math.floor(s%3600/60)+' min':Math.floor(s/86400)+' d '+Math.floor(s%86400/3600)+' '+u}
function age(ms){return ms<0?'nooit':ms<1000?'nu':ms<60000?Math.round(ms/1000)+' s geleden':Math.round(ms/60000)+' min geleden'}
function every(fn,ms){clearInterval(timer);const run=()=>{if(busy||document.hidden)return;busy=true;Promise.resolve(fn()).catch(()=>{}).finally(()=>busy=false)};run();timer=setInterval(run,ms)}
function msg(el,text,cls){el.innerHTML='<div class="msg '+(cls||'')+'">'+text+'</div>'}
function xhrUpload(url,file,field,onProg){return new Promise((res,rej)=>{const x=new XMLHttpRequest(),fd=new FormData();fd.append(field,file,file.name);x.open('POST',url);x.setRequestHeader('X-P1-Request','1');x.upload.onprogress=e=>{if(e.lengthComputable)onProg(e.loaded/e.total)};x.onload=()=>x.status<300?res(x.responseText):rej(new Error(x.responseText||('HTTP '+x.status)));x.onerror=()=>rej(new Error('verbinding verbroken'));x.send(fd)})}
function waitReboot(el){let tries=0,down=false;msg(el,'Wachten tot de ESP opnieuw opstart...');const t=setInterval(()=>{tries++;fetch('/version',{cache:'no-store'}).then(r=>r.text()).then(v=>{if(down||tries>10){clearInterval(t);msg(el,'Terug online met v'+esc(v)+'. Pagina wordt herladen...','ok');setTimeout(()=>location.reload(),1500)}}).catch(()=>{down=true});if(tries>60){clearInterval(t);msg(el,'ESP reageert niet. Herlaad de pagina handmatig.','bad')}},2000)}

/* ---------- Dashboard ---------- */
const hist=[];
function vDash(){
app.innerHTML=`<div class="card alarm hide" id="alm"></div><div class="grid">
<div class="card"><h2>Verbruik nu</h2><div class="big use" id="p">–</div></div>
<div class="card"><h2>Teruglevering nu</h2><div class="big ret" id="r">–</div></div>
<div class="card"><h2>Tarief</h2><div class="big" id="tar">–</div></div></div>
<div class="card"><h2>Netto vermogen (laatste minuten)</h2><svg class="spark" id="sp" viewBox="0 0 300 60" preserveAspectRatio="none"></svg></div>
<div class="card"><h2>Per fase</h2><table><thead><tr><th></th><th class="r">Verbruik</th><th class="r">Terug</th><th class="r">Stroom</th><th class="r">Spanning</th><th class="r hide" id="ldh">Belasting</th></tr></thead><tbody id="ph"></tbody></table></div>
<div class="grid"><div class="card"><h2>Meterstanden</h2><table id="tot"></table></div>
<div class="card"><h2>Netkwaliteit</h2><table id="ev"></table></div></div>
<div class="card hide" id="capc"><h2>Capaciteitstarief</h2><table id="cap"></table></div>
<div class="grid"><div class="card"><h2>Vandaag</h2><table id="td"><tr><td class="mut">Laden...</td></tr></table></div>
<div class="card"><h2>Gisteren</h2><table id="yd"><tr><td class="mut">Laden...</td></tr></table></div>
<div class="card"><h2>Deze maand</h2><table id="mo"><tr><td class="mut">Laden...</td></tr></table></div></div>
<div class="card"><div class="hhead"><h2>Geschiedenis</h2><div class="seg" id="seg"><button data-r="h">24 uur</button><button data-r="d">30 dagen</button><button data-r="m">12 maanden</button></div></div>
<svg class="hchart" id="hc" viewBox="0 0 640 170"></svg>
<svg class="hchart hide" id="hg" viewBox="0 0 640 70"></svg>
<div class="legend"><span><i style="background:var(--use)"></i>Verbruik</span><span><i style="background:var(--ret)"></i>Teruglevering</span><span id="hgl" class="hide"><i style="background:var(--gas)"></i>Gas</span><a class="csv" href="/api/history.csv" download>CSV</a></div></div>
<div class="card st" id="st"></div>`;
$('#seg').onclick=e=>{const r=e.target.dataset.r;if(r){HR=r;try{localStorage.setItem('p1range',r)}catch(x){}drawHist()}};
loadHist();
every(()=>api('/api/live').then(d=>{
$('#p').innerHTML=n(d.p,0)+' <small>W</small>';$('#r').innerHTML=n(d.r,0)+' <small>W</small>';
$('#tar').innerHTML=d.tarif==1?'Laag <small>(T1)</small>':d.tarif==2?'Normaal <small>(T2)</small>':'–';
hist.push(d.p-d.r);if(hist.length>150)hist.shift();spark();
L={imp:d.t1+d.t2,exp:d.r1+d.r2,gas:d.gas,hour:String(d.ts).slice(6,8)};if(H&&(Date.now()-hT>60000||(H.now&&+L.hour!==H.now.hour)))loadHist();else drawHist();
const ol=d.ol||0;$('#ldh').classList.toggle('hide',!ol);
$('#ph').innerHTML=d.ph.map((x,i)=>{if(i&&!(x[3]>0))return'';let ld='';if(ol){const ma=Math.max(x[2],x[3]>0?(x[0]+x[1])*1e6/x[3]:0),pc=ma/(ol*10),c=pc>=100?'var(--bad)':pc>=80?'var(--warn)':'var(--ok)';
 ld=`<td class="r"><span class="lb"><i style="width:${Math.min(pc,100).toFixed(0)}%;background:${c}"></i></span> ${n(pc,0)}%</td>`}
 return`<tr><td><b>L${i+1}</b></td><td class="r use">${n(x[0],0)} W</td><td class="r ret">${n(x[1],0)} W</td><td class="r">${n(x[2]/1000,0)} A</td><td class="r">${n(x[3]/1000,1)} V</td>${ld}</tr>`}).join('');
const al=[];if(d.oa)al.push(`Overbelasting op L${d.oph}: ${n(d.om/1000,1)} A (grens ${d.ol} A)`);
if(d.ca&&d.cap)al.push(`Capaciteitstarief: kwartiergemiddelde ${n(d.cap[0]/1000,2)} kW, grens ${n(d.cl/1000,2)} kW`);
$('#alm').classList.toggle('hide',!al.length);$('#alm').innerHTML=al.map(t=>`<div>⚠ <span>${t}</span></div>`).join('');
$('#tot').innerHTML=`<tr><td>Verbruik T1 (laag)</td><td class="r">${n(d.t1/1000,3)} kWh</td></tr><tr><td>Verbruik T2 (normaal)</td><td class="r">${n(d.t2/1000,3)} kWh</td></tr><tr><td>Teruglevering T1</td><td class="r">${n(d.r1/1000,3)} kWh</td></tr><tr><td>Teruglevering T2</td><td class="r">${n(d.r2/1000,3)} kWh</td></tr><tr><td>Gas</td><td class="r">${n(d.gas/1000,3)} m³</td></tr>`;
if(d.cap){$('#capc').classList.remove('hide');$('#cap').innerHTML=`<tr><td>Kwartiergemiddelde nu</td><td class="r">${n(d.cap[0]/1000,3)} kW</td></tr><tr><td>Hoogste kwartier deze maand</td><td class="r">${n(d.cap[1]/1000,3)} kW</td></tr>`+(d.cl?`<tr><td>Waarschuwingsgrens</td><td class="r">${n(d.cl/1000,3)} kW</td></tr>`:'')}
$('#ev').innerHTML=`<tr><td>Korte onderbrekingen</td><td class="r">${d.ev[0]}</td></tr><tr><td>Lange onderbrekingen</td><td class="r">${d.ev[1]}</td></tr><tr><td>Spanningsdips L1</td><td class="r">${d.ev[2]}</td></tr><tr><td>Spanningspieken L1</td><td class="r">${d.ev[3]}</td></tr>`;
$('#safe').classList.toggle('hide',!d.safe);const fresh=d.age>=0&&d.age<5000;
$('#st').innerHTML=`<span><span class="dot ${fresh?'ok':'bad'}"></span>Telegram: ${age(d.age)}</span><span><span class="dot ${d.mqtt?'ok':'bad'}"></span>MQTT ${d.mqtt?'verbonden':'niet verbonden'}</span><span>Interval: ${d.interval/1000} s</span><span>Telegrammen: ${d.ok} &middot; CRC fouten: ${d.crc}</span><span>Meter tijd: ${esc(d.ts)}</span>`;
}),1000)}
/* Vandaag, gisteren, laatste 24 uur (standen uit /api/history, live standen uit /api/live) */
let H=null,hT=0,L=null,HL=null,hLD=-1,HR=(()=>{try{return localStorage.getItem('p1range')||'h'}catch(e){return'h'}})();
function loadHist(){hT=Date.now();api('/api/history').then(d=>{H=d;drawHist();
 if(d.now&&(d.now.day!==hLD||!HL))api('/api/history/long').then(x=>{HL=x;hLD=d.now.day;drawHist()}).catch(()=>{})}).catch(()=>{})}
const hh=m=>String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0');
const D0=Date.UTC(2000,0,1),dOf=k=>new Date(D0+k*864e5),loc=()=>LANG=='en'?'en-GB':'nl-NL',
 fd=(k,o)=>dOf(k).toLocaleDateString(loc(),Object.assign({day:'numeric',month:'short',timeZone:'UTC'},o||{})),
 mOf=k=>{const d=dOf(k);return(d.getUTCFullYear()-2000)*12+d.getUTCMonth()},
 mD=m=>Math.round((Date.UTC(2000+Math.floor(m/12),m%12,1)-D0)/864e5),
 fm=(m,o)=>new Date(Date.UTC(2000+Math.floor(m/12),m%12,1)).toLocaleDateString(loc(),Object.assign({month:'short',timeZone:'UTC'},o||{}));
function dayRows(i,e,g,since){const r=(a,b)=>`<tr><td>${a}</td><td class="r">${b}</td></tr>`;
return r('Verbruik',n(i/1000,2)+' kWh')+r('Teruglevering',n(e/1000,2)+' kWh')+r('Netto',n((i-e)/1000,2)+' kWh')+(g||H.now&&H.now.gas?r('Gas',n(g/1000,3)+' m³'):'')+(since?`<tr><td colspan="2" class="mut">sinds ${since}</td></tr>`:'')}
const NOD='<tr><td class="mut">Nog geen gegevens</td></tr>';
function dif(a,b){if(!a||!b)return null;const v=[b[1]-a[1],b[2]-a[2],b[3]-a[3]];return v[0]<0||v[1]<0||v[2]<0?null:v}
function drawHist(){if(!H||!$('#td'))return;const nw=H.now;if(!nw){$('#td').innerHTML=$('#yd').innerHTML=$('#mo').innerHTML=NOD;return}
const t=H.today,cur=L&&t&&L.imp>=t.imp&&L.exp>=t.exp&&L.gas>=t.gas?L:nw,C=[0,cur.imp,cur.exp,cur.gas],en=LANG=='en';
$('#td').innerHTML=t&&t.day==nw.day?dayRows(cur.imp-t.imp,cur.exp-t.exp,cur.gas-t.gas,t.from>0?hh(t.from):''):NOD;
const y=H.yday;$('#yd').innerHTML=y&&y.day==nw.day-1?dayRows(y.imp,y.exp,y.gas,y.from>0?hh(y.from):''):NOD;
const dm={},mm={},cM=mOf(nw.day);if(HL){HL.days.forEach(r=>dm[r[0]]=r);HL.months.forEach(r=>mm[r[0]]=r)}
if(t&&t.day==nw.day){if(!dm[t.day])dm[t.day]=[t.day,t.imp,t.exp,t.gas,t.from];if(!mm[cM])mm[cM]=[cM,t.imp,t.exp,t.gas,(t.day-mD(cM))*1440+t.from]}
const mr=mm[cM],mv=dif(mr,C);
$('#mo').innerHTML=mv?dayRows(mv[0],mv[1],mv[2],mr[4]>0?fd(mD(cM)+Math.floor(mr[4]/1440))+' '+hh(mr[4]%1440):''):NOD;
document.querySelectorAll('#seg button').forEach(b=>b.classList.toggle('on',b.dataset.r==HR));
const bars=[],now=en?' (now)':' (nu)';
if(HR=='d'){for(let k=nw.day-29;k<=nw.day;k++){const a=dm[k];bars.push({l:(nw.day-k)%5==0?fd(k):'',t:fd(k,{weekday:'short'})+(k==nw.day?now:''),v:dif(a,k==nw.day?C:dm[k+1]),p:k==nw.day||a&&a[4]>0})}}
else if(HR=='m'){for(let m=cM-11;m<=cM;m++){const a=mm[m];bars.push({l:fm(m),t:fm(m,{month:'long',year:'numeric'})+(m==cM?now:''),v:dif(a,m==cM?C:mm[m+1]),p:m==cM||a&&a[4]>0})}}
else{const sn={};H.hours.forEach(x=>sn[x[0]]=x);const ni=nw.day*24+nw.hour;
 for(let k=ni-23;k<=ni;k++){const h=k%24,p2=x=>String(x).padStart(2,'0');bars.push({l:(ni-k)%3==0?p2(h):'',t:p2(h)+':00–'+p2((h+1)%24)+':00'+(k==ni?now:''),v:dif(sn[k],k==ni?C:sn[k+1]),p:k==ni})}}
drawBars(bars)}
function drawBars(bars){const en=LANG=='en';let mi=0,me=0,mg=0;bars.forEach(b=>{if(b.v){mi=Math.max(mi,b.v[0]);me=Math.max(me,b.v[1]);mg=Math.max(mg,b.v[2])}});
const W=640,G=62,N=bars.length,bw=(W-G)/N,top=8,hgt=138,sc=hgt/((mi+me)||1),y0=top+mi*sc,dp=HR=='h'?3:HR=='d'?2:1,op=' fill-opacity=".55"';
let o=`<line x1="${G}" x2="${W}" y1="${y0.toFixed(1)}" y2="${y0.toFixed(1)}" stroke="currentColor" stroke-opacity=".25"/>`;
bars.forEach((b,i)=>{const x=(G+i*bw+1).toFixed(1),w=(bw-2).toFixed(1),v=b.v;
 if(b.l){const last=i==N-1&&b.l.length>3;o+=`<text x="${(last?W-1:G+i*bw+bw/2).toFixed(1)}" y="166" font-size="10" text-anchor="${last?'end':'middle'}" fill="currentColor" fill-opacity=".6">${b.l}</text>`}
 if(!v)return;const tip=`${b.t} · ${en?'usage':'verbruik'} ${n(v[0]/1000,dp)} kWh · ${en?'return':'terug'} ${n(v[1]/1000,dp)} kWh`+(mg?` · gas ${n(v[2]/1000,dp)} m³`:'');
 o+=`<g><title>${tip}</title><rect x="${x}" y="${(y0-v[0]*sc).toFixed(1)}" width="${w}" height="${Math.max(v[0]*sc,v[0]?1:0).toFixed(1)}" fill="var(--use)"${b.p?op:''}/><rect x="${x}" y="${y0.toFixed(1)}" width="${w}" height="${Math.max(v[1]*sc,v[1]?1:0).toFixed(1)}" fill="var(--ret)"${b.p?op:''}/><rect x="${x}" y="${top}" width="${w}" height="${hgt}" fill="transparent"/></g>`});
const unit=x=>n(x/1000,x>=100000?0:x>=10000?1:2);
if(mi)o+=`<text x="${G-4}" y="${top+9}" text-anchor="end" font-size="10" fill="currentColor" fill-opacity=".6">${unit(mi)} kWh</text>`;
if(me)o+=`<text x="${G-4}" y="${top+hgt-2}" text-anchor="end" font-size="10" fill="currentColor" fill-opacity=".6">${unit(me)} kWh</text>`;
if(!mi&&!me)o+=`<text x="${(G+W)/2}" y="${top+hgt/2}" text-anchor="middle" font-size="12" fill="currentColor" fill-opacity=".5">${en?'No data yet':'Nog geen gegevens'}</text>`;
$('#hc').innerHTML=o;
$('#hg').classList.toggle('hide',!mg);$('#hgl').classList.toggle('hide',!mg);
if(mg){let g='';bars.forEach((b,i)=>{const v=b.v;if(!v||!v[2])return;const hg=v[2]/mg*56;g+=`<rect x="${(G+i*bw+1).toFixed(1)}" y="${(60-hg).toFixed(1)}" width="${(bw-2).toFixed(1)}" height="${hg.toFixed(1)}" fill="var(--gas)"${b.p?op:''}><title>${b.t} · gas ${n(v[2]/1000,3)} m³</title></rect>`});
 $('#hg').innerHTML=g+`<text x="${G-4}" y="10" text-anchor="end" font-size="10" fill="currentColor" fill-opacity=".6">${n(mg/1000,mg>=10000?1:3)} m³</text>`}}
function spark(){const el=$('#sp');if(!el||hist.length<2)return;const mx=Math.max(...hist,10),mn=Math.min(...hist,0),rg=mx-mn||1,w=300/(150-1);
const pts=hist.map((v,i)=>(i*w).toFixed(1)+','+(58-(v-mn)/rg*56).toFixed(1)).join(' ');const z=(58-(0-mn)/rg*56).toFixed(1);
el.innerHTML=`<line x1="0" x2="300" y1="${z}" y2="${z}" stroke="currentColor" stroke-opacity=".2" stroke-dasharray="3 3"/><polyline points="${pts}" fill="none" stroke="var(--acc)" stroke-width="1.5" vector-effect="non-scaling-stroke"/>`}

/* ---------- Info ---------- */
function vInfo(){
app.innerHTML=`<div id="inf"></div><div class="card"><h2>Acties</h2><div class="actions"><a class="btn sec" href="/telegram" target="_blank">Telegram JSON</a><a class="btn sec" href="/api/info" target="_blank">Info JSON</a><button class="danger" id="rb">Herstarten</button><button class="sec" id="rs">Herstart in veilige modus</button></div><div id="rbm"></div></div>
<div class="card"><h2>Debug: ruw telegram</h2><p class="mut">Vangt het eerstvolgende geldige telegram op zoals de meter het stuurt. Gebruikt alleen tijdens debuggen 2 KB geheugen.</p>
<div class="actions"><button class="sec" id="rw">Ruw telegram ophalen</button><button class="sec hide" id="rc">Kopiëren</button><button class="sec hide" id="rf">Geheugen vrijgeven</button></div><div id="rm"></div><pre id="rp" class="hide"></pre></div>`;
$('#rw').onclick=()=>{$('#rw').disabled=true;msg($('#rm'),'Wachten op volgend telegram...');let n=0;
const t=()=>fetch('/api/raw',{cache:'no-store'}).then(r=>r.text().then(x=>{if(r.status==200){$('#rm').innerHTML='';$('#rp').textContent=x;$('#rp').classList.remove('hide');$('#rc').classList.remove('hide');$('#rf').classList.remove('hide');$('#rw').disabled=false}else if(++n<30)setTimeout(t,1000);else{msg($('#rm'),'Geen geldig telegram ontvangen binnen 30 s.','bad');$('#rw').disabled=false}})).catch(e=>{msg($('#rm'),esc(e.message),'bad');$('#rw').disabled=false});t()};
$('#rc').onclick=()=>{const x=$('#rp').textContent;(navigator.clipboard?navigator.clipboard.writeText(x):Promise.reject()).then(()=>msg($('#rm'),'Gekopieerd.','ok')).catch(()=>{const r=document.createRange();r.selectNodeContents($('#rp'));getSelection().removeAllRanges();getSelection().addRange(r)})};
$('#rf').onclick=()=>api('/api/raw?free=1').then(()=>{$('#rp').classList.add('hide');$('#rc').classList.add('hide');$('#rf').classList.add('hide');msg($('#rm'),'Vrijgegeven.','ok')});
$('#rb').onclick=()=>{if(!confirm('ESP herstarten? (Start in normale modus, ook vanuit veilige modus.)'))return;post('/restart',{}).then(()=>waitReboot($('#rbm'))).catch(e=>msg($('#rbm'),esc(e.message),'bad'))};
$('#rs').onclick=()=>{if(!confirm('Herstarten in veilige modus? P1 uitlezing en MQTT data staan dan uit tot een normale herstart.'))return;post('/restart?safe=1',{}).then(()=>waitReboot($('#rbm'))).catch(e=>msg($('#rbm'),esc(e.message),'bad'))};
const T=(t,rows)=>`<div class="card"><h2>${t}</h2><table>${rows.map(r=>`<tr><td class="mut">${r[0]}</td><td class="r ${r[2]||''}">${r[1]}</td></tr>`).join('')}</table></div>`;
every(()=>api('/api/info').then(d=>{
const q=d.rssi>-60?'goed':d.rssi>-75?'redelijk':'zwak';
$('#inf').innerHTML='<div class="grid">'+
(()=>{$('#safe').classList.toggle('hide',!d.safe_mode);const c=d.last_crash;return T('Stabiliteit',[['Modus',d.safe_mode?'<span class="dot bad"></span>veilige modus':'<span class="dot ok"></span>normaal'],['Reden laatste start',esc(d.boot_reason)],['Crashes na elkaar',d.crash_count],['Laatste crash',c?esc(c.reason)+(c.meter_time?' <span class="mut">('+esc(c.meter_time)+')</span>':''):'geen'],...(c?[['Uptime bij crash',c.uptime?dur(c.uptime):'?'],['Vrij heap bij crash',c.free_heap?bytes(c.free_heap):'?']].concat(c.epc1&&c.epc1!='0x00000000'?[['epc1 / excvaddr','<span class="mono">'+c.epc1+' / '+c.excvaddr+'</span>'],['Stack','<span class="mono">'+esc(c.stack||'-')+'</span>']]:[]):[])])})()+

T('Systeem',[['Chip',esc(d.chip||'ESP8266')],['Firmware','v'+esc(d.version)+(d.latest_ha&&vcmp(d.latest_ha,d.version)>0?' <a href="/update" style="color:var(--bad)">→ v'+esc(d.latest_ha)+' beschikbaar</a>':'')],['Hostname',esc(d.hostname)+'.local'],['HA apparaat-ID','<span class="mono">'+esc(d.ha_device_id||'')+'</span>'],['Uptime',dur(d.uptime)],['Laatste reset',esc(d.reset_reason)],['Chip ID',d.chip_id],['CPU',d.cpu_mhz+' MHz'],['Core / SDK',esc(d.core)+' / '+esc(d.sdk).split('(')[0]],['Langste loop (10 s)',n(d.max_loop_us/1000,1)+' ms']])+
T('Geheugen',[['Vrij heap',bytes(d.heap_free)],['Grootste blok',bytes(d.heap_max_block)],['Fragmentatie',d.heap_frag+' %'],['Flash',bytes(d.flash_size)+(d.flash_config&&d.flash_config!=d.flash_size?' <span style="color:var(--bad)">(build: '+bytes(d.flash_config)+'!)</span>':'')],['Sketch',bytes(d.sketch_size)],['Vrij voor OTA',bytes(d.sketch_free)],['Bestandssysteem',bytes(d.fs_used)+' / '+bytes(d.fs_total)]])+
T('WiFi',[['SSID',esc(d.ssid)],['Signaal',d.rssi+' dBm ('+q+')'],['Kanaal',d.channel],['IP',d.ip],['Gateway',d.gateway],['DNS',d.dns],['MAC',d.mac],['BSSID',d.bssid],['Reconnects',d.wifi_reconnects]])+
T('MQTT',[['Status','<span class="dot '+(d.mqtt_connected?'ok':'bad')+'"></span>'+(d.mqtt_connected?'verbonden':'niet verbonden (rc='+d.mqtt_state+')')],['Broker',esc(d.mqtt_host)+':'+esc(d.mqtt_port)],['Root topic','<span class="mono">'+esc(d.mqtt_topic)+'</span>'],['Interval',d.interval/1000+' s'],['Laatste publicatie',age(d.last_publish_age)+' ('+d.last_publish_count+' topics)'],['Berichten verstuurd',d.mqtt_publishes],['Mislukt',d.mqtt_failures],['Verbindingen',d.mqtt_reconnects],['HA discovery',d.ha_discovery?'aan':'uit'],['DSMR poort',d.dsmr_port?'aan, poort '+d.dsmr_port_nr+' ('+d.dsmr_clients+' verbonden)':'uit'],['JSON topic',d.json_topic?'aan':'uit'],['HomeWizard API',d.hw_api?'<a href="/api/v1/data" target="_blank">aan</a>':'uit']])+
T('P1 meter',[['Meter tijd',mtime(d.meter_time)],['Laatste telegram',age(d.last_telegram_age)],['Geldige telegrammen',d.telegrams_ok],['CRC fouten',d.crc_errors+(d.telegrams_ok?' ('+n(100*d.crc_errors/(d.telegrams_ok+d.crc_errors),2)+' %)':'')],['Telegrammen begonnen / afgesloten',d.telegram_starts+' / '+d.telegram_ends],['Gemiste seconden (metertijd)',d.meter_skipped+(d.telegrams_ok?' ('+n(100*d.meter_skipped/(d.telegrams_ok+d.meter_skipped),1)+' %)':'')],['Interval min / max',d.interval_min+' / '+d.interval_max+' ms'],['DSMR versie',esc(d.dsmr_version)],['Meter ID','<span class="mono">'+esc(d.meter_id)+'</span>'],['Gasmeter ID','<span class="mono">'+esc(d.gas_id)+'</span>'+(d.gas_channel>1?' (M-Bus '+d.gas_channel+')':'')]])+
(()=>{const st=(on,lim,act)=>on?'<span class="dot '+(act?'bad':'ok')+'"></span>'+(act?'actief':'normaal')+' · grens '+lim:'uit',
 cnt=(c,l)=>c+(l?', laatst: '+mtime(l):''),r=[['Overbelasting',st(d.overload_limit,d.overload_limit+' A',d.overload_active)]];
 if(d.overload_limit)r.push(['Aantal keer overbelast',cnt(d.overload_count,d.overload_last)]);
 if(d.capacity||d.capacity_limit_w){r.push(['Capaciteitstarief',st(d.capacity_limit_w,n(d.capacity_limit_w/1000,2)+' kW',d.capacity_active)]);
  if(d.capacity_limit_w)r.push(['Aantal keer boven grens',cnt(d.capacity_count,d.capacity_last)])}
 return T('Waarschuwingen',r)})()+
(d.power_failures_seen?T('Stroomstoringen (lang)',d.power_failures.length?d.power_failures.slice().sort((a,b)=>a[0]<b[0]?1:-1).map(x=>[mtime(x[0]),dur(x[1])]):[['Geen','']]):'')+
'</div>';
}),5000)}

/* ---------- Instellingen ---------- */
function vSettings(){
app.innerHTML=`<div class="card"><h2>Algemeen</h2>
<label>MQTT update interval (seconden, 1–3600)</label><input type="number" id="iv" min="1" max="3600">
<div class="row"><div><div class="t">Home Assistant discovery</div><div class="s">Sensors automatisch aanmaken in Home Assistant</div></div><input type="checkbox" id="ha"></div>
<div class="row"><div><div class="t">DSMR netwerkpoort</div><div class="s" id="dps">Ruwe telegrammen voor de DSMR integratie van Home Assistant</div></div><input type="checkbox" id="dp"></div>
<div class="row"><div><div class="t">JSON topic</div><div class="s" id="jts">Alle waarden in één MQTT bericht, voor Node-RED, InfluxDB en Telegraf</div></div><input type="checkbox" id="jt"></div>
<div class="row"><div><div class="t">HomeWizard-compatibele API</div><div class="s">Lokale API op /api/v1/data voor evcc, laadpalen, omvormers en de HomeWizard integratie</div></div><input type="checkbox" id="hw"></div>
<div class="actions"><button id="s1" disabled>Opslaan</button></div><div id="m1"></div><p class="mut">Wordt direct actief, geen herstart nodig.</p></div>
<div class="card"><h2>Waarschuwingen</h2>
<label>Max. stroom per fase (A, 0 = uit)</label><input type="number" id="ol" min="0" max="100" step="1">
<p class="mut">Bijvoorbeeld 25 bij een 3×25 A aansluiting. Aan als een fase 10 seconden boven de grens zit, uit na 30 seconden minstens 1 A eronder. Home Assistant: binary sensor "Overload".</p>
<label>Capaciteitstarief: max. kwartiergemiddelde (kW, 0 = uit)</label><input type="number" id="cl" min="0" max="50" step="0.1">
<p class="mut">Alleen voor Belgische meters; nog niet getest op een echte meter. Home Assistant: binary sensor "Capacity Warning".</p>
<div class="actions"><button id="s6" disabled>Opslaan</button></div><div id="m6"></div></div>
<div class="card"><h2>MQTT broker</h2>
<label>Host</label><input type="text" id="mh" maxlength="63">
<label>Poort</label><input type="text" id="mp" maxlength="5">
<label>Gebruiker</label><input type="text" id="mu" maxlength="31" autocomplete="off">
<label>Wachtwoord</label><input type="password" id="mw" maxlength="31" autocomplete="new-password" placeholder="leeg = ongewijzigd">
<label>Root topic</label><input type="text" id="mt" maxlength="31">
<div class="actions"><button id="s2" disabled>Opslaan en herstarten</button></div><div id="m2"></div></div>
<div class="card"><h2>Apparaat</h2>
<label>Apparaatnaam (hostname, 3–31 tekens: a-z, 0-9, -)</label><input type="text" id="dn" maxlength="31" autocomplete="off">
<div class="actions"><button id="s5" disabled>Opslaan en herstarten</button></div><div id="m5"></div>
<p class="mut">Bereikbaar als <span class="mono" id="dnl"></span>. Ook de naam voor MQTT en Arduino OTA. Elke P1 meter in je netwerk moet een eigen naam hebben.</p></div>
<div class="card"><h2>Beveiliging</h2><p class="mut" id="pws">Laden...</p>
<label>Nieuw wachtwoord (8–32 tekens)</label><input type="password" id="pw1" maxlength="32" autocomplete="new-password">
<label>Herhaal wachtwoord</label><input type="password" id="pw2" maxlength="32" autocomplete="new-password">
<div class="actions"><button id="s3" disabled>Wachtwoord opslaan</button><button class="sec" id="s4" disabled>Wachtwoord verwijderen</button></div><div id="m3"></div>
<p class="mut">Geldt voor deze webinterface, de API en (na een herstart) Arduino OTA. Vergeten? Dan kun je de P1 meter alleen via USB opnieuw installeren met "wissen".</p></div>
<div class="card"><h2>Back-up en reset</h2>
<p class="mut">Sla de instellingen op als bestand, bijvoorbeeld voor een nieuw bordje. Wachtwoorden en WiFi worden niet opgeslagen.</p>
<div class="actions"><button class="sec" id="s7" disabled>Instellingen exporteren</button></div>
<label>Instellingen importeren (.json)</label><input type="file" id="imf" accept=".json,application/json">
<div class="row"><div><div class="t">Apparaatnaam ook overnemen</div><div class="s">Alleen als dit bordje het oude vervangt. Twee P1 meters met dezelfde naam werken niet naast elkaar.</div></div><input type="checkbox" id="imn"></div>
<div class="actions"><button id="s8" disabled>Importeren</button></div><div id="m7"></div>
<h2 style="margin-top:18px">Fabrieksinstellingen</h2>
<p class="mut">Instellingen wissen: MQTT, waarschuwingen, wachtwoord en opties terug naar standaard. WiFi en geschiedenis blijven, de P1 meter blijft bereikbaar op hetzelfde adres.</p>
<p class="mut">Alles wissen: ook WiFi, geschiedenis en bestanden. Daarna start de P1 meter een eigen WiFi-netwerk om opnieuw in te stellen, dus je moet in de buurt zijn.</p>
<p class="mut">De apparaatnaam en het Home Assistant apparaat-ID blijven in beide gevallen bewaard.</p>
<div class="actions"><button class="sec" id="s9" disabled>Instellingen wissen</button><button class="sec" id="s10" disabled style="color:var(--bad)">Alles wissen</button></div><div id="m8"></div></div>`;
api('/api/settings').then(d=>{['#s1','#s2','#s3','#s4','#s5','#s6','#s7','#s8','#s9','#s10'].forEach(b=>$(b).disabled=false);$('#ol').value=d.overload_a||0;$('#cl').value=(d.capacity_w||0)/1000;$('#dn').value=d.device_name;$('#dnl').textContent='http://'+d.device_name+'.local/';$('#pws').innerHTML=d.web_pass_set?'Er is een wachtwoord ingesteld (gebruiker: <b>'+esc(d.web_user)+'</b>).':'<b style="color:var(--bad)">Geen wachtwoord ingesteld.</b> Iedereen in je netwerk kan de P1 meter aanpassen of nieuwe firmware installeren.';$('#s4').classList.toggle('hide',!d.web_pass_set);$('#iv').value=d.interval;$('#ha').checked=d.ha_discovery;$('#dp').checked=d.dsmr_port;$('#jt').checked=d.json_topic;$('#hw').checked=d.hw_api;$('#jts').textContent='Alle waarden in één MQTT bericht op '+d.mqtt_topic+'/json, voor Node-RED, InfluxDB en Telegraf';$('#dps').textContent='Ruwe telegrammen op poort '+d.dsmr_port_nr+' voor de DSMR integratie van Home Assistant (verbinding: netwerk)';$('#mh').value=d.mqtt_host;$('#mp').value=d.mqtt_port;$('#mu').value=d.mqtt_user;$('#mt').value=d.mqtt_topic;if(d.mqtt_pass_set)$('#mw').placeholder=tr('•••••• (leeg = ongewijzigd)')}).catch(e=>msg($('#m1'),esc(e.message),'bad'));
$('#s1').onclick=()=>post('/api/settings',{interval:$('#iv').value,ha_discovery:$('#ha').checked?1:0,dsmr_port:$('#dp').checked?1:0,json_topic:$('#jt').checked?1:0,hw_api:$('#hw').checked?1:0}).then(()=>msg($('#m1'),'Opgeslagen.','ok')).catch(e=>msg($('#m1'),esc(e.message),'bad'));
$('#s7').onclick=()=>api('/api/settings').then(d=>{const o={p1meter_settings:1,firmware:$('#ver').textContent.trim(),exported:new Date().toISOString()};
['device_name','interval','ha_discovery','dsmr_port','json_topic','hw_api','overload_a','capacity_w','mqtt_host','mqtt_port','mqtt_user','mqtt_topic'].forEach(k=>o[k]=d[k]);
const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([JSON.stringify(o,null,2)],{type:'application/json'}));a.download='p1meter-settings-'+d.device_name+'-'+o.exported.slice(0,10)+'.json';document.body.appendChild(a);a.click();a.remove();
msg($('#m7'),'Geëxporteerd.','ok')}).catch(e=>msg($('#m7'),esc(e.message),'bad'));
$('#s8').onclick=()=>{const f=$('#imf').files[0];if(!f){msg($('#m7'),'Kies eerst een bestand.','bad');return}
f.text().then(t=>{let c;try{c=JSON.parse(t)}catch(e){c=null}if(!c||c.p1meter_settings!==1)throw new Error('Geen geldig P1 meter instellingenbestand.');
const p={},b=v=>v===true?1:v===false?0:v;['interval','ha_discovery','dsmr_port','json_topic','hw_api','overload_a','capacity_w'].forEach(k=>{if(c[k]!==undefined)p[k]=b(c[k])});
['mqtt_host','mqtt_port','mqtt_user','mqtt_topic'].forEach(k=>{if(c[k])p[k]=c[k]});if($('#imn').checked&&c.device_name)p.device_name=c.device_name;
if(!confirm('Instellingen importeren? De ESP herstart als MQTT of de naam verandert. Wachtwoorden blijven ongewijzigd.'))return;
return post('/api/settings',p).then(d=>d.restart?waitReboot($('#m7')):(msg($('#m7'),'Geïmporteerd.','ok'),setTimeout(()=>location.reload(),1200)))}).catch(e=>msg($('#m7'),esc(e.message),'bad'))};
$('#s9').onclick=()=>{if(!confirm('Alle instellingen wissen? WiFi en geschiedenis blijven. De ESP herstart.'))return;post('/api/reset',{mode:'settings'}).then(()=>waitReboot($('#m8'))).catch(e=>msg($('#m8'),esc(e.message),'bad'))};
$('#s10').onclick=()=>{if(!confirm('ALLES wissen, ook WiFi en geschiedenis? Daarna moet je de P1 meter ter plekke opnieuw instellen via zijn eigen WiFi-netwerk.'))return;
if(!confirm('Zeker weten? Dit kan niet ongedaan worden gemaakt.'))return;post('/api/reset',{mode:'all'}).then(()=>msg($('#m8'),'Gewist. De P1 meter start nu een eigen WiFi-netwerk om opnieuw in te stellen.','ok')).catch(e=>msg($('#m8'),esc(e.message),'bad'))};
$('#s6').onclick=()=>{const a=parseInt($('#ol').value||'0',10),w=Math.round(parseFloat(String($('#cl').value||'0').replace(',','.'))*1000);
if(!(a>=0&&a<=100)||!(w>=0&&w<=50000)){msg($('#m6'),'Ongeldige waarde.','bad');return}
post('/api/settings',{overload_a:a,capacity_w:w}).then(()=>msg($('#m6'),'Opgeslagen.','ok')).catch(e=>msg($('#m6'),esc(e.message),'bad'))};
$('#s5').onclick=()=>{const v=$('#dn').value.trim().toLowerCase();if(!/^[a-z0-9][a-z0-9-]{1,29}[a-z0-9]$/.test(v)){msg($('#m5'),'Gebruik 3–31 tekens: a-z, 0-9 en -, niet beginnen of eindigen met -.','bad');return}
if(!confirm('Apparaatnaam wijzigen naar '+v+'? De P1 meter herstart.'))return;post('/api/settings',{device_name:v}).then(d=>d.restart?waitReboot($('#m5')):msg($('#m5'),'Niets gewijzigd.','ok')).catch(e=>msg($('#m5'),esc(e.message),'bad'))};
$('#s3').onclick=()=>{const a=$('#pw1').value,b=$('#pw2').value;if(a.length<8){msg($('#m3'),'Minimaal 8 tekens.','bad');return}if(a!==b){msg($('#m3'),'De wachtwoorden zijn niet gelijk.','bad');return}
post('/api/settings',{web_pass:a}).then(()=>{msg($('#m3'),'Opgeslagen. Je browser vraagt nu om in te loggen (gebruiker: admin).','ok');setTimeout(()=>location.reload(),1500)}).catch(e=>msg($('#m3'),esc(e.message),'bad'))};
$('#s4').onclick=()=>{if(!confirm('Wachtwoord verwijderen? Dan kan iedereen in je netwerk de P1 meter weer aanpassen.'))return;post('/api/settings',{web_pass:''}).then(()=>{msg($('#m3'),'Verwijderd.','ok');setTimeout(()=>location.reload(),1000)}).catch(e=>msg($('#m3'),esc(e.message),'bad'))};
$('#s2').onclick=()=>{if(!confirm('MQTT instellingen opslaan? De ESP herstart bij wijzigingen.'))return;post('/api/settings',{mqtt_host:$('#mh').value,mqtt_port:$('#mp').value,mqtt_user:$('#mu').value,mqtt_pass:$('#mw').value,mqtt_topic:$('#mt').value}).then(d=>d.restart?waitReboot($('#m2')):msg($('#m2'),'Niets gewijzigd.','ok')).catch(e=>msg($('#m2'),esc(e.message),'bad'))};
}

/* ---------- Bestanden ---------- */
function vFiles(){
app.innerHTML=`<div class="card"><h2>Bestandssysteem (LittleFS)</h2><div class="bar"><div id="fu"></div></div><p class="mut" id="ft"></p>
<table><thead><tr><th>Naam</th><th class="r">Grootte</th><th></th></tr></thead><tbody id="fl"></tbody></table></div>
<div class="card"><h2>Uploaden</h2><input type="file" id="ff"><div class="actions"><button id="fb">Upload</button></div><div class="bar" style="margin-top:10px"><div id="fp"></div></div><div id="fm"></div><p class="mut">Max. 31 tekens per bestandsnaam (inclusief /).</p></div>`;
const load=()=>api('/api/fs/list').then(d=>{
$('#fu').style.width=(d.total?100*d.used/d.total:0)+'%';$('#ft').textContent=bytes(d.used)+' van '+bytes(d.total)+' gebruikt';
$('#fl').innerHTML=d.files.length?d.files.map(f=>{const u=encodeURIComponent(f.name);return`<tr><td class="mono"><a href="/api/fs/file?path=${u}" target="_blank">${esc(f.name)}</a></td><td class="r">${bytes(f.size)}</td><td class="r"><a class="btn sec" href="/api/fs/file?path=${u}&download=1">&#8595;</a> <button class="sec" data-del="${esc(f.name)}">&#10005;</button></td></tr>`}).join(''):'<tr><td colspan="3" class="mut">Geen bestanden</td></tr>';
}).catch(e=>msg($('#fm'),esc(e.message),'bad'));
$('#fl').onclick=e=>{const p=e.target.dataset.del;if(!p||!confirm('Verwijder '+p+'?'))return;post('/api/fs/delete',{path:p}).then(load).catch(e=>msg($('#fm'),esc(e.message),'bad'))};
$('#fb').onclick=()=>{const f=$('#ff').files[0];if(!f)return;if(f.name.length>30){msg($('#fm'),'Bestandsnaam te lang.','bad');return}
$('#fb').disabled=true;xhrUpload('/api/fs/upload',f,'file',p=>$('#fp').style.width=p*100+'%').then(()=>{msg($('#fm'),'Geüpload: '+esc(f.name),'ok');load()}).catch(e=>msg($('#fm'),esc(e.message),'bad')).finally(()=>{$('#fb').disabled=false})};
load()}

/* ---------- Update ---------- */
function vcmp(a,b){a=a.split('.').map(Number);b=b.split('.').map(Number);for(let i=0;i<3;i++){const d=(a[i]||0)-(b[i]||0);if(d)return d}return 0}
function vUpdate(){
app.innerHTML=`<div class="card"><h2>Firmware</h2><div id="us">Laden...</div><div id="gh"></div>
<div id="ha"></div>
<p class="mut">De versiecheck doet je browser rechtstreeks bij GitHub, of Home Assistant via MQTT; de ESP zelf maakt geen verbinding met internet.</p></div>
<div class="card"><h2>Update via .bin bestand</h2><input type="file" id="bf" accept=".bin"><div class="actions"><button id="bb">Upload en installeer</button></div><div class="bar" style="margin-top:10px"><div id="bp"></div></div><div id="bm"></div>
<p class="mut">Arduino IDE: Sketch &rarr; Export Compiled Binary. PlatformIO: .pio/build/d1_mini/firmware.bin</p></div>`;
api('/update/check').then(d=>{
$('#us').innerHTML=`<div class="msg">Huidige versie: <b>v${esc(d.current)}</b></div>`;
if(d.latest_ha){const nh=vcmp(d.latest_ha,d.current)>0;$('#ha').innerHTML=`<div class="msg ${nh?'bad':'ok'}">Volgens Home Assistant: ${nh?'nieuwe versie <b>v'+esc(d.latest_ha)+'</b>':'up-to-date (v'+esc(d.latest_ha)+')'}</div>`}
fetch('https://api.github.com/repos/'+d.repo+'/releases/latest').then(r=>r.ok?r.json():Promise.reject()).then(g=>{
const v=String(g.tag_name||'').replace(/^v/i,''),nw=vcmp(v,d.current)>0,as=(g.assets||[]).filter(a=>/\.bin$/i.test(a.name)&&!/merged/i.test(a.name)),pf=d.platform||'esp8266',bin=as.find(a=>a.name.toLowerCase().includes(pf))||(pf=='esp8266'?as.find(a=>a.name=='firmware.bin'):null);
$('#gh').innerHTML=`<div class="msg ${nw?'bad':'ok'}">${nw?'Nieuwe versie beschikbaar: <b>v'+esc(v)+'</b>':'Up-to-date (laatste release: v'+esc(v)+')'}</div>`+
`<div class="actions">${bin?`<a class="btn${nw?'':' sec'}" href="${esc(bin.browser_download_url)}">Download ${esc(bin.name)}</a>`:''}<a class="btn sec" href="${esc(g.html_url)}" target="_blank">Release notes</a></div>`+
(nw&&bin?'<p class="mut">Download het bestand en upload het hieronder.</p>':'')}).catch(()=>{$('#gh').innerHTML='<div class="msg">Kon GitHub niet bereiken (of er is nog geen release).</div>'})});
$('#bb').onclick=()=>{const f=$('#bf').files[0];if(!f)return;if(!confirm('Firmware '+f.name+' installeren?'))return;$('#bb').disabled=true;
xhrUpload('/update/upload',f,'firmware',p=>$('#bp').style.width=p*100+'%').then(()=>waitReboot($('#bm'))).catch(e=>{msg($('#bm'),esc(e.message),'bad');$('#bb').disabled=false})};
}

/* ---------- Router ---------- */
const views={'/':vDash,'/info':vInfo,'/settings':vSettings,'/files':vFiles,'/update':vUpdate};
function route(){clearInterval(timer);let p=location.pathname.replace(/\/$/,'')||'/';(views[p]||vDash)();
document.querySelectorAll('nav a').forEach(a=>a.classList.toggle('on',a.getAttribute('href')==p))}
document.querySelector('nav').onclick=e=>{const a=e.target.closest('a');if(!a)return;e.preventDefault();history.pushState(0,'',a.getAttribute('href'));route()};
window.onpopstate=route;
api('/version').then(v=>$('#ver').textContent='v'+v).catch(()=>{});
// Update-balk: eerst wat Home Assistant via MQTT doorgaf, anders de browser zelf bij GitHub (6 uur onthouden)
function updBanner(){api('/update/check').then(d=>{$('#noauth').classList.toggle('hide',d.auth!==false);const show=v=>{if(v&&vcmp(v,d.current)>0){$('#updv').textContent='v'+v;$('#upd').classList.remove('hide')}};
if(d.latest_ha){show(d.latest_ha);return}
let c=null;try{c=JSON.parse(localStorage.getItem('p1gh')||'null')}catch(e){}
if(c&&Date.now()-c.t<216e5){show(c.v);return}
fetch('https://api.github.com/repos/'+d.repo+'/releases/latest').then(r=>r.ok?r.json():Promise.reject()).then(g=>{const v=String(g.tag_name||'').replace(/^v/i,'');try{localStorage.setItem('p1gh',JSON.stringify({t:Date.now(),v}))}catch(e){}show(v)}).catch(()=>{})}).catch(()=>{})}
updBanner();
route();
if(LANG=='en')trNode(document.body);
</script></body></html>)rawliteral";
