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

## Existing installs are repaired on launch

An `Unreal.ini` created before multiplayer has no `[IpDrv.TcpNetDriver]`,
`[IpDrv.UdpBeacon]`, or `ServerActors`; without the repair it would keep the
compiled 120 s connect timeout and never advertise a LAN game. On launch the
port writes an atomic `.tmp` + `.bak` replacement that:

- seeds the `TcpNetDriver` values and **always enforces**
  `InitialConnectTimeout=20.0` (the 20 s value is a port requirement);
- seeds `UdpBeacon` and forces the working ports `BeaconPort=7776`,
  `ServerBeaconPort=7778`, `BeaconProduct=KHG`;
- adds `IpDrv.UdpBeacon` to a free `ServerActors[N]` slot (under
  `[Engine.GameEngine]`) without overwriting unrelated actors; this base class
  sends the port-only beacon payload the stock `ClientBeaconReceiver` parses
  (the retail `ServerBeacon` sends the full IP:port URL, which the client
  misreads as port 192); older `IpDrv.ServerBeacon` rows are migrated; the
  optional `UdpServerQuery` is not spawned because its next-available bind
  takes 7778 and would starve the beacon;
- sets `DeathMatchGame MaxPlayers=8` / `InitialBots=0` only when absent or at
  the legacy 5/4 defaults, so a deliberate larger value survives;
- preserves comments, unknown rows, and line endings; one-time HUD repair uses
  the same atomic path.

If you need to keep a different connect timeout, set it after launch; the next
launch re-enforces 20 s.

## Ports and firewalls

| Purpose | Protocol | Port |
|---|---|---|
| Game traffic | UDP | 7777 |
| LAN beacon (server listen) | UDP | 7778 |
| LAN beacon (client reply) | UDP | 7776 |
| Server query (optional, not spawned by default) | UDP | 7777 next-free (can take 7778) |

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

## Optional self-hosted master list

There is no hosted public master. If you run one, `tools/khg_master.py` is a
dependency-free reference (UDP heartbeat receiver + HTTP text list):

```bash
python3 tools/khg_master.py --udp-port 27900 --http-port 8080
```

On the host's `Unreal.ini` (the OBB `System/Unreal.ini`), enable the uplink:

```ini
[IpServer.UdpServerUplink]
DoUplink=True
MasterServerAddress=<master-LAN-IP>
MasterServerPort=27900
UpdateMinutes=5
```

On clients, point the optional master-list reader at it:

```ini
[KHG.Master]
Url=http://<master-LAN-IP>:8080/servers
```

The reader fills only **empty** Favorites slots, so the player's own favorites
always win. This is direct-IP infrastructure: the master must be reachable by
both the host (UDP 27900) and clients (HTTP 8080), and the host still needs UDP
7777 forwarded for internet play. It is not a NAT-traversal or relay service.

## Dedicated / headless server (experimental)

The branch includes `KhgServerActivity` in a separate `:server` process using
SDL dummy video/audio and `-server DR01?Game=Klingons.DeathMatchGame?Listen`.
It is not reachable from the normal launcher; the intended launch path is:

```bash
adb shell am start -n com.khg.android/.MainActivity --ez khg_server true
# optional map/game override, including a coop attempt:
adb shell am start -n com.khg.android/.MainActivity --ez khg_server true \
  --es khg_server_map M02 --es khg_server_game Klingons.CoopGame
```

`KhgServerService` is started as a foreground service and the activity holds
`FLAG_KEEP_SCREEN_ON`. This path has not been runtime-validated; Android may
still pause SDL when the activity is backgrounded, and the coop override only
selects `CoopGame` on the requested map — it does not fix campaign scripts,
coop starts, or save/hub assumptions.

## HUD visual check (needs a screenshot)

`HudMode` is per HUD class again (`Klingons.KlingonHUD=2`, intro/null `5`,
`DMHudMode=2`), only `Crosshair` is shared, and the touch action pills were
moved off the bottom weapon/ammo/armour strip.  If the HUD still looks wrong on
a device, the remaining likely variable is the global `UIScale` (currently
`2.0` in `[Unreal.UnrealOptionsMenu]`): KHG's HUD was authored for a 4:3
640x480 canvas and `UIScale` also drives the menu/text scale.  Try
`UIScale=1.75` or `1.5` for a visual comparison before changing native code;
the HUD-scale/menu-scale split needs a screenshot to tune correctly.

## Current limits

- IPv4 LAN and direct-IP internet play; optional self-hosted master list
  (`tools/khg_master.py`), but no hosted public master and no NAT traversal or
  relay yet.
- Listen server is the supported path. A headless `KhgServerActivity` is
  experimental and needs a foreground service for reliable background hosting.
- Deathmatch first. Team modes and cooperative campaign play are not yet
  validated for multiplayer.
- **Auto Aim is single-player only.** In any networked game the effective
  setting is forced off, even if the saved single-player preference is on; the
  preference itself is restored/left untouched for single-player.
- No voice chat; use the in-game text chat.

---

## Android ↔ Linux cross-play

The Linux desktop build uses the same `IpDrv`/`IpServer` source and the same ports. LAN
discovery uses the same UDP broadcast fan-out (limited broadcast, each interface's directed
broadcast, and a /24 fallback) on both platforms.

| Direction | LAN list | Direct IP |
|---|---|---|
| Linux hosts, Android joins | required | `connect <linux-ip>` |
| Android hosts, Linux joins | required | `connect <android-ip>` |
| Linux ↔ Linux | baseline | baseline |
| Android ↔ Android | regression | regression |

Linux firewall:

```sh
sudo ufw allow 7777/udp
sudo ufw allow 7778/udp
```

Manual checks:

1. Both peers use the same retail data set (`Core.u`, `Engine.u`, `Klingons.u`, maps).
2. Host starts DeathMatch (`g_gametype 1`) on a `DR01`–`DR12` map.
3. Client uses the LAN list, or `connect <host-lan-ip>` when discovery is blocked.
4. `netinfo` on the host prints the local IP, game port and beacon ports.
5. `status` on the host lists the joined player with a sane ping.
6. End a match, change map, and reconnect; quit the host and verify the client returns to the
   menu instead of hanging.

Cross-platform runtime results are **needs-runtime-test**; no game or emulator was launched by
the implementation agent. The protocol is the shared UE1 version 1 handshake, and a mismatch in
game data is reported as a package/class load failure.
