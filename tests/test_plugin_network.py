import ctypes as C
import shutil
import subprocess
import tempfile
import threading
import unittest
from pathlib import Path
from http.server import ThreadingHTTPServer
from server import Handler, Service, Error

class State(C.Structure):
    _fields_=[("id",C.c_int32),("seq",C.c_int32),("x",C.c_int32),("y",C.c_int32)]

@unittest.skipUnless(shutil.which("gcc"), "C compiler unavailable")
class PluginNetworkTest(unittest.TestCase):
    def test_two_native_plugin_contexts_exchange_state(self):
        root=Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as temp:
            source=root/"console/ps4/src"
            plugin=root/"console/ps4-plugin/src"
            library=Path(temp)/"arcadia_network.so"
            subprocess.run(["gcc","-std=c11","-Wall","-Wextra","-Werror","-fPIC","-shared",
                            "-I"+str(source),str(source/"arcadia.c"),str(plugin/"network.c"),"-o",str(library)],check=True)
            lib=C.CDLL(str(library))
            ptr=C.c_void_p
            functions={
                "open":(ptr,[C.c_char_p,C.c_uint]),"close":(None,[ptr]),
                "pair":(C.c_int,[ptr]),"poll":(C.c_int,[ptr]),"refresh":(C.c_int,[ptr]),
                "code":(C.c_char_p,[ptr]),"error":(C.c_char_p,[ptr]),"name":(C.c_char_p,[ptr]),
                "room":(C.c_char_p,[ptr]),"id":(C.c_int,[ptr]),"match":(C.c_int,[ptr]),
                "join":(C.c_int,[ptr,C.c_char_p]),"leave":(C.c_int,[ptr]),
                "send":(C.c_int,[ptr,C.c_int,C.c_int,C.c_int]),
                "read":(C.c_int,[ptr,C.POINTER(State),C.c_size_t]),"logout":(C.c_int,[ptr])
            }
            api={}
            for name,(result,args) in functions.items():
                f=getattr(lib,"arcadia_net_"+name); f.restype=result;f.argtypes=args;api[name]=f
            srv=ThreadingHTTPServer(("127.0.0.1",0),Handler)
            svc=Service(Path(temp)/"service.sqlite3",enable_dev_pairing=True);srv.service=svc
            worker=threading.Thread(target=srv.serve_forever,daemon=True);worker.start()
            contexts=[]
            def auth(name):
                credentials={"name":name,"password":"secure-test-password-123"}
                svc.dispatch("POST","/v1/auth/register",credentials)
                return svc.dispatch("POST","/v1/auth/login",credentials)["token"]
            def create_session(name):
                token=auth(name)
                ctx=api["open"](b"127.0.0.1",srv.server_port)
                self.assertTrue(ctx);contexts.append(ctx)
                self.assertEqual(api["pair"](ctx),0)
                self.assertEqual(api["poll"](ctx),0)
                code=api["code"](ctx).decode()
                svc.dispatch("POST","/v1/device/approve",{"code":code},token)
                self.assertEqual(api["poll"](ctx),1)
                self.assertEqual(api["refresh"](ctx),0,api["error"](ctx))
                self.assertEqual(api["name"](ctx).decode(),name)
                return ctx,token
            try:
                self.assertFalse(api["open"](b"8.8.8.8",80))
                self.assertFalse(api["open"](b"\r\n127.0.0.1",80))
                self.assertFalse(api["open"](b"127.0.0.1",0))
                a,ta=create_session("ProbeAlpha")
                b,tb=create_session("ProbeBeta")
                outsider=auth("ProbeOutsider")
                self.assertEqual(api["match"](a),0)
                self.assertEqual(api["match"](b),0)
                rid=api["room"](a).decode()
                self.assertEqual(api["room"](b).decode(),rid)
                route="/v1/rooms/"+rid+"/state"
                with self.assertRaises(Error) as unauth:
                    svc.dispatch("GET",route,{},outsider)
                self.assertEqual(unauth.exception.status,403)
                with self.assertRaises(Error) as invalid:
                    svc.dispatch("POST",route,{"seq":1,"x":10001,"y":0},ta)
                self.assertEqual(invalid.exception.status,400)
                self.assertEqual(api["send"](a,1,125,500),0,api["error"](a))
                self.assertEqual(api["send"](b,1,800,100),0,api["error"](b))
                self.assertEqual(api["send"](a,1,1,2),-1)
                self.assertEqual(api["error"](a),b"state_sequence_conflict")
                # Deterministic timing check instead of relying on test execution speed.
                with svc.db() as db:
                    import time
                    db.execute("UPDATE demo_state SET updated_ms=? WHERE room=? AND user_id=?",
                               (int(time.time()*1000)+1000,rid,api["id"](a)))
                self.assertEqual(api["send"](a,2,1,2),-1)
                self.assertEqual(api["error"](a),b"state_rate_limit")
                states=(State*32)()
                for ctx in (a,b):
                    self.assertEqual(api["read"](ctx,states,32),2,api["error"](ctx))
                    by_id={s.id:(s.seq,s.x,s.y) for s in states[:2]}
                    self.assertEqual(by_id,{api["id"](a):(1,125,500),api["id"](b):(1,800,100)})
                self.assertEqual(api["read"](a,states,1),-1)
                self.assertEqual(api["leave"](b),0)
                self.assertEqual(api["read"](a,states,32),1)
                self.assertEqual(states[0].id,api["id"](a))
                self.assertEqual(api["leave"](a),0)
                for ctx in (a,b): self.assertEqual(api["logout"](ctx),0)
            finally:
                for ctx in contexts: api["close"](ctx)
                srv.shutdown();srv.server_close();worker.join()

    def test_demo_state_disabled_by_default(self):
        with tempfile.TemporaryDirectory() as temp:
            svc=Service(Path(temp)/"off.db")
            creds={"name":"DefaultOff","password":"local-test-password"}
            svc.dispatch("POST","/v1/auth/register",creds)
            token=svc.dispatch("POST","/v1/auth/login",creds)["token"]
            room=svc.dispatch("POST","/v1/matchmaking",{"game":"arcadia-demo"},token)
            with self.assertRaises(Error) as error:
                svc.dispatch("GET","/v1/rooms/"+room["id"]+"/state",{},token)
            self.assertEqual(error.exception.status,403)
