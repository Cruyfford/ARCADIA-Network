"""Smoke test using two independent HTTP clients against a running server."""
import json
import secrets
import urllib.request

BASE="http://127.0.0.1:8765/v1"

def api(method,route,data=None,token=None):
    headers={"Content-Type":"application/json"}
    if token: headers["Authorization"]="Bearer "+token
    req=urllib.request.Request(BASE+route, data=json.dumps(data).encode() if data is not None else None, headers=headers, method=method)
    with urllib.request.urlopen(req,timeout=5) as response:
        return json.load(response)

def player():
    d={"name":"demo_"+secrets.token_hex(4),"password":secrets.token_urlsafe(24)}
    api("POST","/auth/register",d)
    return api("POST","/auth/login",d)

def main():
    assert api("GET","/health")["status"]=="ok"
    a,b=player(),player()
    for u in (a,b): api("POST","/presence",{"platform":"pc"},u["token"])
    api("POST","/friends/request",{"name":b["name"]},a["token"])
    api("POST","/friends/accept",{"id":a["id"]},b["token"])
    # Use a unique room for a deterministic multi-user demonstration.
    room=api("POST","/rooms",{"name":"Demo "+secrets.token_hex(2),"game":"arcadia-demo","capacity":2},a["token"])
    path="/rooms/"+room["id"]
    assert api("POST",path+"/join",{},b["token"])["players"]==2
    api("POST",path+"/messages",{"message":"Connected through ARCADIA!"},b["token"])
    assert api("GET",path+"/messages",token=a["token"])["messages"][0]["body"]=="Connected through ARCADIA!"
    api("POST",path+"/leave",{},a["token"])
    for u in (a,b): api("POST","/auth/logout",{},u["token"])
    print("PASS: two HTTP clients registered, authenticated, joined the same room and exchanged a message.")
if __name__=="__main__": main()
