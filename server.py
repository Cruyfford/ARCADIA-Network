"""ARCADIA Network v0.1: independent, development-only multiplayer service."""
import argparse
import base64
import contextlib
import getpass
import hashlib
import hmac
import json
import os
import re
import secrets
import sqlite3
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

VERSION = "0.5.0"
PLATFORMS = {"pc", "web", "ps3", "ps4", "ps5", "xbox360"}
VERIFIED_GAMES = {"arcadia-demo"}
SCHEMA = """
PRAGMA foreign_keys=ON;
CREATE TABLE IF NOT EXISTS users(
 id INTEGER PRIMARY KEY, name TEXT UNIQUE COLLATE NOCASE NOT NULL, password TEXT NOT NULL,
 role TEXT NOT NULL DEFAULT 'user', banned INTEGER NOT NULL DEFAULT 0, last_seen INTEGER DEFAULT 0,
 platform TEXT DEFAULT 'web');
CREATE TABLE IF NOT EXISTS sessions(
 token TEXT PRIMARY KEY, user_id INTEGER NOT NULL REFERENCES users(id), expires INTEGER NOT NULL);
CREATE TABLE IF NOT EXISTS friends(
 requester INTEGER REFERENCES users(id), recipient INTEGER REFERENCES users(id),
 accepted INTEGER DEFAULT 0, PRIMARY KEY(requester, recipient));
CREATE TABLE IF NOT EXISTS rooms(
 id TEXT PRIMARY KEY, owner INTEGER NOT NULL REFERENCES users(id), game TEXT NOT NULL,
 name TEXT NOT NULL, capacity INTEGER NOT NULL, created INTEGER NOT NULL);
CREATE TABLE IF NOT EXISTS members(
 room TEXT NOT NULL REFERENCES rooms(id) ON DELETE CASCADE, user_id INTEGER NOT NULL REFERENCES users(id),
 PRIMARY KEY(room,user_id));
CREATE TABLE IF NOT EXISTS demo_state(
 room TEXT NOT NULL, user_id INTEGER NOT NULL, seq INTEGER NOT NULL,
 x INTEGER NOT NULL, y INTEGER NOT NULL, updated_ms INTEGER NOT NULL,
 PRIMARY KEY(room,user_id),
 FOREIGN KEY(room,user_id) REFERENCES members(room,user_id) ON DELETE CASCADE);
CREATE TABLE IF NOT EXISTS messages(
 id INTEGER PRIMARY KEY, room TEXT NOT NULL REFERENCES rooms(id) ON DELETE CASCADE,
 author INTEGER REFERENCES users(id), body TEXT NOT NULL, created INTEGER NOT NULL);
CREATE TABLE IF NOT EXISTS device_pairs(
 code TEXT PRIMARY KEY, secret_hash TEXT UNIQUE NOT NULL, expires INTEGER NOT NULL,
 user_id INTEGER REFERENCES users(id));
CREATE TABLE IF NOT EXISTS pairing_throttle(
 user_id INTEGER PRIMARY KEY REFERENCES users(id), window INTEGER NOT NULL, attempts INTEGER NOT NULL);
CREATE TABLE IF NOT EXISTS saves(
 user_id INTEGER REFERENCES users(id), game TEXT, slot TEXT, data BLOB, revision INTEGER,
 PRIMARY KEY(user_id,game,slot));
"""
class Error(Exception):
    def __init__(self, status, message):
        self.status, self.message = status, message

def require(ok, message, status=400):
    if not ok:
        raise Error(status, message)

def now(): return int(time.time())

def password_hash(password, salt=None):
    salt = salt or secrets.token_bytes(16)
    raw = hashlib.scrypt(password.encode(), salt=salt, n=2**14, r=8, p=1)
    return salt.hex() + ":" + raw.hex()

def password_ok(password, encoded):
    return hmac.compare_digest(password_hash(password, bytes.fromhex(encoded.split(":")[0])), encoded)

