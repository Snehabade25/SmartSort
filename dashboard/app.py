"""SmartSort local dashboard server. Uses Python standard library only."""
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
from pathlib import Path
from datetime import datetime
from urllib.parse import urlparse, unquote
from email.parser import BytesParser
from email.policy import default
import subprocess, csv, json, os, sys, threading, mimetypes, html

ROOT=Path(__file__).resolve().parents[1]
RESULTS=ROOT/'results'; GRAPHS=ROOT/'graphs'/'output'; HISTORY=RESULTS/'dashboard_history.json'
EXE=ROOT/('SmartSort.exe' if os.name=='nt' else 'SmartSort')
LOCK=threading.Lock()

def ensure_dirs(): RESULTS.mkdir(exist_ok=True); GRAPHS.mkdir(parents=True,exist_ok=True)
def compile_engine():
    src=[ROOT/'src/main.cpp',ROOT/'src/sorting_algorithms.cpp',ROOT/'src/benchmark.cpp']
    if not all(x.exists() for x in src): raise RuntimeError('SmartSort C++ files are missing from src/.')
    if EXE.exists() and EXE.stat().st_mtime>=max(x.stat().st_mtime for x in src): return 'C++ engine ready.'
    cmd=['g++','-std=c++17','-O2','-Wall','-Wextra',*[str(x) for x in src],'-o',str(EXE)]
    p=subprocess.run(cmd,cwd=ROOT,capture_output=True,text=True,timeout=180)
    if p.returncode: raise RuntimeError('C++ compilation failed. Install MinGW-w64 and add g++ to PATH.\n'+p.stderr[-5000:])
    return 'C++ engine compiled.'
def run_engine(args=None,stdin_text=None,timeout=900):
    compile_engine(); p=subprocess.run([str(EXE),*(args or [])],cwd=ROOT,input=stdin_text,capture_output=True,text=True,timeout=timeout)
    out=(p.stdout or '')+('\n'+p.stderr if p.stderr else '')
    if p.returncode: raise RuntimeError(out[-7000:] or f'Engine exited with {p.returncode}')
    return out
def read_csv(path):
    if not path.exists(): return []
    with path.open(newline='',encoding='utf-8-sig') as f: return list(csv.DictReader(f))
def read_recommendations(path):
    result=[]
    for r in read_csv(path):
        result.append({'dataset':r.get('Dataset',''),'size':int(float(r.get('Size') or 0)),'algorithm':r.get('Algorithm',''),
          'time':float(r.get('Time_ms') or 0),'comparisons':int(float(r.get('Comparisons') or 0)),
          'threshold':int(float(r.get('Threshold') or 0)),'pareto':str(r.get('Pareto','')).lower()=='true',
          'score':float(r['NormalizedBalancedScore']) if r.get('NormalizedBalancedScore') else None,
          'recommended':str(r.get('Recommended','')).lower()=='true'})
    return result
def save_history(label,mode,source,recs):
    try: h=json.loads(HISTORY.read_text(encoding='utf-8')) if HISTORY.exists() else []
    except Exception: h=[]
    h.insert(0,{'id':datetime.now().strftime('%Y%m%d%H%M%S%f'),'date':datetime.now().isoformat(timespec='seconds'),
      'label':label,'mode':mode,'source':source,'groups':sum(1 for r in recs if r['recommended']),
      'winners':[r for r in recs if r['recommended']][:20]})
    HISTORY.write_text(json.dumps(h[:100],indent=2),encoding='utf-8')
def generate_graphs():
    script=ROOT/'graphs'/'graphs.py'
    if not script.exists(): return 'Graph script not found.'
    p=subprocess.run([sys.executable,str(script)],cwd=ROOT,capture_output=True,text=True,timeout=180)
    return (p.stdout.strip() or p.stderr[-1000:] or 'Graph generation completed.')
def api_custom(data):
    n=int(data.get('size',10000)); ds=int(data.get('dataset',1)); reps=int(data.get('repetitions',3))
    if not 1<=n<=2000000: raise ValueError('Array size must be between 1 and 2,000,000.')
    if not 1<=ds<=5: raise ValueError('Choose a valid dataset.')
    if not 1<=reps<=20: raise ValueError('Repetitions must be between 1 and 20.')
    output=run_engine(stdin_text=f'2\n{n}\n{ds}\n{reps}\n',timeout=900)
    rec=read_recommendations(RESULTS/'recommendations_custom_benchmark_results.csv'); rows=read_csv(RESULTS/'custom_benchmark_results.csv')
    name=['Random','Sorted','Reverse','NearlySorted','Duplicates'][ds-1]
    save_history(f'{n:,} elements - {name}','Custom','custom_benchmark_results.csv',rec)
    return {'output':output,'rows':rows,'recommendations':rec,'graphs':generate_graphs(),'source':'custom_benchmark_results.csv'}
