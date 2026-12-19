# ARCADIA Network roadmap

## 0.1 — local service
Implemented: accounts, sessions, presence, friends, lobbies, chat, matching, demo saves and administrative moderation. Test coverage includes multi-user flows. Transport is JSON over HTTP only.

## 0.2 — original web companion (development) and production readiness
- HTTPS reverse proxy, rate limits, login throttling, abuse reports, audit logs, account deletion, backup, monitoring.
- Implemented: original responsive web portal, account/forms, room/chat, friend requests, demo saves, administrator actions. Native console and mobile applications remain planned.
- Real-time events with reconnect; lobby expiration and session lifecycle.
- Application-level gameplay demo via authenticated relay; performance and loss tests.

## 0.3+ — native client research
- PS3 HEN/CFW: first test a legal homebrew API client; build on the appropriate open development toolchain and test on user-owned hardware.
- PS4: native companion prototype source and CI package target added in 0.3. Portable C client passes server integration tests; cross-compile and physical console testing remain necessary. Native commercial-game adapters are not implemented.
- PS5 and Xbox 360: investigate available homebrew APIs before claiming support.
- Per-game adapters: document supported title IDs, versions, platforms, networking modes, legal availability, and evidence of successful tests. No fabricated compatibility entries.
- Prioritize original homebrew multiplayer games and games with documented or authorized dedicated-server interfaces.
- Evaluate voice, opt-in trophies, and cloud-save integrations separately.

No planned stage is marked complete simply because a console identifier exists in the backend.
