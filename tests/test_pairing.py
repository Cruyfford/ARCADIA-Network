import tempfile
import unittest
from pathlib import Path
from server import Service, Error, digest

class PairingTest(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory()
        self.s=Service(Path(self.tmp.name)/"pair.db",enable_dev_pairing=True)
        self.call=self.s.dispatch
        self.credentials={"name":"PairTest","password":"a-long-local-password"}
        self.call("POST","/v1/auth/register",self.credentials)
        self.user=self.call("POST","/v1/auth/login",self.credentials)["token"]
    def tearDown(self):self.tmp.cleanup()
    def fail(self,status,fn):
        with self.assertRaises(Error) as c:fn()
        self.assertEqual(c.exception.status,status)
    def test_single_use_device_pairing(self):
        pair=self.call("POST","/v1/device/start",{"platform":"ps4"})
        self.assertRegex(pair["code"],r"^[0-9]{6}$")
        secret={"device_secret":pair["device_secret"]}
        self.assertEqual(self.call("POST","/v1/device/poll",secret)["state"],"pending")
        self.fail(401,lambda:self.call("POST","/v1/device/approve",{"code":pair["code"]}))
        self.fail(404,lambda:self.call("POST","/v1/device/poll",{"device_secret":"x"*43}))
        self.call("POST","/v1/device/approve",{"code":pair["code"]},self.user)
        self.fail(404,lambda:self.call("POST","/v1/device/approve",{"code":pair["code"]},self.user))
        result=self.call("POST","/v1/device/poll",secret)
        self.assertEqual(result["state"],"approved")
        self.assertEqual(self.call("GET","/v1/me",{},result["token"])["name"],"PairTest")
        self.fail(404,lambda:self.call("POST","/v1/device/poll",secret))
    def test_expiry_and_disabled(self):
        pair=self.call("POST","/v1/device/start",{"platform":"ps4"})
        with self.s.db() as db:db.execute("UPDATE device_pairs SET expires=0 WHERE code=?",(pair["code"],))
        self.fail(404,lambda:self.call("POST","/v1/device/poll",{"device_secret":pair["device_secret"]}))
        disabled=Service(Path(self.tmp.name)/"disabled.db")
        self.fail(403,lambda:disabled.dispatch("POST","/v1/device/start",{"platform":"ps4"}))
    def test_throttle(self):
        for _ in range(10):
            self.fail(404,lambda:self.call("POST","/v1/device/approve",{"code":"000000"},self.user))
        self.fail(429,lambda:self.call("POST","/v1/device/approve",{"code":"000000"},self.user))

if __name__=="__main__":unittest.main()
