"""HTML for the screen page, the admin site and the code page."""
from datetime import datetime
from html import escape
from zoneinfo import available_timezones
from .sprites import CHARACTERS

L = {
 'en': dict(sim='Screen', admin='Settings', feed='Feed', pet='Cuddle', double='Double click a button for the menu',
            name='Your name', name_hint='So your friend knows who you are', birthday='My birthday',
            birthday_hint='On that day there is a special birthday view', message='Start message',
            message_hint='Shown the very first time. Empty: "Hello [name]!"',
            who='Choose your companion', reborn='Choosing a new companion starts again from the egg. Continue?',
            lang='Language', zone='Time zone', zone_auto="The computer's own", vac='Vacation mode',
            vac_hint='Nothing changes while you are away: no hunger, no longing, no growing',
            vac_days='Days (empty: 28)', until='On until', sleep='Night sleep', from_='Falls asleep', to='Wakes up',
            place='Town for the weather', place_hint='Forecast from SMHI, Nordic area only. Town lookup by Open-Meteo.',
            found='Forecast for', unknown='Town not found',
            wfail="No forecast. Check the internet, or the town is outside SMHI's area.",
            ics='Calendar link (ICS)', ics_hint='Paste the secret or public .ics address of your calendar',
            events='events in the coming week', cfail='Could not read the calendar link',
            training='Training (Intervals.icu, optional)', key='API key', key_saved='A key is saved. Leave empty to keep it.',
            key_hint='From Settings → Developer Settings on intervals.icu. 40 minutes of training = one meal.',
            forget='Remove the key', tok='Connected', tfail='Could not log in', save='Save', saved='Saved',
            dates='Dates to remember', date='Date', what='What is it?', yearly='Every year', add='Add', remove='Remove',
            wifi='Wi-Fi', network='Network name', password='Password', connect='Connect',
            wifi_hint='The TVgotchi network disappears while it connects. If it fails, it comes back.',
            gift='Before you give it away', arm='Make the next start the real one', disarm='Cancel',
            armed='Ready. Shut down now. The next start is a new egg with your settings.',
            arm_hint='Keeps your settings. Erases the life, your code and your Wi-Fi.',
            off='Shut down', off_ask='Shut down now?', reset='Reset everything',
            reset_ask='Erase everything: companion, settings, dates, code and Wi-Fi?',
            code='Code', choose='Choose a code', choose_hint='At least 4 characters. You need it to open this page.',
            login='Enter your code', open='Open', wrong='Wrong code', wait='Too many tries. Wait a minute.',
            test='Test controls', upd='Update', ver='Installed version', check='Check for update', install='Update now',
            latest='You have the newest version.', avail='Version {v} is available.', noweb='Could not reach GitHub. Check the internet.',
            installing='Updating. This takes a few minutes, do not unplug.', ufail='The update failed. Try again.',
            only_pi='Installing only works on the TVgotchi itself.', install_ask='Update now?', hour='+1 hour', day='+1 day', news='💬 Messages', offline='📶 No Wi-Fi',
            star='Star', astronaut='Astronaut', planet='Planet', dog='Space dog'),
 'es': dict(sim='Pantalla', admin='Ajustes', feed='Dar de comer', pet='Mimar', double='Doble clic en un botón para el menú',
            name='Tu nombre', name_hint='Para que sepa quién eres', birthday='Mi cumpleaños',
            birthday_hint='Ese día hay una vista especial de cumpleaños', message='Mensaje de inicio',
            message_hint='Se muestra la primera vez. Vacío: «¡Hola [nombre]!»',
            who='Elige tu compañía', reborn='Al cambiar, vuelve a empezar desde el huevo. ¿Continuar?',
            lang='Idioma', zone='Zona horaria', zone_auto='La del ordenador', vac='Modo vacaciones',
            vac_hint='Nada cambia mientras no estás: ni hambre, ni ganas de mimos, ni crecer',
            vac_days='Días (vacío: 28)', until='Activado hasta', sleep='Sueño nocturno', from_='Se duerme', to='Se despierta',
            place='Ciudad para el tiempo', place_hint='Pronóstico de SMHI, solo zona nórdica. Búsqueda de ciudad por Open-Meteo.',
            found='Pronóstico para', unknown='Ciudad no encontrada',
            wfail='Sin pronóstico. Revisa internet, o la ciudad está fuera de la zona de SMHI.',
            ics='Enlace de calendario (ICS)', ics_hint='Pega la dirección .ics de tu calendario',
            events='eventos en la próxima semana', cfail='No se pudo leer el calendario',
            training='Entrenamiento (Intervals.icu, opcional)', key='Clave API', key_saved='Hay una clave guardada. Déjalo vacío para mantenerla.',
            key_hint='En Settings → Developer Settings de intervals.icu. 40 minutos de entreno = una comida.',
            forget='Borrar la clave', tok='Conectado', tfail='No se pudo acceder', save='Guardar', saved='Guardado',
            dates='Fechas para recordar', date='Fecha', what='¿Qué es?', yearly='Cada año', add='Añadir', remove='Borrar',
            wifi='Wifi', network='Nombre de la red', password='Contraseña', connect='Conectar',
            wifi_hint='La red TVgotchi desaparece mientras se conecta. Si falla, vuelve.',
            gift='Antes de regalarlo', arm='Que el próximo arranque sea el de verdad', disarm='Cancelar',
            armed='Listo. Apágalo ahora. El próximo arranque será un huevo nuevo con tus ajustes.',
            arm_hint='Guarda tus ajustes. Borra la vida, tu código y tu wifi.',
            off='Apagar', off_ask='¿Apagar ahora?', reset='Borrar todo',
            reset_ask='¿Borrar todo: compañía, ajustes, fechas, código y wifi?',
            code='Código', choose='Elige un código', choose_hint='Mínimo 4 caracteres. Lo necesitas para abrir esta página.',
            login='Escribe tu código', open='Entrar', wrong='Código incorrecto', wait='Demasiados intentos. Espera un minuto.',
            test='Pruebas', upd='Actualizar', ver='Versión instalada', check='Buscar actualización', install='Actualizar ahora',
            latest='Ya tienes la última versión.', avail='Hay versión {v}.', noweb='No se pudo conectar con GitHub. Revisa internet.',
            installing='Actualizando. Tarda unos minutos, no lo desenchufes.', ufail='La actualización ha fallado. Inténtalo de nuevo.',
            only_pi='Instalar solo funciona en el propio TVgotchi.', install_ask='¿Actualizar ahora?', hour='+1 hora', day='+1 día', news='💬 Mensajes', offline='📶 Sin wifi',
            star='Estrella', astronaut='Astronauta', planet='Planeta', dog='Perro espacial'),
}

