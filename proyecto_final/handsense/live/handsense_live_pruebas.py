#!/usr/bin/env python3
import os, sys, termios, threading, time, re, json
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
from collections import deque
port=sys.argv[1] if len(sys.argv)>1 else '/dev/ttyACM0'
state={'connected':False,'error':'','last':0,'F':0,'C':0,'fusion':0,'inc':0,'LED_F':0,'LED_C':0,'estado':'ESPERANDO','evento':'NINGUNO','raw_flex':None,'raw_contacto':None,'feedback':'—'}
history=deque(maxlen=120); raw_history=deque(maxlen=120); lock=threading.Lock()
def parse(line):
    with lock:
        m=re.search(r'ADC raw/mV flex=(\d+)/\d+ contacto=(\d+)/\d+',line)
        if m:
            state.update(raw_flex=int(m[1]),raw_contacto=int(m[2]),last=time.time()); raw_history.append([int(m[1]),int(m[2])])
        m=re.search(r'SENAL NO EVALUABLE raw_flex=(\d+) \(\d+ mV\) raw_contacto=(\d+) \(\d+ mV\) estado=(\w+)',line)
        if m:
            state.update(raw_flex=int(m[1]),raw_contacto=int(m[2]),estado=m[3],last=time.time(),valid=False); raw_history.append([int(m[1]),int(m[2])])
        m=re.search(r'F=(\d+) C=(\d+) estado=(\w+) evento=(\w+) fusion=(\d+) flex_solo=(\d+) inc=(\d+) LED_F=([01]) LED_C=([01])',line)
        if m:
            for k,v in zip(('F','C','estado','evento','fusion','flex_solo','inc','LED_F','LED_C'),m.groups()): state[k]=v if k in ('estado','evento') else int(v)
            state['valid']=True; state['last']=time.time(); history.append([state['F'],state['C']])
            if state['evento']!='NINGUNO': state['ultimo_evento']=state['evento']
        if line.startswith('FEEDBACK '): state['feedback']=line

def reader():
    while True:
        fd=None
        try:
            fd=os.open(port,os.O_RDONLY|os.O_NOCTTY|os.O_NONBLOCK)
            a=termios.tcgetattr(fd); a[0]=0; a[1]=0; a[2]=termios.CS8|termios.CREAD|termios.CLOCAL; a[3]=0; a[4]=a[5]=termios.B115200; a[6][termios.VMIN]=0; a[6][termios.VTIME]=0; termios.tcsetattr(fd,termios.TCSANOW,a)
            with lock: state.update(connected=True,error='')
            buf=b''
            import select
            while True:
                if not select.select([fd],[],[],0.5)[0]: continue
                try: chunk=os.read(fd,4096)
                except BlockingIOError: continue
                if not chunk: raise OSError('Puerto desconectado')
                buf+=chunk
                while b'\n' in buf:
                    line,buf=buf.split(b'\n',1); parse(line.decode('utf-8','replace').strip())
                if len(buf)>8192: buf=b''
        except OSError as e:
            with lock: state.update(connected=False,error=str(e))
            time.sleep(1)
        finally:
            if fd is not None: os.close(fd)