def api_full(data):
    reps=int(data.get('repetitions',3))
    if not 1<=reps<=10: raise ValueError('Repetitions must be between 1 and 10.')
    output=run_engine(['32',str(reps),'--full'],timeout=1800)
    rec=read_recommendations(RESULTS/'recommendations_benchmark_results.csv'); rows=read_csv(RESULTS/'benchmark_results.csv')
    save_history('Full benchmark + threshold experiment','Full','benchmark_results.csv',rec)
    return {'output':output,'rows':rows,'recommendations':rec,'graphs':generate_graphs(),'source':'benchmark_results.csv'}
def api_analyze(path):
    output=run_engine(['32','3','--analyze',str(path)],timeout=300)
    rec=read_recommendations(RESULTS/('recommendations_'+path.stem+'.csv')); rows=read_csv(path)
    save_history(path.name,'CSV analysis',path.name,rec)
    return {'output':output,'rows':rows,'recommendations':rec,'source':path.name}

class Handler(BaseHTTPRequestHandler):
    def log_message(self,*args): pass
    def send_bytes(self,data,ctype='application/json',status=200):
        self.send_response(status); self.send_header('Content-Type',ctype); self.send_header('Cache-Control','no-store'); self.send_header('Content-Length',str(len(data))); self.end_headers(); self.wfile.write(data)
    def send_json(self,obj,status=200): self.send_bytes(json.dumps(obj).encode('utf-8'),'application/json; charset=utf-8',status)
    def do_GET(self):
        u=urlparse(self.path); path=unquote(u.path)
        if path=='/':
            f=ROOT/'dashboard'/'templates'/'index.html'; self.send_bytes(f.read_bytes(),'text/html; charset=utf-8'); return
        if path=='/api/status':
            ensure_dirs(); hist=json.loads(HISTORY.read_text()) if HISTORY.exists() else []
            self.send_json({'project':'SmartSort 2.1','engine':EXE.exists(),'results':len(list(RESULTS.glob('*.csv'))),'history':len(hist),'csvs':[x.name for x in RESULTS.glob('*.csv')]}); return
        if path=='/api/history':
            self.send_json(json.loads(HISTORY.read_text()) if HISTORY.exists() else []); return
        if path=='/api/graph-list': self.send_json([x.name for x in GRAPHS.glob('*.png')]); return
        if path.startswith('/api/graphs/'):
            self.serve_safe(GRAPHS,path[len('/api/graphs/'):]); return
        if path.startswith('/api/files/'):
            self.serve_safe(RESULTS,path[len('/api/files/'):],True); return
        self.send_bytes(b'Not found','text/plain',404)
    def serve_safe(self,folder,name,download=False):
        name=unquote(name); p=(folder/name).resolve()
        if folder.resolve() not in p.parents or not p.is_file(): self.send_bytes(b'Not found','text/plain',404); return
        data=p.read_bytes(); typ=mimetypes.guess_type(p.name)[0] or 'application/octet-stream'
        self.send_response(200); self.send_header('Content-Type',typ); self.send_header('Content-Length',str(len(data)))
        if download: self.send_header('Content-Disposition',f'attachment; filename="{p.name}"')
        self.end_headers(); self.wfile.write(data)
    def do_POST(self):
        path=urlparse(self.path).path; length=int(self.headers.get('Content-Length','0'))
        raw=self.rfile.read(length)
        try:
            with LOCK:
                if path=='/api/custom': result=api_custom(json.loads(raw or b'{}'))
                elif path=='/api/full': result=api_full(json.loads(raw or b'{}'))
                elif path=='/api/analyze':
                    ctype=self.headers.get('Content-Type','')
                    if ctype.startswith('multipart/form-data'):
                        msg=BytesParser(policy=default).parsebytes((f'Content-Type: {ctype}\r\nMIME-Version: 1.0\r\n\r\n').encode()+raw)
                        upload=None
                        for part in msg.iter_parts():
                            if part.get_param('name',header='content-disposition')=='file': upload=(part.get_filename(),part.get_payload(decode=True))
                        if not upload: raise ValueError('Choose a CSV file first.')
                        filename,blob=upload
                        if not filename.lower().endswith('.csv'): raise ValueError('Please upload a CSV file.')
                        safe='uploaded_'+datetime.now().strftime('%Y%m%d_%H%M%S')+'.csv'; target=RESULTS/safe; target.write_bytes(blob)
                    else:
                        data=json.loads(raw or b'{}'); name=data.get('filename','benchmark_results.csv')
                        if Path(name).name!=name or not name.lower().endswith('.csv'): raise ValueError('Select a CSV inside results/.')
                        target=RESULTS/name
                        if not target.exists(): raise FileNotFoundError('CSV not found in results folder.')
                    result=api_analyze(target)
                else: self.send_json({'error':'Unknown endpoint.'},404); return
            self.send_json(result)
        except Exception as e: self.send_json({'error':str(e)},500)

def main():
    ensure_dirs()
    try: print(compile_engine())
    except Exception as e: print(e)
    print('SmartSort dashboard: http://127.0.0.1:8765')
    server = ThreadingHTTPServer(('127.0.0.1', 8765), Handler)
try:
    server.serve_forever()
except KeyboardInterrupt:
    print("\nSmartSort server stopped.")
finally:
    server.server_close()
if __name__=='__main__': main()
