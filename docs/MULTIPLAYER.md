# Multiplayer (LAN)

This build supports **LAN deathmatch** on Android. It uses KHG's original UE1
networking stack (`IpDrv.TcpNetDriver`, UDP port **7777**) and the original
KHG menus.

## Host a game

1. Main menu → **Multiplayer** → **Host Game**.
2. Choose **Deathmatch** and a DeathRite map (`DR01`–`DR12`).
3. Choose **Start** (listen server). The host plays and serves at the same time.
4. The game advertises itself on the LAN. Clients normally find it under
   **Multiplayer → Join Game → LAN** within a few seconds.

The host's local address is shown by the `NETINFO` console command. The host
must stay in the foreground; Android may freeze background apps and drop the
session.

## Join a game

- **LAN:** Multiplayer → Join Game → LAN, then select the server.
- **Direct IP:** Multiplayer → Join Game, select the server-address field and
  enter `192.168.1.50:7777` (or `hostname:7777`). This works even when the LAN
  list is empty or broadcasts are blocked.
- **Favorites:** the Join menu's Favorites page stores addresses between runs.

If a connection cannot be established, the game returns to the menu after a
short timeout. Press **Back** to cancel a connection attempt immediately.

## Ports and firewalls

| Purpose | Protocol | Port |
|---|---|---|
| Game traffic | UDP | 7777 |
| LAN beacon (server listen) | UDP | 7778 |
| LAN beacon (client reply) | UDP | 7776 |
| Server query (optional) | UDP | 7779 (next free after 7777/7778) |

For LAN play, allow UDP 7776–7778 on the host device and turn off Wi-Fi
**AP/client isolation** on the router. For internet play, forward UDP **7777**
(and 7778 if you want LAN discovery) on the router; carrier-grade NAT prevents
hosting over mobile data.

## Troubleshooting

- **LAN list is empty:** some Wi-Fi stacks filter broadcast. Use **Direct IP**,
  or put both devices on the same hotspot/AP with isolation disabled.
- **"Could not connect":** verify the host is in a game, the IP/port are
  correct, and UDP 7777 is allowed.
- **Connection drops when switching apps:** Android suspends the game; resume
  quickly or rejoin. Background hosting is not supported in this build.
- **Different game data:** both devices must use the same KHG data/version.
  The server rejects incompatible packages before loading the map.

## Current limits

- IPv4 LAN and direct-IP internet play; no built-in master server or NAT
  traversal yet.
- Listen server only (the host renders and plays); no headless dedicated
  server UI yet.
- Deathmatch first. Team modes and cooperative campaign play are not yet
  validated for multiplayer.
- No voice chat; use the in-game text chat.
