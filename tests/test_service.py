import base64
import tempfile
import unittest
from pathlib import Path
from server import Service, Error

class NetworkTest(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory()
        self.service=Service(Path(self.temp.name)/"network.db")
        self.call=self.service.dispatch
        self.a=self.player("Cruyfford")
        self.b=self.player("PlayerTwo")
    def tearDown(self): self.temp.cleanup()
    def player(self,name):
        data={"name":name,"password":"a-test-password-"+name}
        self.call("POST","/v1/auth/register",data)
        return self.call("POST","/v1/auth/login",data)
    def post(self,path,data,user=None):
        return self.call("POST",path,data,(user or self.a)["token"])
    def get(self,path,user=None):
        return self.call("GET",path,{},(user or self.a)["token"])
    def fail(self,status,fn):
        with self.assertRaises(Error) as ctx: fn()
        self.assertEqual(ctx.exception.status,status)
    def test_auth_presence(self):
        self.fail(401,lambda:self.call("GET","/v1/me",{}))
        self.post("/v1/presence",{"platform":"ps3"})
        self.assertEqual(self.get("/v1/me")["platform"],"ps3")
        self.post("/v1/auth/logout",{})
        self.fail(401,lambda:self.get("/v1/me"))
    def test_friends(self):
        self.post("/v1/friends/request",{"name":"PlayerTwo"})
        self.post("/v1/friends/accept",{"id":self.a["id"]},self.b)
        self.assertEqual(self.get("/v1/friends")["friends"][0]["accepted"],1)
    def test_rooms_messages(self):
        room=self.post("/v1/rooms",{"game":"arcadia-demo","name":"test","capacity":2})
        path="/v1/rooms/"+room["id"]
        self.fail(403,lambda:self.get(path+"/messages",self.b))
        self.assertEqual(self.post(path+"/join",{},self.b)["players"],2)
        self.post(path+"/messages",{"message":"hello"},self.b)
        self.assertEqual(self.get(path+"/messages")["messages"][0]["body"],"hello")
        self.post(path+"/leave",{})
        self.assertEqual(self.get("/v1/rooms")["rooms"],[])
    def test_matchmaking(self):
        a=self.post("/v1/matchmaking",{"game":"arcadia-demo"})
        b=self.post("/v1/matchmaking",{"game":"arcadia-demo"},self.b)
        self.assertEqual(a["id"],b["id"])
        self.fail(422,lambda:self.post("/v1/matchmaking",{"game":"gta-v"}))
    def test_cloud_saves(self):
        path="/v1/saves/arcadia-demo/main"
        self.call("PUT",path,{"data":"aGVsbG8=","revision":0},self.a["token"])
        self.assertEqual(base64.b64decode(self.get(path)["data"]),b"hello")
        self.fail(404,lambda:self.get(path,self.b))
        self.fail(409,lambda:self.call("PUT",path,{"data":"aGVsbG8=","revision":0},self.a["token"]))
    def test_admin_ban(self):
        self.fail(403,lambda:self.get("/v1/admin/users"))
        admin={"name":"admin","password":"test-admin-password"}
        with self.service.db() as db: self.service.create_user(db,admin,"admin")
        a=self.call("POST","/v1/auth/login",admin)
        self.post("/v1/admin/ban",{"id":self.b["id"],"banned":True},a)
        self.fail(401,lambda:self.get("/v1/me",self.b))
        self.post("/v1/admin/ban",{"id":self.b["id"],"banned":False},a)
        self.fail(401,lambda:self.get("/v1/me",self.b))

if __name__=="__main__": unittest.main()
