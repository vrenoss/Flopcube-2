import os, re, secrets, sqlite3, hashlib, subprocess, tempfile, time, sys, struct, zlib
from pathlib import Path
from contextlib import closing
from threading import Lock, BoundedSemaphore
from fastapi import FastAPI, Request, Response, HTTPException, Query
from starlette.concurrency import run_in_threadpool

root=Path(__file__).resolve().parents[1]
dbfile=os.getenv("FC_DB",str(root/"community.sqlite"))
app=FastAPI(docs_url=None,redoc_url=None,openapi_url=None)
slots=BoundedSemaphore(2)
lock=Lock()
rates={}

def db():
    c=sqlite3.connect(dbfile,timeout=10)
    c.row_factory=sqlite3.Row
    return c

with closing(db()) as c:
    c.executescript("""
    PRAGMA journal_mode=WAL;
    CREATE TABLE IF NOT EXISTS users(name TEXT PRIMARY KEY COLLATE NOCASE,salt BLOB,pw BLOB,role TEXT DEFAULT 'player');
    CREATE TABLE IF NOT EXISTS sessions(token TEXT PRIMARY KEY,owner TEXT,expires INT);
    CREATE TABLE IF NOT EXISTS levels(id INTEGER PRIMARY KEY,owner TEXT,title TEXT,hidden INT DEFAULT 0,UNIQUE(owner,title));
    CREATE TABLE IF NOT EXISTS versions(id INTEGER PRIMARY KEY,level INT,rev INT,data BLOB,replay BLOB,state TEXT DEFAULT 'pending',rating INT DEFAULT 0,UNIQUE(level,rev));
    CREATE TABLE IF NOT EXISTS likes(level INT,owner TEXT,PRIMARY KEY(level,owner));
    CREATE TABLE IF NOT EXISTS reports(level INT,owner TEXT,PRIMARY KEY(level,owner));
    CREATE TABLE IF NOT EXISTS audit(version INT,actor TEXT,action TEXT,rating INT,stamp INT);
    """)

def require(cond,msg='Unauthorized',status=401):
    if not cond: raise HTTPException(status,msg)

@app.middleware("http")
async def limits(req:Request,call_next):
    if req.method=='POST':
        n=req.headers.get('content-length','')
        if not n.isdecimal() or len(n)>7 or int(n)>500000:
            return Response(status_code=413)
        key=(req.client.host,req.url.path.split('/')[1])
        now=int(time.time()/60)
        with lock:
            stamp,num=rates.get(key,(now,0))
            if stamp!=now: num=0
            if num>= (10 if key[1] in ('auth','publish') else 60):
                return Response(status_code=429)
            rates[key]=(now,num+1)
    return await call_next(req)

def digest(s):
    return hashlib.sha256(s.encode()).hexdigest()

def user(c,r):
    token=r.headers.get('authorization','').removeprefix('Bearer ')
    u=c.execute('SELECT name,role FROM sessions JOIN users ON owner=name WHERE token=? AND expires>? AND role!="banned"',(digest(token),time.time())).fetchone()
    require(u)
    return u

@app.post('/auth/{action}')
def auth(action:str,body:dict):
    name,pw=body.get('name'),body.get('password')
    require(action in ('register','login') and isinstance(name,str) and re.fullmatch('[a-zA-Z0-9_-]{3,24}',name) and isinstance(pw,str) and 10<=len(pw)<=96,'Name 3-24, password 10-96',400)
    with closing(db()) as c,c:
        u=c.execute('SELECT * FROM users WHERE name=?',(name,)).fetchone()
        salt=u['salt'] if u else secrets.token_bytes(16)
        with slots:
            hashed=hashlib.scrypt(pw.encode(),salt=salt,n=32768,r=8,p=3,maxmem=67108864)
        if action=='register':
            try: c.execute('INSERT INTO users(name,salt,pw) VALUES(?,?,?)',(name,salt,hashed))
            except sqlite3.IntegrityError: raise HTTPException(409,'Name taken')
        else:
            require(u and secrets.compare_digest(hashed,u['pw']) and u['role']!='banned','Login refused')
        token=secrets.token_urlsafe(32)
        c.execute('DELETE FROM sessions WHERE expires<?',(time.time(),))
        c.execute('INSERT INTO sessions VALUES(?,?,?)',(digest(token),u['name'] if u else name,time.time()+86400))
        return dict(token=token,name=u['name'] if u else name,role=u['role'] if u else 'player')

def verify(data,keys):
    require(len(data)>=24 and data[:6]==b'FCLV\x05\x00' and 0<len(keys)<=432000,'Invalid format or duration',400)
    n,crc=struct.unpack_from('<II',data,6)
    pos=14+n*8
    require(0<n<=8000 and len(data)>=pos+10 and len(data)==pos+10+data[pos+3] and data[pos+3]<64 and zlib.crc32(data[14:])==crc,'Invalid level',400)
    require(data[-2]<3 and data[-1]<5 and re.fullmatch(rb"[A-Za-z0-9 _.'()-]*",data[pos+4:-6]) and b'..' not in data[pos+4:-6],'Invalid metadata',400)
    for x,y,t,flip in struct.iter_unpack('<IHBB',data[14:pos]):
        require(x<100000 and y<10000 and (t&63)<33 and (t&63) not in (2,22) and not flip&~12,'Remove StartPos or invalid object',400)
    with slots,tempfile.TemporaryDirectory() as d:
        a,b=Path(d)/'map',Path(d)/'keys'
        a.write_bytes(data)
        b.write_bytes(keys)
        try:
            proc=subprocess.run([root/('verify.exe' if os.name=='nt' else 'verify'),a,b],timeout=15)
        except subprocess.TimeoutExpired: raise HTTPException(422,'Replay too complex')
        require(proc.returncode==0,'Replay failed',422)

