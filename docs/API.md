# JSON HTTP API v1

Base URL: http://127.0.0.1:8765

All protected routes use Authorization: Bearer <token>. POST and PUT accept JSON. Responses are JSON. The service returns descriptive error codes and HTTP status codes. Newly created account names are 3–24 characters, A-Z, a-z, 0-9, minus, underscore. Passwords: 12–128 characters.

| Method | Route | JSON payload | Access |
|---|---|---|---|
| GET | /v1/health | — | Public |
| GET | /v1/games | — | Public |
| POST | /v1/auth/register | name, password | Public |
| POST | /v1/auth/login | name, password | Public |
| POST | /v1/auth/logout | — | User |
| GET | /v1/me | — | User |
| POST | /v1/presence | platform | User |
| GET | /v1/friends | — | User |
| POST | /v1/friends/request | name | User |
| POST | /v1/friends/accept | id (requester) | User |
| GET | /v1/rooms | — | User |
| POST | /v1/rooms | game, name, capacity (2–32) | User |
| POST | /v1/matchmaking | game | User |
| POST | /v1/rooms/{id}/join | — | User |
| POST | /v1/rooms/{id}/leave | — | Member |
| POST | /v1/rooms/{id}/messages | message | Member |
| GET | /v1/rooms/{id}/messages | — | Member |
| PUT | /v1/saves/{game}/{slot} | data (base64), revision (0 for new save) | Owner |
| GET | /v1/saves/{game}/{slot} | — | Owner |
| GET | /v1/admin/users | — | Admin |
| POST | /v1/admin/ban | id (user ID), banned (boolean) | Admin |

The accepted demo game ID is arcadia-demo. Console identifiers pc, web, ps3, ps4, ps5, xbox360 are accepted as presence metadata, not a claim of working console support. The demo client uses this API only.

## Trusted-LAN device pairing (opt in with --enable-dev-pairing)

| Method | Route | Payload | Access |
|---|---|---|---|
| POST | /v1/device/start | platform: ps4 | Public, opt-in only |
| POST | /v1/device/approve | code | Signed-in web user |
| POST | /v1/device/poll | device_secret | Holder of temporary device secret |

Codes expire after five minutes. Polling delivers a new eight-hour session once, never the account password. Approvals are throttled per signed-in user. This is local test-only HTTP.


## Original demo player snapshots (trusted LAN only)
Available only with `--enable-dev-pairing`, authenticated members of an `arcadia-demo` room:
- POST `/v1/rooms/{id}/state`: `{"seq":1,"x":125,"y":500}`. Sequence must increase (positive signed 32-bit); coordinates are integers 0–10000. A member may publish at most once every 100 ms; repeated/stale sequences are rejected. Each player occupies at most one row.
- GET `/v1/rooms/{id}/state`: `{"players":[{"id":1,"seq":1,"x":125,"y":500}]}`. Maximum 32 entries; only snapshots younger than 20 seconds, filtered by room membership and ban state. Leaving a room removes the state; owner leaving closes the room.

This is a low-frequency, server-mediated snapshot demo, not general-purpose game netcode, rollback, a LAN-to-internet bridge or a PSN protocol.
