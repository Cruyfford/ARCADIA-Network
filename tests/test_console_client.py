import json
import shutil
import subprocess
import tempfile
import threading
import unittest
from pathlib import Path
from http.server import ThreadingHTTPServer
from server import Handler, Service

@unittest.skipUnless(shutil.which("gcc"), "C compiler unavailable")
class ConsoleClientTest(unittest.TestCase):
    def test_portable_native_api_client(self):
        root=Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/"arc-client-test"
            source=root/"console/ps4"
            subprocess.run(["gcc","-std=c11","-Wall","-Wextra","-Werror",
                str(source/"src/arcadia.c"),str(source/"tests/live_client.c"),"-o",str(exe)],check=True)
            server=ThreadingHTTPServer(("127.0.0.1",0),Handler)
            service=Service(Path(d)/"pair.db",enable_dev_pairing=True)
            server.service=service
            th=threading.Thread(target=server.serve_forever,daemon=True);th.start()
            try:
                creds={"name":"ConsoleHost","password":"test-console-host-password"}
                service.dispatch("POST","/v1/auth/register",creds)
                token=service.dispatch("POST","/v1/auth/login",creds)["token"]
                p=subprocess.Popen([str(exe),str(server.server_port)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True)
                try:
                    code=p.stdout.readline().strip()
                    self.assertRegex(code,r"^[0-9]{6}$")
                    service.dispatch("POST","/v1/device/approve",{"code":code},token)
                    out,errors=p.communicate("\n",timeout=20)
                    self.assertEqual(p.returncode,0,errors+out)
                    self.assertIn("PASS:",out)
                finally:
                    if p.poll() is None:p.kill();p.communicate()
            finally:
                server.shutdown();server.server_close();th.join()

if __name__=="__main__":unittest.main()
