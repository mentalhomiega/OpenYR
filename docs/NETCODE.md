# Network timing and order delay

An order issued on frame F executes on frame E = B + MA. MA is the look-ahead in frames, and B is the first send frame at or after F. A send frame is a multiple of the send period, FSR. A master machine sets FSR and MA with a timing event, and every machine applies the event on the same frame. All machines therefore execute each order on the same frame.

Two policies pick FSR and MA:

- gamemd timing is the default. It follows gamemd's online timing. The game speed sets the start values, and the master re-sets the look-ahead every 256 frames from the worst round trip. Online games (the spawner's game mode 4 here, `Session.Type == GAME_INTERNET`) and LAN games (mode 3, `GAME_IPX`) both use it.
- The adaptive table is OpenYR's own policy. It is selected with `TimingPolicy=Adaptive` in a spawner launch file. See [Adaptive policy](#adaptive-policy).

Under gamemd timing, a match from the built-in CnCNet lobby whose host chose a send period and no look-ahead takes its look-ahead from the measured round trip instead of gamemd's formula. See [Measured look-ahead](#measured-look-ahead).

The timing event is the same for both. Only the master evaluates, so a machine's own choice of policy decides the events only while that machine is the master.

This page covers protocol 2 (`COMM_PROTOCOL_MULTI_E_COMP`). Every assignment to `Session.CommProtocol` in this build uses it, so the protocol 0 and 1 branches do not run in a network game.

## Master

The master is the host's seat once the host announces itself. Before the first frame, the announced seat replaces the lowest seat that connection setup chose, so every machine names the same master. Only the machine that names itself master sends timing events. If the machines name different masters, none sends them and the rate stays at its start value.

## Order delay

An order issued on frame F executes on frame E = B + MA, where B is the first send frame at or after F. The delay E − F is MA plus between 0 and FSR − 1 frames. MA is a multiple of FSR in every valid setting, so E is a send frame too.

- The order enters `OutList` with the frame it was created in. `EventClass` constructors set `Frame` to `::Frame`.
- Every frame runs the network step. It returns early on frames that are not send frames (`Process_Send_Period`). Game logic runs on every frame.
- On a send frame, `Add_Compressed_Events` sets each queued order's frame to E, moves it to `DoList`, and sends it.
- Each machine runs `Execute_DoList` for E.

An order created before the network step of frame F can go out in frame F. The 120-second run below shows this: an order created on frame 120 went out on frame 120.

### Frame advance

A machine moves past a send frame when both of these hold (`Can_Advance`):

