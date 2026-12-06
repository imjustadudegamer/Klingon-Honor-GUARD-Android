package com.khg.android;

import java.util.ArrayList;
import java.util.List;

/**
 * Pure-Java, line-preserving Unreal.ini repair for existing installs.
 *
 * The shipped asset has multiplayer sections, but an install whose Unreal.ini
 * predates multiplayer has none of them.  These repairs seed/force only the
 * port-required rows, preserve comments/unknown rows/line endings, and never
 * duplicate a ServerActor.  Host-side fixture-tested.
 */
final class KhgConfigRepair {
    private KhgConfigRepair() {}

    static String repairMultiplayerConfig(String text) {
        if (text == null) text = "";
        String out = text;

        // Existing installs often have NetworkDevice but no TcpNetDriver block,
        // so they kept the compiled 120 s connect timeout.  20 s is a port
        // requirement; the other values are seeded only when absent.
        out = setIfAbsent(out, "IpDrv.TcpNetDriver", "ConnectionTimeout", "15.0");
        out = setValue(out, "IpDrv.TcpNetDriver", "InitialConnectTimeout", "20.0");
        out = setIfAbsent(out, "IpDrv.TcpNetDriver", "AckTimeout", "1.0");
        out = setIfAbsent(out, "IpDrv.TcpNetDriver", "KeepAliveTime", "1.0");
        out = setIfAbsent(out, "IpDrv.TcpNetDriver", "DefaultByteLimit", "12000");
        out = setIfAbsent(out, "IpDrv.TcpNetDriver", "MaxClientByteLimit", "25000");
        out = setValue(out, "IpDrv.TcpNetDriver", "MaxTicksPerSecond", "60");
        out = setIfAbsent(out, "IpDrv.TcpNetDriver", "ServerTravelPause", "4.0");

        out = setIfAbsent(out, "IpDrv.UdpBeacon", "DoBeacon", "True");
        out = setIfAbsent(out, "IpDrv.UdpBeacon", "BeaconTime", "0.50");
        out = setIfAbsent(out, "IpDrv.UdpBeacon", "BeaconTimeout", "5.0");
        // These two ports must match the beacon/client code; force rather than
        // seed so an old 7777/7776 mismatch cannot silently break discovery.
        out = setValue(out, "IpDrv.UdpBeacon", "BeaconPort", "7776");
        out = setValue(out, "IpDrv.UdpBeacon", "ServerBeaconPort", "7778");
        out = setValue(out, "IpDrv.UdpBeacon", "BeaconProduct", "KHG");

        out = setIfAbsent(out, "IpServer.UdpServerUplink", "DoUplink", "False");
        out = setIfAbsent(out, "IpServer.UdpServerUplink", "MasterServerPort", "27900");
        out = setIfAbsent(out, "IpServer.UdpServerUplink", "UpdateMinutes", "5");

        // UdpBeacon is the LAN advertiser used by the stock client parser.
        // UdpServerQuery is not spawned: it binds GetServerPort() with
        // next-available and would take 7778, preventing the beacon from
        // binding its port.
        out = ensureServerActors(out, new String[] { "IpDrv.UdpBeacon" });

        // PC/controller keyboard weapon bindings; set-if-absent preserves user rebinds.
        out = setIfAbsent(out, "Engine.Input", "0", "SwitchWeapon 10");
        for (int i = 1; i <= 9; i++)
            out = setIfAbsent(out, "Engine.Input", String.valueOf(i), "SwitchWeapon " + i);
        out = setIfAbsent(out, "Engine.Input", "MouseWheelDown", "NextWeapon");
        out = setIfAbsent(out, "Engine.Input", "MouseWheelUp", "PrevWeapon");
        out = setIfAbsent(out, "Engine.Input", "Slash", "NextWeapon");
        out = setIfAbsent(out, "Engine.Input", "GreyPlus", "NextWeapon");
        out = setIfAbsent(out, "Engine.Input", "GreyMinus", "PrevWeapon");
        out = setIfAbsent(out, "Engine.Input", "R", "ReloadWeapon");
        out = setIfAbsent(out, "Engine.Input", "Semicolon", "ThrowWeapon");

        // DM only: a legacy 5-player/4-bot default is widened once; a deliberate
        // larger MaxPlayers or non-legacy InitialBots is preserved.
        String maxPlayers = getValue(out, "Klingons.DeathMatchGame", "MaxPlayers");
        if (maxPlayers == null || maxPlayers.trim().isEmpty() || atoi(maxPlayers) <= 5)
            out = setValue(out, "Klingons.DeathMatchGame", "MaxPlayers", "8");
        String initialBots = getValue(out, "Klingons.DeathMatchGame", "InitialBots");
        if (initialBots == null || initialBots.trim().isEmpty() || atoi(initialBots) == 4)
            out = setValue(out, "Klingons.DeathMatchGame", "InitialBots", "0");

        return out;
    }

