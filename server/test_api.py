import os,struct,tempfile,zlib,math
from pathlib import Path
from fastapi.testclient import TestClient
from contextlib import closing
temp=tempfile.TemporaryDirectory()
os.environ['FC_DB']=temp.name+'/test.db'
import api
client=TestClient(api.app)
def register(name):
    res=client.post('/auth/register',json={'name':name,'password':'example-long-password'})
    assert res.status_code==200,res.text
    return {'Authorization':'Bearer '+res.json()['token']}
a=register('Alice')
m=register('Moderator')
with closing(api.db()) as c,c:
    c.execute("UPDATE users SET role='mod' WHERE name='Moderator'")
def level(x,t=3):
    body=struct.pack('<IHBB',x,60,t,0)+bytes(10)
    data=b'FCLV'+struct.pack('<HII',5,1,zlib.crc32(body))+body
    ticks=math.ceil((x/10+3.6)*720/10.386)
    return struct.pack('<I',len(data))+data+bytes(ticks)
def post(data):
    return client.post('/publish/Test',headers=a,content=data)
assert post(level(150)[:-20]).status_code==422
assert post(level(150,22)).status_code==400
first=post(level(150))
assert first.status_code==200,first.text
assert client.post('/action/1/approve?rating=7',headers=a).status_code==403
assert client.post('/action/1/approve?rating=11',headers=m).status_code==400
assert client.post('/action/1/approve?rating=7',headers=m).status_code==200
assert post(level(160)).json()['rev']==2
assert client.get('/levels?tab=approved').json()[0]['rating']==7
assert client.get('/levels').json()[0]['rev']==2
assert client.get('/play/1').content==level(150)[4:36]
for op in ['like','like','report']:
    assert client.post('/action/2/'+op,headers=a).is_success
assert client.get('/levels?tab=mod',headers=m).json()[0]['likes']==1
assert client.post('/action/2/reject',headers=m).is_success
assert client.get('/levels').json()[0]['state']=='rejected'
assert client.post('/action/2/hide',headers=m).is_success
assert client.get('/levels').json()==[]
assert client.get('/play/1').status_code==404
assert client.post('/action/2/restore',headers=m).is_success
assert client.get('/levels?tab=approved').json()[0]['rev']==1
print('Community API and replay tests OK')