def digest(token): return hashlib.sha256(token.encode()).hexdigest()

def string(body, key, maxlen=100, minlen=1):
    value = body.get(key)
    require(isinstance(value, str) and minlen <= len(value) <= maxlen, "invalid_" + key)
    return value

def integer(body, key, low, high):
    value = body.get(key)
    require(type(value) is int and low <= value <= high, "invalid_" + key)
    return value

class Service:
    def __init__(self, path, enable_dev_pairing=False):
        self.path = str(path)
        self.enable_dev_pairing = enable_dev_pairing
        with self.db() as db:
            db.executescript(SCHEMA)
            db.execute("PRAGMA journal_mode=WAL")

    @contextlib.contextmanager
    def db(self):
        db = sqlite3.connect(self.path, timeout=10)
        db.row_factory = sqlite3.Row
        db.execute("PRAGMA foreign_keys=ON")
        try:
            yield db
            db.commit()
        except:
            db.rollback()
            raise
        finally:
            db.close()

    def create_user(self, db, body, role="user"):
        name = string(body, "name", 24, 3)
        require(re.fullmatch(r"[A-Za-z0-9_-]+", name), "invalid_name")
        pw = string(body, "password", 128, 12)
        try:
            uid = db.execute("INSERT INTO users(name,password,role) VALUES(?,?,?)",
                             (name,password_hash(pw),role)).lastrowid
        except sqlite3.IntegrityError:
            raise Error(409, "name_taken")
        return {"id":uid,"name":name,"role":role}

    def user(self, db, token):
        require(isinstance(token,str) and 20 <= len(token) <= 200, "auth_required",401)
        u = db.execute("""SELECT u.* FROM sessions s JOIN users u ON u.id=s.user_id
            WHERE s.token=? AND s.expires>? AND u.banned=0""",(digest(token),now())).fetchone()
        require(u is not None, "auth_required",401)
        return u

    def member(self, db, uid, room):
        require(db.execute("SELECT 1 FROM members WHERE room=? AND user_id=?",(room,uid)).fetchone(),
                "room_membership_required",403)

    def summary(self, db, room):
        r = db.execute("""SELECT r.*, COUNT(m.user_id) AS players FROM rooms r
                LEFT JOIN members m ON m.room=r.id WHERE r.id=? GROUP BY r.id""",(room,)).fetchone()
        require(r is not None,"room_not_found",404)
        return dict(r)

    def dispatch(self, method, path, body, token=None):
        with self.db() as db:
            if (method,path)==("GET","/v1/health"):
                return {"status":"ok","version":VERSION,"dev_pairing":self.enable_dev_pairing}
            if (method,path)==("GET","/v1/games"):
                return {"games":[{"id":"arcadia-demo","name":"ARCADIA Demo Protocol","status":"development"}],
                        "console_support":"not_verified"}
            if (method,path)==("POST","/v1/auth/register"):
                return self.create_user(db,body)
            if (method,path)==("POST","/v1/auth/login"):
                name=string(body,"name",24,3); pw=string(body,"password",128,1)
                u=db.execute("SELECT * FROM users WHERE name=?",(name,)).fetchone()
                stored=u["password"] if u else password_hash("invalid-account-placeholder")
                valid=password_ok(pw,stored)
                require(u and not u["banned"] and valid,"invalid_credentials",401)
                raw=secrets.token_urlsafe(32)
                db.execute("DELETE FROM sessions WHERE expires<=?",(now(),))
                db.execute("INSERT INTO sessions VALUES(?,?,?)",(digest(raw),u["id"],now()+86400))
                db.execute("UPDATE users SET last_seen=? WHERE id=?",(now(),u["id"]))
                return {"token":raw,"expires_in":86400,"id":u["id"],"name":u["name"],"role":u["role"]}
            if path.startswith("/v1/device/"):
                require(self.enable_dev_pairing,"device_pairing_disabled",403)
                if (method,path)==("POST","/v1/device/start"):
                    require(body.get("platform")=="ps4","invalid_platform")
                    db.execute("BEGIN IMMEDIATE")
                    db.execute("DELETE FROM device_pairs WHERE expires<=?",(now(),))
                    require(db.execute("SELECT count(*) FROM device_pairs").fetchone()[0]<100,"pairing_capacity",429)
                    while True:
                        code=f"{secrets.randbelow(1000000):06d}"
                        if not db.execute("SELECT 1 FROM device_pairs WHERE code=?",(code,)).fetchone(): break
                    secret=secrets.token_urlsafe(32)
                    db.execute("INSERT INTO device_pairs VALUES(?,?,?,NULL)",(code,digest(secret),now()+300))
                    return {"code":code,"device_secret":secret,"expires_in":300}
                if (method,path)==("POST","/v1/device/poll"):
                    secret=string(body,"device_secret",64,32)
                    db.execute("BEGIN IMMEDIATE")
                    row=db.execute("SELECT * FROM device_pairs WHERE secret_hash=? AND expires>?",(digest(secret),now())).fetchone()
                    require(row is not None,"pairing_expired",404)
                    if row["user_id"] is None: return {"state":"pending"}
                    user=db.execute("SELECT * FROM users WHERE id=? AND banned=0",(row["user_id"],)).fetchone()
                    require(user is not None,"pairing_denied",403)
                    raw=secrets.token_urlsafe(32)
                    db.execute("INSERT INTO sessions VALUES(?,?,?)",(digest(raw),user["id"],now()+28800))
                    db.execute("DELETE FROM device_pairs WHERE code=?",(row["code"],))
                    return {"state":"approved","token":raw,"name":user["name"],"expires_in":28800}
            u=self.user(db,token)
            uid=u["id"]
            if (method,path)==("POST","/v1/device/approve"):
                code=string(body,"code",6,6)
                require(re.fullmatch(r"[0-9]{6}",code),"invalid_code")
                db.execute("BEGIN IMMEDIATE")
                row=db.execute("SELECT * FROM pairing_throttle WHERE user_id=?",(uid,)).fetchone()
                window=now()//300
                attempts=(row["attempts"] if row and row["window"]==window else 0)+1
                require(attempts<=10,"pairing_rate_limit",429)
                db.execute("INSERT INTO pairing_throttle VALUES(?,?,?) ON CONFLICT(user_id) DO UPDATE SET window=excluded.window,attempts=excluded.attempts",(uid,window,attempts))
                if not db.execute("UPDATE device_pairs SET user_id=? WHERE code=? AND expires>? AND user_id IS NULL",(uid,code,now())).rowcount:
                    db.commit()
                    raise Error(404,"pairing_code_not_found")
                return {"ok":True}

            if (method,path)==("POST","/v1/auth/logout"):
                db.execute("DELETE FROM sessions WHERE token=?",(digest(token),))
                return {"ok":True}
            if (method,path)==("GET","/v1/me"):
                return {key:u[key] for key in ("id","name","role","platform","last_seen")}
            if (method,path)==("POST","/v1/presence"):
                platform=string(body,"platform",12)
                require(platform in PLATFORMS,"invalid_platform")
                db.execute("UPDATE users SET last_seen=?,platform=? WHERE id=?",(now(),platform,uid))
                return {"ok":True,"platform":platform,"compatibility":"not_verified" if platform not in {"pc","web"} else "development"}
            if (method,path)==("GET","/v1/friends"):
                data=db.execute("""SELECT u.id,u.name,f.accepted, (f.requester=?) AS outgoing,
                    (u.last_seen>?) AS online FROM friends f JOIN users u
                    ON u.id=CASE WHEN f.requester=? THEN f.recipient ELSE f.requester END
                    WHERE f.requester=? OR f.recipient=?""",(uid,now()-90,uid,uid,uid)).fetchall()
                return {"friends":[dict(r) for r in data]}
            if (method,path)==("POST","/v1/friends/request"):
                name=string(body,"name",24)
                other=db.execute("SELECT id FROM users WHERE name=? AND banned=0",(name,)).fetchone()
                require(other and other["id"]!=uid,"unknown_player",404)
                oid=other["id"]
                db.execute("BEGIN IMMEDIATE")
                existing=db.execute("SELECT 1 FROM friends WHERE (requester=? AND recipient=?) OR (requester=? AND recipient=?)",(uid,oid,oid,uid)).fetchone()
                require(not existing,"request_exists",409)
                db.execute("INSERT INTO friends VALUES(?,?,0)",(uid,oid))
                return {"ok":True}
            if (method,path)==("POST","/v1/friends/accept"):
                oid=integer(body,"id",1,2**31-1)
                require(db.execute("UPDATE friends SET accepted=1 WHERE requester=? AND recipient=? AND accepted=0",(oid,uid)).rowcount==1,"request_not_found",404)
                return {"ok":True}
            if (method,path)==("GET","/v1/rooms"):
                ids=db.execute("SELECT id FROM rooms ORDER BY created DESC LIMIT 100").fetchall()
                return {"rooms":[self.summary(db,r["id"]) for r in ids]}
            if method=="POST" and path in {"/v1/rooms","/v1/matchmaking"}:
                game=string(body,"game",40)
                require(game in VERIFIED_GAMES,"game_not_supported",422)
                db.execute("BEGIN IMMEDIATE")
                if path.endswith("matchmaking"):
                    for rec in db.execute("SELECT id FROM rooms WHERE game=? ORDER BY created",(game,)).fetchall():
                        room=self.summary(db,rec["id"])
                        if room["players"] < room["capacity"]:
                            db.execute("INSERT OR IGNORE INTO members VALUES(?,?)",(room["id"],uid))
                            return self.summary(db,room["id"])
                    name="Open matchmaking"; capacity=8
                else:
                    name=string(body,"name",64); capacity=integer(body,"capacity",2,32)
                rid=secrets.token_hex(6)
                db.execute("INSERT INTO rooms VALUES(?,?,?,?,?,?)",(rid,uid,game,name,capacity,now()))
                db.execute("INSERT INTO members VALUES(?,?)",(rid,uid))
                return self.summary(db,rid)
            # Original demo only: authenticated room-scoped, bounded state snapshots.
            # Not a transparent transport or an implementation of any commercial game protocol.
            state_match=re.fullmatch(r"/v1/rooms/([0-9a-f]{12})/state",path)
            if state_match and method in {"GET","POST"}:
                rid=state_match.group(1)
                require(self.enable_dev_pairing,"demo_state_disabled",403)
                if method=="POST": db.execute("BEGIN IMMEDIATE")
                self.member(db,uid,rid)
                require(self.summary(db,rid)["game"]=="arcadia-demo","game_not_supported",422)
                tick=int(time.time()*1000)
                if method=="POST":
                    seq=integer(body,"seq",1,2**31-1)
                    x=integer(body,"x",0,10000); y=integer(body,"y",0,10000)
                    old=db.execute("SELECT seq,updated_ms FROM demo_state WHERE room=? AND user_id=?",(rid,uid)).fetchone()
                    if old:
                        require(seq>old["seq"],"state_sequence_conflict",409)
                        require(tick-old["updated_ms"]>=100,"state_rate_limit",429)
                    db.execute("""INSERT INTO demo_state VALUES(?,?,?,?,?,?)
                        ON CONFLICT(room,user_id) DO UPDATE SET seq=excluded.seq,x=excluded.x,
                        y=excluded.y,updated_ms=excluded.updated_ms""",(rid,uid,seq,x,y,tick))
                    db.execute("UPDATE users SET last_seen=? WHERE id=?",(now(),uid))
                    return {"ok":True,"seq":seq}
                rows=db.execute("""SELECT d.user_id AS id,d.seq,d.x,d.y FROM demo_state d
                    JOIN users u ON u.id=d.user_id
                    WHERE d.room=? AND u.banned=0 AND d.updated_ms>? ORDER BY d.user_id LIMIT 32""",
                    (rid,tick-20000)).fetchall()
                return {"players":[dict(r) for r in rows]}
            m=re.fullmatch(r"/v1/rooms/([0-9a-f]{12})/(join|leave|messages)",path)
            if m:
                rid,action=m.groups()
                if (method,action)==("POST","join"):
                    db.execute("BEGIN IMMEDIATE")
                    room=self.summary(db,rid)
                    if not db.execute("SELECT 1 FROM members WHERE room=? AND user_id=?",(rid,uid)).fetchone():
                        require(room["players"]<room["capacity"],"room_full",409)
                        db.execute("INSERT INTO members VALUES(?,?)",(rid,uid))
                    return self.summary(db,rid)
                self.member(db,uid,rid)
                if (method,action)==("POST","leave"):
                    room=self.summary(db,rid)
                    if uid==room["owner"]:
                        db.execute("DELETE FROM rooms WHERE id=?",(rid,))
                    else:
                        db.execute("DELETE FROM members WHERE room=? AND user_id=?",(rid,uid))
                    return {"ok":True}
                if (method,action)==("POST","messages"):
                    msg=string(body,"message",500)
                    db.execute("INSERT INTO messages(room,author,body,created) VALUES(?,?,?,?)",(rid,uid,msg,now()))
                    return {"ok":True}
                if (method,action)==("GET","messages"):
                    rows=db.execute("""SELECT m.id,u.name,m.body,m.created FROM messages m
                        JOIN users u ON u.id=m.author WHERE room=? ORDER BY m.id DESC LIMIT 100""",(rid,)).fetchall()
                    return {"messages":[dict(r) for r in reversed(rows)]}
            m=re.fullmatch(r"/v1/saves/([a-z0-9-]{1,40})/([A-Za-z0-9_-]{1,32})",path)
            if m:
                game,slot=m.groups()
                require(game in VERIFIED_GAMES,"game_not_supported",422)
                if method=="GET":
                    r=db.execute("SELECT data,revision FROM saves WHERE user_id=? AND game=? AND slot=?",(uid,game,slot)).fetchone()
                    require(r,"save_not_found",404)
                    return {"data":base64.b64encode(r["data"]).decode(),"revision":r["revision"]}
                if method=="PUT":
                    encoded=string(body,"data",700000,0)
                    try: data=base64.b64decode(encoded,validate=True)
                    except ValueError: raise Error(400,"invalid_base64")
                    require(len(data)<=512*1024,"save_too_large",413)
                    rev=integer(body,"revision",0,2**31-2)
                    db.execute("BEGIN IMMEDIATE")
                    current=db.execute("SELECT revision FROM saves WHERE user_id=? AND game=? AND slot=?",(uid,game,slot)).fetchone()
                    require((current["revision"] if current else 0)==rev,"revision_conflict",409)
                    db.execute("""INSERT INTO saves VALUES(?,?,?,?,?) ON CONFLICT(user_id,game,slot)
                        DO UPDATE SET data=excluded.data,revision=excluded.revision""",(uid,game,slot,data,rev+1))
                    return {"revision":rev+1}
            if path.startswith("/v1/admin/"):
                require(u["role"]=="admin","admin_required",403)
                if (method,path)==("GET","/v1/admin/users"):
                    return {"users":[dict(r) for r in db.execute("SELECT id,name,role,banned,last_seen,platform FROM users ORDER BY id LIMIT 500")]}
                if (method,path)==("POST","/v1/admin/ban"):
                    target=integer(body,"id",1,2**31-1)
                    banned=body.get("banned")
                    require(type(banned) is bool and target!=uid,"invalid_target")
                    require(db.execute("UPDATE users SET banned=? WHERE id=? AND role='user'",(int(banned),target)).rowcount,"user_not_found",404)
                    if banned:
                        db.execute("DELETE FROM sessions WHERE user_id=?",(target,))
                        db.execute("DELETE FROM rooms WHERE owner=?",(target,))
                        db.execute("DELETE FROM members WHERE user_id=?",(target,))
                    return {"ok":True}
            raise Error(404,"not_found")

