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
    CREATE TABLE IF NOT EXISTS friends(src TEXT COLLATE NOCASE,dst TEXT COLLATE NOCASE,PRIMARY KEY(src,dst));
    CREATE TABLE IF NOT EXISTS awards(owner TEXT COLLATE NOCASE,stage TEXT,points INTEGER,PRIMARY KEY(owner,stage));
    CREATE TABLE IF NOT EXISTS users(name TEXT PRIMARY KEY COLLATE NOCASE,salt BLOB,pw BLOB,role TEXT DEFAULT 'player');
    CREATE TABLE IF NOT EXISTS sessions(token TEXT PRIMARY KEY,owner TEXT,expires INT);
    CREATE TABLE IF NOT EXISTS levels(id INTEGER PRIMARY KEY,owner TEXT,title TEXT,hidden INT DEFAULT 0,UNIQUE(owner,title));
    CREATE TABLE IF NOT EXISTS versions(id INTEGER PRIMARY KEY,level INT,rev INT,data BLOB,replay BLOB,state TEXT DEFAULT 'pending',rating INT DEFAULT 0,UNIQUE(level,rev));
    CREATE INDEX IF NOT EXISTS revision_idx ON versions(level,id);
    CREATE TABLE IF NOT EXISTS likes(level INT,owner TEXT,PRIMARY KEY(level,owner));
    CREATE TABLE IF NOT EXISTS dislikes(level INT,owner TEXT,PRIMARY KEY(level,owner));
    CREATE TABLE IF NOT EXISTS comments(id INTEGER PRIMARY KEY, level INT, owner TEXT, body TEXT);
    CREATE INDEX IF NOT EXISTS comment_order ON comments(level,id);
    CREATE TABLE IF NOT EXISTS progress(owner TEXT COLLATE NOCASE,stage TEXT,hash TEXT,
        attempts INT,best INT,practice INT,PRIMARY KEY(owner,stage,hash));
    CREATE TABLE IF NOT EXISTS runs(vid INTEGER,owner TEXT COLLATE NOCASE,day INTEGER,
        score INTEGER,stamp INTEGER,PRIMARY KEY(vid,day,owner));
    CREATE INDEX IF NOT EXISTS run_order ON runs(vid,day,score DESC,stamp,owner);
    CREATE TABLE IF NOT EXISTS reports(level INT,owner TEXT,PRIMARY KEY(level,owner));
    CREATE TABLE IF NOT EXISTS audit(version INT,actor TEXT,action TEXT,rating INT,stamp INT);
    """)

    for table in ('versions','audit'):
        if 'quality' not in {r['name'] for r in c.execute(f'PRAGMA table_info({table})')}:
            c.execute(f'ALTER TABLE {table} ADD COLUMN quality INTEGER NOT NULL DEFAULT 0')
    c.executescript("""
    CREATE VIEW IF NOT EXISTS player_scores AS
    SELECT u.name, coalesce(f.fp,0) fp, coalesce(p.cp,0) cp FROM users u
    LEFT JOIN (SELECT owner,sum(points) fp FROM awards GROUP BY owner) f ON f.owner=u.name
    LEFT JOIN (SELECT l.owner,sum(1+max(0,v.quality-3)) cp FROM levels l
        JOIN versions v ON v.level=l.id AND v.state='approved'
        WHERE l.hidden=0 GROUP BY l.owner) p ON p.owner=u.name
    WHERE u.role!='banned';
    """)

@app.get('/leaderboard')
def leaderboard(board:str='fp',page:int=Query(0,ge=0,le=100000)):
    if board not in ('fp','cp'): raise HTTPException(400,'Unknown leaderboard')
    with closing(db()) as c:
        return [dict(r) for r in c.execute(f"""SELECT name,fp,cp FROM player_scores
            ORDER BY {board} DESC,name COLLATE NOCASE LIMIT 7 OFFSET ?""",(page*6,))]

def require(cond,msg='Unauthorized',status=401):
    if not cond: raise HTTPException(status,msg)

@app.middleware("http")
async def limits(req:Request,call_next):
    if req.method=='POST':
        n=req.headers.get('content-length','')
        if not n.isdecimal() or len(n)>7 or int(n)>2450000:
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
    require(len(data)>=24 and data[:6] in (b'FCLV\x05\x00',b'FCLV\x06\x00',b'FCLV\x07\x00',b'FCLV\x08\x00') and 0<len(keys)<=432000,'Invalid format or duration',400)
    n,crc=struct.unpack_from('<II',data,6)
    modern=data[4]>=6
    v7=data[4]>=7
    v8=data[4]==8
    fixed=pos=14+n*(40 if v8 else 38 if v7 else 12 if modern else 8)
    if v8:
        require(n<=8000 and fixed<=len(data)<=2000000,'Invalid v8 size',400)
        for offset in range(14,fixed,40):
            count=struct.unpack_from('<H',data,offset+38)[0]
            prev=struct.unpack_from('<H',data,offset+18)[0]
            end=pos+2*count
            require(end<=len(data) and (not count or prev),'Invalid group list',400)
            for (gid,) in struct.iter_unpack('<H',data[pos:end]):
                require(gid>prev,'Duplicate or unsorted groups',400)
                prev=gid
            pos=end
    require(0<n<=8000 and len(data)>=pos+10 and len(data)==pos+10+data[pos+3] and data[pos+3]<64 and zlib.crc32(data[14:])==crc,'Invalid level',400)
    require(data[-2]<(4 if modern else 3) and data[-1]<(6 if modern else 5) and re.fullmatch(rb"[A-Za-z0-9 _.'()-]*",data[pos+4:-6]) and b'..' not in data[pos+4:-6],'Invalid metadata',400)
    for x,y,t,flip,*extra in struct.iter_unpack('<IHBBBBBBH20xBBBB2x' if v8 else '<IHBBBBBBH20xBBBB' if v7 else '<IHBBBBBB' if modern else '<IHBB',data[14:fixed]):
        if v7:
            y+=extra[4]<<16
            require(25<=extra[0]<=200 and extra[5]<=100 and extra[6]<13 and extra[7]<=1 and not extra[8],'Invalid settings',400)
        elif modern: require(1<=extra[0]<=8,'Invalid scale',400)
        require(x<(4000000 if v7 else 400000 if modern else 100000) and y<(400000 if v7 else 40000 if modern else 10000) and (t&63)<(56 if v8 else 51 if v7 else 42 if modern else 35) and (t&63) not in (2,22) and not flip&~12,'Remove StartPos or invalid object',400)
    simulate(data,keys)

def simulate(data,keys,rank=False):
    require(0<len(keys)<=432000,"Invalid run",400)
    with slots,tempfile.TemporaryDirectory() as d:
        a,b=Path(d)/'map',Path(d)/'keys'
        a.write_bytes(data)
        b.write_bytes(keys)
        try:
            proc=subprocess.run([root/('verify.exe' if os.name=='nt' else 'verify'),a,b]+(['rank'] if rank else []),timeout=15,stdout=subprocess.PIPE)
        except subprocess.TimeoutExpired: raise HTTPException(422,'Replay too complex')
        except OSError: raise HTTPException(503,'Replay verifier unavailable')
        require(proc.returncode==0,'Replay failed',422)
        if rank:
            require(proc.stdout.strip().isdigit(),'Update verifier',503)
            score=int(proc.stdout.strip())
            require(0<score<=100,'Empty run',422)
            return score

def store_run(c,vid,owner,score):
    now=time.time_ns()
    for day in (-1,now//86400000000000):
        c.execute('''INSERT INTO runs VALUES(?,?,?,?,?)
            ON CONFLICT(vid,day,owner) DO UPDATE SET score=excluded.score,stamp=excluded.stamp
            WHERE excluded.score>runs.score''',(vid,owner,day,score,now))

def playable(c,vid):
    row=c.execute('''SELECT v.data,v.level,v.rating,v.state FROM versions v JOIN levels l ON v.level=l.id
        WHERE v.id=? AND l.hidden=0 AND (v.state='approved' OR v.id=(
            SELECT max(id) FROM versions WHERE level=l.id))''',(vid,)).fetchone()
    require(row,'Missing version',404)
    return row

@app.get('/board/{vid}')
def board(vid:int,request:Request,tab:str='global',page:int=Query(0,ge=0,le=100000)):
    require(tab in ('global','friends','daily'),'Invalid board',400)
    with closing(db()) as c:
        playable(c,vid)
        me=user(c,request)['name'] if tab=='friends' else None
        day=int(time.time()//86400) if tab=='daily' else -1
        return [dict(r) for r in c.execute('''SELECT r.owner AS name,r.score FROM runs r
            JOIN users u ON u.name=r.owner WHERE r.vid=? AND r.day=? AND u.role!='banned'
            AND (? IS NULL OR r.owner=? OR EXISTS(SELECT 1 FROM friends a JOIN friends b
                ON a.src=b.dst AND a.dst=b.src WHERE a.src=? AND a.dst=r.owner))
            ORDER BY r.score DESC,r.stamp,r.owner LIMIT 9 OFFSET ?''',(vid,day,me,me,me,page*8))]

@app.post('/finish/run/{vid}')
async def submit_run(vid:int,request:Request):
    with closing(db()) as c:
        me=user(c,request)['name']
        data=playable(c,vid)['data']
    score=await run_in_threadpool(simulate,data,await request.body(),True)
    with closing(db()) as c,c:
        c.execute('BEGIN IMMEDIATE')
        row=playable(c,vid)
        store_run(c,vid,me,score)
        earned=0
        if score==100 and row['state']=='approved':
            earned=row['rating']*c.execute('INSERT OR IGNORE INTO awards VALUES(?,?,?)',
                (me,'level:'+str(row['level']),row['rating'])).rowcount
        return dict(score=score,earned=earned)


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
        store_run(c,c.execute('SELECT last_insert_rowid()').fetchone()[0],owner,100)
        return dict(id=lid,rev=rev)

@app.get('/levels')
def levels(request:Request,tab:str='all',page:int=Query(0,ge=0,le=100000),q:str='',difficulty:int=0,creator:str=''):
    with closing(db()) as c:
        u=user(c,request) if tab in ('mine','mod','friends') else None
        if tab=='mod': require(u['role'] in ('admin','mod'),'Forbidden',403)
        approved="AND state='approved'" if tab=='approved' else ''
        where='1' if tab=='mod' else 'hidden=0'
        args=[]
        if tab=='friends':
            where+=" AND EXISTS(SELECT 1 FROM friends a JOIN friends b ON a.src=b.dst AND a.dst=b.src WHERE a.src=? AND a.dst=l.owner)"
            args.append(u['name'])
        if creator:
            where+=" AND l.owner=? COLLATE NOCASE"
            args.append(creator)
        order='reports DESC,v.id DESC' if tab=='mod' else 'likes DESC,v.id DESC' if tab=='popular' else 'v.id DESC'
        rows=c.execute(f"""SELECT l.id,v.id AS vid,title,l.owner,rev,state,rating,quality,hidden,length(v.replay) AS ticks,
          (SELECT count(*) FROM likes WHERE level=l.id) likes,
          (SELECT count(*) FROM dislikes WHERE level=l.id) dislikes,
          (SELECT count(*) FROM reports WHERE level=l.id) reports
          FROM levels l JOIN versions v ON v.id=(SELECT max(id) FROM versions WHERE level=l.id {approved})
          WHERE {where} AND (?='' OR l.owner=?) AND (title LIKE ? OR l.owner LIKE ? OR CAST(l.id AS TEXT)=?)
          AND (?=0 OR rating=?) ORDER BY {order} LIMIT 7 OFFSET ?""",
          (*args,(u['name'] if tab=='mine' else ''),u['name'] if u else '',f'%{q}%',f'%{q}%',q,difficulty,difficulty,page*6))
        return [dict(r) for r in rows]

@app.get('/play/{vid}')
def play(vid:int):
    with closing(db()) as c:
        row=c.execute('SELECT data FROM versions JOIN levels ON level=levels.id WHERE versions.id=? AND hidden=0 AND (state="approved" OR versions.id=(SELECT max(id) FROM versions v WHERE v.level=levels.id))',(vid,)).fetchone()
        require(row,'Unavailable',404)
        return Response(row[0],media_type='application/octet-stream')

@app.post('/action/{vid}/{op}')
def action(vid:int,op:str,request:Request,rating:int=0,quality:int=1):
    with closing(db()) as c,c:
        c.execute('BEGIN IMMEDIATE')
        u=user(c,request)
        v=c.execute('SELECT level FROM versions WHERE id=?',(vid,)).fetchone()
        require(v,'Missing version',404)
        lid=v[0]
        if op in ('like','dislike','report'):
            table={'like':'likes','dislike':'dislikes','report':'reports'}[op]
            if op!='report':
                other='likes' if op=='dislike' else 'dislikes'
                c.execute(f'DELETE FROM {other} WHERE level=? AND owner=?',(lid,u['name']))
            c.execute(f'INSERT OR IGNORE INTO {table} VALUES(?,?)',(lid,u['name']))
        else:
            require(u['role'] in ('mod','admin'),'Forbidden',403)
            require(op in ('approve','reject','hide','restore','clear'),'Invalid action',400)
            if op in ('approve','reject'):
                if op=='approve':
                    require(1<=quality<=5,'Quality 1-5',400)
                    require(1<=rating<=10,'Difficulty 1-10',400)
                    c.execute("UPDATE versions SET state='archived' WHERE level=? AND state='approved'",(lid,))
                c.execute('UPDATE versions SET state=?,rating=?,quality=? WHERE id=?',('approved' if op=='approve' else 'rejected',rating if op=='approve' else 0,quality if op=='approve' else 0,vid))
            elif op=='clear': c.execute('DELETE FROM reports WHERE level=?',(lid,))
            else: c.execute('UPDATE levels SET hidden=? WHERE id=?',(int(op=='hide'),lid))
            c.execute('INSERT INTO audit(version,actor,action,rating,stamp,quality) VALUES(?,?,?,?,?,?)',(vid,u['name'],op,rating,int(time.time()),quality if op=='approve' else 0))
        return {'ok':True}

if __name__=='__main__':
    _,name,role=sys.argv
    if role not in ('admin','mod','player','banned'): sys.exit('Unknown role')
    with closing(db()) as c,c:
        if not c.execute('UPDATE users SET role=? WHERE name=?',(role,name)).rowcount: sys.exit('Unknown account')
        c.execute('DELETE FROM sessions WHERE owner=? COLLATE NOCASE',(name,))
        print(name,role)

@app.get('/profile/{name}')
def profile(name:str,request:Request,page:int=Query(0,ge=0,le=100000)):
    with closing(db()) as c:
        me=user(c,request)['name'] if request.headers.get('authorization') else ''
        row=c.execute('SELECT name FROM users WHERE name=?',(name,)).fetchone()
        require(row,'Unknown player',404)
        name=row[0]
        fp,cp=c.execute('SELECT fp,cp FROM player_scores WHERE name=?',(name,)).fetchone() or (0,0)
        def follows(a,b):
            return int(bool(c.execute('SELECT 1 FROM friends WHERE src=? AND dst=?',(a,b)).fetchone()))
        people=[]
        if name==me:
            people=[dict(r) for r in c.execute("""SELECT dst AS name,1 AS sent,
              EXISTS(SELECT 1 FROM friends b WHERE b.dst=a.src AND b.src=a.dst) AS received
              FROM friends a WHERE src=? UNION ALL SELECT src,0,1 FROM friends a WHERE dst=?
              AND NOT EXISTS(SELECT 1 FROM friends b WHERE b.dst=a.src AND b.src=a.dst)
              ORDER BY sent,name LIMIT 6 OFFSET ?""",(me,me,page*5))]
        return dict(name=name,fp=fp,cp=cp,sent=follows(me,name),received=follows(name,me),people=people)

@app.post('/friend/{name}/{op}')
def friend(name:str,op:str,request:Request):
    with closing(db()) as c,c:
        me=user(c,request)['name']
        other=c.execute('SELECT name FROM users WHERE name=?',(name,)).fetchone()
        require(other and other[0]!=me and op in ('add','remove'),'Invalid friend',400)
        if op=='add':
            c.execute('INSERT OR IGNORE INTO friends VALUES(?,?)',(me,other[0]))
        else:
            c.execute('DELETE FROM friends WHERE (src=? AND dst=?) OR (src=? AND dst=?)',(me,name,name,me))
        return {'ok':True}

@app.post('/finish/{kind}/{stage}')
async def finish(kind:str,stage:str,request:Request):
    with closing(db()) as c:
        me=user(c,request)['name']
        if kind=='official':
            maps={f.stem:f for f in (root/'lvl'/'official').glob('*.lvl')}
            require(stage in maps,'Unknown official level',404)
            data=maps[stage].read_bytes()
            points=5
            key='official:'+stage
        else:
            require(kind=='rated' and re.fullmatch('[0-9]{1,10}',stage),'Invalid version',400)
            row=c.execute("""SELECT data,rating,level FROM versions v JOIN levels l ON v.level=l.id
              WHERE v.id=? AND hidden=0 AND state='approved'""",(stage,)).fetchone()
            require(row,'Not rated',409)
            data,points,lid=row
            key='level:'+str(lid)
        if c.execute('SELECT 1 FROM awards WHERE owner=? AND stage=?',(me,key)).fetchone():
            return {'earned':0}
    keys=await request.body()
    await run_in_threadpool(simulate,data,keys)
    with closing(db()) as c,c:
        c.execute('BEGIN IMMEDIATE')
        if kind=='rated':
            require(c.execute("""SELECT 1 FROM versions v JOIN levels l ON v.level=l.id
                WHERE v.id=? AND hidden=0 AND state='approved' AND rating=?""",(stage,points)).fetchone(),'Rating changed',409)
            store_run(c,int(stage),me,100)
        added=c.execute('INSERT OR IGNORE INTO awards VALUES(?,?,?)',(me,key,points)).rowcount
        return {'earned':points*added}

def visible(c,lid):
    require(c.execute('SELECT 1 FROM levels WHERE id=? AND hidden=0',(lid,)).fetchone(),'Unavailable',404)

@app.get('/comments/{lid}')
def comments(lid:int,request:Request,page:int=Query(0,ge=0,le=100000)):
    with closing(db()) as c:
        visible(c,lid)
        rows=c.execute("""SELECT id,owner,body FROM comments WHERE level=?
                        ORDER BY id DESC LIMIT 6 OFFSET ?""",(lid,page*5))
        return [dict(row) for row in rows]

@app.post('/comments/{lid}')
def comment(lid:int,request:Request,body:dict):
    with closing(db()) as c,c:
        c.execute('BEGIN IMMEDIATE')
        who=user(c,request)
        visible(c,lid)
        if 'delete' in body:
            cid=body['delete']
            require(type(cid)==int and 0<cid<2**63,'Invalid ID',400)
            row=c.execute('SELECT owner FROM comments WHERE id=? AND level=?',(cid,lid)).fetchone()
            require(row and (row[0]==who['name'] or who['role'] in ('admin','mod')),'Forbidden',403)
            c.execute('DELETE FROM comments WHERE id=?',(cid,))
        else:
            text=body.get('text')
            require(isinstance(text,str) and 1<=len(text.strip())<=140 and
                    all(ch.isprintable() and ord(ch)<=255 for ch in text),'Use 1-140 printable Latin characters',400)
            c.execute('INSERT INTO comments(level,owner,body) VALUES(?,?,?)',(lid,who['name'],text.strip()))
        return {'ok':True}

# Personal progress is never used to award points or verify a publication.
@app.post('/sync')
def sync(request:Request,body:dict,page:int=Query(0,ge=0,le=100000)):
    items=body.get('records',[])
    require(isinstance(items,list) and len(items)<=500,'Invalid batch',400)
    with closing(db()) as c,c:
        c.execute('BEGIN IMMEDIATE')
        owner=user(c,request)['name']
        for r in items:
            require(isinstance(r,dict) and isinstance(r.get('stage'),str)
                    and re.fullmatch(r'(official|community)_[a-zA-Z0-9_ -]{1,80}',r['stage'])
                    and isinstance(r.get('hash'),str) and re.fullmatch('[0-9]{1,20}',r['hash'])
                    and int(r['hash'])<2**64,'Invalid save',400)
            for k in ('attempts','best','practice'):
                require(type(r.get(k))==int and 0<=r[k]<=(1000000000 if k=='attempts' else 100),'Invalid score',400)
            c.execute("""INSERT INTO progress VALUES(?,?,?,?,?,?)
                ON CONFLICT(owner,stage,hash) DO UPDATE SET attempts=max(attempts,excluded.attempts),
                best=max(best,excluded.best),practice=max(practice,excluded.practice)""",
                (owner,r['stage'],r['hash'],r['attempts'],r['best'],r['practice']))
        rows=c.execute("""SELECT stage,hash,attempts,best,practice FROM progress
                         WHERE owner=? ORDER BY stage,hash LIMIT 501 OFFSET ?""",(owner,page*500))
        return [dict(row) for row in rows]
