import shutil
import subprocess
import tempfile
import threading
import unittest
from pathlib import Path
from http.server import ThreadingHTTPServer
from server import Handler,Service

@unittest.skipUnless(shutil.which("gcc"),"C compiler unavailable")
class HostBridgeTest(unittest.TestCase):
    def test_dynamic_module_host(self):
        root=Path(__file__).resolve().parents[1]
        src=root/"console/ps4/src"
        test=root/"console/ps4/tests"
        plugin=root/"console/ps4-plugin/src"
        with tempfile.TemporaryDirectory() as d:
            d=Path(d); lib=d/"arcadia_network.so"; incompatible=d/"wrong.so"; exe=d/"host"
            subprocess.run(["gcc","-std=c11","-Wall","-Wextra","-Werror","-shared","-fPIC",
                "-I"+str(src),str(src/"arcadia.c"),str(plugin/"network.c"),"-o",str(lib)],check=True)
            (d/"wrong.c").write_text("unsigned arcadia_net_abi_version(void){return 999;}\n")
            subprocess.run(["gcc","-shared","-fPIC",str(d/"wrong.c"),"-o",str(incompatible)],check=True)
            subprocess.run(["gcc","-std=c11","-Wall","-Wextra","-Werror",
                str(src/"bridge.c"),str(src/"arena.c"),str(test/"bridge_test.c"),"-ldl","-o",str(exe)],check=True)
            server=ThreadingHTTPServer(("127.0.0.1",0),Handler)
            service=Service(d/"test.db",enable_dev_pairing=True);server.service=service
            worker=threading.Thread(target=server.serve_forever,daemon=True);worker.start()
            process=None
            try:
                tokens=[]
                for name in ("HostAlpha","HostBeta"):
                    creds={"name":name,"password":"local-test-password-123"}
                    service.dispatch("POST","/v1/auth/register",creds)
                    tokens.append(service.dispatch("POST","/v1/auth/login",creds)["token"])
                process=subprocess.Popen([str(exe),str(lib),str(incompatible),str(server.server_port)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True)
                codes=process.stdout.readline().strip().split()
                self.assertEqual(len(codes),2)
                for code,token in zip(codes,tokens):
                    self.assertRegex(code,r"^\d{6}$")
                    service.dispatch("POST","/v1/device/approve",{"code":code},token)
                out,err=process.communicate("\n",timeout=20)
                self.assertEqual(process.returncode,0,err+out)
                self.assertIn("PASS:",out)
            finally:
                if process and process.poll() is None:
                    process.kill();process.communicate()
                server.shutdown();server.server_close();worker.join()
