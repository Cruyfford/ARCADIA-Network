import tempfile
import threading
import unittest
from http.server import ThreadingHTTPServer
from pathlib import Path
from urllib.request import urlopen
from server import Handler, Service

class WebTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        self.server.service = Service(Path(self.temp.name) / "test.db")
        self.thread = threading.Thread(target=self.server.serve_forever, daemon=True)
        self.thread.start()
        self.base = "http://127.0.0.1:" + str(self.server.server_port)

    def tearDown(self):
        self.server.shutdown()
        self.server.server_close()
        self.thread.join()
        self.temp.cleanup()

    def test_portal_and_assets(self):
        with urlopen(self.base + "/") as r:
            html = r.read().decode()
            self.assertIn("ARCADIA Network", html)
            self.assertIn('src="/app.js"', html)
            self.assertIn("frame-ancestors 'none'", r.headers["Content-Security-Policy"])
        for path, kind in [("/app.js", "text/javascript"), ("/styles.css", "text/css"),
                           *[("/assets/"+name+".webp", "image/webp") for name in ("hero","frontier","relay","expanse")]]:
            with urlopen(self.base + path) as r:
                self.assertIn(kind, r.headers["Content-Type"])
                self.assertGreater(len(r.read()), 100)

if __name__ == "__main__": unittest.main()
