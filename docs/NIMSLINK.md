# NIMS PRO LINK

NIMS PRO LINK sends a DJ's decks from Traktor to the VJ's program on another computer, as Pioneer's Pro DJ Link and Denon's StageLinQ do for their players. When the DJ starts a track, the clip linked to it starts on its layer, at the track's place, and follows it: pause, cue, hotcues, loops and the pitch fader. The deck that is on leads the tempo, and its stems (drums, bass, other, vocals) can move any parameter.

It is a prototype, made to show Native Instruments. Traktor itself is not changed. NIMS PRO LINK adds a small script of its own to the mapping of the Kontrol D2 controller, the same way Traktor draws its controllers' screens.

## The parts

- **The transmitter** runs on the DJ's computer, next to Traktor. It is `NIMSProLink.exe` on Windows and `NIMS PRO LINK.app` on macOS. It has a small window and no settings: three lights (Traktor, the network, the VJs listening) and the four decks.
- **The script in Traktor** reads the decks about 33 times a second and posts them to the transmitter on the same computer. It is two files, `TraktorNIMSLink.qml` and `NIMSLinkDeck.qml`, plus one line added to the D2's `D2.qml`. The transmitter installs it and can remove it. The sources are in `app/resources/nimslink/qml`.
- **The receiver** is built into STLT. It finds the transmitters on its networks by itself.

## Setting up

### On the DJ's computer

1. Open the transmitter.
2. If it says *Not set up in Traktor yet*, press **Set up Traktor**. Windows asks for an administrator, because Traktor is under Program Files. macOS asks for an administrator's password, and the first time it may also ask to let the transmitter change apps (*App Management*).
3. In Traktor, go to *Preferences > Controller Manager*, press *Add... > Native Instruments > Kontrol D2*, then restart Traktor. No D2 hardware is needed: the mapping is what loads the script.
4. The TRAKTOR light turns green, showing *Traktor connected, 33 updates/s*.

**If Windows Defender or SmartScreen stops it.** The transmitter is not signed, and it changes files in another program's folder (Traktor's), which is what antivirus programs watch for: some take it for a threat when it is not. It carries its icon, its version and maker (*Properties > Details*) and a manifest that says it runs as the user, which makes this rarer. If it still happens: SmartScreen's *More info > Run anyway*; for Defender, *Windows Security > Virus & threat protection > Protection history*, open the entry, *Actions > Allow on device*, and please send the threat's name (e.g. *Trojan:Win32/Wacatac*) so it can be reported to Microsoft as a false positive.

A Traktor that has the earlier prototype's script (`TraktorVJLink.qml` from the *traktor_modulare* folder, or `TraktorNILink.qml`) is updated in the same step: its files go, and its copy of Traktor's own `D2.qml` is kept as the original.

**Remove from Traktor** (bottom right of the window) puts Traktor's own `D2.qml` back and deletes the script. The original `D2.qml` is kept as `D2.qml.nimslink-backup` while NIMS PRO LINK is installed.

The same can be done from a command line:

- `NIMSLink --install` puts the script in and quits; the exit code is 0 when it worked and 3 when permission was refused.
- `NIMSLink --uninstall` takes it out and quits.

### On the VJ's computer

Open STLT. Nothing needs setting: NIMS PRO LINK is on by default (*Preferences > Sync*). The first time, Windows asks whether STLT may use the network; allow it on private networks.

### The network

- **Best**: a direct Ethernet cable between the two computers, or both on the same wired switch. Without a router, both computers give themselves an address (169.254.x.x) and find each other all the same.
- **Wi-Fi works**, with more jitter. The receiver measures the network and takes most of it out (see *Measurements*).
- **When broadcasts don't get through** (some venue networks), enter the DJ computer's address in STLT's *Preferences > Sync > NIMS PRO LINK addresses*, for example `192.168.1.14`.

### Trying the network before Traktor

`NIMSLink --demo` sends four made-up decks:

- deck A plays "Kerala" by Bonobo;
- deck B has "Kong" loaded and paused;
- deck C has "Cirrus" loaded;
- deck D is empty.