HTML='''<!doctype html><html lang="es"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>HandSense Live</title><style>
*{box-sizing:border-box}body{background:#101722;color:#eaf0fa;font:16px system-ui;margin:0}main{max-width:1060px;margin:auto;padding:28px}h1{font-size:32px;margin:0}p{color:#a8b7cb}header{display:flex;justify-content:space-between;align-items:center;gap:15px;flex-wrap:wrap}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(200px,1fr));gap:14px;margin:18px 0}.card{background:#1b2534;border:1px solid #354359;border-radius:16px;padding:18px}.big{font-size:35px;font-weight:700;margin:8px 0}.muted{color:#a8b7cb;font-size:14px}.track{height:10px;background:#334155;border-radius:8px;overflow:hidden}.fill{height:100%;width:0;background:#55dca0}.amber{background:#ffc05c}.dot{display:inline-block;width:12px;height:12px;border-radius:50%;background:#536176;margin-right:8px}.onF{background:#55dca0}.onC{background:#ffc05c}canvas{width:100%;height:260px;display:block}#status{font-weight:600} .warn{color:#ffc05c}.ok{color:#55dca0}</style><main><header><div><h1>HandSense · Live</h1><p>Prototipo de reconocimiento de gestos · ESP32 / USB</p></div><div id="status" class="warn">Esperando datos</div></header><section class="grid"><div class="card"><span class="dot" id="df"></span>Flexión<div class="big" id="f">—</div><div class="track"><div class="fill" id="bf"></div></div><p class="muted" id="rf"></p></div><div class="card"><span class="dot" id="dc"></span>Contacto FSR<div class="big" id="c">—</div><div class="track"><div class="fill amber" id="bc"></div></div><p class="muted" id="rc"></p></div><div class="card">Gestos completos<div class="big" id="n">—</div>Incompletos: <span id="i">—</span></div></section><section class="card"><b>Señales ADC crudas en tiempo real</b><p class="muted">Verde: sensor flexivo · Ámbar: contacto · Últimas 120 muestras · escala 0–4095</p><canvas id="plot" width="960" height="260"></canvas></section><section class="grid"><div class="card">Estado actual<div class="big" id="st">—</div>Último evento: <span id="ev">—</span></div><div class="card">Salida acústica (orden del firmware)<p id="fb">—</p><span class="muted">No confirma emisión física de sonido.</span></div></section><p class="muted">Gráfica ADC cruda; porcentajes relativos a la calibración; no representan grados ni fuerza física. Los indicadores muestran estados lógicos del firmware.</p></main><script>
const el=id=>document.getElementById(id);function put(id,v){el(id).textContent=v}function draw(h){let cv=el('plot'),g=cv.getContext('2d'),w=cv.width,H=cv.height;g.clearRect(0,0,w,H);g.font='12px system-ui';for(let k=0;k<=4;k++){let y=12+k*(H-28)/4;g.strokeStyle='#354359';g.beginPath();g.moveTo(45,y);g.lineTo(w-8,y);g.stroke();g.fillStyle='#a8b7cb';g.fillText(Math.round(4095*(1-k/4)),2,y+4)}for(let j=0;j<2;j++){g.beginPath();g.strokeStyle=j?'#ffc05c':'#55dca0';g.lineWidth=2.5;h.forEach((v,i)=>{let x=45+(120-h.length+i)*(w-53)/119,y=12+(1-Math.max(0,Math.min(4095,v[j]))/4095)*(H-28);if(i===0)g.moveTo(x,y);else g.lineTo(x,y)});g.stroke()}}
async function update(){try{let r=await fetch('/data',{cache:'no-store'}),s=await r.json(),live=s.connected&&Date.now()/1000-s.last<3;put('status',live?'● ESP32 conectado':'● Sin datos recientes '+(s.error||''));el('status').className=live?'ok':'warn';for(let [id,k] of [['f','F'],['c','C']])put(id,live&&s.valid?Math.round(s[k]*100/4095)+'%':'—');el('bf').style.width=(live&&s.valid?s.F:0)*100/4095+'%';el('bc').style.width=(live&&s.valid?s.C:0)*100/4095+'%';el('df').className='dot '+(live&&s.valid&&s.LED_F?'onF':'');el('dc').className='dot '+(live&&s.valid&&s.LED_C?'onC':'');put('rf','ADC: '+(s.raw_flex??'—'));put('rc','ADC: '+(s.raw_contacto??'—'));put('n',live&&s.valid?s.fusion:'—');put('i',live&&s.valid?s.inc:'—');put('st',s.estado);put('ev',live&&s.valid?(s.ultimo_evento||'—'):'No evaluable');put('fb',s.feedback);draw(s.raw_history)}catch(e){put('status','● Servidor desconectado');el('status').className='warn'}finally{setTimeout(update,250)}}update();</script></html>'''
class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path=='/data':
            with lock: payload=json.dumps(dict(state,history=list(history),raw_history=list(raw_history))).encode()
            typ='application/json'
        elif self.path=='/': payload=HTML.encode(); typ='text/html; charset=utf-8'
        else: self.send_error(404); return
        self.send_response(200); self.send_header('Content-Type',typ); self.send_header('Cache-Control','no-store'); self.send_header('Content-Length',str(len(payload))); self.end_headers(); self.wfile.write(payload)
    def log_message(self,*args): pass
if __name__=='__main__':
    threading.Thread(target=reader,daemon=True).start()
    print('HandSense Live: http://127.0.0.1:8765',flush=True)
    ThreadingHTTPServer(('127.0.0.1',8765),Handler).serve_forever()