CSS = """
*{box-sizing:border-box}
body{margin:0;min-height:100vh;font:16px/1.5 system-ui,sans-serif;color:#f4f1ff;
 background:radial-gradient(1px 1px at 20% 30%,#fff,transparent),radial-gradient(1px 1px at 70% 15%,#fff,transparent),
 radial-gradient(1.5px 1.5px at 85% 60%,#fff,transparent),radial-gradient(1px 1px at 40% 80%,#fff,transparent),
 radial-gradient(1px 1px at 10% 70%,#fff,transparent),linear-gradient(170deg,#0d0b24,#241845 60%,#3b1d52)}
body:before{content:"";display:block;height:6px;background:linear-gradient(90deg,#e40303,#ff8c00,#ffed00,#008026,#2a5bff,#8b2bb0)}
main{max-width:600px;margin:auto;padding:20px 16px 48px}
nav{display:flex;justify-content:space-between;align-items:center}
h1{margin:0;font-size:1.5rem;letter-spacing:.04em}
a{color:#c9b8ff}
.card{margin-top:18px;padding:18px;border-radius:20px;background:#ffffff12;border:1px solid #ffffff22}
.screen{display:block;width:100%;height:auto;aspect-ratio:264/176;box-sizing:content-box;max-width:calc(100% - 20px);image-rendering:pixelated;background:#fff;border:10px solid #111;border-radius:14px}
.row{display:flex;gap:12px;margin-top:14px}
.row form{flex:1;display:flex}
button{width:100%;padding:14px;border:0;border-radius:14px;font:600 1rem system-ui;color:#170f30;
 background:linear-gradient(135deg,#ffd36e,#ff8fc7);cursor:pointer}
button.small{padding:8px;background:#ffffff1c;color:#f4f1ff}
label.title{display:block;font-weight:600;margin-bottom:8px}
input[type=text],input[type=url],input[type=date],input[type=time],input[type=password],input[type=number],select,textarea{width:100%;padding:12px;border-radius:12px;border:1px solid #ffffff33;background:#0d0b2499;color:#fff;font-size:1rem}
.hint{color:#bfb6dd;font-size:.85rem;margin:6px 0 0}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.pick input{position:absolute;opacity:0}
.pick span{display:block;padding:8px;border-radius:16px;border:2px solid #ffffff22;text-align:center;cursor:pointer}
.pick img{width:100%;image-rendering:pixelated;border-radius:8px;background:#fff}
.pick input:checked+span{border-color:#ffd36e;background:#ffd36e22}
.pick input:focus-visible+span{outline:2px solid #fff}
.toggle{display:flex;gap:12px;align-items:center;font-weight:600}
.toggle input{width:22px;height:22px;accent-color:#ff8fc7}
.danger{background:#ff7a7a}
textarea{font-family:inherit;resize:vertical}
.ok{color:#8ff0b0;font-weight:600}
.bad{color:#ffb4b4;font-size:.85rem}
.list{display:flex;gap:10px;align-items:center;justify-content:space-between;padding:8px 0;border-bottom:1px solid #ffffff22}
.list button{width:auto}
.stack{display:flex;flex-direction:column;gap:10px;margin-top:12px}
.cols>.card{break-inside:avoid}
@media(min-width:800px){
 main.wide{max-width:960px}
 .cols{columns:2;column-gap:18px}
 .cols>.card{display:inline-block;width:100%;vertical-align:top}
}
"""