In STLT, link a clip to deck A in the Traktor panel: it starts on its layer at once.

## How a clip follows a track

- **Linking.** In the **Traktor** panel (*View*), drag a deck onto a clip of the grid. Or right-click a clip and choose a track loaded now. Or, in the **NIMS Links** panel, drag any track the decks have had onto a clip. The clip is then linked to that track by its title, artist and length, saved with the composition. The file's path is not used, because it is the DJ computer's path.
- **One clip per track.** Linking a track to a clip unlinks the clip it had before, in every deck of clips. The **X** next to a deck's linked clip (Traktor panel) or next to a track (NIMS Links) unlinks it; so does *Unlink* in the Clip panel and in a clip's right-click menu.
- **NIMS Links.** Every track a deck loads is remembered in `traktor-tracks.json` in the settings folder, from one night to the next: title, artist, length, BPM and key. The panel lists them in alphabetical order with their clip, the deck that has each one now (its letter, filled while it plays), a search and *All / Linked / Not linked*. Tracks linked in the composition but never seen on a deck are listed too. Right-click a track to unlink it or to forget it.
- **Linked clips in the grid.** A linked clip shows its deck's letter in the deck's colour while the track is loaded, and a link sign while no deck has it. The *Traktor* section of the Clip panel shows the track, where it plays, an offset in seconds and *Unlink*.
- **Starting.** A layer plays its linked clip when the track plays with its channel fader up, whichever deck of clips (page) it is in and whichever one the VJ is looking at. While the DJ only cues a track in the headphones (fader down), the visual waits. When two linked tracks play at once, the louder one holds the layer. The clip that is on keeps the layer until another is clearly louder.
- **The fader.** A linked clip's opacity follows its track's channel fader, so the DJ's mix is the visuals' mix.
- **Following.** The clip's playhead is the track's position, updated every frame. Small differences are taken up over a few frames; jumps (a cue, a hotcue, a beatjump, a loop going round) are followed at once.
- **Pausing.** When the deck pauses, the clip holds its frame.
- **Long and short movies.** A movie at least half as long as the track follows the track and holds its last frame at the end. A shorter movie is a loop that goes round with the track (or bounces, or plays once, as its play mode says).
- **Tempo.** With *Preferences > Sync > Follow Traktor's tempo* on, the BPM and the beat come from the deck that is on: playing, with the highest fader. Bars fall on Traktor's grid. A MIDI clock coming in leads over Traktor. With Ableton Link on, Link's other peers get the tempo too.
- **Stems.** Any parameter's *Animate* menu has *Traktor Drums*, *Traktor Bass*, *Traktor Other*, *Traktor Vocals* and *Traktor Level*: the levels of the stems (and of the channel) of the deck that is on. Stems need a Stem file in Traktor; *Traktor Level* works with any track.
- **Latency.** *Preferences > Sync > Latency* takes the decks this much ahead, for a projector that shows late.

## The NIMS switch: the VJ takes over and gives back

Resolume's Pro DJ Link locks a layer while its linked track plays: *"a layer playing a Pioneer clip is locked until the song is finished, or a different linked video is started in the same layer"*, and there is no way round it during the show. STLT does it like Ableton Link instead: one switch.

- **The NIMS button**, in the toolbar next to LINK and at the top of the Traktor panel. Lit: NIMS PRO LINK launches the linked clips, follows the tracks and the faders. Off: it touches no clip; the decks still show, and the tempo and the stems still follow Traktor as *Preferences > Sync* says. Off leaves what plays where it is: a linked clip that was on goes on at its own speed and at full opacity.
- **Taking over.** Launch or stop a clip by hand (a click, a key, MIDI, OSC, a column) on a layer NIMS is playing, and NIMS goes off by itself, with a word in the status bar. Nothing fights you back. A launch on a layer NIMS is not using leaves it on.
- **Giving back.** Press NIMS: every layer plays again the clip of the track that plays now, at the track's place, with the fader.
- **Mapping.** The switch is `/composition/nims` (a key or a pad flips it; a value of 0 or 1 sets it), mappable like any control (Ctrl+K, Ctrl+M).
- It is not saved: STLT starts with NIMS on. *Preferences > Sync > NIMS PRO LINK* still turns the whole receiver off.