@app.post('/publish/{title}')
async def publish(title:str,request:Request):
    require(re.fullmatch('[A-Za-z0-9_-]{1,31}',title),'Invalid title',400)
    with closing(db()) as c: owner=user(c,request)['name']
    raw=await request.body()
    size=int.from_bytes(raw[:4],'little')
    data,keys=raw[4:4+size],raw[4+size:]
    await run_in_threadpool(verify,data,keys)
    with closing(db()) as c,c:
        c.execute('INSERT OR IGNORE INTO levels(owner,title) VALUES(?,?)',(owner,title))
        row=c.execute('SELECT * FROM levels WHERE owner=? AND title=?',(owner,title)).fetchone()
        require(not row['hidden'],'Hidden level',403)
        lid=row['id']
        prev=c.execute('SELECT rev,data FROM versions WHERE level=? ORDER BY rev DESC LIMIT 1',(lid,)).fetchone()
        require(not prev or prev['data']!=data,'Already published',409)
        rev=prev['rev']+1 if prev else 1
        c.execute('INSERT INTO versions(level,rev,data,replay) VALUES(?,?,?,?)',(lid,rev,data,keys))
        return dict(id=lid,rev=rev)

@app.get('/levels')
def levels(request:Request,tab:str='all',page:int=Query(0,ge=0,le=100000),q:str='',difficulty:int=0):
    with closing(db()) as c:
        u=user(c,request) if tab in ('mine','mod') else None
        if tab=='mod': require(u['role'] in ('admin','mod'),'Forbidden',403)
        approved="AND state='approved'" if tab=='approved' else ''
        where='1' if tab=='mod' else 'hidden=0'
        order='reports DESC,v.id DESC' if tab=='mod' else 'likes DESC,v.id DESC' if tab=='popular' else 'v.id DESC'
        rows=c.execute(f"""SELECT l.id,v.id AS vid,title,l.owner,rev,state,rating,hidden,
          (SELECT count(*) FROM likes WHERE level=l.id) likes,
          (SELECT count(*) FROM reports WHERE level=l.id) reports
          FROM levels l JOIN versions v ON v.id=(SELECT max(id) FROM versions WHERE level=l.id {approved})
          WHERE {where} AND (?='' OR l.owner=?) AND (title LIKE ? OR l.owner LIKE ? OR CAST(l.id AS TEXT)=?)
          AND (?=0 OR rating=?) ORDER BY {order} LIMIT 7 OFFSET ?""",
          ((u['name'] if tab=='mine' else ''),u['name'] if u else '',f'%{q}%',f'%{q}%',q,difficulty,difficulty,page*6))
        return [dict(r) for r in rows]

@app.get('/play/{vid}')
def play(vid:int):
    with closing(db()) as c:
        row=c.execute('SELECT data FROM versions JOIN levels ON level=levels.id WHERE versions.id=? AND hidden=0 AND (state="approved" OR versions.id=(SELECT max(id) FROM versions v WHERE v.level=levels.id))',(vid,)).fetchone()
        require(row,'Unavailable',404)
        return Response(row[0],media_type='application/octet-stream')

@app.post('/action/{vid}/{op}')
def action(vid:int,op:str,request:Request,rating:int=0):
    with closing(db()) as c,c:
        c.execute('BEGIN IMMEDIATE')
        u=user(c,request)
        v=c.execute('SELECT level FROM versions WHERE id=?',(vid,)).fetchone()
        require(v,'Missing version',404)
        lid=v[0]
        if op in ('like','report'):
            table='likes' if op=='like' else 'reports'
            c.execute(f'INSERT OR IGNORE INTO {table} VALUES(?,?)',(lid,u['name']))
        else:
            require(u['role'] in ('mod','admin'),'Forbidden',403)
            require(op in ('approve','reject','hide','restore','clear'),'Invalid action',400)
            if op in ('approve','reject'):
                if op=='approve':
                    require(1<=rating<=10,'Difficulty 1-10',400)
                    c.execute("UPDATE versions SET state='archived' WHERE level=? AND state='approved'",(lid,))
                c.execute('UPDATE versions SET state=?,rating=? WHERE id=?',('approved' if op=='approve' else 'rejected',rating if op=='approve' else 0,vid))
            elif op=='clear': c.execute('DELETE FROM reports WHERE level=?',(lid,))
            else: c.execute('UPDATE levels SET hidden=? WHERE id=?',(int(op=='hide'),lid))
            c.execute('INSERT INTO audit VALUES(?,?,?,?,?)',(vid,u['name'],op,rating,int(time.time())))
        return {'ok':True}

if __name__=='__main__':
    _,name,role=sys.argv
    if role not in ('admin','mod','player','banned'): sys.exit('Unknown role')
    with closing(db()) as c,c:
        if not c.execute('UPDATE users SET role=? WHERE name=?',(role,name)).rowcount: sys.exit('Unknown account')
        c.execute('DELETE FROM sessions WHERE owner=? COLLATE NOCASE',(name,))
        print(name,role)
