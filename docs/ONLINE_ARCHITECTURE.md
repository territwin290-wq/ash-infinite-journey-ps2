# Online Architecture

Ash Infinite Journey PS2 Edition is offline-first. Network play is an optional layer and must never block the single-player campaign.

## Proposed layout
- PS2 game client: menus, local save data, game simulation, and network client.
- Online gateway: a small HTTPS service for login/profile and a TCP or UDP game protocol only where needed.
- Backend services: profiles, friends/presence, trade listings and confirmations, battle session coordination, and event data.
- Database: server-authoritative player IDs, inventory ownership, trade history, and event state.
- Admin/moderation tools: abuse reports, account restrictions, server status, and audit logs.

## Feature rollout
1. Read-only server status and downloadable event/news data.
2. Player profile lookup and friend codes.
3. Trade request, both-player confirmation, and atomic server-side inventory exchange.
4. Turn-based battle session matchmaking and result validation.
5. Small co-op lobbies and synchronized player positions.
6. Seasonal events and additional shared activities.

## Security and reliability
- Do not store passwords in the PS2 game client.
- Use short-lived session tokens and server-side authorization.
- Validate every trade and reward on the server; never trust client-supplied inventory changes.
- Add request IDs, replay protection, rate limits, timeouts, and disconnect recovery.
- Keep a local save backup and make online features fail gracefully.
- Avoid peer-to-peer authority for valuable items or progression.

## Hardware reality
PS2 online support depends on the console/network adapter or compatible emulator networking, plus a compatible homebrew network stack and server protocol. Network functionality must be tested on actual target hardware and emulator configurations. Modern HTTPS/TLS and authentication can be demanding for original hardware, so the gateway may need a deliberately small, well-documented protocol. No online feature is considered complete until tested on supported setups.