- Its frame is below the oldest peer frame plus MA. A peer's frame is its `FRAMEINFO` frame minus its `Delay` field, which is the peer's frame at its last send.
- It has every order that could run on its next frame. Orders missing from a peer hold it only from the frame they could run on, see [Missing orders](#missing-orders). The order count in the packet has 16 bits and starts again at zero after 65,535 orders, so the receiver extends it to a 32-bit total (`NetSemantic::Total_Orders_Sent`).

Each connection's send queue holds 32 packets that wait for an acknowledgement. While one is full, no peer gets a packet, so `Send_Packets` leaves the orders in `OutList` and they go out on the next send frame with room for them.

When either check fails, `Wait_For_Players` services the connections and resends the frame-sync packet about every 100 ms (`WAIT_FRAMESYNC_RESEND_DELTA`, 6 ticks). Two machines that each lost the other's last packet both wait until one of these arrives. It also draws the stall marker. If the wait passes `ReconnectTimeout`, `Handle_Timeout` runs. If that does not clear the stall, the game reports the player as not responding.

## gamemd timing

We read these functions in the decompiled `gamemd.exe` (YR 1.001) in `decomp/`:

- `Queue_AI_Multiplayer` (`_global.c`, from line 13451): the master's evaluation, the TIMING event, the response-time term.
- `Game::MainLoop` (`Game.c`, from line 591): the frame wait and the online pacing waits.
- `CChatEventSink::OnGameStart` (`CChatEventSink.c`, from line 3): the start values and the start ping.
- `EventClass` TIMING handler (`EventClass.c`, line 907): how a machine applies an event.

The menu sets game mode 3 for the UDP network game and mode 4 for the online game (`_global.c` 6398 and 6682). Modes 0 and 5 do not run this timing.

### Start values

When a game starts, gamemd sets the send period and look-ahead from the game speed (`OnGameStart`). The frame rate starts at the rate for the speed.

| `GameSpeed` | 0 | 1 | 2 | 3 | 4 | 5 | 6 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Frame rate | 60 | 45 | 30 | 20 | 15 | 12 | 10 |
| Send period | 10 | 10 | 5 | 5 | 5 | 5 | 5 |
| Look-ahead | 40 | 40 | 30 | 20 | 20 | 20 | 10 |

A match through a tunnel adds 20 frames to the look-ahead. gamemd tests `unknown_2854[0x20f]` for this, and that flag comes from the lobby data. We take the spawner's `[Tunnel]` section as the same condition, which is an inference.

gamemd also sends the start frame rate and look-ahead in a precalculated timing event at frame 0. The decompile does not show that path's look-ahead in every case, so we set the table's look-ahead on each machine at start and send no start event.

Each machine sets these values before its first frame, from `GameSpeed` and the tunnel flag. A launch file refuses a `GameSpeed` outside 0 to 6, so the table covers every game the spawner starts.

### Evaluation

The master evaluates when the frame is a multiple of 256 (`(char)CurrentFrame == 0`). Frame 0 is not an evaluation, because no player has reported a process time yet. gamemd makes no evaluation while any seated player's process time is missing. We also make none while a report is older than 512 frames, where gamemd keeps the last value. The rules that follow are the ones an evaluation applies.

1. Frame rate. F is the lower of the speed's rate and 1000 divided by the worst process time among seated players, in milliseconds, rounded down. A worst process time of 0 gives 60. Each player's process time is the average from its last report.
2. Send period. FSR is 10 when F is 31 or more, and 5 otherwise (`_global.c` 13766 to 13770). gamemd applies this to online games. For LAN games it keeps the send period it started with, which is the same at speeds 0 to 2. We apply the online rule to both (see open questions).
3. Response time. R is the worst connection's average response time, in ticks of 1/60 second (`IPXManagerClass::ResponseTime`, `IPXManagerClass.c` 585). We convert each player's smoothed round trip to ticks: R = floor(round trip in ms × 60 / 1000).
4. Latency stage. The stage is 1. gamemd sets 1 for a start ping up to 1000 ms and 2 above that, and the lobby's latency setting can change it. We always use 1.
5. Scaled response and add-on. With stage 1, R' = R + R/2 and the add-on is 10 frames. Stage 2 gives R' = 2R and 20 frames, and stage 3 gives R' = 3R and 30 frames. When R is 0, nothing is scaled and the add-on is 0.
6. Target. T = floor(R' × F / 120) + add-on. This is the one-way trip in frames plus the add-on.
7. Rise limit. If T is above the current look-ahead and at least one send period above it, T is the current look-ahead plus FSR. A fall is not limited.
8. Alignment. MA = ceil(T / FSR) × FSR.
9. Floor. MA is at least 3 × FSR.
10. Ceiling. MA is at most ceil(250 / FSR) × FSR. That is 250 at FSR 5 or 10.
11. Event. The master sends TIMING with F, MA and FSR. gamemd sends this at every evaluation. We send it only when the values differ from the current target. The values that every machine applies are the same either way.

Special flags: gamemd adds 10 to MA in the event when the scenario's special-flags bit 0x1000 is set, and the TIMING handler subtracts the same 10. OpenYR does not read that bit, so it never adds 10.

### Applying a timing event

The TIMING handler (`EventClass.c` 907) sets the frame rate, the look-ahead (less 10 when bit 0x1000 is set) and the send period when the event executes. A rise also sets a window end (`DAT_00a8b1dc`) from the event frame. We did not trace how the order code uses it. gamemd applies a fall at once. OpenYR stages a fall, as described under [Applying a change](#applying-a-change).

### Frame wait

`Game::MainLoop` arms each network frame for 1000 / F whole milliseconds, counted from the start of the frame (`DAT_00887330`, `DAT_00887328`). The fraction is dropped, so a frame at 45 FPS waits 22 ms (45.5 FPS at most) and a frame at 60 FPS waits 16 ms (62.5 FPS at most). Solo games use a different rule, with exact periods (see [Frame rate and game speed](#frame-rate-and-game-speed)).

In an online game (mode 4) with look-ahead MA of at least 31, each of floor(MA/4), floor(MA/2) and floor(3MA/4) adds 10 ms to the frame's wait when the largest per-connection value is at least that many frames. The waits apply only when the largest value is nonzero. The table holding the per-connection values has no writer that we identified, so OpenYR uses the frames the most-behind connected peer trails this machine (see open questions).

### Tunnelled response term (not reproduced)

In an online game through the packet router (`unknown_2854[0x20f]`), gamemd sets `unknown_2854[0x45]` (`SessionClass.c` 327). With that flag, R is the global connection's average response plus the largest per-connection value, which defaults to 20 ticks (`_global.c` 13766 to 13771). We do not reproduce this term. A tunnelled match here therefore keeps a shorter look-ahead than gamemd would choose in steady state.

## Adaptive policy

This section describes the adaptive table. It runs only when the spawner's launch file sets `TimingPolicy=Adaptive`. The default policy is [gamemd timing](#gamemd-timing). The master, the reports and the events below apply to both policies, except where a section says otherwise.

### Rungs

The policy chooses a rung from 1 to 10. Rung r sets FSR r and MA 3r. Rung 1 sets FSR 1 and MA 4.
Every game starts on rung 2 (FSR 2, MA 6). MA never exceeds 250.

### Choice

The master computes the desired frame rate F (see [Frame rate](#frame-rate-and-game-speed)) and R,
the worst reported round trip among seated players, in milliseconds. The one-way delay is
ceil(R × F / 2000) frames. A rung must hold that one-way delay plus one send period, and MA must be
at least three send periods. The limits follow:

- Rung 1 covers R ≤ 6000 / F ms.
- Rung r ≥ 2 covers R ≤ 4000 × r / F ms.

The policy picks the lowest rung whose limit covers R.

The drop check uses 1.25 × R, rounded up, in place of R. A link must therefore improve about 20%
past a limit before the rung drops. At 45 fps, rung 1 replaces rung 2 once R is 106 ms or less.

### Reports

Each machine sends a network report every 128 frames, or every 32 frames for the first two. A report
holds the machine's average process time, its worst smoothed round trip over its connections, and
its longest wait. Under this policy and under the [measured look-ahead](#measured-look-ahead), each round
trip is first raised by the link's [lateness](#lateness). The master takes the worst value of each across seated players, in all 16 seats of a match.

- A player with no round-trip sample makes the census incomplete.
- A player that has been seated for 512 frames without a round-trip sample forces the conservative
  choice: rung 10 with MA 250. At 43 fps, 250 frames is about 6 seconds.

### When the policy evaluates

- The first evaluation is at frame 64 if the census is complete. If it is still incomplete at frame
  128, the policy picks rung 3 (FSR 3, MA 9).
- After that it evaluates every 256 frames.
- A rise (a worse link) applies at the next evaluation.
- A drop needs three good evaluations in a row. While the drops keep qualifying, each following drop
  needs one good evaluation. The first evaluation that does not qualify ends this, and the next drop
  then needs three again. A drop also needs the last change to be at least 256 frames old, unless a
  drop is already under way.
- A census with a wait of 100 ms or more blocks a drop.
- Each drop step moves one rung.

At 43 fps, the first drop needs about three evaluations, roughly 18 seconds.

### Applying a change

The master sends the new FSR, MA and frame rate in a `TIMING` event. Each machine applies it on the
event's frame.

- A rise applies at once. Orders already scheduled inside the new window move to the window's end
  (`NewMaxAheadFrame1` and `NewMaxAheadFrame2`). This keeps a machine that runs ahead to the new
  horizon from passing an order it has not received.
- A drop is staged. It activates at the first multiple of lcm(old FSR, new FSR) at or after the
  event frame plus the old MA. At activation, MA becomes the larger of the new MA and (old MA − old
  FSR), aligned to the new FSR. Each later send frame lowers MA by the new FSR until it reaches the
  new value.

In the measured runs, the first drop (2/6 to 1/4) was sent on frame 70. It activated on frame 76,
and MA went from 6 to 4 at once.

## Frame rate and game speed

A campaign or skirmish takes its frame length from the game speed, as a network game does. By default both use the network table below, at every speed. Speed 0 is 60 frames a second, not unlimited, and a campaign has its speed slider. Fast-forward removes the limit.

| `GameSpeed` | 0 | 1 | 2 | 3 | 4 | 5 | 6 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Default, campaign and skirmish frames a second | 60 | 45 | 30 | 20 | 15 | 12 | 10 |

The slider names the speeds from 6 to 0 Slowest, Slower, Slow, Medium, Fast, Faster and Fastest.

`ClassicGameSpeeds=yes` under `[Options]` in `RA2MD.INI` switches to gamemd's own solo pacing (the frame timer at `0x55E160`, started in `Game::MainLoop` at `0x55D340`). The timer counts units of 16 ms (`SystemTimer::GetTime` is `timeGetTime() >> 4`, `0x6C8C40`), and a skirmish frame lasts as many units as the game speed is. Speed 0 has no limit.

| `GameSpeed` | 0 | 1 | 2 | 3 | 4 | 5 | 6 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Classic skirmish frame | no limit | 16 ms | 32 ms | 48 ms | 64 ms | 80 ms | 96 ms |
| Classic skirmish frames a second | no limit | 62.5 | 31.25 | 20.83 | 15.62 | 12.5 | 10.41 |

A classic campaign mission (`GAME_NORMAL`) ignores the game speed: gamemd sets the frame timer to 2 units whatever the option is and hides the slider, so every campaign frame lasts 32 ms. The in-game game controls dialog hides the slider in a classic campaign too. `NetTiming::Solo_Frame_Period` picks the period for both tables, and the pacer, the menu battle and the replay list's length read it. The menu battle runs at game speed 2, 30 frames a second (31.25 with the classic option). In either case the option itself still selects the animation delay table, which depends on the speed value and not on the frame rate, so a solo game and a network game at one speed delay their animations alike. A recording does not store which table it was played at, so the replay list works its lengths out with the option as it is now.

The option's switch is on the game controls dialog next to the speed slider, and the Settings screen's Game tab shows the same dialog. The classic style's main menu options page has no speed slider and no switch. A network game ignores the option.

A solo frame ends at a deadline on the steady clock in nanoseconds (`NetTiming::FrameDeadline`, given a `NetTiming::FramePeriod` so a period need not be a whole rate). Each deadline is the previous one plus the period, with the fractional part carried, so a minute holds exactly as many frames as the rate says. gamemd times each frame from its own start and never shortens a later frame to make up for a slow one; the pacer does the same. A frame that starts more than 2 ms after the deadline (`FRAME_LATE_SLACK_NANOSECONDS`), because of a slow frame, a pause, a dialog or a change of rate, restarts the schedule from the time it started. A slow frame therefore lowers the average rate and never raises the rate above the setting. The wait sleeps on a high-resolution timer and spins only for the last 1.5 ms (`Fine_Wait_Until` in `code/framewait.cpp`).

The map is drawn while a frame waits for its deadline. `RenderFrameRate`, `FrameRateLimit` and `VSync` set how often it is drawn and presented; they do not change when game frames end, except that a draw longer than the time left is skipped.

In a network game, the desired frame rate F is the lower of the game-speed rate and 1000 divided by the longest process time among seated players. Process time runs from the start of `Main_Loop` to the end of AI logic. It includes the map render and excludes the network wait. A process time of 0 ms gives 60 fps. While a seated player's process report is missing or stale, F keeps its synchronized value.

| `GameSpeed` | 0 | 1 | 2 | 3 | 4 | 5 | 6 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Network frame rate | 60 | 45 | 30 | 20 | 15 | 12 | 10 |

Values above 6 give 60 fps here. gamemd gives 60 divided by the speed for speeds 2 and up. The launch file refuses a value above 6.

A network frame waits as described under [Frame wait](#frame-wait) (gamemd's rule). The adaptive policy uses the solo deadline above, which carries the fraction so the average rate is exact. It applies only with `TimingPolicy=Adaptive`.

MA counts frames, so its time depends on F. A look-ahead of 30 frames is 500 ms at 60 fps and 667 ms at 45 fps. A slow machine lowers F for every player, so the same look-ahead takes longer in milliseconds.

The game starts with the rate and look-ahead in [Start values](#start-values). Before the change, a network game started at 30 fps and waited for the first timing event.

## Host choice

The host can fix the send period (FSR), the look-ahead (MA) or both for a match. The built-in CnCNet lobby and the LAN lobby take the chat commands `/FrameSendRate`, `/MaxAhead` and `/ProtocolVersion` (alias `/Protocol`). A launch file carries the choice as `FrameSendRate`, `MaxAhead` and `Protocol`. Without a choice, nothing in this page changes. The code is `NetTiming::HostTimingChoice` and `NetTiming::HostNetworkOptions` in `code/nettiming.h`, kept in `Session.NetworkTimingChoice`. The online room shows its network line and lists the commands in debug mode only.

- Ranges. FSR is 1 to 10. MA is 4 to 250. A value outside its range is refused by the command and passed over in a launch file. MA is rounded up to a whole number of send periods and held at or below 250, and it is at least `3 * FSR` (4 for FSR 1), the smallest the TIMING event accepts. FSR 7 with MA 30 plays 7/35.
- Start. `Network_Start_Timing` puts the choice over the game-speed table. A chosen MA replaces the tunnel's extra 20 frames.
- Evaluation. The master still evaluates every 256 frames. `Gamemd_Timing_Settings` uses the chosen FSR in place of the 10 or 5 and returns the chosen MA, so the TIMING event it sends repeats the choice. With only FSR chosen, MA still follows the round trip, aligned to the chosen FSR: through gamemd's formula from a launch file, and through the [measured look-ahead](#measured-look-ahead) from the built-in CnCNet lobby. A chosen option also applies to the never-measured round trip case (MA 250 under the chosen FSR).
- Adaptive table. It ignores the choice. The built-in CnCNet lobby writes `TimingPolicy=Gamemd` when the host chose anything.
- Identity. A chosen value is part of the session identity, so the out-of-sync report shows a mismatch. The identity of a match without a choice is unchanged.
- Launch file defaults. The CnCNet client forces `FrameSendRate=2` and `Protocol=0` in its game options and shows 7 and 2 as its host command defaults. A file with FSR 2 or 7, no `MaxAhead` and no `HostTiming=yes` is no choice, so stock-client games keep gamemd's timing. A host who wants exactly 2 or 7 through the stock client cannot get it; the built-in lobby writes `HostTiming=yes`.
- LAN. The host's choice travels in the `NET_GO` packet (`GlobalPacketType::ResponseTime.Options`, packed by `Pack_Host_Options`). A start with no choice is the short packet older builds send.

### Protocol 0

`Protocol=0` selects `COMM_PROTOCOL_SINGLE_NO_COMP`. The queue sends an uncompressed packet every frame, TIMING and NETWORK_REPORT events are refused, and the send period is 1. `Session::Reset_Network_Timing` sets MA to the chosen value, or to the game-speed start value, and the frame rate to the speed's rate. These stay for the match. Protocol 1 (single frame, compressed) is not offered.

## Measured look-ahead

A match from the built-in CnCNet lobby whose host chose a send period and no look-ahead (`/FrameSendRate` without `/MaxAhead`, under protocol 2) plays gamemd's timing with one change: the look-ahead follows the measured round trip instead of gamemd's formula. The lobby writes `MeasuredMaxAhead=yes` into every player's launch file. A typed `/MaxAhead` wins, and `/ProtocolVersion 0` turns it off. The stock CnCNet client never writes the key and LAN games never set it, so those games, and every match with no choice, keep the timing described above. The code is `NetTiming::Measured_Timing_Settings` and `NetTiming::Measured_Max_Ahead`.

### Rule

MA is the smallest whole number of send periods that holds the one-way trip, a 50 ms jitter margin (`MEASURED_JITTER_MARGIN`) and one send period. R is the worst reported round trip among seated players, in milliseconds, raised by the [lateness](#lateness) that the margin does not hold. F is the desired frame rate:

- Needed frames: ceil((R / 2 + 50) × F / 1000) + FSR.
- MA is that rounded up to whole send periods, at least the TIMING event's floor of 3 × FSR (4 at FSR 1), and at most 250 (`Host_Max_Ahead_For`).
- A rise applies in full at the next evaluation. gamemd's limit of one send period per evaluation does not apply.
- A fall must also hold for 1.25 × R, rounded up to a whole millisecond: MA falls to the value for 1.25 × R when that is below the current MA, and otherwise stays. The fall is staged as under [Applying a change](#applying-a-change).
- FSR stays the host's.
- The master evaluates at frames 64 and 128 as well as at every multiple of 256, so the start value is soon replaced. It skips an evaluation while a seated player has not reported a round trip, since a missing round trip would lower MA to the floor. A round trip that no connection has measured for 512 frames still gives MA 250.

At 60 fps:

| Round trip | FSR 1 | FSR 2 | FSR 3 | FSR 5 | gamemd's formula at FSR 3 |
| --- | --- | --- | --- | --- | --- |
| 40 ms | 6 (100 ms) | 8 (133 ms) | 9 (150 ms) | 15 (250 ms) | 12 |
| 76 ms | 7 (117 ms) | 8 (133 ms) | 9 (150 ms) | 15 (250 ms) | 15 |
| 100 ms | 7 (117 ms) | 8 (133 ms) | 9 (150 ms) | 15 (250 ms) | 15 |
| 150 ms | 9 (150 ms) | 10 (167 ms) | 12 (200 ms) | 15 (250 ms) | 18 |
| 220 ms | 11 (183 ms) | 12 (200 ms) | 15 (250 ms) | 15 (250 ms) | 21 |
| 300 ms | 13 (217 ms) | 14 (233 ms) | 15 (250 ms) | 20 (333 ms) | 24 |

An order waits MA frames plus up to FSR − 1 more for the next send frame. gamemd's column is the value after its rises; it climbs one send period per evaluation from the start value.

### What we reused

The cover is the adaptive table's: a rung must hold the one-way trip plus one send period, and never less than three send periods (`Select_Timing_Settings`). Both now compute the one-way trip with the same helper, and the fall's 1.25 × R is the adaptive table's drop headroom. The jitter margin is new. The early evaluation frames are the adaptive table's first two. We did not reuse the rung table itself, because a rung ties FSR to MA and the host has fixed FSR. Alignment, floor and ceiling come from `Host_Max_Ahead_For`, which a chosen look-ahead already uses.

### Margin

A machine may run until its frame reaches the oldest peer's last send frame plus MA (`Can_Advance`). That send frame is up to FSR − 1 frames old when it leaves the peer and a one-way trip old when it arrives. With both machines at one rate, MA must therefore exceed the one-way trip plus FSR − 1 frames, which the one send period covers. The 50 ms margin covers what the smoothed round trip does not show: single datagrams later than the average, and the wait loop, which checks again only after a tick and a map draw. In the real match the reported round trip moved between 75 and 99 ms, about 12 ms each way, and the relay runs below add up to 20 or 30 ms each way. A first version used a quarter of the round trip instead, which is 19 ms at 76 ms and shrinks on a short link although jitter does not; on the 100 ms relay link it chose 12 frames, and that run waited often. Rounding up to a whole send period adds up to FSR − 1 frames more. At FSR 3 and 60 fps, the floor of 9 frames (150 ms) holds every round trip up to 100 ms, which covers the real match.

The margin stays at 50 ms on every link whose [lateness](#lateness) is 50 ms or less, and grows with the lateness above that.

We did not size the margin to cover a single lost datagram. A lost order arrives with its first [early copy](#lost-packets), 50 ms after the send, and covering that would cost every order the same time. On a link that loses more than about one packet in twenty, the losses count as lateness and raise the margin.

### Lateness

Each machine measures how late the packets of every other player come (`NetTiming::LatenessMeter`), because the smoothed round trip shows only their average.

- A send frame counts as arrived when every order before it is here, so a lost packet and a missing order count as well as a slow packet.
- A packet arrives when it comes off the socket. Outside a wait the game reads its packets only on send frames, so the time of that read would round a small delay up to a whole send period.
- A send frame's lateness is its arrival against the median arrival of the next five send frames, after the time those frames should take. A delay that stays, such as after a long frame of the peer, is therefore no lateness.
- The link's lateness is the 95th percentile of the last 128 send frames, 6 seconds at FSR 3 and 60 fps, and 0 until ten are known. Values above 150 ms count as 150 ms (`MAXIMUM_LATENESS_COVER`), because no useful look-ahead covers a dropout.
- The report raises the round trip by twice the lateness beyond what the policy covers by itself: 50 ms under the measured look-ahead, and 16 ms under the adaptive table (`ADAPTIVE_JITTER_COVER`). It is twice, because both policies halve the round trip.

A rise acts at the next evaluation. A fall comes slowly: the lateness of the last 128 send frames has to pass first, and then the policy's own rule for a fall has to hold.

The `NETWORK_REPORT` format is unchanged. Only the master works out the timing, and its TIMING event carries the result, so machines cannot come to different values. A report from a build without the lateness carries the plain round trip. gamemd's timing uses the plain round trip as well.

### Start

gamemd's start is the game-speed table plus 20 frames through a tunnel: 40 + 20 = 60 frames at speed 0, one second. A chosen FSR 3 keeps 60, since it is a whole number of send periods. The first evaluation is at frame 256, and its TIMING event goes out on the next send frame and executes 60 frames later, so the real match below played its first 318 frames at 60.

With the measured look-ahead, the host's lobby sends its ping to the tunnel it took from the tunnel list. It sends twice that ping as the match's round-trip estimate (the `Ping` key of the start message), which takes each guest's leg to the tunnel to be as long as the host's. Every machine writes the estimate as `StartRoundTrip`, and the start settings are the rule above for that round trip at the game speed's frame rate. A lobby with no ping, because `Tunnel=` names the tunnel or the tunnel never answered, writes no estimate, and the match starts with gamemd's value. An estimate that is too low stalls the start until the evaluation at frame 64; one that is too high delays orders until then.

### Same values on every machine

Every machine writes `MeasuredMaxAhead` and `StartRoundTrip` from the host's room options and start message, so every machine starts with the same FSR and MA. Both keys are part of the session identity when `MeasuredMaxAhead` holds; the identity of every other match is unchanged. After the start, only the master evaluates and the TIMING event carries the result, as before.

### No choice

A host who chose nothing keeps the lobby's existing default, `TimingPolicy=Adaptive` (the `[CnCNet]` `TimingPolicy` setting in `RA2MD.INI`). The adaptive table already picks FSR and MA together from the measured round trip and starts on rung 2 (2/6, 100 ms at 60 fps), so we left the send period to it. With `TimingPolicy=Gamemd` in that setting, the match plays gamemd's timing exactly.

### Waits in the real match

These come from the host's log of a two-player match through the built-in lobby, at speed 0 with FSR 3 chosen (`DEBUG_19-11-2026_23-59-06.LOG`). The look-ahead was 60 frames to frame 318 and 15 frames (250 ms) after it, on a round trip of 75 to 99 ms.

- 71 of the 834 reports carried a longest wait of 50 ms or more, up to 366 ms. A report carries the larger of its own and the previous report's longest wait, so each wait shows in two reports: about 36 waits in 14 minutes. Player 0, the host, reported 52 of the 71.
- Waits are whole ticks of 1/60 second: 50 ms is 3 ticks and 133 ms is 8.
- Player 0 reported a wait of 16 or 33 ms in 306 of its 417 reports. It ran a little faster than player 1 and sat at the look-ahead's edge, waiting a tick or two at most send frames. A machine at that edge has no slack, so every late frame or late packet from the other machine becomes a wait of its full length, whatever the look-ahead.
- The waits of 50 ms or more are therefore most likely player 1's frames running long (a hitch on that machine) or a lost datagram waiting for its retransmission. A one-way trip of 40 ms cannot by itself account for a wait at a 250 ms look-ahead. That log has no packet timing, so it does not separate the two; a match played with the [packet record](#packet-record) does. The relay runs below with 20 ms of jitter and 1% loss show waits of 116 and 133 ms at gamemd's 15 frames.
- The wait loop draws the map on each pass (`Wait_For_Players`), so a wait ends only after a draw, which can lengthen it by one draw at a high resolution.

A lower look-ahead does not remove the slack that the leading machine never had, so these waits do not grow with it, except where jitter passes the margin.

A local match with one slower machine shows the same pattern; see [Even pacing](#even-pacing) for the runs and the setting that removes it.

## Even pacing

`EvenPacing=yes` under `[Options]` in `RA2MD.INI` slows a machine down a little while it runs ahead of the others. It is off by default.

Two machines never run at exactly the same speed. Without the setting, the faster one moves ahead until it reaches the look-ahead's edge and stays there. gamemd's own pacing holds a leading machine back only in online games at a look-ahead of 31 frames or more ([Frame wait](#frame-wait)), and matches usually play below that. At the edge, each long frame or lost packet of the other machine is a wait of about its full length.

After each network step the machine works out how far it is surely ahead (`NetTiming::Certain_Lead`): its lag to the most-behind player, less half the worst round trip in frames, rounded up, and less the send period minus one frame. With no round trip measured yet the lead is 0. Each frame then waits longer by `1 + lead / 4` ms, up to 4 ms (`NetTiming::Even_Pacing`), and by nothing at a lead of 0.

The setting changes only when frames happen. It is not sent, is not part of the session identity and does not touch the simulation, so one player can use it alone. It helps the machine that is ahead, so it does the most when every player has it on.

Measured on one PC, two copies on `XMP29U2`, speed 0, FSR 3, look-ahead 15 after the start, relay with 40 ms and 5 ms of jitter each way. "Slower" means that side B ran each frame 1 ms longer and stopped for 120 ms every 300 frames.

| Run | Pacing | Waits of 16 ms or more | Of 50 ms or more | Longest |
| --- | --- | --- | --- | --- |
| Side B slower, about 55 s | off | 403 | 9 | 141 ms |
| | on | 5 | 2 | 67 ms |
| Side B slower, 1% of packets lost | off | 364 | 17 | 185 ms |
| | on | 0 | 0 | under 16 ms |
| Equal speed, side B stops for 300 ms three times | off | 16 | 3 | 287 ms |
| | on | 3 | 3 | 140 ms |

In the slower runs both settings played the same number of frames, within 0.2%, because the slower machine sets the speed either way. All six runs stayed in sync. A Mental Omega match with six computer players gave the same check value on all 8,581 frames with the setting off and on. We have not measured it between two PCs.

## Lost packets

A packet with orders asks for an acknowledgement and is sent again until one arrives. A machine that lacks an order stops at the first frame the order could run on, until a copy arrives. See [Missing orders](#missing-orders).

- Early copies: on a link with a round-trip estimate, the packet is sent again 50, 100 and 150 ms after the first send, until it is acknowledged or its first retry is due (`EARLY_REPEAT_INTERVAL`, `EARLY_REPEATS`). A link that answers within 50 ms sends none.
- Retries: the first retry comes one RTO after the first send. The wait then doubles up to 200 ms, or stays at the first RTO when that is longer (`MAXIMUM_BACKOFF_DELAY`).
- Copies during a wait: while `Wait_For_Players` waits in a match, the machine sends each unacknowledged packet again 100 ms after its last copy (`WAIT_REPEAT_INTERVAL`), whatever the RTO is. The machine whose order was lost soon waits as well, because the machine that lacks the order stops.
- Reminder: a waiting machine repeats its frame-sync packet every 100 ms, so two machines that wait for each other after a dropout go on soon after it ends.

An early copy or a copy during a wait does not count as a retransmission for the round-trip estimate, and does not move the retries. Otherwise a link slower than 50 ms would never be measured again. The estimate is timed from the first send, so a lost first copy adds at most 150 ms to that one sample outside a wait, and at most the first RTO during one.

The packet format is unchanged, and the receiver already acknowledged and dropped a second copy. A machine's early copies shorten the waits of the other players.

The table was measured before the copies during a wait were added, with two copies on one PC, `XMP29U2`, speed 0, FSR 3, the measured look-ahead, 65 s, and an order every 10 to 40 frames from each side. The dropout row loses every packet for 0.4 s in every 5 s, and ran 45 s before and 55 s after. The Mental Omega row is `XMP22S8` with six computer players and 75 s. Waits are those of 16 ms or more from frame 60, of both players. Traffic is what one player sends to the other, with IP and UDP headers. Each row is one run, and the sum of the waits differed by more than a factor of two between some repeated runs. About eight other games ran on the computer during every "after" run and during the "before" runs of the last two links, which can only add waits.

| Relay, each way | Build | Waits | Of 50 ms or more | Longest | Sum | Traffic |
| --- | --- | --- | --- | --- | --- | --- |
| 40 ± 5 ms, 2% loss | before | 21 | 6 | 143 ms | 0.8 s | 1.5 kB/s |
| | after | 19 | 3 | 72 ms | 0.6 s | 1.8 kB/s |
| 50 ± 15 ms, 5% loss | before | 102 | 48 | 316 ms | 7.8 s | 1.4 kB/s |
| | after | 9 | 0 | 49 ms | 0.2 s | 2.1 kB/s |
| 30 ± 5 ms, 10% loss | before | 116 | 57 | 440 ms | 9.4 s | 1.4 kB/s |
| | after | 53 | 16 | 92 ms | 2.1 s | 1.8 kB/s |
| 125 ± 50 ms, 15% loss | before | 124 | 71 | 9298 ms | 50.4 s | 1.0 kB/s |
| | after | 37 | 15 | 389 ms | 2.5 s | 2.4 kB/s |
| 40 ± 5 ms, 0.4 s dropouts | before | 30 | 17 | 1098 ms | 10.6 s | 1.3 kB/s |
| | after | 31 | 19 | 550 ms | 6.1 s | 1.7 kB/s |
| Mental Omega, 30 ± 5 ms, 10% loss | before | 67 | 20 | 631 ms | 4.0 s | 1.2 kB/s |
| | after | 54 | 14 | 130 ms | 2.1 s | 1.3 kB/s |

Every run stayed in sync. Trial builds on the 125 ms link, one run each, waited as long as before with no early copies, up to 1408 ms with one and up to 783 ms with two. The shorter backoff and the faster reminder made no clear difference there; they shorten the pause after a dropout. We have not measured a match between two PCs.

The copies during a wait shorten the rare long waits. Measured with the same map and settings, 65 s a run. In the forced row the relay dropped the first six copies of every tenth order and nothing else; the other rows add up runs with the same relay seeds. Two matches ran at a time.

| Relay, each way | Build | Runs | Waits of 50 ms or more | Of 400 ms or more | Longest | Sum | Traffic |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 125 ± 50 ms, six copies lost | before | 1 | 48 | 39 | 1566 ms | 43.8 s | 1.8 kB/s |
| | after | 1 | 57 | 18 | 849 ms | 20.2 s | 2.4 kB/s |
| 125 ± 50 ms, 30% loss | before | 3 | 185 | 6 | 787 ms | 26.9 s | 2.2 kB/s |
| | after | 3 | 178 | 3 | 512 ms | 25.4 s | 2.5 kB/s |
| 125 ± 50 ms, 15% loss | before | 5 | 70 | 0 | 146 ms | 10.9 s | 2.4 kB/s |
| | after | 5 | 40 | 0 | 210 ms | 7.0 s | 2.5 kB/s |
| 30 ± 5 ms, 10% loss | before | 2 | 24 | 0 | 111 ms | 3.1 s | 1.9 kB/s |
| | after | 2 | 18 | 0 | 124 ms | 3.3 s | 1.9 kB/s |
| 50 ± 15 ms, 5% loss | before | 2 | 4 | 0 | 85 ms | 0.5 s | 2.1 kB/s |
| | after | 2 | 3 | 0 | 52 ms | 0.4 s | 2.1 kB/s |
| 40 ± 5 ms, 2% loss | before | 2 | 2 | 0 | 59 ms | 0.5 s | 1.8 kB/s |
| | after | 2 | 1 | 0 | 54 ms | 0.2 s | 1.8 kB/s |

In the forced row, the average wait for a lost order went from 1123 to 428 ms, counting waits of 200 ms or more. An interval of 200 ms gave 617 ms. The five runs at 15% loss had no wait long enough to show a gain. Every run stayed in sync.

### Missing orders

A packet that arrives before an older packet with orders shows that an order is missing. The game goes on until the first frame that order could run on (`Can_Advance`). An order sent on frame F runs on frame F + MA, so each machine keeps, for every other player, the last frame before which no order is missing (`NetSemantic::Complete_Frame`), and runs the frames below that frame plus MA. Before, a machine stopped at its next send frame after it learned that an order was missing, however long the look-ahead was. On a 100 ± 80 ms link under the measured look-ahead, that caused three quarters of the time spent waiting, see [Jitter and loss runs](#jitter-and-loss-runs).

The rule treats newer packets as if they had not arrived yet, so it changes when a frame runs and never what runs on it. It changes no packet. Players with and without it can meet as far as the timing goes, although two builds refuse each other for other reasons.

A packet's `CommandCount` holds the orders of earlier frames, without those the packet carries. Once that many orders are here, no order from before the packet's frame is missing, even when a later one is.

## Causes of long waits

The [packet record](#packet-record) of local matches names these causes for a frame or wait of 50 ms or more. The November match has no record, so its share of each is not known.

| Cause | Measured | Remedy |
| --- | --- | --- |
| The leading machine sits at the look-ahead's edge | It adds no wait of 50 ms by itself, but makes every cause below cost its full length. | Built: [even pacing](#even-pacing), off by default. |
| A lost packet | At the edge, 59 to 77 ms for a packet without orders, and 185 ms for one lost beside a 120 ms hitch. A packet with orders waited for its resend, 100 ms or more. With even pacing on, no wait of 16 ms or more in the run above. | Even pacing. Built: early copies of packets with orders, see [Lost packets](#lost-packets). |
| A [timed save](#timed-saves) | One frame of 187 to 245 ms in Mental Omega with four copies on one PC when this was recorded, 31 to 39 ms since the state is collected faster. Every machine saves at the same frame, so machines that are level see a hitch and no wait. | None needed at this size; [What a save costs](#timed-saves) lists what is left. |
| The local player is defeated while the match goes on | One frame of 67 to 80 ms that reveals the map on that player's machine, then one of 40 to 58 ms that redraws it. | Proposal: reveal every cell in one pass and work out the shroud edges once, instead of checking the neighbours of each cell. |
| The system gives the game's thread no processor time | Frames of 50 to 76 ms in which the thread ran for 3 to 14 ms, with four copies on one PC. | None built. Even pacing keeps about 100 ms in reserve at a look-ahead of 15 on this link, which covers these. |

## Launch file keys

| Key (`[Settings]`) | Effect |
| --- | --- |
| `GameSpeed` | Sets the frame-rate cap and the start look-ahead in the tables above. |
| `TimingPolicy` | `Adaptive` selects the [adaptive table](#adaptive-policy). Any other value, or no key, plays gamemd's timing. Each machine reads its own value, so the key is left out of the session identity. |
| `ReconnectTimeout` | Longest frame stall, in ticks, before the game gives up. Default 2400 (40 s). The value is clamped to 60 through 36000. |
| `ConnTimeout` | Longest wait for loading progress. Default 3600 (60 s). It does not apply to frame stalls. |
| `FrameSendRate`, `MaxAhead` | The host's send period (1 to 10) and look-ahead (4 to 250). See [Host choice](#host-choice). The CnCNet client's defaults (`FrameSendRate` 2 or 7 with no `MaxAhead`) count as no choice. |
| `HostTiming` | `yes` takes `FrameSendRate`, `MaxAhead` and `Protocol` literally, including the client's default values. The built-in lobby writes it. |
| `MeasuredMaxAhead` | `yes` plays the [measured look-ahead](#measured-look-ahead) under gamemd's timing. Read only without a chosen `MaxAhead` and under protocol 2. The built-in lobby writes it when the host chose a send period and no look-ahead. Part of the session identity when it holds. |
| `StartRoundTrip` | The lobby's round-trip estimate in milliseconds, 0 to 5000, for the start look-ahead. Read only with `MeasuredMaxAhead=yes`, and then part of the session identity. |
| `Protocol` | `0` plays protocol 0, only with `HostTiming=yes`. Any other value plays protocol 2. |
| `PeerCheck` | `Refuse`, `Warn` or `Off`; see [Peer check](#peer-check). Each machine reads its own value, so the key is left out of the session identity. |
| `ParallelPaths` | `yes` searches unit paths in batches on several threads ([Parallel path searches](PERFORMANCE.md#parallel-path-searches)). Every player's file must hold the same value. `yes` is part of the session identity; a file without the key, or with `no`, keeps the identity it had. |
| `PreCalcMaxAhead` | Not read. |

## Comparison with gamemd

The reference is our decompilation of gamemd, which is kept outside this repository. We traced the protocol 2 path for the timing generator, the frame wait and the TIMING handler. The other call sites are noted where they matter.

| Area | gamemd | OpenYR, default | OpenYR, `TimingPolicy=Adaptive` |
| --- | --- | --- | --- |
| Start | Speed table, and +20 look-ahead when tunnelled (`OnGameStart`). | Same. | Rung 2 (2/6). |
| Evaluation | Every 256 frames, skipped while a process time is missing. | Same, and also skipped after 512 frames without a report. | Bootstrap at 64 and 128, then every 256. |
| Frame rate | Lower of speed and 1000 / worst process ms. | Same. | Same. |
| Send period | 10 at 31 fps and up, else 5 (online). | Same rule for online and LAN. | Rung table. |
| Look-ahead | One-way ticks times F / 120, plus the stage add-on, rise limited to one send period, rounded up, floor 3 send periods, ceiling 250. | Same. | Rung table from the round trip, with hysteresis and staged drops. |
| Stage | 1 by default. | 1. | Not used. |
| Fall of the look-ahead | Applied on execution. | Staged until the old horizon drains. | Staged. |
| TIMING event | F, MA (plus 10 for bit 0x1000), FSR. | Same format. The +10 is not read. | Same format. |
| Frame wait | 1000 / F whole ms, from frame start. | Same. | Solo deadline, exact average. |
| Online pacing (mode 4, MA ≥ 31) | +10 ms per threshold reached by the per-connection lag. | Same, with the peer frame lag. | None. |
| Tunnelled response term | Adds the largest per-connection value (default 20 ticks). | Not reproduced. | None. |

## LAN lobby input checks

The LAN lobby treats every packet as input from an untrusted machine.

| Input | Rule |
| --- | --- |
| File offered by the host | The name is a short name with an extension of `.MAP`, `.MPR`, `.YRM`, `.MMX`, `.SED` or `.BIN`, and a DOS device name such as `CON` is refused. A host cannot choose `RA2MD.INI` or another settings file. |
| File download | The guest writes `<name>.PART` and moves it over the old file when every chunk has arrived. A transfer that times out leaves the old file unchanged. |
| File upload | The host keeps up to 10 blocks on the way to each guest, and 120 to all of them. There is no limit on the whole transfer: a guest is left out when it leaves a packet unanswered for the global channel's 10 seconds, and the others go on. |
| Map preview | The file size and the announced size are capped at 16 MB, the picture sides at 4096, the palette at 256 entries, and every pixel index must lie inside the palette. A preview that fails is ignored. |
| Roster | The roster never holds more than `MAX_NETWORK_PLAYERS` players or more than the map's seats. A host's lobby ignores `NET_ANSWER_PLAYER`, and a guest ignores one that reuses a listed name. |
| Host options | `UnitCount` is 0 to 100, the tech level 0 to 10 and the credits 0 to 100000000. Options outside these ranges are dropped whole. |
| Sender | `NET_CONFIRM_JOIN`, `NET_GO`, `NET_LOADGAME`, `NET_PREVIEW_MODE`, `NET_REJECT_JOIN` and the full options in `NET_PUB_GAMEOPT` count only from the address a guest sent its join request to. A player's accept status and `NET_PRIV_GAMEOPT` count only from the roster address that holds the packet's name. Only a host takes `NET_QUERY_JOIN`, and it answers `NET_REQ_PREVIEW` only for the address of a player in the room. In a room, a `NET_MESSAGE` is shown only from the roster address that holds its name. |

A host that runs a mod with `MPUnitCount` above 100 is refused by its guests; the lobby's own limit is 10.

### Mods in the game list

A host that runs mods adds its mod signature ([`code/modsync.h`](../code/modsync.h)) to `NET_ANSWER_GAME`, after what Beta 37.2 sends, and sets the bit `NamesMods`. A host without mods sets the bit alone, so its packet keeps the old length. The packet's size limit stays the same, and Beta 37.2 and older accept the longer answer and ignore the rest. The list shows the mods' names under the game. It shows "No mods" when only this machine runs any, and nothing for a host that does not set the bit.

### Players who go away

A guest asks for the room's players and its game about once a second. A host that has not heard from a guest for 20 seconds drops it and says so in the chat. A guest that has not heard from its host for 20 seconds leaves the room with a message. A pause of our own of more than two seconds starts the count again. The Remove button takes a player out of the host's room at once, since a player whose game is gone sends no sign-off.

Guests also keep to the names in the host's options text. A player who is no longer in it is taken out of the guest's room and everybody accepts again, as after a sign-off. A guest that has not met a player in it says so and cannot accept. When the host starts anyway, that guest leaves, because the match would run with a player missing on its machine.

### Back to the room after a match

A LAN room has a random number that stays the same through its matches. The host sends it in `NET_GO`. As the match starts, each machine keeps the map, the mode, the options, the computer players and everybody's country, color, team and start. After the match, however it ended, the host opens the room again with them, and each guest takes the same seat, not ready. A match from a launch file and an online room have no LAN room and do not use this.

The public packet `NET_ROOM_WORD` carries the sender's name, the number of the room and one word:

| Word | Who says it | When |
| --- | --- | --- |
| `OPEN` | The host in the room | Once a second while a seat waits for its player, and to each guest who says `WAITING` |
| `WAITING` | A guest who is back before the host | Once a second |
| `PLAYING` | A machine that is still in the match | The host answers `WAITING` with it, and a guest `OPEN` |
| `LEFT` | A machine that left the room | To everybody when it leaves, and as the answer to any later question about that room while its game runs |

Only `OPEN` and `WAITING` are answered. A guest who hears `OPEN` from the host sends a normal join request. The host gives the seat back when the name and the IP address are those of the player it waits for, so a build, mod or rules check applies as for any join. The port may differ.

Start stays off while a seat waits. The host's options text names those who are still away (`R` and the names), and a guest's room shows them as In match. A new player can join meanwhile and gets a seat of their own. When the match starts from a room again, `NET_GO` carries the same number.

| Case | What happens |
| --- | --- |
| A player leaves the room or closes the game with its window | The seat opens at once |
| A player is not heard from for 40 seconds after the match | The host opens the seat and says so in the chat |
| The host removes a player who is still in the match | The seat opens, and the player is refused on coming back |
| The host closes the room, or the game with its window | The guest gets "The host closed the room." and the list of games |
| The host is not heard from for 40 seconds | The guest gets "The connection to the host was lost." and the list of games |

The 20 seconds of the section above apply once a player is back. `code/lanreturn.h` keeps what has to outlast the match, and `tests/lanreturn` tests it.

## Players per match

A LAN match holds up to 16 players: MAX_NETWORK_PLAYERS people, and in all MAX_MATCH_HOUSES houses with computer players. A room of the built-in CnCNet lobby holds up to 16 too; see [CnCNet rooms above eight players](#cncnet-rooms-above-eight-players). A room of the CnCNet client, and every launch file the client writes, stays at MAX_CNCNET_PLAYERS (8). A launch file may seat up to 16 people.

No packet has a per-player array. The roster travels as name, house, colour, team and start in the game options text of at most MAX_GAMEOPT_LENGTH bytes. Players that do not fit, as 16 long names in three-byte letters do not, follow in a second text, `P<tag>,<rows>`, and the first then ends with `+<tag>`. The tag is a hash of all the rows, so a guest joins two texts of one roster only, in whichever order they arrive (`GameoptRules::Split_Roster`, `RosterReaderClass`). Event IDs are house indexes, so 16 fit.

The network version carries a revision in its top byte (`NETWORK_REVISION` in [`code/version.h`](../code/version.h)), and `Build_Number` carries it in its last part. Builds up to Beta 37 compare only these two, so the revision has to rise when a new build must refuse them. Newer builds compare the build id first; see [Two builds that meet](#two-builds-that-meet).

The match size is the smaller of the rules [Maximums] Players (default 16) and the map's numbered starts plus the seats the host added (`Seat_Counts`, [`code/startspots.h`](../code/startspots.h)). Players past the numbered starts start on open ground, from the same spread on every copy. A LAN game offers all 16 colours; a CnCNet room offers 8 until its seats pass 8, and then 16.

### CnCNet rooms above eight players

A room of the built-in lobby seats the map's numbered starts plus the seats the host added, up to 16, people and computer players together, with the same `Seat_Counts` as the LAN lobby. The host's added seats travel in the room options as `ExtraSeats` (absent when none), so every guest shows the same open-ground note. Add Computer adds such a seat once the others are taken. The computer players reach `CnCNet_Max_AI_Players(seats)`: 6 up to 8 seats, as before, and the seats left after two people above that.

What a room of 8 or fewer seats sends is unchanged: the same `OYRPLAYERS` and `OYRSTART` lines with the same queue keys, the same `+klnNs` mode with the limit 8, and a `GAME` listing as before. The `ExtraSeats` option is the one addition, and only once the host adds a seat.

Above 8 players the room changes in these places:

| What | How |
| --- | --- |
| Roster | More than 8 rows travel as `OYRPLAYERP` pieces, `<set>;<index>;<count>;<rows>`, each within `CNCNET_ROOM_LINE_LIMIT`, built by `CnCNet_Split_Room_Text` and put back together by `CnCNetRoomPiecesReaderClass`. A guest takes a roster only when every piece of its set has arrived, in any order, and ignores a piece of an older set. A row that cannot fit a line alone refuses the roster with a message to the host. |
| Long messages | The options, the roster and the start of a smaller room travel in such pieces too when one line cannot hold them, the options as `OYROPTSP`. |
| Start | More than 8 players start with `OYRSTARTP` pieces of the same form, split between the key=value entries; the guest starts when the set is whole and the options digest matches. |
| Channel limit | The room opens with `+klnNs <key> 8` as always. When the seats pass 8 the host sends `MODE +l <seats>`, and `MODE +l 8` when they fall back. |
| Who may be the ninth | A joiner past the eighth is not listed at its join. Its hello shows its build. A build that is not the host's is refused with a message, a joiner that never says hello is refused after the hello time (as every joiner that does not say hello is), and a joiner on the host's build waits while any listed player has not shown the host's build, up to half the hello time, then is refused with a message. A stock client in the room therefore keeps it at eight people. |
| Colours | 16 when the seats pass 8; the room's colour limit, the lobby and the match use them. In a room of 8 seats or fewer that spectators bring above 8 people, `CnCNet_Settle_Match` gives the spectators the colours the players leave free, past the eighth when it has to, since the match refuses two people on one colour. The launch file counts as wide when it holds more than 8 people or a person on a colour from the ninth on (`SpawnerConfigClass::Humans_Need_Wide_Colors`). |
| Alliances | The launch file writes up to 16 `HouseAlly` keys (`SPAWN_ALLY_KEYS`); a match of 8 or fewer writes the same keys as before. |

A room of more than 8 seats lists its seats as `MaxPlayers` in the `GAME` line it sends to the broadcast channel. The CnCNet client reads that line as a game with a password and that many places, 9 or more of them, and lists its players as the line names them. It would ask its user for the password; we have not seen it with a room above eight. A stock client that joins the channel anyway is refused after the hello time, and never takes a place past the eighth. When the listing line would pass the line limit, names are left out from the end down to eight; the count the list shows is then lower than the room's.

Measured with `scripts/run_netsync_many.ps1` (LAN) and a pair of copies through the local stand-in servers (CnCNet room, `tests/autotest/cncnet-room-16-host.txt`): 2 people and 14 computer players from the room to the match ran 3300 ticks in sync.

Measured with scripts/run_netsync_many.ps1: 2 people and 14 computer players ran 6671 common ticks in sync, 9 people 6381 ticks in sync, and 16 people with one leaving at 50 s kept the other 15 in sync to tick 1900.
## Stall analysis

We read the host's and the guest's logs of a two-player test match. Both are from build `9737a743`, which predates the master fix. That build started at 30 fps and sent no timing event, so both copies ran with look-ahead 6 and send period 2 for the whole match. The order-delay lines show delays of 6 and 7 frames.

**What a stall line shows.** A `Network report` line carries the longest wait the copy spent in `Wait_For_Players` for another copy's frame, in the 128 frames since its last report. The host's report at frame 134 gives 783 ms, and the guest's gives 416 ms. A dialog that opens while the game waits counts toward that wait.

**The host's frame gaps are its own dialogs.** The host's gap of 637 ms between frames 118 and 119 contains a load of `gameopt.rml`, which the log reports as "opened over 3090 passes in 1109 ms". Its gap of 875 ms between frames 164 and 165 ends as `display.rml` opens. The guest kept its frames at about 30 ms during those gaps, so it waited for the host's frame data. The `Demand loading` lines in both logs do not fall inside the stall windows.

**Two of the guest's gaps have no local cause.** The guest's gaps of 754 ms (frame 124 to 125) and 936 ms (frame 170 to 171) have no dialog or load line in its log. The host ran about 190 ms per frame over frames 123 to 125, so both copies were waiting on each other's send-period packets within a 200 ms horizon. The logs do not record packets, retransmissions or their timing, so we cannot say why the packets were late.

**Would the change remove them?** Only partly, and we have not measured it on a real link. The new policy at speed 0 with an 83 ms round trip starts at 60 frames (1 s, through a tunnel) and drops to 30 frames (500 ms at 60 fps) at frame 256. The old look-ahead was 6 frames (200 ms at 30 fps). A copy's pause shorter than its look-ahead no longer stalls the other copy. A longer pause stalls the other copy only for the excess. On that estimate the host's 637 ms and 875 ms pauses would stall the guest for about 140 ms and 375 ms, where the old look-ahead would have given about 440 ms and 675 ms. These figures come from the horizon arithmetic. The loopback runs below contain no pause, so they do not test this case. With ±30 ms of jitter, the longest report wait fell from 50 ms to 0 ms, but the jitter is not the real link's, and one run each does not establish it.

## Menus during a match

A network match goes on while a player has the pause menu or the settings open, so whatever blocks one machine there holds up every player. Three
things keep the menus short (`UI_Game_Options_Warm` and `UI_Settings_Warm`, called at the end of `Read_Scenario`; `UISettingsHostViewClass::Load`; `Pause_Scenario`):

- The end of a network match's loading loads the document of the pause menu and of each settings page once and lets it go. The style sheets stay read, and so does the list of display modes, which took 128 ms the first time.
- The settings open with one page. Another page's document is loaded when its tab is first chosen; before, opening the settings loaded all eight.
- The menu no longer draws the whole map view again as it opens and closes. A campaign mission or a skirmish, which stops under the menu, still does.

Measured on 22 December 2026 with `tests/netsync/menu-open-side-a.txt` on XMP29U2 at 1920x1080 and 60 fps, two copies on one busy PC. The time is the longest between two game frames of side A as the screen opened; side B did nothing.

| | Before | After |
| --- | --- | --- |
| Pause menu, first time | 114 ms | under 30 ms |
| Pause menu, again | 62 ms | under 30 ms |
| Settings | 523 ms (479 ms on side B) | 33 ms (under 30 ms on side B) |
| Interface page of the settings | loaded with the others | 56 ms (under 30 ms on side B) |
| Keyboard page of the settings | loaded with the others | 70 ms (under 30 ms on side B) |

The preparation adds about 0.3 seconds to the loading. `scripts/tick_gaps.py` lists such gaps from the logs of any match with `SyncLog` on.

## Timed saves

A match started from the LAN lobby or an online room saves itself at the interval of the host's `AutoSaveMinutes` (10 by default, 0 for off). `AutosaveClass::Match_Interval` turns the minutes into frames at the match's game speed,
and every machine gets that number: in the `AutosaveFrames` field of `NET_GO` on a LAN, and as the room option `AutoSave` in an online room (absent when off), which the room's launch file writes as `AutoSaveInterval`.
A match the CnCNet client launches uses the `AutoSaveInterval` or `AutoSaveGame` of its launch file as before.

`SaveManagerClass::Autosave_Service` arms a save when the frame count reaches the interval, on the same frame everywhere. Nothing local moves that count in a network match: not the player's own setting, not a save a player made, and not a save that failed on one machine.

**Keeping the machines apart from the disk.** The state has to be collected between two frames, so that part holds the match up. Compressing the file and writing it happen on another thread (`SaveManagerClass::MatchSaveWrite`); the next save, a load, the out-of-sync dialog and the next match wait for it first.

**Which saves are offered.** `MatchSavesClass` ([`code/matchsaves.h`](../code/matchsaves.h)) lists the saves of the match. A save is named by its frame and the sync checksum of that frame, since the file number is only good on one machine.
`Execute_DoList` keeps the last frame on which each player's checksum matched, and a save becomes offered once every player still in the match has passed its frame. When the match goes out of sync, or a load is agreed on, the saves nobody confirmed are deleted.
The load request carries the frame and the checksum, and each machine loads its own file of that save. In the out-of-sync dialog the heartbeats list the saves each machine holds, and only one that all hold can be picked.

**How many are kept.** The lobbies' matches offer the five newest timed saves (`AutosaveClass::SLOT_COUNT`; `AutoSaveKeep=5` in the room's launch file). A sixth file stays for a machine a few frames behind. A launch file without `AutoSaveKeep` keeps every save, because the CnCNet client lists `SVGM_nnn.NET` from 000 on without gaps.

A match cannot be resumed from the LAN lobby or a room after everyone has left it: `NET_LOADGAME` is read but nothing sends it, and a launch file refuses a save of a LAN match. A saved match can only be loaded while its players are still connected. A match that a launch file started is resumed by a launch file with `LoadSaveGame=yes`. A player who is missing from the loaded match leaves their house to the computer, as `HouseClass::AI_Takeover` sets it up.

**What a save costs.** The match stands still for 17 to 23 ms in a large Yuri's Revenge match and for 28 to 39 ms in Mental Omega. In Beta 37.3 the same saves took about five times as long. Measured in Release on a Ryzen 5 5600X (2026-12-29), on `XMP22S8.MAP` with eight players:

| Match | Before | After |
|---|---|---|
| Yuri's Revenge, two copies, saves at frames 900 to 3600 | 83 to 87 ms | 17 to 20 ms |
| Mental Omega, two copies, saves at frames 900 to 4500 | 154 to 183 ms, one of 269 ms | 31 to 39 ms |
| Yuri's Revenge, one copy, frames 20000 and 37000 | 87 to 92 ms | 17 to 23 ms |
| Mental Omega, one copy, frame 20000 | 149 to 151 ms | 28 to 31 ms |

The two network matches of a row ran beside each other, four copies on the PC. The Yuri's Revenge match with one copy ran beside a Mental Omega match; the Mental Omega times with one copy are from a match on its own. The `savetime` step of an [autotest script](AUTOTEST.md) measures one copy and lists the parts of a save.

The types and the map take most of the time, so the pause depends on the rules and the map size more than on how far the match has come. In Mental Omega at frame 20000 the types take 17.5 ms, the map cells 9.6 ms and the rest 2 ms. A save is mostly small members written one at a time, so what each write costs decides the total: `Build_Save_File` therefore collects them in a block (`SaveStreamClass::Begin_Block`), and the pointers are numbered in a flat table (`PointerIDTable`).

The content is unchanged. During development the old code and the new wrote the same frame one after the other at five frames of each game: the snapshots without clocks were equal byte for byte, and the full saves differed only where two saves by the old code differ, in the clocks. Beta 37.3 and this code load each other's saves.

Two ways to shorten it further were left out. Writing the types ahead over several frames needs proof that no type changes during a match, for at most 17.5 ms. Setting the memory aside on another thread saved 2 to 3 ms.

Since December 2026 several threads collect the save in parts (`Collect_Save`), and the file is made of them on the thread that writes it. The times above are from before that; [PERFORMANCE.md](PERFORMANCE.md#saves-in-parts) has the new ones. The bytes are the same.

At normal speed a game frame lasts 17 to 67 ms, so a save is a hitch of one or two frames, once in ten minutes by default. In an earlier test the 37000 frames of the Yuri's Revenge match and the 36800 of the Mental Omega match stayed in sync, and the same match with and without saves gave the same checksums on the 92 frames both logged.

## Measurements

### Measured look-ahead runs

These runs used `scripts/run_netsync.ps1 -Tunnel -RelayBuffer 2048 -GameSpeed 0 -FrameSendRate 3 -Seconds 120` with the XMP29U2 map and the `xmp29u2` order scripts. "Before" is the build without the measured look-ahead; "after" adds `-MeasuredMaxAhead -StartRoundTripMs 80`, which writes the keys the built-in lobby writes. Frames is the frames side A played in the 120 s. A wait is a report's longest wait; one wait shows in two reports. Each row is one run, and other games ran on the computer during some of them.

| Relay hop | Run | Look-ahead | Order delay (frames) | Frames | Longest wait | Reports with 50 ms or more | Mean report wait |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 40 ms | Before | 60 to frame 318, then 15 | 15 to 17, 60 at the start | 7307 | 16 ms | 0 of 116 | 0.3 ms |
| 40 ms | After | 9 throughout | 9 to 11 | 7402 | 0 ms | 0 of 118 | 0.0 ms |
| 40 ± 20 ms, 1% loss | Before | 60 to frame 318, then 15 | 15 to 17, 60 at the start | 7109 | 133 ms | 2 of 114 | 2.6 ms |
| 40 ± 20 ms, 1% loss | Before, again | 60 to frame 318, then 15 | 15 to 17, 60 at the start | 7089 | 116 ms | 12 of 114 | 10.2 ms |
| 40 ± 20 ms, 1% loss | After | 9, then 12 from frame 777 | 9 to 14 | 7095 | 133 ms | 4 of 114 | 6.5 ms |
| 40 ± 20 ms, 1% loss | After, again | 9, then 12 from frame 75 | 9 to 14 | 7393 | 216 ms | 8 of 118 | 11.1 ms |
| 100 ± 30 ms, 2% loss | Before | 60 to frame 318, then 21 | 21 to 23, 60 at the start | 7372 | 200 ms | 6 of 118 | 8.0 ms |
| 100 ± 30 ms, 2% loss | After | 9, then 15 from frame 75 | 9 to 17 | 7230 | 566 ms | 16 of 116 | 35.9 ms |

These runs predate the [early copies](#lost-packets), the [missing-order rule](#missing-orders) and the [lateness](#lateness); [Jitter and loss runs](#jitter-and-loss-runs) has newer ones. Every run printed `IN SYNC`, and no order arrived too late. On the real match's link the order delay falls from 15 frames (250 ms) to 9 (150 ms) with no added waits. With 20 ms of jitter and 1% loss the waits of the two look-aheads overlap from run to run, and the loss waits reach 100 to 200 ms at either. On the 200 ms link with 30 ms of jitter and 2% loss the lower look-ahead waited about four times as long on average, for orders 6 frames sooner. Two more runs of the 40 ± 20 ms link with the measured look-ahead ran at 26 to 34 fps for their first 2000 frames on both copies, with the round trip reading 150 to 160 ms instead of about 110; other games were starting on the computer then, and a repeat ran at 62.5 fps throughout. We count those two as the computer's load, not the policy.

A run with `-MeasuredMaxAhead` and no `-StartRoundTripMs` started at 60, as gamemd does. The reports sent at frame 32 arrived after frame 64, so the evaluation at frame 64 waited, and the one at frame 128 sent 3/9, which applied at frame 189. The `lookahead` order scripts (`tests/netsync/lookahead-side-a.txt` and `-b.txt`) with the estimate stayed at 9 frames, with delays of 9 to 11 frames and no wait.

### Jitter and loss runs

With the [missing-order rule](#missing-orders) and the [lateness](#lateness), both policies that measure the round trip wait far less on links with much jitter or loss, and about as long as before on the others. On the two worst links the measured look-ahead waits no longer than gamemd's timing, within the spread of the runs, with a look-ahead that is usually 3 to 6 frames shorter.

Two copies ran on one PC through the relay of `scripts/run_netsync.ps1`, with the map `XMP29U2`, speed 0, 65 s a run, and an order every 10 to 40 frames from each side. Two matches ran at a time. Waits are those of 16 ms or more from frame 400, of both players, as the average of one run; the longest is over all runs. Single runs differ widely: the three "after" runs of the 125 ± 50 ms link under the measured look-ahead waited 0.4, 0.7 and 1.5 s. "Before" has the [early copies](#lost-packets) and neither of the two changes. gamemd's timing ran without them too. Every run stayed in sync. What each player sent grew by less than 0.1 kB/s, or fell.

Under the measured look-ahead, with FSR 3:

| Relay, each way | Timing | Runs | Look-ahead | Waits | Of 50 ms or more | Longest | Sum |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 40 ± 5 ms | before | 3 | 9 or 12 | 3.3 | 0 | 34 ms | 0.1 s |
| | after | 3 | 9 or 12 | 4.0 | 0 | 22 ms | 0.1 s |
| 40 ± 5 ms, 2% loss | before | 1 | 9 | 9 | 2 | 59 ms | 0.3 s |
| | after | 1 | 9 | 17 | 0 | 48 ms | 0.4 s |
| 30 ± 5 ms, 10% loss | before | 1 | 9 | 64 | 20 | 190 ms | 2.8 s |
| | after | 1 | 9 to 12 | 31 | 8 | 83 ms | 1.1 s |
| 60 ± 60 ms, 1% loss | before | 2 | 12 | 15.5 | 2 | 62 ms | 0.5 s |
| | after | 2 | 12 | 3.5 | 0 | 29 ms | 0.1 s |
| 100 ± 80 ms, 2% loss | before | 3 | 12 to 15 | 52 | 9.7 | 134 ms | 1.9 s |
| | after | 3 | 15 | 7.3 | 0 | 49 ms | 0.2 s |
| | gamemd | 2 | 18 to 21 | 35 | 9.5 | 87 ms | 1.3 s |
| 125 ± 50 ms, 15% loss | before | 3 | 15 to 18 | 74 | 22 | 160 ms | 3.1 s |
| | after | 3 | 18 to 21 | 17 | 5 | 256 ms | 0.8 s |
| | gamemd | 3 | 21 to 27 | 17 | 5 | 167 ms | 0.7 s |
| 40 ± 5 ms, 0.4 s dropouts | before | 3 | 9 or 12 | 29 | 20 | 508 ms | 7.0 s |
| | after | 2 | 9 or 12 | 36 | 21.5 | 507 ms | 7.7 s |
| | gamemd | 1 | 15 | 20 | 20 | 418 ms | 5.6 s |

Under the adaptive policy. gamemd's row is its default timing, FSR 10 and MA 30:

| Relay, each way | Timing | Runs | Look-ahead | Waits | Of 50 ms or more | Longest | Sum |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 40 ± 5 ms | before | 1 | 6 | 0 | 0 | 0 ms | 0 s |
| | after | 1 | 9, then 6 | 3 | 0 | 39 ms | 0.1 s |
| 40 ± 5 ms, 2% loss | before | 1 | 9, then 6 | 45 | 4 | 66 ms | 1.3 s |
| | after | 1 | 9, then 6 | 34 | 2 | 73 ms | 0.9 s |
| 40 ± 20 ms, 1% loss | before | 1 | 6 | 50 | 0 | 39 ms | 1.0 s |
| | after | 1 | 9 | 3 | 0 | 22 ms | 0.1 s |
| | gamemd | 1 | 30 | 0 | 0 | 0 ms | 0 s |
| 100 ± 80 ms, 2% loss | before | 2 | 12 to 15 | 122 | 27.5 | 135 ms | 4.5 s |
| | after | 2 | 15 to 18 | 28.5 | 7 | 140 ms | 1.1 s |
| | gamemd | 2 | 30 | 1 | 1 | 71 ms | 0.1 s |
| 125 ± 50 ms, 15% loss | before | 2 | 15 to 18 | 151.5 | 74 | 371 ms | 9.4 s |
| | after | 2 | 24 to 30 | 21.5 | 9.5 | 214 ms | 1.5 s |
| | gamemd | 2 | 30 | 15.5 | 10 | 182 ms | 1.1 s |
| 40 ± 5 ms, 0.4 s dropouts | before | 1 | 6 | 50 | 23 | 495 ms | 9.3 s |
| | after | 1 | 6 | 44 | 24 | 487 ms | 9.2 s |
| | gamemd | 1 | 30 | 16 | 14 | 415 ms | 2.1 s |

The adaptive policy still waits longer than gamemd's default timing on the worst links, with a look-ahead up to 15 frames shorter. Neither change helps against the dropouts, which are longer than any of these look-aheads except gamemd's 30 frames.

The missing-order rule alone, with the lateness off, brought the 100 ± 80 ms link from 1.9 s to 0.5 s a run under the measured look-ahead (three runs each). Under the adaptive policy it gained nothing there alone, 5.4 s against 4.5 s (two runs each), because the look-ahead itself was too short.

One Mental Omega match with both changes, `XMP22S8` with six computer players and 75 s, ran under the measured look-ahead on the 125 ± 50 ms link with 15% loss. It stayed in sync, with 12 waits, the longest 56 ms, and 0.4 s in all.

On the steady 40 ± 5 ms link, one run in three settled on 12 frames, before and after. Its first round trip read a little over 100 ms, the most that 9 frames hold, and a fall needs the look-ahead for 1.25 times the round trip to be lower.

### Latency runs

These runs used `scripts/run_netsync.ps1 -Tunnel -LatencyMs 50 -RelayBuffer 2048 -Seconds 150` with the XMP29U2 map and the autotest order scripts. The relay adds 50 ms in each direction, so each round trip was about 122 to 130 ms, with no jitter. FPS is the frame count over the logged frame lines. The steady gap is the longest gap between consecutive frames after frame 1, so the start is left out. Each row is one run.

| Run | Game speed | Host side | Common frames | FPS (A / B) | Steady gap (A / B) | Longest report wait | Look-ahead |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Before | 1 | 0 | 6579 | 44.8 / 44.7 | 35 ms / not kept | 33 ms | 6 (rung 2) |
| After | 1 | 0 | 6655 | 45.4 / 45.4 | 34 ms / 33 ms | 16 ms | 60 to frame 255, then 30 |
| Before | 0 | 8 | 8725 | 59.5 / 59.5 | 36 ms / 36 ms | 16 ms | 9 (rung 3) |
| After | 0 | 8 | 9216 | 62.4 / 62.4 | 26 ms / 26 ms | 0 ms | 60 to frame 255, then 30 |

"Before" is the build at the base commit, `fc9c7cec`, which has the master fix and the adaptive table. Every run printed `IN SYNC`. An earlier run of the changed build at speed 0 with the same settings reported a 16 ms longest wait. That build did not yet compute the peer lag that the pacing reads.

The rates sit a little above the speed's target. gamemd's whole-millisecond wait allows 62.5 fps at 60 and 45.5 fps at 45, and the runs follow that wait. The start gap from frame 0 to 1 was 35 to 124 ms before, and 52 to 169 ms after.

With a fixed delay and no pauses, neither policy stalls. The longest report wait was 0 to 16 ms in every run after the change. The new look-ahead of 30 frames is 500 ms at 60 fps, against 150 ms before at speed 0. Jitter and a local pause are the cases where the difference would show, and the jittered runs below test that.

### Jittered runs

These runs add `-JitterMs 30` to the same relay, so each datagram is delayed by 50 ms plus or minus 30 ms in each direction. Both ran at game speed 0 with the host in seat 8. Both copies run the pacing in the changed build, but the logs do not record when the pacing waits fired.

| Run | Common frames | FPS (A / B) | Steady gap (A / B) | Longest report wait | Look-ahead | Datagrams the relay forwarded |
| --- | --- | --- | --- | --- | --- | --- |
| Before | 8719 | 59.5 / 59.4 | 35 ms / 47 ms | 50 ms | 9 (rung 3) | 6113 |
| After | 9219 | 62.4 / 62.4 | 28 ms / 38 ms | 0 ms | 60 to frame 255, then 30 | 2123 |

Both runs printed `IN SYNC`. The start gap from frame 0 to 1 was 142 and 177 ms before, and 134 and 169 ms after. The after run sends fewer datagrams, because at speed 0 it sends every 10 frames where the rung-3 policy sent every 3. Both runs use relay seed 1, but they send different numbers of datagrams, so they draw different delays. Each is a single run. An earlier run of the changed build with the same settings had a 16 ms longest report wait.

### Loopback runs, adaptive policy

#### Setup

`scripts/run_netsync.ps1 -Build agent18`, map XMP29U2, seed 1, two human seats that send no input,
two computer players, loopback (`127.0.0.1`), `GameSpeed=1` (45 fps cap).

Orders come from autotest `order` steps, which queue networked mission events. The `move` step
assigns the mission on the local objects only. It is not networked, so it cannot drive a two-copy
test.

#### Results

| Run | Length | Orders | Order delay (frames) | Wall-clock issue to execution | Result |
| --- | --- | --- | --- | --- | --- |
| 1 | 120 s, 5016 common frames | 40 per side, every 120 frames from frame 120 | 4 for all 80 | mean 97 ms, range 88 to 268 ms (both sides) | In sync |
| 2 | 20 s, 748 common frames | 50 per side, consecutive frames 12 to 40 and 60 to 80 | 6, 7, 5, 4 (see below) | not measured | In sync |

Run 1 details:

- The policy started on rung 2 (2/6). The census at frame 64 had a 1 ms round trip, so it chose rung
  1. The drop was sent on frame 70 and took effect on frame 76 (run 2 shows the frame-76 change).
- The policy stayed on rung 1 for the rest of the run. It logged 20 evaluations.
- Every executed order ran on its scheduled frame. Both copies logged 80 executions.
- The frame rate averaged 42.9 fps against the 45 fps target (23.3 ms per frame).
- The largest delays, 223 ms and 268 ms, were issued on frames 3840 and 3960. The frame-4096 report
  records a 183 ms wait in that stretch.

Run 2 shows the send-frame wait at FSR 2 and the drop to FSR 1:

| Issue frame | Delay (frames) | Reason |
| --- | --- | --- |
| Even frames from 12 to 74 (none from 41 to 59) | 6 | Issued on a send frame. FSR 2, MA 6. |
| Odd frames from 13 to 73 | 7 | Waits one frame for the next send frame. |
| 75 | 5 | Sent on frame 76, where MA had dropped to 4. |
| 76 to 80 | 4 | FSR 1, MA 4. |

Every execution in run 2 ran on its scheduled frame.

#### Policy output from the formulas

These values come from calling `Select_Timing_Settings` in `code/nettiming.cpp` with the same
inputs. Each cell is the rung chosen when the round trip rises, as FSR/MA, then the minimum delay
in milliseconds. The delay can be up to FSR − 1 frames longer.

| Round trip (ms) | 30 fps | 45 fps | 60 fps |
| --- | --- | --- | --- |
| 0 | 1/4, 133 ms | 1/4, 89 ms | 1/4, 67 ms |
| 50 | 1/4, 133 ms | 1/4, 89 ms | 1/4, 67 ms |
| 100 | 1/4, 133 ms | 1/4, 89 ms | 1/4, 67 ms |
| 150 | 1/4, 133 ms | 2/6, 133 ms | 3/9, 150 ms |
| 200 | 1/4, 133 ms | 3/9, 200 ms | 3/9, 150 ms |
| 300 | 3/9, 300 ms | 4/12, 267 ms | 5/15, 250 ms |
| 400 | 3/9, 300 ms | 5/15, 333 ms | 6/18, 300 ms |

At 50, 100 and 200 ms with 45 fps the choice is rung 1, rung 1 and rung 3. Rung 1 keeps a 4-frame
delay until the round trip passes 133 ms.

## Force Start

The host of a CnCNet room or a LAN game can start while some guests are not ready. The button is the same as Start, which reads Force Start while there are guests who are not ready and the start can be forced; pressing it asks "Player_ and Other_ are not ready." (from four names, "A, B and 2 others"). The question follows the list: a player who gets ready leaves it, a new player not ready is added, and it closes when nobody is left or the start can no longer be forced. The start itself checks the list again, so it never starts with a player the question did not name.

**CnCNet room.** Three messages join the room's others; a build that lacks them ignores them, and such a build differs from ours, so it is blocked from the start anyway:

| Message | From | Text |
| --- | --- | --- |
| `OYRFILES` | guest to host | the digest of the options it is about, then the reason it lacks the map or files, empty when it has them. Sent when the options change and when its answer changes, and rechecked every 2 seconds. While the guest's copy of a match runs, the reason is that it is still in the last match, which keeps a host who came back early from forcing the next start |
| `OYRREADY` | guest to host | `0`, or `1;` and the digest of the options the guest accepts. The host ignores an accept of other options than its present ones. A guest on another build than the host sends `1` alone. |
| `OYRDECLINE` | guest to host | why this machine will not play the start it got |
| `OYRABORT` | host to the room | why the match is cancelled |

`OYRSTART` gains a `Forced` entry, the nicks of the guests who are not ready, only when there are any; a start with everyone ready is byte for byte the old one. The host can force when every guest is on its build, has reported files for the current options with nothing lacking, and no two players share a colour, and when the map holds the players. A guest that is not ready plays a start only when `Forced` names it, as a ready guest plays any start from the host; a start from anyone else is ignored. A guest that cannot play (build, files, options digest, the relay check, or later the map or SPAWN.INI) stays in the room, says why in its chat, and sends `OYRDECLINE`; the host, if the start is less than 60 seconds old, sends `OYRABORT`, ends its own match copy and each guest ends its own, and everybody is back in the room with the reason in the chat. A decline after 60 seconds is ignored, so a player who quits a running match cannot end it for the others.

**LAN lobby.** A guest that has not accepted repeats `A0` every 2 seconds, or `A2` when it cannot play the match, because its mod files for the host's game mode are missing or because it lacks the host's map and cannot get it from the host; the guest's lobby says which. The host keeps `A2` apart from the status, so the player still counts as not accepted. Force Start is off while any player reported `A2`. A guest fetches a map it lacks from the host at the start. The packet that offers the file has room for a name of 12 characters, and a map that comes with the game is not sent (`NetGlobal::Map_Can_Be_Sent`); a guest that lacks such a map cannot accept. A guest whose transfer fails signs off, and the host's chat says who left. A guest that did not accept and gets a start from the host plays it and says in its chat that the host started without it; one that cannot play it signs off. The host's wait for each guest's answer ends early when a guest signs off. A LAN game needs every machine on one build, so there are no older guests to handle.

Measured with the local stand-ins (CnCNet, `tests/autotest/cncnet-force-start-host.txt`) and two copies with `OPENYR_LAN_MEET=1` (LAN, `lan-force-start-host.txt`): a guest that never accepted was forced into the match and both copies played 1500 ticks in sync, in each. With a map only the host has, the CnCNet host's Force Start stayed off and named the guest.

## Peer check

Every player of a launch-file network match, whether it came from the CnCNet client or from our built-in lobby, sends every other player a `NET_PEER_CHECK` message as soon as the network opens. The message carries the game build number, the identities of the rules, art and AI files, and the mod signature ([`code/modsync.h`](../code/modsync.h)), the same facts a LAN host compares when a player joins. Each machine keeps its own facts from that moment, so a rules overlay that the scenario loads later changes nothing.

After the scenario has loaded and before the connections are created, each machine compares its own facts with every other player's report. The first difference found is named, coarsest first. The harness also uses the check: it refuses steps that change one copy only unless every player runs it ([AUTOTEST.md](AUTOTEST.md#the-harness-in-a-network-game)).

| Level | Text names |
| --- | --- |
| Game build | The names of both builds and who has to update; see [Two builds that meet](#two-builds-that-meet) |
| Mod list | The mods each side runs, which mods one side lacks, mods whose files differ, and a different order |
| Game data | Which of the rules, art and AI files differ, when the mods are the same |
| Development switches | Whether the autotest harness is active, and whether `OPENYR_PATH_AHEAD` forces paths ahead on or off. Both change what a copy does and neither is part of the match's identity, so every player must have the same ones. The netsync runner starts both copies the same way. The message carries them as a `Switches` word after the mod signature; a build without it sends a shorter message and counts as no report |

A player who sent no report, as every build before this check does, is logged as unknown and does not stop the match. The wait for that report is at most two seconds, so an older build adds that delay to every start. Copies under the test harness wait up to 15 seconds, because the steps they may play depend on every report.

A player whose machine opens its network late may miss the others' reports, because an unanswered global packet is dropped after ten seconds. So each machine answers the first report it gets from a player with its own, and a report that arrives after the check is judged while the machine waits for the first frame, with the same message.

`PeerCheck` in `[Settings]` is each machine's own choice and is left out of the session identity:

| Value | Effect |
| --- | --- |
| `Refuse` (default, also any other text) | Shows a message that names each player who differs and how, writes it to the debug log as `[PeerCheck]` lines, and ends the start. `OpenYRGame.exe` exits, so the client or lobby that started it sees it go. Every machine that sees a difference ends its own start, so all players get a message. A machine that ends the start keeps its network open for up to three seconds so that the others receive its report. |
| `Warn` | Writes the same `[PeerCheck]` lines and starts the match. It is likely to go out of sync. |
| `Off` | Sends no report and judges none, like an older build. |

A machine set to `Warn` or `Off` still plays on while another machine on `Refuse` leaves, so testers who change the key should change it on every machine. The packet is ignored by older builds, which log it as an invalid command. A game started from a save with a multiplayer load is checked the same way.

### Two builds that meet

A LAN join request, a LAN refusal, a `NET_PEER_CHECK` and the hello of a CnCNet room each carry the sender's build as `<id>;<commit time>;<name>` ([`code/buildidentity.h`](../code/buildidentity.h)). The id is the one the CnCNet room has compared since `OYRHELLO`: the commit, `-modified` for a changed tree, the platform and the packed version in hex. Two builds are the same when their ids are equal. The commit time tells which one is older, and the name is what the player reads, such as `Beta 37.1`. The name shows the commit too when both builds have the same name.

In the LAN packets and `NET_PEER_CHECK` the build is a 128-byte field after what Beta 37 sends. A packet without it ends before it, and a receiver fills the rest of its buffer with zeros, so a build that names nothing counts as Beta 37 or older.

| Who meets | What Beta 37 reads | What a newer build reads |
| --- | --- | --- |
| Beta 37 asks to join a newer LAN host | "Your game version is outdated." | In the chat: "Bob has an older version of OpenYR. You have Beta 37.1. Bob must update OpenYR." |
| A newer build asks to join a Beta 37 LAN host | Nothing | "The host has an older version of OpenYR. You have Beta 37.1. The host must update OpenYR." |
| Both are in a match from the CnCNet client | "Bob runs game build 0.2.2, 64-bit. You run build 0.2.0, 64-bit." | "Ann has an older version of OpenYR. You have Beta 37.1. Ann must update OpenYR." |
| Beta 37 joins a newer host's online room | That its build differs from the host's and to update | The note "different OpenYR build" with the commit, and "Ann has OpenYR (3b1914c4f). You have Beta 37.1. Ann must update OpenYR." |
| A newer build joins a Beta 37 host's online room | The note with the commit | "The host has OpenYR (3b1914c4f). You have Beta 37.1. The host must update OpenYR." |

A LAN host judges a request in this order: the name, the places in the room, the build, the mods, then the rules, art and AI files ([`code/lanjoin.h`](../code/lanjoin.h)).

## Starting state

Every network match, over a LAN or from a launch file, compares what the players' games hold before the first commands run, because the checksum does not cover object IDs or the objects that have no position. Without it, a copy that made extra objects while loading runs on until an order that names an object ID works on one side only.

On the first frame it plays, each machine takes its summary (the next object ID, the number of units, infantry, buildings, aircraft, terrain objects, overlay cells, ore cells due to grow or spread, triggers and teams, the game mode, a checksum of the map size and cells, one of the random number generator's state, one each of the match options, the special flags and the rules, and one each of the countries, difficulties, credits, alliances and start positions of all houses), writes it to the debug log, and sends it to every other player as a `NET_START_STATE` message, ahead of its first frame sync. It reads the game without drawing a random number. After the frame-0 wait it gives the reports up to two seconds to arrive, so that a lost packet does not leave one machine to judge alone. The comparison runs where the checksums are compared, and a difference takes the same path as a checksum mismatch. A report is kept under its sender's address, since it can arrive while a save loads and before the sender has a house. It is judged once, against the summary of the same frame number, so one from a later load waits for this machine's own.

The summary leaves out what may differ between machines that play the same match: names, sounds, local settings, the game speed and the scenario's place in the map list. The rules checksum counts only against a player whose rules files are the same, since the [peer check](#peer-check) has already told the players about other files. The out-of-sync report prints the summary, the match options and each house in words.

A build without the message logs it as a dropped global packet and sends none. It is not refused or reported, and it costs the other players the two-second wait. A save made after a lost connection is not compared, as its checksum is not. `code/startstate.cpp` holds the exchange and `PeerCheck::Start_Differences` the comparison.

### State kept between games

A LAN match from the menus runs in a program that may have played other games before, so everything a setup or a map may leave unsaid is put back to what it is when the program starts:

- `SessionClass::Forget_Last_Match`, at the start of `Select_Game` and so before a menu, a lobby or a launch file sets anything up: the computer seats, the multiplayer mode, and the match options that no stock lobby offers or sends. The options a lobby shows are kept for the next time it opens.
- `Clear_Scenario`, which every mission, match, replay and load passes: the special flags. A network match then takes its own from the session, with `Commit_Session_Specials`.
- `RulesClass::Reset`, at the start of `RulesClass::Initialize` and of `RulesClass::Load`: every value of the rules, the land types, the mission controls and the crate settings.

A new global that a rules file, a map or a lobby can change belongs in one of these.

## Log lines

Under `-SYNCLOG`, the copies write three kinds of line to their debug logs:

- `SYNC timing frame F rtt_ms R rtt_complete C stall_ms S process_ms P fps G policy FSR/MA changed X`
  is written by the master at each timing evaluation.
- `SYNC order issued I sent S executes E delay D type T house H` is written by the sending copy
  for each order.
- `SYNC order executed frame X scheduled E type T house H` is written by every copy when an order
  runs.

All three need `-SYNCLOG`. The order lines skip frame-sync, frame-info, response-time, process-time,
timing and network-report events.

## Packet record

`-PACKETLOG`, or `PacketLog=yes` under `[Options]` in `RA2MD.INI`, writes a `PACKETS_*.BIN` file to the `Debug` folder
for each network match. It holds the time of each game frame, each packet sent to or read from another player (a resend
and an acknowledgement included) and each wait in `Wait_For_Players`. The record is written to disk about once a second.
It does not change a packet, the session identity or the simulation, so one player can use it alone.

```powershell
python -I scripts/packet_waits.py <player A's file> <player B's file>
```

The script names one cause for each wait of 16 ms or more after frame 60:

| Cause | Meaning |
| --- | --- |
| lost packet | The first copy of the packet that ended the wait never arrived. |
| late packet | It arrived later than the packets sent around the same time. |
| late read | This machine did not read its socket for a while, so the packet may have been waiting there. |
| slow frame | The other player sent it late, after one long frame. |
| slow frames | The other player sent it late, after several frames that ran over their time. |
| close pace | The other player sent it late with no slow frame: this machine runs ahead, at the look-ahead's edge. |
| slow redraw | The packet had been read, and the wait went on until this machine finished a pass of its wait loop. |
| unknown | The file of the player it waited for is missing, or does not hold the packet. |

When the other player was itself waiting, the wait gets the cause of that wait, marked "through player N". When two causes
overlap, the script names the one that took the larger part of the wait.

A game frame that ran more than 3 ms over its time, its wait for other players left out, is also recorded with the time of each part of
it: the phases of `code/perfstat.h`, the save, and the processor time the game's thread got (`code/slowframe.cpp`). The script names the
largest part of a slow frame, as in `logic > houses`, and ends with each player's slow frames added up by that part. `wait` means the
system woke the game late from its sleep at the end of the frame. `untimed` is time in none of the parts.

A frame's time runs from its network step to the next frame's. Work the game does early in frame 600, before that step,
therefore counts as frame 599.

The machines' clocks need not agree. The script compares each packet's trip with the median trip of up to 101 packets
sent around it, so a delay that lasts longer than those packets counts as the usual trip and is not reported as late.

A packet without orders is never resent, and the next packet replaces it. A lost one therefore holds the other player up
for about one send period when it has no slack. A lost packet with orders holds it up until a later copy arrives. The script counts an early copy as a resend.

`scripts/run_netsync.ps1 -PacketLog` records and explains a test match.

## Proposal: adaptive policy, order delay that follows measured ping

This is a plan for the adaptive policy. Item 2 is built, the rest is not. [Measured look-ahead](#measured-look-ahead) takes
the look-ahead from the measured round trip under gamemd timing only.

The aim is an order delay close to one-way time plus one send period plus a margin for jitter,
with the same frame model and values that every machine agrees on.

### What to change

1. Lower the floor for links with small jitter. The 3-send-period floor adds two periods over the
   minimum. At 45 fps, every round trip from 0 to 133 ms gets 4 frames. Test a floor of two send
   periods plus a jitter margin. Keep the current floor as the default until tests show the stall
   cost.
2. Built: account for jitter, see [Lateness](#lateness). It raises the rung, and with it the send
   period, so a packet lost without an early copy is replaced later. Raising only the look-ahead
   would avoid that. It needs a report that carries the lateness apart from the round trip.
3. Raise faster. Evaluate rises on each report, every 128 frames, and keep the drop cadence. Check
   for flapping, because hysteresis now covers drops only.
4. Consider gamemd's growth limit. MA could rise at most one FSR per evaluation. It would slow the
   response to a large spike. Test whether the current immediate rise is safe before adopting it.
5. Keep the schedule out of local decisions. A machine must not change its own FSR or MA from its
   own measurements. Local measurements feed only the census.
6. Local pacing is optional. Adding gamemd's 10 ms waits changes only wall-clock time. The
   schedule stays the same, so the waits cannot desync by themselves.

### Risks

- Stalls. A horizon shorter than one-way time plus a late packet's wait makes the game wait,
  even when nothing is lost. The 120-second run recorded a 183 ms wait on loopback, where no network
  delay exists. The floor is the protection. Each candidate floor needs a measured stall count.
- Late orders. A packet that arrives after its execution frame is reported as too late
  (`Execute_DoList`). A shorter horizon raises that risk. The rise window covers only the changes
  made through the `TIMING` event. It does not cover packet loss.
- Desync. Every machine must hold the same FSR, MA and activation frame. Only the master
  computes the schedule, and the `TIMING` event carries the result. A change that lets one machine
  set its own MA would let machines execute the same order on different frames.
- Master handoff during a drop. `Prepare_Network_Timing_Master` restarts the policy from the
  current target. A drop that is staged when the master leaves must complete the same way on every
  machine.
- Mixed builds. A policy-only change keeps the packet format, so it needs no version gate by
  itself. Test a mixed pair before shipping. A new field in `TIMING`, or a new meaning for a reported
  value, needs a version gate. Bump `REVISION` only if serialized data changes.
- Frame rate. The desired rate follows the slowest machine's process time. A slow machine raises
  the millisecond delay for everyone. This does not desync.

### Tests

- Unit tests. Extend `tests/nettiming` with the rung limits (4000 × r / F and 6000 / F) and the
  1.25 × R drop threshold. Add the staged-drop activation and the master handoff.
- Latency. `scripts/run_netsync.ps1 -Tunnel -LatencyMs <ms> -JitterMs <ms>` delays each datagram on a local relay, so the
  engine needs no latency switch. The runs under Measurements use it.
- Matrix. Run symmetric links at 25 and 50 ms per side (round trips of 50 and 100 ms), an
  asymmetric pair, and 0 and 10 ms of jitter, each for at least 400 seconds, at 45 fps. Script orders
  on consecutive frames, as in run 2, to measure the send-frame wait at each FSR.
- Acceptance. Every order runs on its scheduled frame. Each delay lies between MA and MA + FSR − 1
  for the rung logged at that frame. The rung matches the table within the evaluation cadence. The
  run stays in sync. Stall counts and durations are no worse than the baseline. No order arrives too
  late.
- Negative control. `-ForceDesyncB` must still be detected.

## Open questions

- LAN send period. gamemd's LAN games keep the send period they started with, which is 10 at speeds 0 and 1 and 5 otherwise. We apply the online rule to LAN games too, so the two differ only when the process time pulls F below 31 at speed 0 or 1. We have not traced the LAN start path (`Net2Remote_Connect` may set 5), so we do not know which start value a LAN game gets.
- Tunnelled response term. The per-connection values that gamemd adds in a tunnelled game (`0x45`) default to 20 ticks, and their writer is not identified. The table holds them at `DAT_00afa368` with stride 24 bytes, and the lobby's `unknown_8AA[0x41]` gives the packet-router flag (`0x20f`). We take the spawner's `[Tunnel]` section as that flag. Until the writer is found, tunnelled games keep a shorter look-ahead than gamemd's.
- Per-connection pacing values. The 10 ms waits read `unknown_2854[0x3c + i]`, and nothing in the decompile that we read writes that array. We use the frames the most-behind connected peer trails this machine instead.
- Start look-ahead on the precalculated path. gamemd sends a precalculated timing event at frame 0. `PrecalcMaxAhead` is set on the ping-unknown path, and inside a latency branch of the chat sink. We did not find the assignment for a normal start, so we use the speed table.
- Latency stage. gamemd's stage 2 applies when the start ping is above 1000 ms, and the lobby's latency event can change it. Neither is ported. The stage is 1.
- Process-time guard. gamemd computes the frame rate's process term only when `DAT_00afa400 & 0xffff` is above 4. Otherwise the decompile leaves the frame rate unset. We did not resolve what gamemd uses in that case.
- Packet timing in the tester logs. The 754 ms and 936 ms gaps on the guest, and the host's ~190 ms frames around frame 124, have no recorded cause. A log of packet arrival times would show whether they are losses, retransmissions or a late send.
- Fall of the look-ahead. gamemd applies a fall on execution. We stage it, and the staged horizon is shorter than gamemd's during the drain. Whether an immediate fall is safe on a real link is untested.
- The lobby's policy on each machine. The built-in lobby writes `TimingPolicy` from each machine's own `[CnCNet]` setting when the host chose nothing. Two machines with different settings start with different look-aheads (2/6 against 10/60), so a guest could pass the host's orders before they arrive. The default setting is the same on every machine, so this needs an edited `RA2MD.INI`. Sending the host's policy in the start message would close it.
- Start estimate. `StartRoundTrip` takes each guest's leg to the tunnel to equal the host's. A guest's own tunnel ping would need a new room message.
- Real links. Every run here used two copies on one PC and a relay that adds the delay, jitter and loss. We have not run a real internet route under the new policy.