def _page(lang, body, link='', label='', wide=False):
    nav = f'<a href="{link}">{label}</a>' if link else ''
    return (f'<!doctype html><html lang="{lang}"><meta charset="utf-8">'
            '<meta name="viewport" content="width=device-width,initial-scale=1">'
            f'<title>TVgotchi</title><style>{CSS}</style><main{' class="wide"' if wide else ''}><nav><h1>✦ TVgotchi</h1>{nav}</nav>{body}</main></html>')

def code_page(language, choosing, error=''):
    t = L[language]
    action = '/code' if choosing else '/login'
    note = f'<p class="bad">{t[error]}</p>' if error else ''
    hint = f'<p class="hint">{t["choose_hint"]}</p>' if choosing else ''
    body = (f'<form class="card stack" method="post" action="{action}">'
            f'<label class="title" for="code">{t["choose"] if choosing else t["login"]}</label>'
            f'<input type="password" id="code" name="code" minlength="4" maxlength="32" required autofocus '
            f'autocomplete="{"new-password" if choosing else "current-password"}">{hint}{note}'
            f'<button>{t["open"]}</button></form>')
    return _page(language, body)

SCRIPT = """<script>
const screen_=document.getElementById('screen');let frame=0,timer,last;
function show(){const i=new Image();i.onload=()=>screen_.src=i.src;i.src='/screen.png?frame='+frame+'&t='+Date.now()}
setInterval(()=>{frame=(frame+1)%3;show()},3000);
const send=p=>fetch('/'+p,{method:'POST'}).then(show);
document.querySelectorAll('[data-side]').forEach(b=>b.onclick=()=>{
 const side=b.dataset.side;
 if(timer&&last===side){clearTimeout(timer);timer=null;send('double');return}
 if(timer){clearTimeout(timer);send(last)}
 last=side;timer=setTimeout(()=>{timer=null;send(side)},450)});
document.querySelectorAll('[data-test]').forEach(b=>b.onclick=()=>send(b.dataset.test));
</script>"""

def simulator(st, on_pi=False):
    t = L[st['language']]
    tests = '' if on_pi else (
        f'<div class="card"><p class="hint">{t["test"]}</p><div class="row">'
        + ''.join(f'<button class="small" data-test="{p}">{t[k]}</button>'
                  for p, k in (('skip/hour', 'hour'), ('skip/day', 'day'), ('news', 'news'), ('offline', 'offline')))
        + '</div></div>')
    body = (f'<div class="card"><img class="screen" id="screen" src="/screen.png" width="264" height="176" alt="TVgotchi">'
            f'<div class="row"><button data-side="left">💜 {t["pet"]}</button>'
            f'<button data-side="right">🍓 {t["feed"]}</button></div>'
            f'<p class="hint">{t["double"]}</p></div>{tests}{SCRIPT}')
    return _page(st['language'], body, '/admin', '⚙ ' + t['admin'])