    /**
     * Port default: HUD mode 2 (the compact combat HUD).  Existing installs
     * that still carry the retail default 1, or the broken null mode 5 copied
     * by an older build, are moved to 2 once.  A deliberate 0/2/3/4 choice is
     * preserved, as is IntroNull's 5.
     */
    static String defaultHudModeTwo(String text) {
        if (text == null) return "";
        String out = text;
        String hud = getValue(out, "Klingons.KlingonHUD", "HudMode");
        if (hud == null || hud.trim().isEmpty() || atoi(hud) == 1 || atoi(hud) == 5)
            out = setValue(out, "Klingons.KlingonHUD", "HudMode", "2");
        String dm = getValue(out, "Klingons.KlingonHUD", "DMHudMode");
        if (dm == null || dm.trim().isEmpty() || atoi(dm) == 1 || atoi(dm) == 5)
            out = setValue(out, "Klingons.KlingonHUD", "DMHudMode", "2");
        return out;
    }

    static String migrateHudMode(String text) {
        if (text == null) return "";
        String out = text;
        if (atoi(getValue(out, "Klingons.KlingonHUD", "HudMode")) == 5)
            out = setValue(out, "Klingons.KlingonHUD", "HudMode", "1");
        for (String section : new String[] {
                "Unreal.UnrealHUD", "UnrealI.UnrealHUD", "UnrealShare.UnrealHUD" }) {
            if (atoi(getValue(out, section, "HudMode")) == 5)
                out = setValue(out, section, "HudMode", "1");
        }
        return out;
    }

    private static int atoi(String s) {
        try { return Integer.parseInt(s.trim()); } catch (Exception e) { return 0; }
    }

    private static String ensureServerActors(String text, String[] desired) {
        List<String> values = new ArrayList<>();
        for (int i = 0; i < 16; i++)
            values.add(trim(getValue(text, "Engine.GameEngine", "ServerActors[" + i + "]")));
        List<Integer> free = new ArrayList<>();
        String out = text;
        // Migrate the retail ServerBeacon class: it sends the full ip:port URL,
        // but ClientBeaconReceiver reads the first token as the port. The base
        // UdpBeacon sends the port-only payload the client expects.
        for (int i = 0; i < 16; i++) {
            if (values.get(i).equalsIgnoreCase("IpDrv.ServerBeacon")) {
                values.set(i, "IpDrv.UdpBeacon");
                out = setValue(out, "Engine.GameEngine", "ServerActors[" + i + "]", "IpDrv.UdpBeacon");
            }
            if (values.get(i).isEmpty()) free.add(i);
        }
        for (String want : desired) {
            boolean present = false;
            for (String v : values) if (v.equalsIgnoreCase(want)) { present = true; break; }
            if (present || free.isEmpty()) continue;
            int slot = free.remove(0);
            values.set(slot, want);
            out = setValue(out, "Engine.GameEngine", "ServerActors[" + slot + "]", want);
        }
        return out;
    }

