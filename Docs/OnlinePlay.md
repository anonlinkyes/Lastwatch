# Private Steam playtest

The online development version uses SteamSockets with Epic's [shared Steam development App ID 480](https://dev.epicgames.com/documentation/en-us/unreal-engine/online-subsystem-steam-interface-in-unreal-engine). Steam may display **Spacewar** while the game is running. This setup is for testing. A release would need its own App ID.

## In the game

Use the same package for everyone. The public [Foundry 0.4.31 ZIP](https://github.com/anonlinkyes/Lastwatch/releases/download/foundry-0.4.31/Lastwatch-0431-Foundry.zip) predates the expanded Mercy market. For a 0.4.32 test, build both copies from the same commit. Market snapshots can carry additional data for the daily supply ledger. Each player needs a separate signed-in Steam account and a Steam friendship with the host. Close other Lastwatch copies first.

1. Start Steam in online mode before opening Lastwatch. Check the status at the bottom of the main menu.
2. The host chooses **New Game → Host on Steam** (N, H), waits until the watch opens and chooses **Copy join code** (C). Before sending privately, check the pasted line begins with **LW4-**. If you see old text, discard it and press C again. Co-op starts in town. Begin story is a solo tutorial. Use **Return to village** to play. Escape reopens the party menu.
3. A guest who has privately received the code copies the whole line beginning with `LW4-`, then chooses **Join a Friend → Paste Code & Join** (J, V). The join screen reads the clipboard when the player chooses that action. If the connection times out, verify the host is still in the same watch. Return to the title and press **J**, then **V** to retry. A host can copy the same watch's code again without restarting.
4. Compare the roster count, harvest and gate health. A majority of players votes to start the night. Leave the host running throughout the game.

The code locates a Steam account and a temporary virtual port. It includes the host's Steam ID. Keep it private. The host also checks the incoming Steam connection's identity and friendship before admitting a player. No public lobby is listed. No contact list is displayed. See [Epic's Steam Sockets documentation](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-steam-sockets-in-unreal-engine) for the relay transport.

## Limits and troubleshooting

- The host and up to nine guests share a session. A Steam guest may be able to reclaim their character after a disconnect. Closing the host ends the session and clears those holds. The dawn checkpoint is solo only.
- If Steam appears offline, check your sign-in and restart the game. Solo is still available. Starting Lastwatch with `-NoSteam` explicitly disables Steam for offline play.
- If a code fails, confirm you are Steam friends with the host, both copies match and the host is still playing. Use a fresh code after the host starts another game.
- The original IP test path requires `-NoSteam` on both sides. Steam mode never falls back to an IP listener. Firewall and router settings are left alone.

## If a guest loses connection

The running host keeps up to nine departed guest kits in memory. After the old connection closes, try the same Steam account and host code within two minutes. The post can go to another friend in the meantime. A returning keeper who gets a free post in the same valley can reclaim their gear and training at the beacon. The watch keeps moving. Votes, a bond to Pip and temporary effects end on departure. A restart, leaving for the outpost or closing the host ends all holds. Local IP sessions always give a returning guest a fresh kit. Real Steam recovery still needs a second PC.

## What the checks establish

In the [full local co-op run](../Saved/Checks/AdventureNet-20261221-133651-288/evidence.json), both players survived all six nights and finished with three relays and a full beacon. The [ten-person check](../Saved/Checks/PartyStress-20261221-133708-195/evidence.json) passed with 55 ms simulated lag, 3% packet loss, a departure, a replacement and 20 retained shots. [Two peers](../Saved/Checks/ArtsNet-20261221-133800-229/evidence.json) agreed on all five schools and both refits. A [0.4.27 host](../Saved/Checks/VersionFence-20261221-133854-391/evidence.json) rejected the new client before assigning a post. These checks used local IP on one PC.

An earlier playtest confirmed the local Steam identity, friends interface, relay availability, a SteamSockets listener and code parsing. The overnight project adds authentication and relay readiness checks. At 8:09 a.m. Central, December 21, a running copy of Interim03 still occupied Steam's shared test app. The 0.4.28 Steam probe remains pending. No invitations were sent.

The [0.4.27 ZIP](../Builds/Lastwatch-04-Morning.zip) was extracted and checked locally. [Two players](../Saved/Checks/AdventureNet-20261221-131051-684/evidence.json) reached Mercy's victory after three nights. A [ten-player trial](../Saved/Checks/PartyStress-20261221-131417-893/evidence.json) included simulated 55 ms lag, 3% loss, a departure and replacement, and 20 retained shots. [Spell effects](../Saved/Checks/ArtsNet-20261221-131049-311/evidence.json) and [assist rewards](../Saved/Checks/SupportNet-20261221-131330-399/evidence.json) agreed on both sides. A [0.4.1 host](../Saved/Checks/VersionFence-20261221-131006-849/evidence.json) rejected 0.4.27 before assigning a guest slot. These sessions ran over local IP on one computer with Steam disabled.

At 7:38 a.m. Central the active Windows profile was Public. A read-only check showed enabled inbound TCP and UDP blocks for the actual game in both the local and test extraction folders. The root launchers had no matching rule. These checks covered **only** the paths below. Another extraction can have a different result.

- `Builds\FieldTrials04\Windows\Lastwatch\Binaries\Win64\Lastwatch.exe`
- `Saved\Checks\Lastwatch-04-FieldTrials\Windows\Lastwatch\Binaries\Win64\Lastwatch.exe`

- `Builds\Morning04\Windows\Lastwatch\Binaries\Win64\Lastwatch.exe`
- `Saved\Checks\Lastwatch-04-Morning\Windows\Lastwatch\Binaries\Win64\Lastwatch.exe`

The original Interim03 runtime had explicit Public inbound allows for both protocols. Its test extraction had blocks for both. The check cannot identify which choice was made in an earlier Windows prompt. No firewall change was made. The blocks may interfere with incoming traffic. No conclusion about the Steam relay follows from these rules alone.

**Still unverified** are an actual remote guest joining and staying connected, Steam friend authorization across accounts, relay routing, and performance over separate networks. Windows rules apply to specific executable paths. A local loopback pass cannot establish how a remote connection will behave.

## First two-PC check

1. Close previous game copies. Verify both players have the same archive and separate online Steam accounts that are friends.
2. Use the host and guest actions above. Allow up to 40 seconds for a connection. Compare the host's and guest's roster counts in Escape. A copied code alone does not prove a guest joined.
3. Have the guest build a gate and the host repair another. Compare the shared timber and gate states. Vote for dusk and check a cast, an enemy kill and the new day on both PCs.
4. To check recovery, take note of your loadout, leave as a guest, wait for the host's count to drop and try the same code within two minutes. Record whether the equipment and rank return. Keep Steam IDs, join codes and raw logs private.