def _field(t, name, label, control, hint=''):
    hint = f'<p class="hint">{hint}</p>' if hint else ''
    return f'<div class="card"><label class="title" for="{name}">{label}</label>{control}{hint}</div>'

def _status(ok, good, bad):
    return f'<p class="ok">✓ {good}</p>' if ok == 'ok' else f'<p class="bad">{bad}</p>' if ok else ''

def _button_form(action, label, ask='', cls='', fields=''):
    confirm = f' data-ask="{escape(ask)}"' if ask else ''
    return (f'<form class="stack" method="post" action="{action}"{confirm}>{fields}'
            f'<button class="{cls}">{label}</button></form>')

def _main_form(t, s):
    picks = ''.join(
        f'<label class="pick"><input type="radio" name="character" value="{c}"'
        f'{" checked" if c == s["character"] else ""}><span><img src="/preview/{c}.png" alt="">{t[c]}</span></label>'
        for c in CHARACTERS)
    languages = ''.join(f'<option value="{v}"{" selected" if v == s["language"] else ""}>{n}</option>'
                        for v, n in (('en', 'English'), ('es', 'Español')))
    zones = f'<option value="">{t["zone_auto"]}</option>' + ''.join(
        f'<option{" selected" if z == s["timezone"] else ""}>{z}</option>'
        for z in sorted(available_timezones()) if '/' in z)
    until = ''
    if s['vacation'] and s['vacation_until']:
        until = f'<p class="ok">✓ {t["until"]} {datetime.fromtimestamp(s["vacation_until"]):%Y-%m-%d}</p>'
    weather = _status(s['weather_status'], f'{t["found"]} {escape(s["place_name"])}',
                      t['unknown'] if s['weather_status'] == 'unknown' else t['wfail'])
    calendar = _status(s['calendar_status'], f'{s["event_count"]} {t["events"]}', t['cfail'])
    forget = (f'<p class="hint">{t["key_saved"]}</p><label class="toggle">'
              f'<input type="checkbox" name="forget_key" value="1">{t["forget"]}</label>') if s['has_key'] else ''
    text = lambda name, value, extra='': f'<input type="text" id="{name}" name="{name}" value="{escape(value)}" {extra}>'
    return (
        f'<form method="post" action="/admin" id="f" data-current="{s["character"]}" data-reborn="{escape(t["reborn"])}"><div class="cols">'
        + _field(t, 'name', t['name'], text('name', s['name'], 'maxlength="20"'), t['name_hint'])
        + _field(t, 'birthday', '🎂 ' + t['birthday'],
                 f'<input type="date" id="birthday" name="birthday" value="{s["birthday"]}">', t['birthday_hint'])
        + _field(t, 'startup_message', t['message'],
                 f'<textarea id="startup_message" name="startup_message" maxlength="120" rows="3">'
                 f'{escape(s["startup_message"])}</textarea>', t['message_hint'])
        + f'<div class="card"><label class="title">{t["who"]}</label><div class="grid">{picks}</div></div>'
        + _field(t, 'language', t['lang'], f'<select id="language" name="language">{languages}</select>')
        + _field(t, 'timezone', '🕒 ' + t['zone'], f'<select id="timezone" name="timezone">{zones}</select>')
        + f'<div class="card"><label class="toggle"><input type="checkbox" name="vacation" value="1"'
          f'{" checked" if s["vacation"] else ""}>🏖 {t["vac"]}</label><p class="hint">{t["vac_hint"]}</p>'
          f'<input type="number" name="vacation_days" min="1" max="365" placeholder="{t["vac_days"]}">{until}</div>'
        + f'<div class="card"><label class="title">🌙 {t["sleep"]}</label><div class="row">'
          f'<label style="flex:1">{t["from_"]}<input type="time" name="sleep_from" value="{s["sleep_from"]}"></label>'
          f'<label style="flex:1">{t["to"]}<input type="time" name="sleep_to" value="{s["sleep_to"]}"></label></div></div>'
        + _field(t, 'place', t['place'], text('place', s['place'], 'maxlength="80"') + weather, t['place_hint'])
        + _field(t, 'ics_url', t['ics'],
                 f'<input type="url" id="ics_url" name="ics_url" value="{escape(s["ics_url"].replace("webcal://", "https://"))}">'
                 + calendar, t['ics_hint'])
        + _field(t, 'intervals_key', '🏃 ' + t['training'],
                 f'<input type="password" id="intervals_key" name="intervals_key" autocomplete="off" placeholder="{t["key"]}">'
                 + forget + _status(s['training_status'], t['tok'], t['tfail']), t['key_hint'])
        + f'</div><div class="row"><button>{t["save"]}</button></div></form>')

