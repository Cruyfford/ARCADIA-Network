# ARCADIA Network

Independent multiplayer-network prototype inspired by community game-revival services. ARCADIA is not affiliated with Sony, Microsoft, or any game publisher. It uses its own API, users, sessions, and demo protocol. No official PSN/Xbox credentials, servers, games, proprietary libraries or assets are included.

## Version 0.1.0 — development preview

- Python 3.12+ standard-library HTTP API with SQLite; no third-party dependencies.
- Account registration/login, expiring bearer sessions, scrypt password hashes, logout.
- Presence heartbeat, friend requests and acceptance.
- Game lobbies, join/leave, capacity enforcement, automatic demo matchmaking.
- Room messages.
- Versioned, account-isolated demo cloud save slots (512 KiB maximum).
- Local administrator creation, user listing, banning/unbanning and session revocation.
- Console identifiers are metadata only. No PS3/PS4/PS5/Xbox 360 plugin, PKG, native game handshake, game transport/relay, voice, trophies, original-game server compatibility or live cloud deployment exists yet.

## Run locally (Windows, macOS, Linux)

Install Python 3.12+ and open a terminal in this folder:

```sh
python server.py
```

The server listens at http://127.0.0.1:8765 by default; it creates a local SQLite database. For a demonstration in another terminal:

```sh
python demo.py
```

Run automated tests:

```sh
python -m unittest discover -s tests -v
```

Create an admin interactively (password is prompted, not stored in command history):

```sh
python server.py --create-admin CRUYFFORD
```

## Arabic — طريقة التشغيل

شغّل server.py باستخدام Python 3.12 أو أحدث. ثم شغّل demo.py في نافذة أخرى لتجربة عميلين على شبكة ARCADIA. هذه نسخة تطوير محلية، وليست بديلاً جاهزاً لخدمة PSN، ولا تشغّل ألعاب PlayStation التجارية حالياً.

## API and next steps

See [API reference](docs/API.md) and [roadmap](docs/ROADMAP.md). The protocol is independent from commercial console protocols. Future support for a game needs a separately tested lawful adapter, with owned games and permission where necessary.

**Do not expose this prototype directly to the internet.** Before production, add HTTPS, rate limits and abuse protection, database backups, audit logging, privacy/account deletion tools, monitoring, moderation, stale-room cleanup, and load tests. Text chat is not end-to-end encrypted. Demo accounts and rooms persist until removed; a room closes when its owner leaves. The in-game transport is not implemented.