## Measurements

From the tests (`app/tests/nimslink_test.cpp`, which print them). The real thing on two computers should be measured too: see *Still to do*.

| Case | Error in the position shown | A jump shown, from the post carrying it |
|---|---|---|
| The script's samples alone (each up to 30 ms late) | 1.6 ms on average, 3.9 ms at worst | at that post |
| Transmitter and receiver on one computer | 0.9 to 2 ms on average | 5 to 15 ms |
| A bad network: 1 to 8 ms each way, 5% lost | 1.6 ms on average, 3.9 ms at worst | 5 to 15 ms |

Traktor itself adds to a jump up to one update (about 30 ms) before its script posts it.

How the jitter comes out:

- Traktor's values reach the script up to one update (30 ms) late.
- While a deck plays steadily, its samples lie on one line, position = rate × time + constant. The least late samples are the ones furthest ahead on that line, so the line is drawn through those.
- The clocks of the two computers are compared as NTP does. The round trips that waited in a queue are left out, and a line through the rest follows the clocks drifting apart. Its error is under 0.05 ms in the tests.

## The protocol

UDP and IPv4. Every value is little-endian. A string is one length byte followed by UTF-8. A packet starts with `NIMS`, the version (1), its type, two spare bytes and the sender's id. The id is random and new each time a program starts.

| Type | Direction | What it carries |
|---|---|---|
| 1 Announce | transmitter → broadcast, port 52130, every second | data port, computer name, program ("Traktor", or empty while Traktor sends nothing) |
| 2 Subscribe | receiver → transmitter, every second | the round trip it measured, its name, what it has for each deck (0 nothing, 1 a linked clip, 2 that clip on air) |
| 3 Ping / 4 Pong | receiver ⇄ transmitter, 10 a second for 3 s, then 2 a second | t0; then t0, t1 (received), t2 (answered) |
| 5 Decks | transmitter → each subscriber, about 33 a second | sequence number, the transmitter's time, and for each deck: loaded / playing / in loop, track version, position, rate, beat phase, beat, BPM, loop start and length, four stem levels, channel level, fader |
| 6 Track | transmitter → each subscriber, when it changes (three times) and one deck every quarter second | deck, version, title, artist, key, file, collection entry, length, BPM, stems, eight hotcues (type, start, length, name) |
| 7 Bye | either way | going away |

Ports:

- The transmitter's socket is 52131, or any free port when that one is taken.
- Traktor's script posts to `http://127.0.0.1:9125/traktor`.
- A subscriber not heard for 5 s is dropped.
- A transmitter not heard for 3 s is shown as offline, and forgotten after a minute.

Data goes to each receiver on its own (unicast), because Wi-Fi delivers broadcasts late and at a low rate.

## Traktor's side

- **Paths.** The deck values and their paths in Traktor 4.5.1 (`app.traktor.decks.N.…`) are listed in the prototype's notes (`traktor_modulare/docs/plugin_vj.md`).
- **Timing.** The script posts when deck A to D's playhead moves, which happens as Traktor updates, and every 30 ms otherwise.
- **Never `abort()`.** The script never aborts a request: in Qt an aborted request can leave the connections stuck. The transmitter answers `Connection: close`, so Traktor carries on by itself when the transmitter restarts.
- **Loaded twice.** Traktor may load the script twice. The transmitter follows one session.
- **Where the D2 mapping is:**
  - Windows: `C:\Program Files\Native Instruments\Traktor Pro 4\Resources64\qml\CSI\D2`
  - macOS: `Traktor Pro 4.app/Contents/Resources/qml/CSI/D2`
- **BPM.** BPMs arrive as Traktor has them. A track gridded at half tempo, such as Kerala at 62.5 BPM, gives 62.5.

## Still to do

- **Measuring on two computers**, by cable and by Wi-Fi, and checking the script on macOS.