WEB_ROOT = Path(__file__).resolve().parent / "web"
WEB_FILES = {
    "/": ("index.html", "text/html; charset=utf-8"),
    "/app.js": ("app.js", "text/javascript; charset=utf-8"),
    "/styles.css": ("styles.css", "text/css; charset=utf-8"),
    **{"/assets/"+name+".webp": ("assets/"+name+".webp", "image/webp")
       for name in ("hero", "frontier", "relay", "expanse")},
}

class Handler(BaseHTTPRequestHandler):
    def serve_web(self):
        entry = WEB_FILES.get(self.path.split("?")[0])
        if entry is None:
            return False
        try:
            raw = (WEB_ROOT / entry[0]).read_bytes()
        except FileNotFoundError:
            self.send_error(404)
            return True
        self.send_response(200)
        self.send_header("Content-Type", entry[1])
        self.send_header("Content-Length", str(len(raw)))
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Referrer-Policy", "no-referrer")
        self.send_header("Content-Security-Policy", "default-src 'self'; script-src 'self'; style-src 'self'; img-src 'self'; connect-src 'self'; object-src 'none'; base-uri 'none'; frame-ancestors 'none'; form-action 'self'")
        self.send_header("Cache-Control", "no-cache")
        self.end_headers()
        self.wfile.write(raw)
        return True

    def handle_api(self):
        if self.command == "GET" and self.serve_web():
            return
        try:
            length=int(self.headers.get("Content-Length","0"))
            require(0<=length<=750000,"body_too_large",413)
            body=json.loads(self.rfile.read(length)) if length else {}
            require(isinstance(body,dict),"invalid_body")
            auth=self.headers.get("Authorization","")
            token=auth[7:] if auth.startswith("Bearer ") else None
            payload=self.server.service.dispatch(self.command,self.path.split("?")[0],body,token)
            code=200
        except Error as e: code,payload=e.status,{"error":e.message}
        except (ValueError,UnicodeError): code,payload=400,{"error":"invalid_request"}
        except Exception:
            self.log_error("Internal error")
            code,payload=500,{"error":"internal_error"}
        raw=json.dumps(payload,separators=(",",":")).encode()
        self.send_response(code)
        self.send_header("Content-Type","application/json; charset=utf-8")
        self.send_header("Content-Length",str(len(raw)))
        self.send_header("Cache-Control","no-store")
        self.send_header("X-Content-Type-Options","nosniff")
        self.end_headers()
        self.wfile.write(raw)
    do_GET=do_POST=do_PUT=handle_api

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--db",default=os.getenv("ARCADIA_DB","arcadia.sqlite3"))
    p.add_argument("--host",default="127.0.0.1")
    p.add_argument("--port",type=int,default=8765)
    p.add_argument("--create-admin")
    p.add_argument("--enable-dev-pairing",action="store_true",help="Enable PS4 pairing ONLY on a trusted local test network")
    args=p.parse_args()
    svc=Service(args.db,enable_dev_pairing=args.enable_dev_pairing)
    if args.create_admin:
        pw=getpass.getpass("Admin password (12+ characters): ")
        with svc.db() as db: print(svc.create_user(db,{"name":args.create_admin,"password":pw},"admin"))
        return
    server=ThreadingHTTPServer((args.host,args.port),Handler)
    server.service=svc
    print(f"ARCADIA Network {VERSION} listening on {args.host}:{args.port}",flush=True)
    server.serve_forever()
if __name__=="__main__": main()