def _dates(t, dates):
    rows = ''.join(
        f'<form class="list" method="post" action="/dates/delete"><span><b>{d["day"][5:] if d["yearly"] else d["day"]}</b> '
        f'{escape(d["text"])}{" ↻" if d["yearly"] else ""}</span><input type="hidden" name="id" value="{d["id"]}">'
        f'<button class="small">{t["remove"]}</button></form>' for d in dates)
    return (f'<div class="card"><label class="title">{t["dates"]}</label>{rows}'
            f'<form class="stack" method="post" action="/dates/add">'
            f'<input type="date" name="day" aria-label="{t["date"]}" required>'
            f'<input type="text" name="text" maxlength="60" placeholder="{t["what"]}" required>'
            f'<label class="toggle"><input type="checkbox" name="yearly" value="1" checked>{t["yearly"]}</label>'
            f'<button>{t["add"]}</button></form></div>')

def _wifi(t, networks):
    options = ''.join(f'<option value="{escape(n)}">' for n in networks)
    return (f'<div class="card"><label class="title">📶 {t["wifi"]}</label><form class="stack" method="post" action="/wifi">'
            f'<input type="text" name="ssid" list="nets" placeholder="{t["network"]}" required><datalist id="nets">{options}</datalist>'
            f'<input type="password" name="password" placeholder="{t["password"]}">'
            f'<button>{t["connect"]}</button></form><p class="hint">{t["wifi_hint"]}</p></div>')

def _update(t, u):
    state = u['state']
    out = f'<p class="hint">{t["ver"]}: {escape(u["current"])}</p>'
    if state == 'installing':
        return out + f'<p class="ok">{t["installing"]}</p><script>setTimeout(()=>location.reload(),15000)</script>'
    if state == 'latest':
        out += f'<p class="ok">✓ {t["latest"]}</p>'
    elif state in ('offline', 'failed'):
        out += f'<p class="bad">{t["noweb" if state == "offline" else "ufail"]}</p>'
    elif state == 'available':
        out += f'<p class="ok">{t["avail"].format(v=escape(u["version"]))}</p>'
        if u['can_install']:
            return out + _button_form('/update/install', t['install'], t['install_ask'])
        out += f'<p class="hint">{t["only_pi"]}</p>'
    return out + _button_form('/update/check', t['check'])

def admin(s, saved=False, networks=None, on_pi=False, updates=None):
    t = L[s['language']]
    if s['armed']:
        gift = (f'<p class="ok">✓ {t["armed"]}</p>'
                + _button_form('/arm', t['disarm'], cls='small', fields='<input type="hidden" name="on" value="">'))
    else:
        gift = (f'<p class="hint">{t["arm_hint"]}</p>'
                + _button_form('/arm', '🎁 ' + t['arm'], fields='<input type="hidden" name="on" value="1">'))
    body = (
        (f'<p class="ok">✓ {t["saved"]}</p>' if saved else '')
        + _main_form(t, s) + '<div class="cols">' + _dates(t, s['dates'])
        + (_wifi(t, networks) if networks is not None else '')
        + (f'<div class="card" id="update"><label class="title">{t["upd"]}</label>{_update(t, updates)}</div>'
           if updates else '')
        + f'<div class="card"><label class="title">{t["gift"]}</label>{gift}</div>'
        + '<div class="card">' + _button_form('/shutdown', '⏻ ' + t['off'], t['off_ask'])
        + _button_form('/reset', t['reset'], t['reset_ask'], 'danger') + '</div></div>'
        + "<script>const f=document.getElementById('f');f.onsubmit=()=>f.elements.character.value===f.dataset.current"
          "||confirm(f.dataset.reborn);document.querySelectorAll('[data-ask]').forEach("
          "x=>x.onsubmit=()=>confirm(x.dataset.ask))</script>")
    if on_pi:        # hand over the phone's time, used only if the Pi has no internet time
        body += "<script>fetch('/clock',{method:'POST',body:new URLSearchParams({now:Date.now()/1000})})</script>"
    return _page(s['language'], body, '/', '📺 ' + t['sim'], wide=True)