    private static String trim(String s) { return s == null ? "" : s.trim(); }

    private static String getValue(String text, String section, String key) {
        List<String> lines = lines(text);
        int header = -1;
        for (int i = 0; i < lines.size(); i++)
            if (isSection(lines.get(i), section)) { header = i; break; }
        if (header < 0) return null;
        for (int i = header + 1; i < lines.size(); i++) {
            if (isHeader(lines.get(i))) break;
            if (isKey(lines.get(i), key)) {
                String body = body(lines.get(i));
                int eq = body.indexOf('=');
                return eq >= 0 ? body.substring(eq + 1).trim() : "";
            }
        }
        return null;
    }

    private static String setIfAbsent(String text, String section, String key, String value) {
        return getValue(text, section, key) != null ? text : setValue(text, section, key, value);
    }

    private static String setValue(String text, String section, String key, String value) {
        if (text == null) text = "";
        String eol = eol(text);
        List<String> lines = lines(text);
        int header = -1;
        for (int i = 0; i < lines.size(); i++)
            if (isSection(lines.get(i), section)) { header = i; break; }
        if (header < 0) {
            StringBuilder out = new StringBuilder(text);
            if (out.length() > 0 && out.charAt(out.length() - 1) != '\n') out.append(eol);
            if (out.length() > 0) out.append(eol);
            out.append('[').append(section).append(']').append(eol);
            out.append(key).append('=').append(value).append(eol);
            return out.toString();
        }
        int end = lines.size();
        for (int i = header + 1; i < lines.size(); i++)
            if (isHeader(lines.get(i))) { end = i; break; }
        int target = -1;
        for (int i = header + 1; i < end; i++)
            if (isKey(lines.get(i), key)) { target = i; break; }
        StringBuilder out = new StringBuilder(text.length() + 32);
        boolean inserted = false;
        for (int i = 0; i < lines.size(); i++) {
            if (i == end && target < 0) {
                if (out.length() > 0 && out.charAt(out.length() - 1) != '\n') out.append(eol);
                out.append(key).append('=').append(value).append(eol);
                inserted = true;
            }
            if (i == target) {
                out.append(key).append('=').append(value).append(term(lines.get(i)));
            } else {
                out.append(lines.get(i));
            }
        }
        if (!inserted && target < 0) {
            if (out.length() > 0 && out.charAt(out.length() - 1) != '\n') out.append(eol);
            out.append(key).append('=').append(value).append(eol);
        }
        return out.toString();
    }

    private static List<String> lines(String text) {
        List<String> out = new ArrayList<>();
        int start = 0;
        for (int i = 0; i < text.length(); i++) {
            if (text.charAt(i) == '\n') { out.add(text.substring(start, i + 1)); start = i + 1; }
        }
        if (start < text.length()) out.add(text.substring(start));
        return out;
    }

    private static String eol(String text) {
        int n = text.indexOf('\n');
        return n > 0 && text.charAt(n - 1) == '\r' ? "\r\n" : "\n";
    }

    private static String body(String line) {
        int end = line.length();
        while (end > 0 && (line.charAt(end - 1) == '\n' || line.charAt(end - 1) == '\r')) end--;
        return line.substring(0, end);
    }

    private static String term(String line) { return line.substring(body(line).length()); }

    private static boolean isHeader(String line) {
        String b = body(line).trim();
        return b.length() >= 2 && b.charAt(0) == '[' && b.charAt(b.length() - 1) == ']';
    }

    private static boolean isSection(String line, String section) {
        String b = body(line).trim();
        return b.length() >= 2 && b.charAt(0) == '['
                && b.charAt(b.length() - 1) == ']'
                && b.substring(1, b.length() - 1).trim().equalsIgnoreCase(section);
    }

    private static boolean isKey(String line, String key) {
        String b = body(line).trim();
        int eq = b.indexOf('=');
        return eq > 0 && b.substring(0, eq).trim().equalsIgnoreCase(key);
    }
}
