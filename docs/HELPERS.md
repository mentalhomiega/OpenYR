# Shared helpers

Check this page before you write a small utility. The engine has about 600,000
lines of code, and a helper that already exists is easy to write a second time.
Names are as typed in the code, and every path is under `code/` unless it starts
with `tools/` or `tests/`.

When you add a helper that a second file could use, add a line here in the same
change. A helper that only one file uses stays in that file; the section at the
end lists a few that are worth moving to a header the next time a second file
needs them.

## Hashing and checksums

| Helper | Header | Use |
|---|---|---|
| `FNV_BASIS`, `FNV_PRIME` | `fnv.h` | Start and multiplier of the 32-bit FNV-1a hash. Start every hash from `FNV_BASIS`. |
| `Fnv_Add_Bytes(hash, data, length)` | `fnv.h` | Adds bytes in memory order. The result depends on padding and byte order, so hash fields, not whole structs. |
| `Fnv_Add_U32(hash, value)` | `fnv.h` | Adds a 32-bit value least significant byte first on any machine. Use it for hashes that two machines compare. |
| `FNV64_BASIS`, `FNV64_PRIME`, `Fnv64_Add_Bytes` | `fnv.h` | The 64-bit FNV-1a forms of the above. |
| `Environment_Is_Set` | `envswitch.h` | Whether an environment variable is set to a value that starts with `1`, as the `OPENYR_*_CHECK` switches are. |
| `CRC::Memory(data, length, crc)`, `CRC::String(string, crc)` | `crc.h` | CRC-32 (polynomial 0x04C11DB7) of a block or a null-terminated string. Pass the previous result as `crc` to continue. |
| `CRCEngine` | `crc.h` | Streaming CRC. Call it with a value to add it, and with no argument to read the result. |
| `SHAEngine` | `sha.h` | The SHA-1 the game files use. `Hash(data, length)` adds data, and `Result(buffer)` writes the 20-byte digest. |
| `CnCNetSHA1Class`, `CnCNet_SHA1_Hex(text)`, `CnCNet_Hex_Digest(digest)` | `cncnet/cncnetsha1.h` | A second SHA-1 for room keys and file hashes, and the 40-digit lowercase hex form of a digest. Not for anything that needs collision resistance. |
| `Compute_Sim_State_Hash()` | `statehash.h` | Two hashes (`State`, `Targets`) of the state that decides play, which replay checks and autotests compare. Selection and other view state are not in them. |
| `Base64_Encode`, `Base64_Decode` | `base64.h` | Base 64 of a buffer; both take `(source, slen, dest, dlen)`. |

## File and path handling

| Helper | Header | Use |
|---|---|---|
| `Read_Disk_File(path, text)` | `diskfile.h` | Reads a whole disk file as bytes into a `std::string`. Returns false and leaves `text` alone when the file cannot be opened. |
| `Write_Disk_File(path, bytes)` | `diskfile.h` | Writes bytes over a disk file in place. Returns false when it cannot open or write. It does not write to a temporary file first. |
| `CCINIClass::Save_Replacing(path, withdigest)` | `ccini.h` | Saves an INI to a temporary file and moves it over the old one, so a crash while writing keeps the old file. Returns false and keeps the old file when the write fails. Settings files use it. |
| `MapParse::Next_Int(fallback)`, `Begin_Map`, `Begin_Line`, `Report` | `mapparse.h` | Reads the next number of a `strtok` comma list, giving the fallback and an INI-check style report (map, section, key) when the line is short. Use it in place of `atoi(strtok(NULL, ","))`. |
| `Read_Placed_Foot_Fields` | `foot.h` | Reads strength, cell, facing, mission, tag, veterancy and group of a placed unit or aircraft map line. Used by `UnitClass` and `AircraftClass::Read_INI`. |
| `MapParse::Read_Tube(line, side, tube)` | `mapparse.h` | Reads a `[Tubes]` line of a map, or refuses it with a report. |
| `MapParse::Size_Fits`, `Index_Fits`, `Copy_Text` | `mapparse.h` | Range checks for a map's size and list indices, and a copy that always ends the text and says when it was cut. |
| `Sale_Passenger_Cell_Index(passenger, cells)` | `saleplace.h` | The foundation cell the nth passenger of a sold Bio Reactor is set down on: its own number up to the last cell, then the list again (gamemd reads past the list there). -1 when there are no cells. |
| `Read_File_Bytes(file, bytes)` | `data.h` | Reads a whole `FileClass` (a mix member, a search-path file or a `RawFileClass`). Returns false, with `bytes` empty, for a missing, empty or short read. |
| `Terminate_Path(path)` | `gamedirs.h` | Appends the platform separator unless the path is empty or already ends in `\`, `/` or `:`. |
| `Running_Build()`, `Build_Difference_Text(here, there, who)`, `Build_Identity_Encode`, `Build_Identity_Decode` | `version.h`, `buildidentity.h` | What this build tells other network players about itself (id, commit time, name), the sentence that names two builds and says who has to update, and the packet text. Two builds are the same when `Same_Build` says so. |
| `Build_Title(name, nightly, base)` | `buildname.h` | The build's name without its commit, such as `Beta 37` or `Dev build after Beta 37`. |
| `Lan_Judge_Join(room, people_cap, name, host, joiner)` | `lanjoin.h` | A LAN host's answer to a request to join, with the reason. |
| `PeerCheck::Judge(here, there, who)` | `peercheck.h` | Compares two players' build, rules, art and AI identities and mods, and returns the coarsest difference with a message for the player. |
| `PeerCheck::Network_Build(packed, revision, arch)`, `PeerCheck::Describe_Build(build)` | `peercheck.h` | The build number network peers compare (version plus platform), and its text for a player, such as `0.2.0, 64-bit`. Use `Build_Number()` for this build's own. |
| `Mod_Folder_Own_Name(folder)` | `modchoice.h` | The last part of a mod folder's path, with a trailing separator ignored. The mod list and the mod signature name a mod this way, and a submod's `For=` is matched against it. |
| `Mod_Kind_From_Text(text)`, `Mod_Kind_Word(kind)`, `Mod_Kind_Label(kind)` | `modchoice.h` | The kind of a mod (`total`, `submod`, `missions`, else ordinary): read strictly from `Type=`, written back, and the words the page shows. |
| `ModChoiceClass::Plan_Toggle(id)`, `Plan_Yuri()`, `Rule_Note(id)`, `Role(mod)`, `Parent_Of(mod)` | `modchoice.h` | The rules of the Mods page (one main game, add-ons bring their game, order, what a change turns off). Put a new rule there, not in the page. |
| `UI_Pack_Install(path)`, `UI_Pack_Remove(folder, name, text)`, `UI_Packs_Changed()` | `ui/screens/packinstall/uipackinstalldlg.h` | Installs a mission pack from a zip or folder with its window, deletes one after a question, and lists the packs again. |
| `Dropped_File_Take()` | `droppedfile.h` | The file or folder dropped on the game window since the last call. |
| `Mod_Kinds()`, `Apply_Mod_Kinds(data)` | `modinstall.h`, `mods.h` | The kind and parent folder content.ini and the mod list give a mod whose `mod.ini` names none, and how the mods in force take them. |
| `Data_Directory()`, `User_Directory()` | `gamedirs.h` | The directories as applied. Each is empty or ends in a separator. Write nothing to the data directory. |
| `User_File_Write_Name`, `Saved_Game_Name`, `Screenshot_Name`, `Replay_Name`, `Music_Folder` | `gamedirs.h` | Where a file the game writes belongs. Do not build these paths by hand. |
| `Hires_Art_Folder(kind)` | `gamedirs.h` | The user directory's `HiRes/<kind>/` folder, ending in a separator, where converted high-resolution art goes. It is not made. |
| `Audio_Test_Name(file)` | `gamedirs.h` | Path of a recording, audio log or decoded sound in the `AudioTest` folder of the user directory. |
| `Executable_Path(&truncated)` | `gamedirs.h` | Full path of the running executable. A path longer than `MAX_PATH` is cut and `*truncated` is set. |
| `Stays_In_Folder(name)` | `strutil.h` | Whether a file name from a map or mod leads to nothing outside the folder it is looked up in: no drive, server, device, root or `..`. Check it before opening a name another player may have written. |
| `CDFileClass::Is_In_Game_Folders(name)`, `CDFileClass::Keep_In_Game_Folders(on)` | `cdfile.h` | Whether a name that may carry a full path leads into a folder the game keeps or finds its files in, without asking the disk; and the switch that has file objects find nothing anywhere else, which is on while a replay is played. |
| `Extension_Start(name)` | `strutil.h` | Position of the dot that starts the extension, or `npos`. A dot in a directory name does not count. |
| `Base_Name(path)`, `Directory_Prefix(path)` | `strutil.h` | The part of a path after its last `/` or `\`, and the part up to and including it. Each is a view into `path`. |
| `LCW_Uncomp_Checked(source, source_length, dest, dest_length)` | `lcw.h` | LCW decompression that never reads or writes outside the two buffers. Use it on data you did not build. `LCW_Uncomp` does no bounds check. |
| `Decode_PCX_RLE_Line(get, out, length, store, allow_empty_run)` | `pcxrle.h` | Decodes one PCX run-length line from a byte callback. Returns false when the data ends before the line does. |

## Strings and text

| Helper | Header | Use |
|---|---|---|
| `Lower(text)`, `Upper(text)` | `strutil.h` | Copies with each byte passed through `tolower` or `toupper`, so the letters changed follow the C locale. |
| `Address_Text(address)` | `strutil.h` | An IPv4 address in network order as dotted numbers, for a list or the log. |
| `Trim_Chars(text, blanks)` | `strutil.h` | A view of `text` without the characters in `blanks` at either end. It points into `text`. |
| `Sidebar_Opacity_In_Force()`, `Sidebar_Opacity_Forced()` | `hud.h` | The percent of the in-game panels' background that stays solid, a mod's `[Display] SidebarOpacity=` when it forces one, else the player's setting; and whether a mod forces it. Read this, never `Options.SidebarOpacity`, wherever the panel is drawn. |
| `UI_Theme_Tint_Count()`, `UI_Theme_Tint_Info(tint)`, `UI_Theme_Tint_Find(id)`, `UI_Theme_Derive_Tokens(accent)` | `ui/uitheme.h` | The menu tints there are (the game's three and those the mods in force add), one by index or name, and the `--t-` colour variables made from an accent colour. `UIShellHostClass::Menu_Tint_Count` and `Menu_Tint_Info` give the shell the same list. |
| `Force_Choice(text)`, `FORCE_NONE` | `uicontrol.h` | The value of a mod's force key such as `SupportPowersTab`: 1 for yes, 0 for no, and `FORCE_NONE` for any other value, such as `auto`, which leaves the choice to the player. |
| `Sentence_Case(text)` | `strutil.h` | A copy with the capital of every word but the first made small, for a label made from a name: "Sky Blue" becomes "Sky blue". |
| `Trimmed(text, blanks)`, `TRIM_SPACE_TAB`, `TRIM_SPACE_TAB_EOL`, `TRIM_ISSPACE` | `strutil.h` | The same trim as an owned string, and the three blank sets callers pass: space and tab, those plus CR and LF, and the six bytes `isspace` accepts in the C locale. Pick the set the file format needs. |
| `Trim_End_Chars(text, blanks)` | `strutil.h` | A view of `text` without the characters in `blanks` at its end only. |
| `Equals_No_Case(left, right)` | `strutil.h` | Whether two texts are equal when only ASCII letters ignore case. High-bit bytes never fold. |
| `Ends_With_No_Case(text, suffix)` | `strutil.h` | Whether `text` ends with `suffix`, folding case as `Equals_No_Case` does. |
| `Split_List(text, separator, blanks, skip_empty)` | `strutil.h` | Splits a list into trimmed strings. An empty `blanks` keeps entries as written. `skip_empty` drops the entries that are empty after trimming. |
| `Starts_With_No_Case(text, prefix)` | `strutil.h` | Whether `text` starts with `prefix`, ignoring ASCII case. For an exact match use `std::string::starts_with`. |
| `NameEntry`, `Enum_From_Name(table, text, fallback)`, `Enum_Name(table, value, fallback)` | `nametable.h` | Name table for an enum saved as text. The lookup ignores case with `stricmp`, takes the first match and gives `fallback` when none matches. Include `always.h` first. |
| `Split_Parts(text, separator)` | `strutil.h` | Splits into strings and keeps empty parts, so `"a,,b"` gives three. |
| `Split_Views(text, separator)` | `strutil.h` | The same split, but returns views into `text`, so `text` must outlive them. |
| `Split_Host_Port(text)` | `strutil.h` | Splits `host:port` at the last colon into two views of `text` and checks neither side. Returns nothing without a colon. Each caller keeps its own host and port rules. |
| `Fill_Numbers(format, {numbers})` | `strutil.h` | Puts whole numbers into a string-table text at its `%d` places. Use it in place of `sprintf` when a mod can write the format, since any other `%` stays as text. |
| `Parse_Decimal_Int(text)` | `strutil.h` | Reads the whole text as a decimal int. Returns nothing for anything but an optional minus sign and digits that fit. Blanks and a plus sign fail. |
| `CnCNet_Equals_No_Case`, `CnCNet_Less_No_Case` | `cncnet/cncnettext.h` | Case folding with `tolower`; only the C locale's letters fold. |
| `CnCNet_Nick_From_Name(name, max_length)` | `cncnet/cncnettext.h` | The chat network's form of a player name; `Player` when no character is left. |
| `CnCNet_Is_Control_Byte(ch)`, `CnCNet_Is_Join_Unsafe(ch)` | `cncnet/cncnettext.h` | Tests for 0x00 to 0x1F and 0x7F, and for those plus space and comma. |
| `Hex_Text(value, digits, upper_case)` | `hexformat.h` | Hex text of a number, zero-padded to at least `digits` digits. A wider value is written in full. |
| `Hex_Digit_Value(ch)` | `hexdigit.h` | Value 0 to 15 of a hex digit in either case, or -1. |
| `ahtoi(str)` | `ahtoi.h` | Hex string to int, built on `Hex_Digit_Value`; stops at the first character that is not a hex digit. |
| `stricmp`, `strcmpi` | `always.h` | Case-insensitive C string compare. Off Windows both map to `strcasecmp`. |
| `Fetch_String(label)` | `csf.h` | String-table text for a label. A missing label gives `MISSING:'<label>'` and a log line. `Fetch_String(int)` in `data.h` is the old numeric form. |
| `Fetch_String_UTF8(label)`, `Wide_To_UTF8(wide)` | `csf.h` | The same text, or any table string, as UTF-8. |
| `UTF8::Decode`, `Encode`, `Is_Valid`, `Copy`, `Boundary_Before`, `From_Windows_1252`, `To_Windows_1252` | `utf8.h` | UTF-8 and code page conversion. `Copy` and `Boundary_Before` never cut a sequence in half. |
| `strtrim(buffer)` | `trim.h` | Trims white space from both ends of a C string in place. |
| `Message_Line_Break(line, prefix, width, char_width)` | `msgwrap.h` | Where a message line wider than the width breaks: its last space that fits, else before the first character that does not. The first `prefix` bytes, the sender's name, are never broken inside, and no character is cut in half. |

## Byte and endian writers

| Helper | Header | Use |
|---|---|---|
| `Put_U16_LE(out, value)`, `Put_U32_LE(out, value)`, `Put_Text_LE(out, text)`, `Read_U32_LE(bytes)` | `littleendian.h` | Append a value least significant byte first, or a text behind its length, to any `push_back` container (`std::vector<std::uint8_t>`, `std::string`); and read a value back. |
| `ByteReaderClass` | `bytereader.h` | Reads numbers, ranges and texts back from bytes that may come from anybody. Nothing is read past the end or over a limit. |
| `Rgb565_Widen(pixel, r, g, b)` | `rgb565.h` | Widens a 16-bit RGB565 pixel to 8 bits per channel, with the top level giving 255. |
| `Rgb565_Widen_Replicated(pixel, r, g, b)` | `rgb565.h` | Widens a 565 pixel by repeating each channel's top bits below it, as the GPU widens the frame texture. `Video_Frame_Replicates_Bits()` in `video.h` says whether the presenter shows the frame that way now or as `Rgb565_Widen` widens it (over a map layer); use the two for a picture that must match the frame pixel for pixel. |
| `Widen_Six_Bit_Palette(palette)` | `palette.h` | Widens 256 six-bit guns (0 to 63) to a `PaletteClass`. |
| `Add_To_Palette(palette, red, green, blue)` | `scheme.h` | Adds an amount to every entry of a palette, each gun held at 255. |
| `Tinted_Drawer(drawer, red, green, blue)` | `custompalette.h` | A cached copy of a plain drawer with colours added to its palette; the drawer's palette is recorded with `Remember_Drawer_Palette`. |
| `Cameo_Palette_Drawer(filename)` | `custompalette.h` | The drawer for a sidebar cameo's palette file (Ares `CameoPalette`, `SidebarPalette`), or `CameoDrawer` for an empty name or a missing file. |
| `Line_Pixel_Count(x0, y0, x1, y1)`, `Line_Pixel(..., index, x, y)`, `Line_Strip(..., strip)` | `linestrip.h` | The pixels `XSurface::Draw_Line` plots for a sloped line, by place in plot order, and the parallelogram whose rasterised pixels are a run of them. Use them before walking a line's pixels again outside the line drawer. |
| `Gpu_Blit_Order(blits, width, height)` | `gpuorder.h` | The order to draw rectangles in so that those of one state follow each other and none moves across one it touches. Use it before adding another way to group the draws of a GPU pass. |
| `Bytes_Equal(a, b, count)`, `Bytes_Are_Zero(values, count)`, `Bytes_Are_All(values, count, value)` | `tilediff.h` | Compare a run of bytes with another, with zero or with one value 64 and 16 bytes at a time. Use them for picture and plane rows, where the inlined `std::memcmp` of the 32-bit build compares 4 bytes at a time. |
| `GpuDrawObjectScope(object, part)`, `DrawKey_Check_Is_On()`, `DrawKey_Set_Check(enabled)` | `gpudraw.h`, `drawkey.h` | Marks what the map pass records in a scope as one draw of an object, for the draw key check, which compares it with the object's draw in the pass before ([GPU_MAP.md](GPU_MAP.md#draw-keys)). Wrap any new place that draws an object of the object layers. |
| `Shape_Memory_Register(begin, size)`, `Shape_Memory_Retire(begin)`, `Shape_Memory_Serial(address)`, `Shape_Memory_Generation()` | `shapememory.h` | The registry of memory that holds shape files and is not written until it is retired: cached archives and their resident members. The GPU map pass keeps the frames of such memory without comparing them ([GPU_MAP.md](GPU_MAP.md#kept-copies)). Register memory only where the same owner retires it before freeing or writing it. |
| `Kept_Tables_Changed()`, `Kept_Table_Generation()`, `Kept_Copy_Needs_Compare(compared)` | `keptcopy.h` | The change count of the tables the GPU map pass keeps copies of (translators, lighting remaps, spot light shapes). Call `Kept_Tables_Changed()` where such a table is written in place or freed; a copy is compared with its table only when the count has moved ([GPU_MAP.md](GPU_MAP.md#kept-copies)). |
| `GpuDraw_Note_Unkept()` | `gpudraw.h` | Call from an object's draw when it does something the map pass's list does not hold, such as queueing a picture for later in the frame, so the draw is made again in every pass ([GPU_MAP.md](GPU_MAP.md#draw-keys)). |
| `Describe_Depth_Blend(desc, kind, translator, remap, mask)` | `blitter.h` | Fills the `BlitDesc` of a 16-bit blitter that blends with a depth test, for its `Describe`; false for any other pixel size. |
| `Tile_Row_Eighths(x, width, total)`, `TILE_ROW_ALL` | `tilediff.h` | The mask of the eighths of a picture row that a run of pixels touches, as the `rows` of `TileDiffClass::Compare`, `Video_Note_Visible_Rows` and `Backend_Note_Changed_Rows` take it. A copy that names what it wrote lets the presenter compare only that part of each row. |

## Time and clocks

| Helper | Header | Use |
|---|---|---|
| `Monotonic_Milliseconds()` | `monotonic.h` | Steady clock in milliseconds. Only differences mean anything. Not sync-safe. |
| `Monotonic_Elapsed_Milliseconds(begin)` | `monotonic.h` | Milliseconds since a `steady_clock` reading. |
| `Frame_Sample_Due(frame, last_frame, interval)` | `framesample.h` | Whether a reading taken every `interval` frames is due. A frame before the last reading (new game, loaded save) counts as due. |
| `Monotonic_Nanoseconds()` | `monotonic.h` | The steady clock in nanoseconds, for waits finer than a millisecond. |
| `RadarClockClass()()`, `RadarClockClass().Milliseconds()` | `radar.h` | The clock for animations that should not depend on how fast frames play: the system clock (60 ticks a second), or in an autotest run four ticks per game frame. Used by the radar animation and, in milliseconds, the HUD status cues. |
| `Fine_Wait_Until(deadline)` | `framewait.h` | Waits until `Monotonic_Nanoseconds()` reaches `deadline`: a coarse sleep, then a short spin. |
| `FrameLag` (`Tick(now)`, `Take(step)`, `Drop_If_Over`, `Reset`) | `framelag.h` | Time owed to a fixed-step loop from 32-bit millisecond readings such as `timeGetTime()`; correct across the clock's wrap. |
| `Wait_Once(gave_up, wait)` | `waitonce.h` | Runs a timed wait unless an earlier one timed out, so a stuck thing costs one timeout in total. |
| `NetTiming::FrameDeadline`, `FramePeriod` | `nettiming.h` | Frame end times that add an exact period each frame, so a rate that does not divide a second does not drift. A frame more than 2 ms late restarts the schedule, so a slow frame is never made up. |
| `Game_Frame_Milliseconds()` | `mainloop.h` | How long a game frame lasts at the game speed, to show a number of frames as a time. Fast-forward does not change it. |
| `Local_Time(stamp, parts)`, `Utc_Time(stamp, parts)` | `wallclock.h` | Portable calendar fields of a `time_t`. Returns false when the conversion fails; read `parts` only after true. |
| `Frame` | `ftimer.h` | The game frame counter. Sync-safe, and the same on every machine. |
| `FrameCountdown` | `ftimer.h` | `Begin(frames)` and `Is_Expired()` on the game frame. Use it for a timer that only needs a start and a length. |
| `CDTimerClass<FrameTimerClass>` | `timer.h` | Countdown that runs on game frames, for simulation. |
| `CDTimerClass<SystemTimerClass>` | `timer.h` | Countdown that runs on the Windows clock. For UI only; it differs between machines. |

## Random numbers

Simulation code must draw from the scenario generator (`Scen->RandomNumber`,
a `Random2Class`), and every machine must make the same draws in the same
order. A draw that only one machine makes, such as a visual effect, uses the
non-critical generator or it desyncs the game.

| Helper | Header | Use |
|---|---|---|
| `Random_Pick(a, b)` | `ccrand.h` | Integer from `a` to `b` inclusive. Sync generator. |
| `Percent_Chance(percent)` | `ccrand.h` | True `percent` times in 100. Sync generator. |
| `Probability_Of(p)` | `ccrand.h` | True with fractional probability `p`, quantised to 1/10000. Sync generator. |
| `Random_Double(a, b)` | `ccrand.h` | Real number between two doubles. Sync generator. The `int, int` overload is a different function (it weighs a percentage), so spell both arguments as doubles. |
| `Sim_Random_Pick(a, b)`, `Sim_Percent_Chance(percent)` | `ccrand.h` | The same draws from `NonCriticalRandomNumber`. Not sync-safe by design: use them only for results that cannot change the game. |
| `Random_Dir(min, max)` | `inline.h` | A random full-circle `DirType` from the sync generator. `min` and `max` are ignored. |
| `Coord_Scatter(coord, distance, lock)` | `coord.h` | A random coordinate around an anchor, from the sync generator. |
| `TypeList<T>::Pick(index)`, `Random_Pick(rand)` | `typelist.h` | An element by index (wrapped) or at random. An empty list gives `T()`. |

## Maths and geometry

Positions are integer leptons, 256 to a cell (`CELL_LEPTON`). There is no
fixed-point class.

| Helper | Header | Use |
|---|---|---|
| `TPoint2D<T>`, `TPoint3D<T>` `Length()`, `Distance_To()`, `Normalize()`, `Dot_Product()` | `point.h` | Vector maths with double-precision square roots. Fine for UI and approximate work. |
| `Gamemd_Length()`, `Gamemd_Distance_To()`, `Gamemd_Distance(a, b)` | `point.h` | Lengths as gamemd computes them. Simulation code that must match gamemd uses these in place of `Length`. |
| `Gamemd_Sqrt`, `Gamemd_Sine`, `Gamemd_Cosine`, `Gamemd_Acos`, `Gamemd_Atan2`, `Gamemd_Length_2D`, `Gamemd_Length_3D`, `Gamemd_Magnitude_2D`, `Gamemd_Magnitude_3D` | `gmmath.h` | gamemd's table-based results bit for bit, identical on every machine. |
| `Sim_Math_Init()` | `simmath.h` | Turns off the C runtime's FMA3 maths paths so sin, cos, atan and the rest give the same bits on every x64 CPU. Start-up and any test of simulation maths call it first. |
| `Sim_Sin`, `Sim_Cos`, `Sim_Tan`, `Sim_Asin`, `Sim_Acos`, `Sim_Atan`, `Sim_Atan2`, `Sim_Sqrt`, `Sim_Pow`, `Sim_Exp`, `Sim_Log`, `Sim_Log10`, `Sim_Hypot`, `Sim_Sinf` and the other f forms | `simmath.h` | The only way simulation code calls the C runtime's maths. They return what the `std::` function returns. The `simmathlint` test fails when a file under `code/` calls the runtime directly; draw-only files are listed in `cmake/CheckSimMath.cmake`. |
| `Find_Type<TypeClass>(list, name)` | `typelookup.h` | A type from its list by the name the engine hard-codes, such as `Find_Type<AnimTypeClass>(AnimTypes, "FIRE3")`. Returns null and logs the name once when the rules define no such type, so callers never index with -1. `Spawn_Named_Anim` in `anim.h` makes an animation from a name the same way. |
| `Gamemd_Lepton_To_Pixel`, `Gamemd_Reveal_Shift_Cells` | `gmmath.h` | gamemd's height-to-pixel lift and the sight shift it implies. |
| `Truncate_To_Single(value)` | `always.h` | Rounds a double toward zero to single precision, as gamemd's float stores do. |
| `Parse_Nearest_Double`, `Parse_Nearest_Single`, `Snprintf_Nearest` | `numparse.h` | Number text read and written under round-to-nearest, whatever the FPU mode. |
| `Distance(cell1, cell2)`, `Distance(coord1, coord2)` | `inline.h` | Distance in cells or leptons. Uses `Length`, so it is not gamemd-exact. |
| `Coord::Distance_Squared(other)` | `coord.h` | The exact squared lepton distance as a `long long`, for range tests that must not round or overflow. |
| `Cell_To_Lepton`, `Lepton_To_Cell` | `inline.h` | Cell counts and leptons. |
| `Coord_Snap`, `Coord_Fraction`, `Coord_Whole`, `Coord_Mid` | `inline.h` | Cell centre, the offset inside the cell, the cell's corner, and the midpoint of two coordinates. |
| `Move_Coord(start, dir, distance)`, `Move_Cell(start, dir, distance)` | `inline.h` | Moves a point along a direction. `Move_Coord` uses the gamemd sine and cosine. |
| `Lerp(a, b, t)` | `wave.h` | Interpolates two `Coord` or two `Point2D`. `RGBClass::Lerp` does the same for colours. |
| `Union(r1, r2)`, `Intersect(r1, r2)`, `Bias_To(point, rect)` | `rect.h` | Rectangle merge and clip. `Intersect` returns an invalid rectangle when they do not overlap; test it with `Is_Valid()`. |
| `For_Each_Rect_Outside(area, inner, each)` | `rect.h` | Calls `each` for up to four rectangles that cover the part of `area` outside `inner`, or for `area` when `inner` is invalid. |
| `Clip_Line_To_Rect(p1, p2, rect)`, `Blit_Clip(...)` | `xsurface.h` | Clips a line or a blit to a rectangle. |
| `Binary_Search(array, n, target)` | `bsearch.h` | Pointer to the element equal to `target` in a sorted array, or `NULL`. |
| `ARRAY_SIZE(x)` | `always.h` | Element count of an array, as an `int`. |
| `TrajMath::...` | `trajmath.h` | The arithmetic of thrown and steered projectiles on plain numbers: cells around a way, the lead on a moving target, turning around an axis, slopes, and `To_Int`, which gives every processor the same integer. |

### Directions and facings

| Helper | Header | Use |
|---|---|---|
| `DirType` | `face.h` | A 16-bit direction. `As_Facing()`, `As_Dir8/32/256()`, `As_Radian()` and `Round_To_8/16/32/64/256()` convert it. |
| `Direction(from, to)` | `inline.h` | The `DirType` from one `Coord`, `Cell` or `Point2D` to another. |
| `Dir_Facing(dir)`, `Facing_Dir(facing)` | `inline.h` | Between `DirType` or `Dir256` and the eight `FacingType` values; precision is lost going to a facing. |
| `Facing_Add(a, b)`, `Facing_Sub(a, b)` | `facing.h` | Wrap-around arithmetic on the eight facings. |
| `Shape_Facing_Index(dir, count)`, `Eight_Facing_Entry(dir, count)` | `face.h` | Frame index for a shape with 8, 16, 32 or 64 facings, and the entry of an 8-way list. Index 0 is northwest for the first and north for the second. |
| `Facing_Between_Points(p1, p2)` | `wave.h` | The nearest facing from one screen point to another, in screen space. |

## Cells and the map

| Helper | Header | Use |
|---|---|---|
| `Adjacent_Cell(cell_or_coord, facing)` | `inline.h` | The neighbouring cell or coordinate. Takes `FacingType` or `Dir256`. |
| `Cell_Spread_Count(radius)`, `Cell_Spread_Offset(index)` | `combat.h` | The cells within a radius, nearest first, in gamemd's order. Walk them for area effects. |
| `cellptr->Can_Step_Into(from, cell_height, onto_bridge)` | `cell.h` | Whether the levels, ramps and bridges of two neighbouring cells allow a step between them, without a look at what stands there. |
| `cellptr->Occupiers(bridge)` | `cell.h` | A list of the objects in a cell. Use it instead of the `Next` chain when the loop may move them. |
| `Map[cell]`, `Map.Is_Valid(cell)`, `Map.In_Radar(cell)` | `map.h` | Cell lookup, bounds test and the radar-area test. |
| `Map.For_Each_Sight_Cell(coord, range, incremental, byheight, fn)` | `sightcells.h` | Each cell a look from the coordinate uncovers, by the rules of `Sight` and `RevealByHeight`. |
| `Close_Unwatched_Gap_Cells()`, `Lift_Gaps_For(house)`, `Restore_Gaps_For(house)`, `Is_Under_Friendly_Gap(coord)` | `gapshroud.h` | The gap generators' shroud: the pass that covers cells nobody watches, taking a house out of the gaps for a whole-map reveal and putting it back, and the radar's dimmed ground. |
| `Refresh_Cell_Occupancy()`, `Cell_May_Be_Occupied(cell)`, `Cell_Slot_May_Be_Occupied(slot)`, `Invalidate_Cell_Occupancy()` | `map.h` | Bit filter for area scans: a clear bit means the cell exists and has no occupier, so the scan need not read it. Refresh before a scan; invalidate after filling or removing a `Map.Array` slot or copying a cell. |
| `Next_Cell_May_Be_Occupied(by_column, line, first, last)`, `Map.Radar_Span(line, first, last)` | `map.h` | The next place along a row or column whose cell the filter does not know to be empty, a word of the filter at a time, and the part of a row or column inside the radar area. |
| `Note_Cell_Mapping(cell)`, `Invalidate_Shroud_Filter()` | `map.h` | Keep the shroud filter that `Map.Is_Shrouded` answers the local player from. Call the first after changing one cell's `IsMapped`, the second after changing many. `Invalidate_Cell_Occupancy` invalidates this filter too. |
| `CellSpread::Is_Beyond_Table(x, y, radius)`, `CellSpread::Sort_Nearest_First(offsets)`, `CellSpread::Is_Table_Cell(x, y)` | `cellspread.h` | Whether `Cells_Beyond_Table` lists an offset for a radius, and the order of that list for offsets taken row by row, so a blast with a very large spread can visit a few of those cells in the order of all of them. |
| `JumpjetLocomotionClass::All_Jumpjets()` | `jumpjet.h` | Every jumpjet locomotor that exists, in no order. Ask these in place of every object when only objects that move by a jumpjet matter. |
| `Cell::As_Coord(z)`, `Coord::As_Cell()` | `coord.h` | Between a cell and its centre coordinate. |
| `Map_Cell_Index(cell)`, `Map_Cell_Count()` | `astar.h` | Flat index of a cell and the cell total. |
| `Follow_Path(cell, count, path)` | `astar.h` | The cell reached by following a move list. Tunnel moves are followed to their far mouth. |
| `Planned_Place_Coord(place, coord)` | `planning.h` | The map position of a planned order's place, on the ground or bridge deck for a cell, where the planning overlay draws its node. False when the place names nothing. |
| `UnitClass::Unload_Speed()` | `unit.h` | The speed type that decides which cells passengers unload onto: foot, or the first passenger's own for an AmphibiousUnload transport. |
| `UnitClass::Nearby_Landing_Cell()` | `unit.h` | A land cell a flying vehicle can come down on among the eight around it; `CELL_NONE` when none fits. |
| `Scen->Get_Waypoint_Cell(n)`, `Scen->Is_Valid_Waypoint(n)`, `Scen->Placed_Waypoints()` | `scenario.h` | A map waypoint's cell (`CELL_NONE` when not placed, for any number, including those past 701 that Phobos maps place), and the placed numbers in ascending order. Walk `Placed_Waypoints()`, not `0` to `WAYPT_COUNT`. |
| `Waypoint_To_Name(n)`, `Waypoint_From_Name(text)` | `waypoint.h` | Between a waypoint number and its letter label (`A`, `AA`, `AAA` for 702). |
| `Spawn_House_Waypoint(name)`, `Spawn_House_Waypoint(house, house_type_count)` | `spawnhouse.h` | Start waypoint 0 to 7 of a `Spawn1`..`Spawn8` house, or -1. A number 50 to 57 is a house type, not a position, when that many types exist. |
| `Screen_To_View_Point`, `View_To_Screen_Point`, `Screen_To_View_Offset`, `View_To_Screen_Offset` | `viewzoom.h` | Between screen pixels and the zoomed tactical view. Do not scale by hand. |
| `AdvancedAIRules::Cells_Between(from, to)` | `advancedai/airules.h` | Distance in cells without a square root, never above the true one by more than a twelfth. Also takes four plain numbers, for code tested without the game. |
| `RouteMapClass` | `advancedai/routemap.h` | The map in blocks of 8 by 8 cells: what ground units can reach, and the way of a group around known enemy fire. |
| `Is_Gap_Hiding(cell, house)` | `gapshroud.h` | Whether an enemy's working gap generator keeps the cell from a house that has no object looking at it. |

## Iteration over game objects

| Helper | Header | Use |
|---|---|---|
| `Technos`, `Objects` | `globals.h` | The global lists of every techno and every object. The count can change while you loop, so re-read it each pass. |
| `Beacons.For_Each_Visible(fn)` | `beacon.h` | Calls `fn(house, beacon)` for each beacon the local player can see, in house and slot order. |
| `ScenarioClass::For_Each_Variable(is_global, fn)` | `scenario.h` | Calls `fn` for each local or global variable of the mission. |
| `CargoClass::For_Each_Attached(body)` | `cargo.h` | Calls `body(object)` for each passenger. The next link is read after `body` returns, so it may change that object. |
| `RadarTrackingClass::For_Each_Pixel(visit)` | `radar.h` | Visits each occupied radar pixel once, with the object drawn on it. |
| `Detach_This_From_All(target, all)` | `tracker.h` | Removes every reference to `target` before it dies. Pass `all` false for a cloaking object that stays in the game. |
| `ObjectTeardown::Is_Active()` | `tracker.h` | True while `Delete_All_Objects` runs. Skip work that walks cell occupier chains or reassigns missions when it is true. |
| `Prefetch_Object_Start(object)`, `Prefetch_Lines(memory, from, size)` | `prefetch.h` | Ask the processor to load an object, or some memory, ahead of its use. A walk that asks little of each object calls the first `WALK_LOADS_AHEAD` objects ahead. |
| `DynamicVectorClass<T>` | `vector.h` | The growable array. `Add`, `Delete(object)`, `Delete_Index`, `Count()`, `ID(object)`, which returns -1 when absent. |
| `TypeList<T>::Is_In_List(object)` | `typelist.h` | Membership test on a `DynamicVectorClass`. |
| `TFind_Or_Make(name, vector)` | `findmake.h` | The type with that INI name, or a new one. `none` and `<none>` give `NULL`. |

## Scope guards

Each of these is not copyable. Declare it as a local and let the scope end.

| Helper | Header | Use |
|---|---|---|
| `Ellipse_Quarter(radx, rady)` | `ellipse.h` | The pixels of a quarter of an ellipse's outline, in order, as `XSurface::Draw_Ellipse` draws them. |
| `SurfaceLock` | `surface.h` | Locks a surface until the end of scope. `As<T>()` is the pixel pointer, `Is_Valid()` is false when the lock failed, and a failed lock is not unlocked. |
| `ScenarioInitScope` | `globals.h` | Raises `ScenarioInit` until the scope ends, on every path out. |
| `PerfScope(phase)` | `perfstat.h` | Times a phase. Costs one flag test while recording is off (neither `PerfLog` nor the performance overlay is on), and a phase already running in an outer scope adds nothing. |
| `FileProbeScope` | `rawfile.h` | While alive, `RawFileClass::Is_Available` on this thread answers a name its folder lacks from one listing of the folder instead of opening the file. A write or delete through `RawFileClass` drops the listings. For a step that probes thousands of art names. |
| `RoomOwnComputersClass` | `roomcomputers.h` | Notes the host's computer players before a co-op map seats its own, and gives them back. |
| `HangWatchDialogScope`, `HangWatchLoadScope`, `HangWatchCounterScope<Counter>` | `hangwatch.h` | Hold the hang watchdog back during a native dialog or a scenario load. |
| `EmissiveDrawScope(strength)` | `emissive.h` | Sets the emissive draw strength and restores the previous one. |
| `PlanningRecordScope(recording)` | `planning.h` | While alive with `recording` true, the player's orders become planned orders. |
| `SaveStreamClass::BoundScope(stream, end)` | `savestream.h` | Limits a load to one record, so a member that reads too much is refused. Nested scopes restore the outer limit. |
| `SelectionVoiceScope(speaks)` | `techno.h` | Selects several objects so that only the first one speaks. Select through its `Select(object)`. |
| `WinsockGuard` | `cncnet/cncnetnative.h` | Holds a Winsock reference; `Started()` is false when startup failed. Always true off Windows. |
| `BenchScopeClass(which)` | `bench.h` | Debug builds only; ends a benchmark on every return path. |

## Logging and diagnostics

| Helper | Header | Use |
|---|---|---|
| `Running_On_Wine()`, `Wine_Description()` | `winehost.h` | Whether the game runs on Wine or Proton, and the text for a log, such as `Wine 9.0 on Linux`. Prefer code that works on both; ask only when none does. |
| `Wine_Renderer_Order(wanted)` | `rendererorder.h` | The graphics APIs to try there, in order. Direct3D 12 and Vulkan are in it only when the player asks for them. |
| `DebugString(format, ...)` | `dbgprint.h` | printf-style line in the debug log, the debugger and the console. A message that starts a line is time-stamped. |
| `DebugStringNoPrefix(format, ...)` | `dbgprint.h` | The same without the stamp, for continuing a line. |
| `Debug_Log_Block(text, wait_ms, flush)` | `dbgprint.h` | Writes whole lines under one lock and flushes unless `flush` is false. Windows only; returns false when the lock stays busy. |
| `Debug_Log_Settle(wait_ms)` | `dbgprint.h` | Writes the lines the log's own thread has not written yet. Call it before reading the log file and before `TerminateProcess` or `_exit`. Windows only. |
| `Last_Error_Text(error)` | `dbgprint.h` | Text of a Windows error code, in a per-thread buffer that the next call overwrites. |
| `AUTOTEST_LOG(...)` | `autotest.h` | `DebugString` with an `AUTOTEST ` prefix, only in an unattended run. Its arguments are not evaluated otherwise, so they may follow pointers that exist only in a test. |
| `AutoTest_Write_Line(format, ...)` | `autotest.h` | Writes an `AUTOTEST ` line that a `waitlog` step can wait for. `AUTOTEST_LOG` uses it; call it directly for a line with a switch of its own, such as `loss`. |
| `AutoTest_Active()` | `autotest.h` | True in an `-AUTOTEST` run. |
| `Startup_Mark(format, ...)`, `StartupSpanClass` | `startuptrace.h` | One `STARTUP` log line with the time since the process started, the bytes read and the files opened, until the title menu stands or a game starts; the span writes its line, with its time and bytes, when it goes out of scope. Costs one flag test afterwards. |
| `Perf_Count(counter, amount)` | `perfstat.h` | Adds to a performance counter while recording is on. |
| `Slow_Draw_Note(event, detail)`, `Slow_Draw_Note_Upload(bytes)` | `slowdraw.h` | Notes an event that can make one draw far slower than the others (a software fallback, a redraw of the whole tile layer, a large upload, a full atlas, a new texture) for the slow sample log, which the `slowdraws` and `drawstats` autotest steps turn on. Costs one flag test while the log is off. |
| `PerfRing<T>`, `Perf_Summarise`, `Perf_Average_Worst`, `Perf_Newest_Since` | `perfring.h` | A fixed-size ring of the newest values, and the average, nearest-rank 99th percentile and worst of its newest part. |
| `Log_Unresolved_House(section, key, name)` | `house.h` | One load-warning line for a scenario house name that resolves to no live house, with the section and key that name it. |
| `ThreadLiftClass` | `threadlift.h` | Raises the process's threads of low priority to normal and puts them back, without using the process heap. |
| `Hang_Watchdog_Beat()` | `hangwatch.h` | Call from a message pump; only beats from the main thread count. |
| `Pe_Debug_Id(image, text, size)`, `Pe_Debug_Key(image, text, size)` | `stallcapture.h` | The GUID and age of a loaded image's pdb, as report text or as a symbol store folder name. |
| `Dump_Game_State(path)`, `Compare_Game_State(path, report)` | `saveload.h` | Writes the state a save holds to a file, and reports where the running game differs from such a file. |
| `Frame_Pipe_Open(name, waitms)`, `Frame_Pipe_Write(data, size)`, `Frame_Pipe_Close()` | `framepipe.h` | Hands pictures to another program over a named pipe, such as an encoder. A window capture with the path `FRAME_PIPE_CAPTURE` goes there. |

## INI reading

Methods on `INIClass` (`ini.h`) and `CCINIClass` (`ccini.h`). Every getter takes
a default and returns it when the section or entry is missing.

| Helper | Use |
|---|---|
| `Get_Bool` | True for a first letter `Y`, `T` or `1`, false for `N`, `F` or `0`, the default for anything else. |
| `Get_Int`, `Get_Hex`, `Get_Double` | Integer, hex (`%x`) and double. |
| `Get_Float` | Reads at single precision as gamemd does, and a trailing `%` divides by 100. Apply `Truncate_To_Single` where gamemd stores a float. |
| `Read_Rules_Single(ini, section, entry, defvalue)` | In `rules.h`. A rules number the original keeps in single precision: cut off as in Yuri's Revenge, or the nearest single when the rules are for Ares. |
| `Get_String(section, entry, default)` | Returns a `std::string`; the buffer overloads and the `TStringID<SIZE>` overloads in `ccini.h` also exist. |
| `Read_Numbers` | Reads a fixed count of ints or floats and reports `Absent`, `Malformed` or `Parsed`. |
| `Get_Lepton`, `Get_Angle`, `Get_Cell`, `Get_RGBClass`, `Get_IntList`, `Get_Vector`, `Get_Offset` | Typed reads. `Get_Lepton` converts cells to leptons and `Get_Angle` converts degrees to 0 to 255. |
| `Is_Present(section, entry)`, `Section_Present` | Test for a key or section without reading it. |
| `Entry_Names_With_Prefix(section, prefix)` | The names of the section's keys that start with the prefix, with the prefix taken off, in file order and matched with case as lookups are. Lets a reader of a family of keys, such as `Versus.<armor>`, ask only for the members a section names. |
| `Locomotor_By_Name(ini, section, fallback)` | `phobosgeneral.h`. The locomotor that `Locomotor` names with a word such as `Drive` (Phobos), or the fallback for other text. |
| `Overlay_Index_From_Word(value, type_count)` | `overlaylayer.h`. The overlay of a two-byte map cell, or -1 for none and for a number past the list. |
| `TGet_TypeList(ini, section, entry, default, size)` | `findmake.h`. Reads a list of type names into a `TypeList`. |
| `UI_User_Ini_Load(ini, name)`, `UI_User_Ini_Save(ini, name)`, `UI_User_Ini_Tell_Unsaved(name)` | `ui/uiuserini.h` | Read and write a small INI file of the player's own in the user folder; the save replaces the file in one piece. A file that is no INI file is kept as `<name>.damaged`. `UI_User_Ini_Tell_Unsaved` tells the player that a save failed. The settings, the map favourites and the lobby presets use them. |
| `UI_Settings_Save()` | `ui/uisettings.h` | Writes the settings file and tells the player when that failed, for a menu that closes. `Options.Save_Settings()` returns whether it was written. |
| `UIUserFileClass`, `UI_User_File_Read(path, file)`, `UI_User_File_Write(path, file)`, `UI_User_File_Set_Aside(path)`, `UI_User_File_Keep_Unreadable(path)`, `UI_User_File_Load_Record(path, record, aside)`, `UI_User_File_Parse_Count(text, value)` | `ui/uiuserfile.h` | A strict INI reader and writer over plain paths, for the records a player keeps (mission progress, statistics). A file that does not parse is DAMAGED; `UI_User_File_Load_Record` moves it to `<name>.damaged` (then `.damaged2`, and so on) so the next write cannot replace it. Needs no game data, so tests use it with a scratch folder. |
| `UIMissionProgressClass`, `UI_Mission_Won(map, level)`, `UI_Mission_Won_Level(map)` | `ui/uimissionprogress.h` | The won campaign missions and the hardest difficulty each was won on, kept in `MissionProgress.ini`. A win keeps the harder of the old and new level. |
| `UIStatsClass`, `UI_Stats()`, `UI_Stats_Counts(context, result, seconds)`, `UI_Stats_Refusal(...)`, `UI_Stats_Match_Ended(result)` | `ui/uistats.h` | The match statistics of this PC (`Statistics.ini`, one scope per mod set) and the one rule for which matches count: not a spectator, replay, test run, menu battle or desynced match, and a match left counts from two minutes. `UI_Stats_Match_Ended` is the single place a finished match enters. |
| `Round_Score_Of(house)` | `mpscore.h` | The score the multiplayer score screen gives one house, before the screen orders the players. |
| `UIMapFavoritesClass`, `UI_Map_Favorites()`, `UI_Map_Played(file)` | `ui/uimapfavs.h` | The starred maps and the last ten maps played, by file name; `UI_Map_Played` notes a game for the recent list. |
| `UI_Mission_Is_Won(map)`, `UI_Mission_Won(map)` | `ui/uimissionprogress.h` | Whether the player has won the campaign mission that starts with a map, and the record of a win. |
| `Map_Is_Shipped(file)` | `netshare.h` | Whether everyone with the same game and mods has a multiplayer map: true for a map in the game's archives or an active mod's folder, false for the player's own map and the random map. It looks on the disk, so keep the answer. |
| `Scenario_Start_Spots_Named(file)` | `netshare.h` | Where each numbered start of a multiplayer map lies on its preview, for the start pins; read once per file name. |
| `LobbyIniClass` | `lobbymodes.h`. INI text in file order that keeps empty values, which `INIClass` drops; names match without regard to case. For files written for the CnCNet client. |
| `SideClass::Read_Presentation_INI(ini)` | `side.h`. The interface keys of a side's section (archives, colors, voice, pictures, themes). It makes no object type, so it can read the local player's side while a match loads; `Read_INI` there draws object IDs on one machine alone and desyncs the match. |

## Colour

| Helper | Header | Use |
|---|---|---|
| `Palette_Scheme_Drawer(name, house, red, green, blue)` | `custompalette.h` | The drawer of a palette file in a house's colours at a light level, kept and shared between the objects that use it. |
| `RGBClass`, `HSVClass` | `rgb.h`, `hsv.h` | Colours that convert to each other with a cast. `RGBClass::Lerp(a, b, t)` interpolates and clamps. |
| `Fetch_Scheme_By_Name(name)` | `scheme.h` | A `ColorScheme` by name. `Fetch_Scheme_Index_By_Name` gives its index. |
| `PhobosGeneralKeys::Scheme_Index(name, is_shaded, fallback)` | `phobosgeneral.h` | The scheme that a Phobos key names, with the brightness steps of a unit or flat, or the fallback. |
| `ObjectTypeClass::Picture_Name()` | `objtype.h` | The file name a type draws from: its art `Image` where `ArtImageSwap` allows it. |
| `Insignia_Picture(own, states, rank, passengers, weapon)` | `phobosinsignia.h` | The file and frame of the insignia for a rank and the object's passengers and weapon. |
| `House_Display_Scheme(house)`, `House_Display_RGB(house)` | `playerdisplay.h` | The scheme and radar colour to draw a house with in the current view, including the colour-blind-safe view. Do not read the house colour directly for display. |
| `Player_Color_Pack`, `Player_Color_Unpack`, `Player_Color_Parse`, `Player_Color_Preview` | `playercolor.h` | Custom player colours as a packed value. |
| `Player_Color_Distance`, `Player_Color_Too_Close` | `playercolor.h` | How far apart two colours look, taking the smallest over normal, protanopic and deuteranopic vision. |
| `ColorBlind_Matrix(mode, strength, matrix)` | `colourblind.h` | The nine-value correction matrix for a mode; the identity for Off. |
| `ColorBlind_Simulation_Matrix`, `COLORBLIND_PROTANOPIA_SIMULATION_D`, `COLORBLIND_DEUTERANOPIA_SIMULATION_D` | `colourblind.h` | The simulation matrices, as float and double. |
| `HDR_COLOUR_ADJUST_IDENTITY` | `hdrcolour.h` | The identity colour adjustment. |
| `Weapon_Beam_Colors(weapon, house, inner, outer)` | `laser.h` | The inner and outer beam colours of a weapon. |
| `Rad_Beam_Color(weapon, house, fallback)` | `radbeam.h` | The colour of a weapon's radiation beam: the house's laser colour with `Beam.IsHouseColor`, else `Beam.Color`, else `fallback`. |
| `UIDialogColorsType` (`UIControls.DialogColors`), `UITextColorScope(color)` | `uicolors.h` | The Ares `Color.*` choices for dialog controls, as colours that stay unset until the UI file sets them. A scope makes the text printed while it lives take the palette entry nearest its colour. |
| `Shape_Opacity(flags)` | `draw.h` | Opacity 0 to 255 of a translucency flag; 255 without one. |

## Surfaces and drawing

| Helper | Header | Use |
|---|---|---|
| `Draw_Type_Cameo(surface, type, at)`, `Draw_Super_Type_Cameo(surface, type, at)` | `cameopcx.h` | Draws a type's or a superweapon's cameo, its PCX picture or its shape in its own palette, onto any hicolor surface. |
| `Country_Flag_File(country)` | `loadscreen.h` | The picture file of a country's flag, a mod's `File.Flag` or the stock one. |
| `UI_Set_Image_Maker(suffix, maker)` | `ui/rml/rmltexture.h` | Has a function make the pictures a document names with that suffix, such as `HTNK.cameo`. |
| `Draw_In_Row_Bands(rows, draw)` | `rowbands.h` | Has up to four threads draw the rows of a picture in bands and returns once all are drawn. For work of several milliseconds. |
| `HelperThreadsClass::Shared().Run(helpers, work)` | `helperthreads.h` | Calls the work on this thread and on waiting helper threads, and returns once every call that began has ended. Use it in place of threads started for one piece of work, which cannot start while a DLL loads. |
| `Draw_Lit_Pixels<KEYED>(...)`, `Draw_Sprite_Groups(...)`, `Lay_Shroud_Pixels(...)` | `pixelruns.h` | The pixel loops of ground tiles, sprite rows with a depth shape and the shroud, eight pixels at a time. |
| `Allocate_Tactical_Surfaces()` | `init.h` | Allocates the hidden, composite, tile and sidebar surfaces for the current interface, and returns the tactical view rectangle. Call it after a display mode change or a save load, then set the map's view size. |
| `Allocate_Surfaces(hidden, composite, tile, sidebar, hidden_first)` | `init.h` | The same with explicit rectangles. |
| `Allocate_Map_Surfaces(kept)` | `viewzoom.h` | Fits the map's own surfaces to the view and zoom: reuses surfaces made for `Largest_Map_View()` on the same screen, or makes them. With `kept`, the tile layer keeps that part of the old picture. |
| `LayerFade_Defer`, `LayerFade_Resolve`, `LayerFadeDrawScope` | `layerfade.h` | Keep the tile layer's picture through an ambient light fade and let the GPU map pass scale it ([GPU_MAP.md](GPU_MAP.md#light-fades)). A change that makes the whole layer stale must still ask for a full redraw. |
| `CellClass::Tile_Brightness_At(ambient)` | `cell.h` | The ground brightness `Recalc_Light` would give a cell at that ambient light level. |
| `WrittenRects` | `writtenrects.h` | The rectangles of a buffer that its writers named since a reader last took them: `Note`, `Note_Run` and `Note_Picture` add, `Take` moves them out. The GPU map pass uploads from these lists. |
| `WriteWatch_Release(memory, first, end)` | `writewatch.h` | Ends the steady state of the pages of a byte range in a watched block, once their values have been read whole, so a steady `WriteWatch_Take` lists them only when they are written again. |
| `WriteWatch_Serial(memory)` | `writewatch.h` | A number that tells a block `WriteWatch_Alloc` made from a later block made at the same address, for a cache keyed by the block's memory. |
| `DSurface::Scroll(dx, dy)` | `dsurface.h` | Moves the picture of a surface constructed with `scrolls` without copying it. False means nothing moved and the caller must copy. |
| `GScreenClass::Is_Map_Picture_Kept()` | `gscreen.h` | Whether this draw may keep the map picture of the last one. A draw that depends on the kept picture asks this in place of the single conditions. |
| `Redraw_Map_After_Device_Restart()` | `gscreen.h` | Draws the whole map again after the display device came back, so a paused game does not show an empty map. |
| `Iso_Tile_Mask()` | `isotype.h` | The mask of the pixels a flat cell's diamond covers. |
| `LineDashPattern` | `surface.h` | The sixteen on and off steps that `Draw_Dashed_Line` and `Draw_Masked_Dashed_Line` take. |
| `RingBuffer16` | `ringbuffer.h` | The 16-bit ring of entries that `ZBuffer` and `ABuffer` derive from: pan, fill, reset, reframe and the wrap helpers. A third buffer kept beside the tactical view derives from it and passes its clear value. |
| `DSurface::Reframe(dx, dy, width, height)`, `RingBuffer16::Reframe(bounds, offset, keep)` | `dsurface.h`, `ringbuffer.h` | Change the size of the picture or covered area within the size the object was made for, moving the picture in place as a scroll does. False means it does not fit and nothing changed. `Surface::Get_Capacity()` is that size; planes kept beside a surface take it. |
| `DSurface::Note_Written(rect)`, `RingBuffer16::Note_Written(rect)` | `dsurface.h`, `ringbuffer.h` | Names a rectangle of the picture a draw wrote, so the GPU map pass uploads it ([GPU_MAP.md](GPU_MAP.md#uploads)). |
| `Note_Cell_Draw(rect)` | `tactical.h` | Names a rectangle a draw may write while `Tactical::Draw_Tiles` redraws one cell, whose draws clip to the whole view; it does nothing at other times. Call it from a draw that this redraw reaches ([GPU_MAP.md](GPU_MAP.md#uploads)). |
| `Decode_RLE_Rows(out, rows, leftmargin, width, height)` | `gpuatlas.h` | Decodes the clipped rows of an RLE shape frame into one colour index a pixel, as the GPU map pass and the GPU tile layer store a blit's picture. |
| `Tactical::Make_Layer_Whole(reason)`, `GpuLayer_Software_Is_Whole()` | `tactical.h`, `gpulayer.h` | With `GpuTerrain=yes` the software leaves its tile layer undrawn while the GPU holds it. New code that reads `TileSurface` or `DepthBuffer` checks and redraws it first ([GPU_DRAW_ALL.md](GPU_DRAW_ALL.md#stage-1-on-this-base)). |
| `GpuAtlasClass(limit, keepskips)`: `Begin_Pass`, `Frame`, `Picture`, `Table_Picture` | `gpuatlas.h` | A growing store of decoded shape frames and pictures that a GPU draw names by offset, kept while their registered memory stands. The object pass's atlas and the GPU tile layer's picture store are two of them. |
| `GpuDraw_Is_Recording(surface)`, `GpuDraw_Pixel(surface, pixel, colour, depth)`, `GpuDraw_Line_Pixel(x, y, value, depth)`, `GpuDraw_Ion_Blast(surface, dest, shifts, depth)`, `GpuDraw_Ring_Glow(surface, dest, values, colour, depth)` | `gpudraw.h` | Whether the draws into the surface are recorded for the GPU map pass, and the records of a depth tested pixel, a line's pixel, an ion blast's shockwave and a RING1 glow. Pass the depth and leave the test to the shader: with `GpuTerrain=yes` the depth buffer may miss the ground. A draw that writes into the locked map view records itself this way, or its pass is drawn in software. |
| `RingBuffer16::Copy_Out(rect, entries)`, `Copy_In(rect, entries)`, `Holds(rect, entries)` | `ringbuffer.h` | Copy a rectangle of the depth or alpha buffer to and from a packed block, and compare the two. |
| `ZBuffer::Copy_From(source, from, to)`, `ABuffer::Copy_From(source, from, to)` | `zbuffer.h`, `abuffer.h` | Copies an area of another buffer of any size to a place in this one. Depths are rewritten for this buffer's scroll bias and row. `Copy_Ring_Rows` in `ringrows.h` does the copy for both. |
| `Effect_Depth_Offset(coord, offset, shape, frame, zadjust)` | `effectdepth.h` | The depth offset for a frame of an upright effect, moved in front of the building that stands on its cell. A new kind of effect drawn with the depth test asks this. |
| `Emissive_Bit_Rows(...)` | `emissive_surface.h` | Writes a highlight strength under the pixels an uncompressed shape draws, with its depth test. |
| `Draw_Shape(...)`, `Blit_Block(...)` | `draw.h` | Draw a shape or surface block with a convert table and clip window. |
| `PixelScale::Repeated(image, times)`, `PixelScale::Enlarged(image, width, height)`, `PixelScale::Doubled(image)` | `pixelscale.h` | Enlarges small pixel art: by a whole number with every pixel a square (a flag), or to any size by Scale2x averaged down (a line of bitmap text). Pictures are RGBA bytes (`PixelScale::Image`). |
| `NativePaint::Painter`, `Draw_Frame`, `Draw_Image` | `nativepaint.h` | Anti-aliased drawing on the 16-bit surface: alpha blend with dither, the Bracket frame, and a picture or tinted line of text. |
| `UI_Game_Font_Strike(font, strike, face, height)` | `ui/rml/rmlfontgame.h` | The game's bitmap font as a strike for documents, at its own height or enlarged to another. |
| `For_Each_Glyph_Run(bits, first, last, each)` | `bitfont.h` | Passes each run of set pixels in a range of columns of a one-bit-per-pixel row, most significant bit first, as `(start, end)`. |
| `Resolve_Glyph(font, fallback, code)`, `GlyphFallbackClass::Find(code)` | `glyphfallback.h` | The glyph a bitmap font draws for a character: its own, else one drawn from a fallback source and cached, else its question mark. Carries the origin (`GlyphOrigin`). |
| `TrueTypeGlyphSource(faces)`, `System_Font_File_Path(file)` | `glyphtruetype.h` | Draws one-bit glyphs from TrueType faces at a bitmap font's height; finds a font by file name in the Windows fonts folder. |
| `SidebarClass::StripClass::Draw_Special_Cameo(surface, at, spc)` | `sidebar.h` | Draws a superweapon's cameo for the local player onto any surface, with its charge clock, caption and darkening. |
| `SidebarClass::Press_Super_Weapon(spc, right)` | `sidebar.h` | What a click on a superweapon cameo does: aim, fire, answer impatiently or leave targeting mode. Call it instead of repeating the click code. |
| `Hud_Text_Right(stock_right)`, `Super_Bar_Text_Left(stock_left)` | `hud.h`, `superbar.h` | The right and left limits for text at the top of the view: the stock edge, or the modern build panel's left edge, or just right of the superweapon column, when that is further in. Messages and the ShowFPS counts use them. |
| `Super_Bar_Places(layout, count, width, height)`, `Super_Bar_Hit(places, x, y)` | `superbarlayout.h` | The cameo places of the superweapon sidebar for an area, and which one a point falls on. Plain arithmetic with a contract test. |
| `Video_Mark_Dirty()` | `video.h` | Records that the visible surface was drawn to since the last present. |
| `Gpu_Voxel_Cull_Hidden(voxels, sizes, draws)`, `Gpu_Voxel_Cull_Holds(projection, lit, sizes)`, `Gpu_Voxel_Walk_Nears(object)` | `gpuvoxel.h` | A voxel layer's walk without the voxels its seven neighbours toward the viewer cover, and the two tests that say the culled walk draws the same picture at scale 1: the projection puts a neighbour on every pixel, and the walk runs toward the viewer ([GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md#an-exact-cull-done)). |
| `Release_Handle(handle)` | `bgfxviews.hh` | Destroys a valid bgfx handle and resets it to invalid; an invalid handle is left alone. |
| `Stock_Voxel_Fix(file, layer, x, y, z, voxels)`, `StockVoxel` | `stockartfixes.h`, `voxlib.h` | Removes the voxels a stock correction names from a decoded voxel layer, when the layer matches the stock one by size and hash. `VoxelLibrary::Voxel_Count(info)` counts a layer's voxels. |
| `Voxel_Frame_Cache_Key(pose_key, frame)` | `voxelcachekey.h` | The voxel picture cache key of a body at an HVA frame, or -1 to draw it without the cache when the pose is uncacheable or the frame is 32 or later. |

## Save and load

| Helper | Header | Use |
|---|---|---|
| `Collect_Save(save, description)`, `CollectedSave::Finish()` | `collectedsave.h` | Takes the running game with several threads while it waits, and makes the save file of it later on any thread. For a save the game makes by itself; the file is that of `Build_Save_File`. |
| `Begin_Save(save, description)`, `Collect_Save_Until(save, until)`, `SavePartsClass::Is_Collected()` | `collectedsave.h`, `saveparts.h` | The same in slices, for a game that draws in between and changes nothing a save holds until the last slice. |
| `SaveVersionInfo::REVISION` | `savever.h` | The layout of the saved game state. Raise it by one with every change to what a save holds. A build refuses a revision `Reads_Revision` does not name. |
| `Is_Readable_Revision()`, `Is_Expected_Version(v)`, `Can_Load(v)` | `savever.h` | Revision test, internal version test, and both. Ask each one alone when the message must say which failed. |
| `Warhead_Accepts_Target(warhead, target, invoker)`, `Warhead_Reaches_Height(warhead, object)` | `warheadhit.h` | Whether the conditions a mod sets on a warhead let it act on an object. Use both beside `Warhead_Affects_House` for any new effect of a warhead. |
| `Blast_Distance(warhead, blast, where)` | `warheadhit.h` | The distance that counts for the reach of a blast, which `CellSpread.Cylinder` measures on the ground. |
| `Explosion_Damage(...)`, `Blast_Damage(...)` | `combat.h` | Area damage with the effects of the warhead on its targets (critical hits, attached effects, the Phobos actions), and without them for a caller that has applied them. |
| `Apply_Burst_Effects(burst)`, `Has_Burst_Effects(warhead)` | `warheadeffects.h` | What a warhead does besides damage where it bursts. |
| `KeyTable::Read/Serialize/Compute_CRC(keys, ...)` | `keytable.h` | Read, save and check every key of a structure from the one table in its static `Each(self, visit)`. Use it for a new group of INI keys, and add the structure to `KEY_TABLES` of `manual/tools/extract_engine.py`. |
| `KeyTable::Distance`, `Speed`, `Mission`, `LandFlags`, `MaybeHouses`, `ShapeName`, `Named<T>` | `keytable.h` | Members of a key structure that tell "not set" apart from a value: cells read as leptons, a speed in percent, a mission, land types, houses, a shape file, a type. |
| `UnitKeys`, `UnitDefaults`, `UnitState` | `unitkeys.h` | The Phobos keys of all object types in groups (`Type->Unit.Motion`), their defaults in the rules (`Rule->UnitDefault.General`), and what one object has to remember of them. Use them for a new key of a TechnoType. |
| `TechnoClass::Has_Weapon_That(test)` | `techno.h` | Whether any weapon the object can use passes a test. |
| `TechnoClass::Takes_Airstrike(warhead)` | `armament.cpp` | Whether an `Airstrike` warhead can be aimed at the object. |
| `TechnoTypeClass::Is_Second_Weapon(slot)` | `armament.cpp` | Whether a slot counts as a secondary weapon, also with `MultiWeapon`. |
| `TechnoTypeClass::Serves_As(type)`, `Leaves_By_Roof()` | `techtype.h` | Whether a team takes the type in place of another, and whether it leaves its factory through the roof. |
| `Warp_Anim(anims, others, fallback)` | `unitservice.h` | An entry of the first list that has any, drawn at random when there are several. |
| `Select_Group_Of(techno)` | `unitservice.h` | The group that selecting a type goes by. |
| `SaveStreamClass::Revision()` | `savestream.h` | The layout revision of the save being read, so that a `Serialize` can read an older layout that `Reads_Revision` allows. |
| `SaveStreamClass::Begin_Block(room)`, `End_Block()` | `savestream.h` | Collects a save without growing the buffer at every member. The buffer has spare bytes at its end until `End_Block` or the end of the stream, so do not read it before then. |
| `SaveStreamClass::Serialize_Group(pointer, numbers...)` | `savestream.h` | Saves or loads a pointer and the numbers after it with one check for room, for a group that a save holds many thousand times. |
| `PointerIDTable` | `pointerids.h` | Numbers pointers from 1 in the order they are first asked for. |
| `Serialize_House_Counts(stream, counts)` | `houseset.h` | Saves a count for each house a match can have, and reads the twenty of a revision 189 save. |
| `Get_Savefile_Info(name, info)` | `saveload.h` | Reads a save's listing fields without loading it. |
| `Save_Object`, `Load_Object`, `Load_Object_As<T>` | `saveload.h` | Object records. `Load_Object_As` destroys a record of the wrong class and fails the stream. |
| `Snapshot_Game_State(content, records, trace, quiet)`, `SaveRecordMark` | `saveload.h` | The game state a save would hold as bytes in memory, with where each part and object record starts. Two snapshots of one game state are equal. With a trace it also names the source line that wrote each value. The game is left as it was. |
| `SaveStreamClass::Is_Steady()` | `savestream.h` | True in a snapshot. Leave out of a steady stream what follows the computer's clock or belongs to the player's view; never use it to change what a real save holds. |
| `Object_CRC_List(names)` | `saveload.h` | The sync checksum of each object on its own, in the order of `Object_CRCs`, with each one's heap and place when asked. |
| `DrawPureScope`, `DrawPure_Set_Check(interval)` | `drawpure.h` | The draw purity check: a scope around a draw compares the game state before and after and logs a `DRAW_PURE` line for each value the draw changed ([PERF_REWORKS.md](PERF_REWORKS.md#rework-c-simulate-and-draw-in-parallel)). |
| `RenderScene_Terrain(object)`, `RenderScene_Anim(object)`, `RenderScene_Infantry(object)`, `RenderItemList<Item>`, `RenderScene_Fill()`, `RenderScene_Reset()` | `renderscene.h` | The render scene: one item for each object of a converted kind with what its draws read, filled at the end of a game frame ([PERF_REWORKS.md](PERF_REWORKS.md#stage-2-render-items)). A draw of a converted kind takes the item and never the object. Call `RenderScene_Reset()` when the game objects are replaced. |
| `ObjectClass::Render_Changed()`, `RenderScene_Cells_Relit()` | `object.h`, `renderscene.h` | A fill leaves an item alone unless its object reported a change. Call `Render_Changed()` after changing a value the object's draws read, unless `Mark()` is called for the change; call `RenderScene_Cells_Relit()` after changing the light or drawer of map cells. |
| `RenderScene_Terrain_Changed()` | `renderscene.h` | Call after changing a map cell's tile, sub-tile, height, ramp, tunnel or bridge state. A soldier's fill keeps its depth adjustment (`InfantryClass::Cached_Z_Adjust`) until this is called or the soldier changes cell or facing. |
| `RenderCheck_Compare(pass, object, item, from_object, from_item, fill_fresh)`, `RenderCheck_Is_On()` | `rendercheck.h` | The render item check: runs one step of a draw pass from the object and from its render item with nothing drawn and logs a `RENDER_ITEM DIFFERENCE` line when their `Draw_Shape` calls or ring glows differ. Call it at every place that draws a converted kind. |
| `ObjectClass::Render_Blend_Offset_Between(current, previous)`, `Render_Sub_Offset_Between(...)`, `TechnoClass::Visual_Shape_Flags(...)`, `Draw_Shape_And_Shadow(...)`, `Shape_Drawer()`, `Drawn_Brightness(brightness)` | `object.h`, `techno.h` | The parts of a shape draw that the draw from an object and the draw from a render item share: the part-way place between two game frames, the flags a cloak gives, the body and shadow draw, the house or disguise drawer, and the brightness after a flash, the Iron Curtain and a tint. |
| `SaveStreamClass::Visit_Pointers(visitor, context)` | `savestream.h` | Makes a saving stream hand every pointer to a game object to the visitor, with the `Serialize` call that named it, and write addresses in place of swizzle identities. Use it to list what an object points at or to compare two states of one object; never write such a stream to a file. |
| `SaveStreamClass::Set_Shared(shared)`, `Serialize_Local(value)` | `savestream.h` | With sharing on, a stream leaves out every value passed to `Serialize_Local`, such as a sound number, which may differ between two players with the same rules. `RulesClass::Match_Checksum` uses it. |
| `Set_Ref(holder, slot, value)`, `Referrer_Added`, `Referrer_Removed`, `Referrers_Removed(holder, list)`, `Referrer_Moved` | `referrers.h` | Store a pointer to a game object in a member the holder's `Detach` clears. Every such store in a unit, soldier, aircraft, building, bullet or animation goes through `Set_Ref`; a list member calls `Referrer_Added` and `Referrer_Removed` beside its own add and erase ([PERFORMANCE.md](PERFORMANCE.md#referrer-lists)). |
| `Scheme_Drawer_Source(drawer, filename)` | `custompalette.h` | The color scheme and palette file a converter in house colors was built from, to save in place of the converter. `Palette_Scheme_Drawer` makes it again. |

## UI screens

| Helper | Header | Use |
|---|---|---|
| `ScoreTintScope` | `scorestage.h` | Gives the menus the colour of the side just played while it exists, for a screen after a match or mission. |
| `UI_Mission_Level_Medal(level)` | `ui/screens/missionbrowser/uimissionbrowser.h` | The star of a win on a difficulty. The `.medal` classes of `ui/lobbyextras.rcss` draw it. |
| `Clamp_Low_Wins(value, low, high)` | `ui/uiclamp.h` | Like `std::clamp`, but safe when rules leave the range empty (low above high): then a value below low gives low and any other value gives high. |
| `Index_In_Range(index, size)` | `ui/uiclamp.h` | Whether an `int` index, which may be negative, names one of `size` elements. |
| `Fill_Count_Choices(list, values, limit)` | `ui/uiscreen.h` | Adds a choice labelled with its number for each value; returns the index of the last value not above the limit, or -1. Used by the sidebar row counts. |
| `UI_Name_At(names, index)` | `ui/uiscreen.h` | The name at an index, or an empty string outside the list. |
| `UI_Difficulty_Names()` | `ui/uienginehost.h` | The display names of the difficulty levels, easiest first. |
| `UI_Fill_Stock_Colors(colors, limit)`, `UI_Stock_Color_Count()`, `UI_Stock_Color_Name(i)` | `ui/uienginehost.h` | The eight stock player colours (name, index, CSS colour) for a lobby's colour list. |
| `UI_Fill_Multiplay_Sides(sides, current, selected)`, `UI_Multiplay_House_Count()`, `UI_Multiplay_House_At(position)` | `ui/uienginehost.h` | The houses a lobby offers (those with `IsMultiplay`), appended to a side list; `selected` receives the position of the `current` house. `At` maps a list position back to the `HouseTypes` index, or -1. |
| `UI_Register_Color_Structs(model)` | `ui/screens/colorpick/uicolorpickview.h` | Registers the picker's preset and ramp-step structs with a document model. Returns false when RmlUi refuses either. |
| `LoadScreenRules::Ares_Campaign_Scheme(mission_id)`, `LoadScreenRules::Yuri_Load_Scheme(has_yuri_load)` | `loadscreenrules.h` | The `[Colors]` scheme for loading screen text under Ares rules: by a campaign mission ID's `SOV`, `YUR` or `TUT` prefix, and for Yuri's side (`YuriLoad`, or `Purple` without it). |
| `Load_Progress_Begin(text)`, `Load_Progress_Step(text, fraction)`, `Load_Progress_End()`, `LoadProgressScopeClass` | `loadprogress.h` | The loading notice with text and a bar over a long load, shown only with the modern menus. See [INGAME_UI.md](INGAME_UI.md#loading-notice). |
| `UI_Cancel_Box(text, work)` | `ui/screens/msgbox/uimsgbox.h` | A box with a Cancel button while `work` runs, which may change the text and ends the box by returning true. |
| `Dirty({names...})` | `ui/rml/rmlview.h` | Marks several bound model variables changed in one call. A view with nothing to refresh needs no `Sync`. |
| `ui/hud.rcss` | `ui/hud.rcss` | The rules every HUD document links: the text font by interface style (`hud-classic`, `hud-modern`, with `.line` for a line of text), `.frame` and `.frame-inner` for a frame in the side's colours, and `.key`, its `img` frames and `.ring` for a button with normal, pressed and disabled frames. A document sets its own placement and colours, not these. |
| `UIHudElementClass`, `Assign(field, value, variable)` | `ui/hud/uihud.h` | A HUD document with its data model. `Assign` stores a value and marks its variable changed only when the value differs, so a document redraws only on change. Add an element by subclassing it and listing it in `uihud.cpp`; see [INGAME_UI.md](INGAME_UI.md#document-drawn-hud-trial). |
| `UIHudPictureClass`, `UIHudSurfaceWatchClass`, `Hud_Surface_Picture(surface, part, type, last, rgba, rows)`, `UIRmlSurfaceElementClass::Set_Stretched`, `Update_Rows` | `ui/hud/uihud.h`, `hud.h`, `ui/rml/rmlsurface.h` | A part of the sidebar surface, or of the command strip's or the credits' (`CommandStripSurface` and `CreditsSurface`, which `TabClass` and `CreditClass` draw on only when the strip or the count changed), shown in a document's `<surface>`, sent only when its pixels changed, and then only the changed rows, into the texture the element already holds: as the modern panel shows it (with the panel background at the sidebar opacity for `PANEL_TRANSLUCENT`) or as the classic sidebar (`CLASSIC`, the frame's own colours); and a `<surface>` that draws its picture at its own size stretched over its box. `UIHudSurfaceWatchClass` tells that the game drew nothing on the surface since the last read. A picture made with a `HudScreenPicture` source (such as `Radar_Screen_Picture`) is drawn by the game at the element's size in window pixels and shown pixel for pixel. `UIRmlRenderClass::Update_Streamed_Texture` is the renderer's in-place texture update. |
| `Hud_Art_Tile`, `Hud_Art_Nine_Slice`, `Hud_Art_Fill`, `Hud_Art_Resized`, `Hud_Art_Flip`, `HudArtImage` | `hudartslice.h` | Tile, nine-slice (corners kept, edges and middle stretched by the nearest pixel) or fill a part of one RGBA picture into another, resize a picture by the average of the pixels each new pixel covers, or turn a part upside down, on plain pictures with no game types. `Hud_Art_Load`, `Hud_Art_Panel` and `Hud_Art_Command_Bar` in `hudart.h` cut the side's sidebar shapes into the modern panel's pieces ([INGAME_UI.md](INGAME_UI.md#classic-panel-art)). |
| `Custom_Color_Of_Scheme(index)` | `scheme.h` | The packed color a scheme was built for by `Custom_Color_Scheme_Index`, or zero for a scheme of the rules. |
| `Text_Scheme(scheme)` | `scheme.h` | The scheme of the same name to print text in, which a lightning storm or a dark map does not dim. `Simple_Text_Print` and `Scheme_Text_RGB` use it already. |
| `Scheme_Text_RGB(scheme)`, `Scheme_Entry_RGB(scheme, entry)` | `playerdisplay.h` | The RGB a colour scheme prints plain text in, or draws a palette entry in, at the display's pixel format. `UI_Color_CSS(rgb)` (`ui/screens/colorpick/uicolorpick.h`) writes it as a style colour. `UI_Color_Readable(css)` lightens a style colour until text in it can be read on a dark panel. |
| `UI_Report_Dialog(state, service)` | `ui/screens/report/uireport.h` | The report window: a text field, the files of the zip, where the report stands, and Send, Copy, Open Folder and Close, which call the service. |
| `UI_Briefing_Dialog(mission, text, video, starting)` | `ui/screens/briefing/uibriefing.h` | Shows a mission's briefing in the modern menu style, over the game or before the mission starts. True when the player asked for the movie. |
| `UI_Bind_Color_Picker(model, picker, names)` | `ui/screens/colorpick/uicolorpickview.h` | Binds the color picker of `ui/room.rml` to a screen's data model. |

## Lobby and network

| Helper | Header | Use |
|---|---|---|
| `Alliance_Can_Change(house)`, `Queue_Alliance(house)` | `queue.h` | Whether the local player may offer or break an alliance with a house, and the event that does it on every machine. The alliance key and the Players window use both. |
| `UI_Net_Fill_Options(state, credits_min)` | `ui/screens/netlobby/uinetlobby.h` | Fills a lobby state from `Session.Options`. Used by LAN and CnCNet. |
| `SessionClass::Forget_Last_Match()` | `session.h` | Clears the seats, the options no lobby offers and the mode the last game of this run left. Called once, before a menu or a launch file sets a game up. Add a new match option here when a lobby may leave it unset. |
| `RulesClass::Reset()` | `rules.h` | Puts the rules, the land types, the mission controls and the crate tables into the state of a freshly started program. Called before the rules are read and before a save is loaded. A table filled from the rules but kept outside `RulesClass` belongs in it. |
| `CNCNET_OPTION_*` | `cncnet/cncnetspawn.h` | Names of the CnCNet room options. |
| `CnCNetIgnoreListClass`, `UI_CnCNet_Ignored()`, `UI_CnCNet_Set_Ignored(session, nick, ignored)` | `cncnet/cncnetignore.h`, `ui/uicncnetignore.h` | The nicks a player ignores in the CnCNet lobby and rooms (matched as the chat network folds nicks), kept in `CnCNetIgnore.ini` of the user folder. `CnCNetLobbyClass::Set_Ignored` drops their chat; `UI_CnCNet_Set_Ignored` changes the list, the file and the session together, for the lobby and the room alike. |
| `SPAWN_ALLY_KEYS` | `cncnet/spawnkeys.h` | SPAWN.INI alliance keys in slot order. Readers and writers must share this order. |
| `Mod_Lobby_Selector_Rows`, `Mod_Lobby_Selector_Pool`, `Mod_Lobby_Pick_House`, `UI_Net_Add_Selectors` | `modlobby.h`, `ui/screens/netlobby/uinetlobby.h` | The mod's random country selectors as list rows, the countries one may land on, and the weighted pick; every lobby uses them. |
| `Mod_Lobby()`, `Mod_Lobby_Launch_Keys(choice, map)` | `modlobby.h` | The game modes and options the mods in force declare, and the launch keys a choice writes for a map (LOBBY_MODES.md). |
| `TCPStreamClass`, `TCPListenerClass` | `cncnet/tcpstream.h` | A TCP connection and a listening port for a worker thread, on Winsock and POSIX. Every call waits at most the time it is given; `Send_Some` and `Accept(stream, 0)` never wait. |
| `NativeSocket`, `NO_SOCKET`, `Close_Native(handle)` | `cncnet/cncnetnative.h` | Socket handle type for Winsock and POSIX. |
| `Room_People_Cap(seats, allowed)`, `Join_Role(...)`, `Seat_Free(...)`, `Fighting_Sides(teams, computers)`, `Sides_Problem(sides, watching)`, `Watching_Line(names)`, `Spectators_Allowed(forced, host)`, `Spectator_Command(line, allow)` | `spectators.h` | Who may join a room as a player or a watcher, the 16-person cap, the count of sides that can fight and the start note when there are too few, the "Watching:" line, and the host's `/spectators on\|off` command. Shared by the LAN lobby, the CnCNet room and the skirmish screen. |
| `Force_Start_Question(names)`, `Force_Start_Names(names)`, `Force_Start_Covers(named, current)`, `ForceStartAskClass` | `forcestart.h` | The host's Force Start question, its names ("A, B and 2 others"), whether a start names every player not ready, and the open question that follows the list. Shared by the LAN lobby and the CnCNet room. |
| `Lobby_Alert_Decide(case)`, `LobbyAlertGateClass`, `Lobby_Line_Names(line, name)`, `UI_Lobby_Alert(event)`, `UILobbyCuesClass` | `lobbyalerts.h`, `ui/uilobbysounds.h` | What a lobby event earns (a sound, a flashing taskbar button) from who caused it, the window focus, the Lobby alerts setting and the 500 ms gap; whether a chat line names the player; the watcher that turns a lobby screen's players, chat and start into events. Shared by the LAN lobby and the CnCNet room and lobby chat. |
| `Show_Random_Map_Preview()` | `netshare.h` | Shows a random map's picture as the dialog preview. |
| `Report_Addresses(setting)`, `Report_Send_In_Turn(addresses, post)` | `report/reportupload.h` | The report receivers in order, and one send that moves on to the next after no answer or 5xx. The game and the launcher both use them. |
| `UI_Room_Level_Name(level)`, `UI_Room_Team_Name(team)` | `ui/screens/room/uiroom.h` | The text of a difficulty and of a team in the match room. |
| `UI_Net_Fill_Seats(state, seats, numbered_starts, people)`, `UI_Net_Fill_Late_Spectators(state, people, may_lift_limit)` | `ui/screens/netlobby/uinetlobby.h` | Fill the seats and the late spectators' switches of a LAN or CnCNet room from the session. |
| `Room_Sides_Problem(player_teams, watching)` | `spectators.h` | Why the teams of a room cannot start a match, as a sentence for the player, or empty when they can. |

## Sound, messages and speech

| Helper | Header | Use |
|---|---|---|
| `AudioEngine.Has_Sample(name)` | `audio/audioengine.h` | Whether a sample is in the archives or a loose file, without loading it. |
| `Sound_Effect(voc, volume, pan, handle, group)` | `voc.h` | A sound with no place in the world. With a handle, a live sound of the same type is re-aimed. |
| `Sound_Effect(voc, coord, handle, group)` | `voc.h` | A sound at a map position, attenuated and panned by the view. |
| `Unit_Voice_Effect(voc)` | `voc.h` | A unit voice response; it follows the unit-voices volume option. |
| `Play_If_In_Range`, `Follow_Sound` | `voc.h` | Keep a placed sound going while it is in range. |
| `PlacedSoundRetry` | `voc.h` | Like `Play_If_In_Range` for a looping placed sound, but one the mixer refused or cut at once is asked for again after 8 ticks, not every tick. |
| `Speak(voice)`, `Speak_Eva(name)` | `vox.h` | EVA speech. |
| `Is_Objective_Eva_Line(line)` | `vox.h` | Whether an announcer line reports a completed objective. |
| `Given_Objective(message)`, `Completed_Objective(message)` | `objectives.h` | The objective a mission message gives (`Objective 2: ...`) or reports complete, with its numbers. |
| `SaveManagerClass::Quick_Save_Allowed()` | `savemgr.h` | Whether a campaign or skirmish may be saved now: in play, not won or lost, input unlocked. |
| `Apply_Sound_Mix()`, `Modern_Sound_Mix_In_Force()` | `voc.h` | Gives the engine the sound mix and the speech duck in force, the sound INI's `[General]` choice over the player's option; call it after changing either. |
| `Voc_Count()`, `Voc_Type_Data(voc)` | `voc.h` | The number of sound list entries, and an entry's sound data with its sample names. |
| `Stop_All_Sound_Effects(fadems)` | `voc.h` | Ends every sound effect and unit voice, at once or over a fade. |
| `Movie_Is_Paused(handle)`, `Ingame_Movie_Holds_Game()` | `movies.h` | Whether a radar movie stands still, and whether one holds the game's clock until it ends. |
| `AudioTrace.Write(kind, format, ...)` | `audio/audiotrace.h` | Writes an audio test log line with the game frame and audio clock. Check `AudioTrace.Is_On()` first so a run without the log pays nothing. |
| `Audio_Write_Wav(path, samples, frames, rate, channels)`, `AudioWavWriterClass` | `audio/audiowav.h` | Writes 16-bit PCM WAV files, whole or a block at a time. |
| `Post_Player_Message(text, ticks)` | `playerdisplay.h` | Message in the local player's scheme. |
| `Show_Super_Message(label, style)` | `super.h` | A string-table message for ten seconds. |
| `Add_Flying_Text(text, coord, scheme, offset)` | `flyingtext.h` | Text that rises from a map position for about a second of game time. Display only; it is not saved. |
| `Add_Flying_Money(amount, source, owner, houses, coord, offset)` | `flyingtext.h` | A credit change as green `+$` or red `-$` flying text for the local player. It checks shroud, a hidden source and the affected-houses list. |
| `FlyingMoneyKeys` | `flyingtext.h` | The `<key>`, `<key>.Houses` and `<key>.Offset` keys of one credit text. `Read` loads them and `Shown`, `Allowed_Houses` and `Offset` apply a default for what a section leaves out. |
| `Planning_Refusal(label)`, `Planning_Message(label)` | `planning.h` | Planning-mode refusal (message and scold sound, at most once a frame) and message. |

## Game actions

| Helper | Header | Use |
|---|---|---|
| `Spring_Tag_If_Waiting(object, event, source, house)` | `tevent.h` | Offers an event to an object's tag only when a trigger on it has that event, so other maps play as before. Use it for each new event an object can raise. |
| `MapNumbers::Find`, `Is_Run`, `Describe` | `mapnumbers.h` | The trigger actions, events and script lines of Phobos: whether this engine runs a number, and its name for a message. |
| `MapVariables::Operate`, `Compare` | `mapvariables.h` | The arithmetic and the comparisons of map variables, which never overflow or divide by zero. |
| `house->Earn_Money(money)` | `house.h` | `Refund_Money` for money a house has earned, such as an oil derrick's or a crate's, so that the spectator's table counts it as income. |
| `Queue_Produce(type, id, count)` | `sidebar.h` | Announces production and sends the player's PRODUCE event `count` times. |
| `AutoTest_Place_For_Agent(name, at_cell, x, y)`, `AutoTest_Find_Type(name)` | `agentbridge.h` | Queue the player's PLACE event for a finished type on a cell, or near the first construction yard, and return `ok` or the reason it was refused; find a building, vehicle, soldier or aircraft type by name. The `place` step and the agent bridge share them. |
| `Do_Reinforcements(team, waypoint)` | `reinf.h` | Brings in a team. |
| `Debug_Actions()`, `Debug_Action_Find(id)` | `debugactions.h` | The table of the debug console's actions: one row per switch, button or choice, read by the window, the tests and the autotest steps. A new cheat is a row. |
| `Debug_Ai_Stopped(house, attacking)` | `debugmode.h` | Whether the debug console has stopped a computer house from starting production or attacks; the AI code asks it before doing either. |
| `Debug_List_Entries(tab, search)`, `Debug_List_Draw(...)`, `Debug_List_Pick(...)` | `debuglists.cpp` | What the debug console's list tabs show, how each cameo is drawn on its sheet and what a click does. |
| `HouseClass::Add_Auxiliary_Power(amount)` | `house.h` | Adds to (or, negative, drains) a house's permanent power and asks for a power recount; the trigger action and the script line of Ares's Auxiliary Power both use it. |
| `HouseClass::Ore_Purifiers()` | `house.h` | The number of ore purifiers that raise what this house earns from ore, with the virtual ones of a computer house left out. |
| `InfantryClass::Can_Take_Vehicle(vehicle)` | `infantry.h` | Whether a vehicle thief or a CanDrive soldier may go and take that enemy vehicle over. |
| `Spawn_Named_Anim(name, coord, ...)`, `Spawn_Wake(where)` | `anim.h` | Create an animation by name, or a wake. |
| `Attach_Control_Ring(techno, type)` | `capture.h` | Attaches the mind control ring animation. |
| `AnimClass::Owner_House()` | `anim.h` | The house that owns an animation, or null. |
| `AnimClass::Damage_House()` | `anim.h` | The house an animation's damage counts as coming from: its owner, else the owner of the object it is attached to or of its structure, or null. |
| `Cloak_Cell_Occupiers(cell)` | `building.h` | Asks the mobile occupants of a cell to reconsider cloaking. |
| `radio->Transmit_To_All(message)` | `radio.h` | Sends a radio message to the object in each of the caller's slots. `Transmit_Message` without a receiver reaches the first slot only. |
| `Linked_Building_Underfoot(unit)` | `building.h` | The building a unit stands on while radio-linked to it, or `NULL`. |
| `Team_Has_Members(team)` | `init.h` | True when a player-controlled, non-limbo object belongs to the team. |
| `Strike_Cell_Damage(...)`, `Wide_Area_Damage(...)`, `Explosion_Damage(...)` | `combat.h` | Cell, area and blast damage. |
| `Aim_Coord(target)`, `Beam_Coord(target)` | `object.h` | The point a projectile homes on, and the point a beam is drawn to. They differ for a cell on a bridge. |
| `ProductionRules::Type_Or_Rule(type_value, rule_value)` | `productionrules.h` | A type's own setting, or the rules value when the type's is below 0, as the Ares per-type overrides of global keys fall back. |
| `ProductionRules::Scaled_Plant_Bonus(bonus, multiplier)` | `productionrules.h` | A factory plant price factor with its effect scaled by `FactoryPlant.Multiplier`; 1.0 returns the factor unchanged. |
| `ProductionRules::Base_Build_Time(cost, speed, frames_per_minute)` | `productionrules.h` | The unmodified build time in frames of an object of that cost at that `BuildSpeed`. |
| `EconomyRules::Harvester_Cells(type_cells, rule_leptons)` | `economyrules.h` | An ore scan distance in cells: the type's `Harvester.*` key when 0 or more, else the `[General]` lepton distance cut to cells. |
| `EconomyRules::Kick_Due(idle_frames, rule_delay, type_set, type_delay)` | `economyrules.h` | Whether an idle mobile slave miner wakes, with `Harvester.KickDelay` replacing `SlaveMinerKickFrameDelay` when written. |
| `EconomyRules::Degrade_Amount(type_amount, power, normal, consumer)` | `economyrules.h` | The hitpoints a structure loses at each low-power wear step (Ares `Degrade.*`). |
| `WarheadRules::Relative_Damage(percent, max_strength, strength, negative)` | `warheadrules.h` | The damage of an Ares `RelativeDamage` hit: a share of full strength when positive, of strength left when negative. |
| `ProjectileRules::Rotating_Frame(facing, anim_length, anim_rate, game_frame)` | `projectilerules.h` | The image frame of a `Rotates=yes` projectile with Ares `AnimLength` frames for each of its 32 facings. |
| `CampaignListRules::List_Height(size, show_summary)`, `Dialog_Height(list_height, summary_room)` | `campaignlistrules.h` | The heights of the campaign list and its dialog for Ares `CampaignListSize` and a summary under the difficulty. |
| `Find_Armor_Type(name, armor)` | `armortypes.h` | Case-insensitive armor lookup; leaves `armor` alone and returns false for an unknown name. |
| `Are_Ares_Rules()` | `armortypes.h` | True when the rules declare `[ArmorTypes]`; gates Ares behaviour that would change what stock data does. |
| `Are_Phobos_Rules()` | `phobosgeneral.h` | True when the rules are written for Phobos (`PhobosRules`, or one of its lists of types); gates what Phobos changes without a key. |
| `Get_Affected_Targets(ini, section, entry, fallback)`, `Get_Affected_Houses(...)` | `phobostarget.h` | Read a Phobos affected-target list (`land`, `units` and so on) or affected-house list (`owner`, `enemies`, `team` and so on) as `PhobosRules` flags. |
| `Phobos_Cell_Allowed`, `Phobos_Techno_Allowed`, `Phobos_House_Allowed`, `Phobos_Target_Allowed` | `phobostarget.h` | Whether those flags allow a cell, an object, a house or a whole target, as Phobos tests them. The number-only forms are in `phobosrules.h`. |
| `Get_Phobos_Choice(ini, section, entry, fallback, names)` | `phobostarget.h` | Read a key that takes one name from a `PhobosRules::FlagName` table, logging an unknown name. |
| `Get_Phobos_Flags(ini, section, entry, fallback, names)` | `phobostarget.h` | Read a comma-separated list of names from a `PhobosRules::FlagName` table as flags, logging an unknown name. |
| `Civilian_House()` | `house.h` | The first house of the Civilian side (Neutral in the stock rules), or NULL. |
| `Is_In_Target_List(type, index)` | `phobosteamtarget.h` | Whether a type is in the list of `[AITargetTypes]` with that index. |
| `AnimClass::Make_Owner_Of_Kind(kind, invoker, killer, victim)` | `anim.h` | The house a `MakeInfantryOwner` or `CreateUnit.Owner` kind names (invoker, killer, victim, Civilian, Special, Neutral or random). |
| `SuperWeaponTypeClass::Is_Inhibited_At(house, cell)`, `Has_Designator_At(house, cell)` | `suprtype.h` | Whether an enemy inhibitor covers the cell, and whether a designator does or none is asked for; the two tests inside `Can_Fire_At`. |
| `SuperClass::Launch_From_Warhead(cell, real_launch, ignore_inhibitors, ignore_designators)` | `super.h` | Fires a superweapon at a cell for its house, owned or not, as `LaunchSW` does. |
| `TechnoClass::Is_Line_Below_Ground(source, target, weapon)` | `techno.h` | The `SubjectToGround` test: whether the straight line from the predicted muzzle to the target dips below the ground. |
| `Phobos_Cell_And_Objects_Allowed` | `phobostarget.h` | Whether a cell and every object in it pass a Phobos affected-target list, and with an owner the affected-house list, as Phobos tests the cell an AreaFire shot strikes. |
| `Get_Int_Vector`, `Get_Percent_List`, `Get_Switch_List` | `phobostarget.h` | Read a Phobos per-item list of whole numbers, chances (`50%` or `0.5`) or switches into a `std::vector`. |
| `Get_Random_Weights(ini, section, entry, format, fallback)` | `phobostarget.h` | Read the numbered weight lists of a Phobos roll, such as `SW.Next.RandomWeights0`, with the list without a number as the first. |
| `Limbo_Deliver`, `Limbo_Kill`, `Limbo_Kill_All`, `Remove_Limbo_Delivered` | `limbobuilding.h` | Give a house a structure that is not on the map, and take such structures away by their ID, all at once, or one by one. |
| `Convert_Foot(object, to)` | `typeconvert.h` | Change a unit, soldier or aircraft into another type of its kind where it stands. |
| `PhobosRules::List_Entry(list, index, fallback)`, `Weight_Sum`, `Weighted_Index` | `phobosrules.h` | Take a per-item list's entry for an item (the last entry past the end), and pick a place by weights. |
| `PhobosRules::Set_Or(value, fallback)` | `phobosrules.h` | Resolves a switch stored as 1 or 0 when a type sets it and -1 when it does not, such as a warhead key that defaults to a `[General]` key. |
| `PhobosRules::FrameTimer` | `phobosrules.h` | A countdown in game frames that can be paused and resumed and is saved as two ints; a stopped timer that resumes completes at once, as Phobos timers do. |
| `PhobosRules::Saturating_Multiply(value, factor)` | `phobosrules.h` | An int times a double, held inside the range of an int. |
| `PhobosRules::Health_In_Threshold(ratio, minimum, maximum)` | `phobosrules.h` | Whether a health ratio is above a lower and at most an upper Phobos percentage, an object with no health left passing a lower bound of 0 or less. |
| `PhobosRules::Shield_Amount(value, strength)` | `phobosrules.h` | The points a Phobos percentage-or-absolute amount stands for: a share of the strength for -1 to 1, else the number itself. |
| `PhobosRules::Shield_Condition`, `Shield_Pip_Frame`, `Shield_Pip_Count`, `Shield_Border_Frame`, `Condition_Entry` | `phobosrules.h` | The colour condition of a shield, the pip frame, number of full pips and border frame of its bar, and the entry a condition picks from a green, yellow and red list. |
| `PhobosRules::Shield_Transfer_Strength`, `Rescale_Frames` | `phobosrules.h` | A shield's strength share on a type of another strength, and a running timer's frames after its rate changes. |
| `PhobosRules::TintRules`, `TintAmount`, `Tint_Of`, `Tint_Combine`, `Tinted_Brightness` | `phobosrules.h` | The Phobos `Tint.*` keys of a type, a tint as palette amounts and brightness, how tints combine, and the brightness after a tint. |
| `PhobosRules::Cumulative_Anim_Index(count, increment, size)` | `phobosrules.h` | The `CumulativeAnimations` entry for a number of active instances. |
| `PhobosRules::Stacked(running, added, mode)` | `phobosrules.h` | What a running count becomes when more is added in a `StackingMode`. |
| `PhobosRules::Keyframe_Value(starts, place, is_linear)` | `phobosrules.h` | The value of a list of keyframes at a place from 0 to 1, stepped or blended. |
| `Keyframes` | `keyframes.h` | Reads and evaluates a numbered Phobos `Key.KeyframeN.*` list; part of a key table. |
| `AnimClass::Set_Invoker`, `Copy_Invoker`, `Invoker_House` | `anim.h` | Who caused an animation, for its visibility and its damage. Set it on every animation that a weapon or an object creates. |
| `Phobos_Tint(owner)`, `Phobos_Tinted_Brightness`, `Phobos_Tint_Visible`, `Phobos_Tint_Changed` | `phobosobject.h` | The tint the local player sees on an object from its shield and attached effects, the brightness after it, and the redraw a structure needs when it changes. |
| `Warhead_Affects_House`, `Play_Random_Anim`, `Damage_Armor_Multiplier`, `Firer_Damage_Multiplier`, `Phobos_Powered_Online` | `phobosobject.h` | Phobos object helpers: whether a warhead's AffectsAllies, AffectsOwner and AffectsEnemies reach an object, a random animation from a list, an object's armor and firepower multipliers as Phobos counts them, and whether a `Powered` shield or effect works. |
| `NamedTypeList<T>` | `namedtypes.h` | Types of one kind that a list section declares and keys name by number, held by value: find or add by name, read one name or a list, read every section, save. |
| `Shield_Type(index)`, `Get_Shield_Type`, `Get_Shield_Type_List` | `shieldtype.h` | A Phobos shield type by number, and the readers for a `ShieldType` name or a list of them, which add a type the rules have not listed. |
| `Create_Status_Anim(owner, type, house)`, `Remove_Status_Anim(anim)` | `attacheffect.h` | A looping animation attached to an object as a status effect, as attached effects show them, and its safe removal. `Apply_Anim_Action(anim, action)` pauses or warps it for an off-line or warped object. |
| `Effect_Type(index)`, `Get_Effect_Type_List`, `Get_Effect_Group_List` | `effecttype.h` | A Phobos attached effect type by number, and the readers for a list of type names, which add a type the rules have not listed, or of effect group names. |
| `Effect_Types_In_Groups(groups)` | `effecttype.h` | The numbers of the Phobos attached effect types in any of the groups, in definition order. |
| `Effect_Requirements_Allow(rules, warhead, firer, target)` | `phoboseffect.h` | Whether a weapon's Phobos `AttachEffect.Required*` and `.Disallowed*` keys let the firer shoot at the target. `WeaponTypeClass::Allows_Target` calls it. |
| `Forced_Weapon(techno, target)` | `forceweapon.h` | The weapon number an object's Phobos `ForceWeapon.*` keys force against the target, or -1. `What_Weapon_Should_I_Use` calls it once both weapons exist. |
| `Leave_Transport(techno)` | `autodeath.h` | Takes a passenger out of its `Transporter`'s hold, handing the gunner's place on as an unload does, before the passenger is removed. |
| `InfantryTypeClass::Sequence_From_Name(name)` | `infatype.h` | The infantry sequence (`DoType`) with an art sequence name such as `Walk`, or `DO_NOTHING`. |
| `TechnoClass::FLH_Coord(flh, on_turret)` | `techno.h` | The world point at a forward, lateral, height offset from an object as drawn, turned with its turret too when asked. `Turret_Coord` adds the weapon mounting and burst side to it. |
| `TechnoClass::Targeting_Armor(warhead)` | `techno.h` | The armor a warhead meets when aimed at an object: an active Phobos shield's, else the type's. Use it in targeting tests, not for damage. |
| `TechnoClass::Has_Anti_Air_Weapon(slot)` | `techno.h` | Whether the weapon in a slot fires projectiles that hit flyers (`AA=yes`). Pair it with `What_Weapon_Should_I_Use`. |
| `TechnoClass::Detonate_Weapon_On_Self(weapon, damage)` | `techno.h` | Sets off a weapon's projectile at the object's centre with the object as firer, as a death weapon or a shield's break weapon goes off. |
| `BulletClass::Detonate_Lone_Warhead(coord, target, warhead, damage, full, bright)` | `bullet.h` | Sets off a warhead alone for a projectile's firer: a full detonation bursts an Invisible projectile, otherwise it deals blast damage only. Extra warheads and Crit.Warhead use it. |
| `Detonate_Warhead_At(coord, target, warhead, damage, firer, house, full, bright, projectile)` | `bullet.h` | The same for any firer and house, with no projectile needed; the firer may be null. |
| `BulletClass::Firer()`, `Source_Coord()`, `Fuse_Coord()`, `Set_Off(forced)` | `bullet.h` | Who fired a projectile, where it started, the point its fuse measures to, and the end of its flight with any animation the warhead puts first. |
| `BulletTypeClass::Pull()` | `bullettype.h` | The gravity a projectile type falls under: its own or that of the rules, halved for a Floater. |
| `BulletTypeClass::Terrain_Obstacle(source, target, is_targeting)` | `bullettype.h` | The first cell on the way whose land or water stops the projectile (`SubjectToLand`, `SubjectToWater`), or null. |
| `LooseShot` | `looseshot.h` | A projectile of a weapon that no muzzle fires, such as a bomblet or a return shot: fill in weapon, target, firer, damage and start, then `Fire()`. It can show the weapon's muzzle effects and its beam. |
| `TechnoClass::Fire_Shots_At(target, which)` | `techno.h` | `Fire_At` for a soldier or vehicle: one shot, or the whole burst with `Burst.NoDelay`. |
| `Firing_Reach(firer, target, weapon)` | `firingreach.h` | What the state of the firer and the target adds to a weapon range, and the minimum range it sets. |
| `TechnoClass::Mounting_Coord(which, burst_index)` | `techno.h` | `Turret_Coord` for a given place in the burst, whatever shot the object is at by now. |
| `LaserDrawClass::Follow_Objects(firer, target, which, weapon)` | `laser.h` | Lets a new laser follow its firer and target as `LaserPositionUpdate` of the weapon says. |
| `OptionalKeys::Read(ini, section, entry, value)`, `OptionalKeys::Add(crc, value)` | `optionalkeys.h` | Read a switch or number that can be unset, and add it to the rules check only when it is set. |
| `FrameRange::Pick()` | `weaponkeys.h` | A number of frames from a key with one number or a range. |
| `Crit_Chance(warhead, firer)` | `crit.h` | A warhead's Phobos critical hit chance for a firer, with its VeteranCritChance when it has the CRITCHANCE ability. |
| `TechnoClass::Clear_Disguise()` | `techno.h` | Drops a disguise and a Mirage vehicle's terrain look. |
| `VeterancyClass::Set_Rank(rank)` | `veteran.h` | Sets experience to the start of rank 0 (rookie), 1 (veteran) or 2 (elite). |
| `TechnoClass::Is_Culled_By(warhead, firer)` | `techno.h` | Whether a hit by a `Culling=yes` warhead from that firer culls the object; may roll the synchronized random number generator. |
| `TechnoClass::Is_Attack_Moving()` | `techno.h` | Whether the object is on an attack-move order, the mega mission that runs its Move and Attack missions. Use it instead of testing for `MISSION_ATTACK_MOVE`, which no object acts on. |
| `TechnoClass::Has_Mega_Mission()` | `techno.h` | Whether an order event left the object an order that outlasts its current mission; only an attack-move does. A parasite coming out keeps its target and destination then. |
| `FootClass::Garrison_Structure()`, `Enter_Battle_Bunker()`, `Enter_Bio_Reactor()` | `foot.h` | Send the object to the nearest structure of that kind that takes it now, as gamemd does, and set the flag that makes its guard mission look again. |
| `Paradrop_Plane_Type()` | `house.h` | The PDPLANE type, or `NULL` when the rules have none. |
| `Paradrop_Plane_Type(house)` | `house.h` | The paradrop aircraft of a house: its country's ParaDrop.Aircraft, else its side's, else PDPLANE. |
| `AircraftClass::Airstrike_Caller()` | `aircraft.h` | The object whose airstrike the plane flies in, or NULL when it is in none. |
| `Original_Game_Font_In_Force()`, `Original_Game_Font_Forced()`, `Read_Game_Font(image, source)` | `gamefont.h` | Whether the original game font is wanted (a mod's `[Display] OriginalGameFont=` force, else the player's option), whether a mod forces it, and the `GAME.FNT` image from the base game's archives or from the first archive that has it. |
| `Glyph_Fallback_In_Force()`, `Glyph_Fallback_Forced()`, `Make_Glyph_Fallback(height)` | `gamefont.h` | Whether missing game font characters are drawn from a system font (a mod's `[Display] GlyphFallback=` force, else the player's option), whether a mod forces it, and the glyph cache the fonts share. |
| `Keep_Movies_Playing_In_Background()` | `movies.h` | Whether a movie plays on while the window is out of focus: the `[AudioVisual] KeepMoviesPlaying` force, else the player's option. |
| `Effects_Over_Buildings()` | `effectdepth.h` | Whether an effect on a building is drawn whole: the `[AudioVisual] EffectsOverBuildings` force, else the player's option. |
| `Show_Airstrike_Recharge_Cue()` | `techno.h` | Whether the player sees the airstrike recharge cue: the `[AudioVisual] AirstrikeRechargeCue` force, else the player's option. |
| `Opposite_Difficulty(d)`, `Computer_Difficulty_Name(d)` | `diff.hh` | The computer difficulty paired with a human one, and its lobby name. |
| `Key_Bits(shift, ctrl, alt)`, `Key_Bits_From_Window(mods)` | `keyboard.h` | The `WWKEY_*_BIT` modifier bits. |
| `Show_Trigger_Text(message)` | `taction.h` | Shows a trigger's text on screen as the text trigger action does. |
| `Phobos_Order(member, mission)` | `phobosteamtarget.h` | Orders an object to a mission and starts it at once. |
| `Camera_Note_Jump()`, `Camera_Note_Scroll()` | `cameramoves.h` | Count a camera move of the player, for the spectator's table. Call them where a new way to move the view is added. |

## Type tests and casts

| Helper | Header | Use |
|---|---|---|
| `RTTI_Is_Foot(rtti)` | `rtti.hh` | True for `RTTI_UNIT`, `RTTI_INFANTRY` and `RTTI_AIRCRAFT`, the only `FootClass` types. `Is_Foot()` is this test on `Fetch_RTTI()`. |
| `As_FootClass()`, `As_UnitClass()`, `As_InfantryClass()`, `As_AircraftClass()`, `As_BuildingClass()`, `As_TechnoClass()` | `abstract.h` | The checked cast from an `AbstractClass`, through `Fetch_RTTI()` instead of `dynamic_cast`. They return NULL for anything else. Use them for a type test on a hot path. |
| `Locomotor_As<T>(locomotion)` | `loco.h` | The locomotor as `T` when its exact type is `T`, for a final locomotor class such as `JumpjetLocomotionClass`. |
| `Piggyback_Of(locomotion)` | `ipiggy.h` | The `IPiggyback` side of a locomotor, or null, without a `dynamic_cast`. A locomotor class that adds `IPiggyback` overrides `LocomotionClass::As_Piggyback`. |
| `RTTI_CROSSCHECK(agrees)` | `rtti.hh` | In a Debug build, or with `OPENTS_RTTI_CROSSCHECK`, counts a call and logs a disagreement between a fast type test and the `dynamic_cast` it replaced. Counts go to `rtti_crosscheck.txt`. |

## Mode and state queries

| Helper | Header | Use |
|---|---|---|
| `Is_Watching_Match()`, `Spectator_View_On()` | `watchview.h` | Whether this machine only watches the match on screen (a Spectator's seat, or a replay playing), and whether the spectator interface stands in place of the build panel. |
| `View_House()`, `Is_View_House(house)`, `View_Sees_All()`, `View_Has_Mapped(cell)`, `View_Sees_Cell(cell)`, `View_Cell_Shadow(cell, fog)`, `techno->Is_Owned_By_View()` | `watchview.h`, `techno.h` | Whose shroud, fog and sensors the screen shows: the player a watcher chose, else the local player. For drawing, the radar, the pointer and sounds, never for the simulation. |
| `Hud_Draws_Build_Panel()`, `Hud_Text_Top(row)` | `hud.h` | Whether the code draws the modern build panel, and the row the text at the top left starts at, below a spectator's table. |
| `AutoTest_Active()` | `autotest.h` | An unattended test run. |
| `Spawner_Is_Active()`, `Spawner_Is_Requested()` | `spawner.h` | Whether the game was started by the spawner. |
| `Replay_Is_Playing()` | `replay.h` | A replay is playing back. |
| `Replay_Skip_Ahead(seconds)`, `Replay_Skip_To(seconds)`, `Replay_Is_Skipping()`, `Replay_Cancel_Skip()`, `Replay_Can_Go_Back()` | `replay.h` | Skips in a replay, ahead or back, and tells why it cannot. |
| `Build_Save_File(file, description)`, `Restore_Save_File(file)`, `SaveFileClass::Pack`, `SaveFileClass::Unpack` | `saveload.h`, `savefile.h` | The state of the running game in memory and back again, without a file. `Object_Order_Copy()` and `Object_Order_Put_Back()` (`tracker.h`) and `Map.Copy_Subzones()` give the parts of the state that follow the course of the match; a save holds both. `Watch_Stats_Copy()` and `Beacons.Copy()` carry what a save does not hold. |
| `MatchTimeClass`, `Parse_Match_Time(text)` | `matchtime.h` | The match time of a frame and the frame of a match time when the frame rate changes on the way; and the seconds of a time a person typed (`12`, `12:30`, `1:02:05`). `Watch_Clock_Text` writes such a time. |
| `Session.Has_Peers()` | `session.h` | The match is played against other machines. False while a replay of a network match plays, although `Session.Type` still says LAN or online. Ask this before any use of `Ipx` or a wait for other players, and `Session.Type` for a rule of the match. |
| `Shellmap_Running()`, `Shellmap_In_Scope()`, `Shellmap_Silent()` | `shellmap.h` | The menu battle is loaded, its session state is swapped in, and its sounds are off. |
| `Modern_Interface()` | `hud.h` | The modern panel interface is on. |
| `Map_Under_Hud()`, `Classic_Hud_Floats()` | `hud.h` | The map takes the whole screen with the interface over it: in the modern style, or while the classic sidebar or command strip floats because the framework is on and its settings are not the defaults. |
| `UIHudLinesClass` | `ui/hud/uihudlines.h` | A HUD document of a few lines of text placed at its element's anchor, such as the timers and the ShowFPS counts: a subclass gives `Lines`. `UI_Hud_Pixels(frames, scale)` in `uihud.h` makes the CSS length of a length in frames. |
| `Hud_Message_Size_Percent()`, `UI_Hud_Message_Char_Width(code)` | `hudlayout.h`, `ui/hud/uihud.h` | The size the messages take in percent of the interface scale (the `MessageSize` option with Auto worked out), and the width the message document draws a character at, 0 while no document is up. Wrap a message line by the second, since the document's font is wider than the game's. |
| `Hud_Drawn_Place(id)`, `Hud_Takes_Click_At(point)`, `Hud_Tip_Box(tip, point)` | `hudlayout.h` | An element as the old code draws it now (the player's settings apply only with `HudFramework=yes`), whether an element that takes clicks holds a frame point, and the box of the element whose tooltip rule is `tip` and holds it. |
| `Hud_Panel_Place()`, `Hud_Strip_Place()`, `Hud_Credits_Place()`, `Hud_Panel_Input_Point(point)`, `Hud_Panel_Shown_Rect(rect)`, `Hud_Strip_Shown_Rect(rect)`, `Hud_Tooltip_Shown_Rect(id, rect)` | `hud.h` | The modern build panel, or the classic sidebar, the classic command strip and the classic credits, where the screen shows them and where their gadgets are laid out, which differ while their documents move, scale or hide them, as a list of pieces (with `HudSeparateParts`, each part shown on its own is a piece); a screen point as the gadgets take it; a gadget's rectangle where the screen shows it, and a tooltip's box by the id of its region. Read a mouse point through `Hud_Panel_Input_Point` before testing it against a panel, sidebar or command strip gadget. |
| `HudLayoutClass::Moved_Parts()`, `Panel_Frames(moved)`, `Part_Frame(part)`, `Docked(id)`, `Hud_Panel_Parts()` | `hudlayout.h` | The build panel's parts that `HudSeparateParts` lets the player move: which are out of the panel, the frames the panel is drawn with (one round each run of parts left in it, one round each part out of it), a part's own frame, and where an element stands while every part is in the panel, which is where its gadgets stay. |
| `Hud_Scale_Percent()`, `Hud_Scale_Set(percent)`, `Map.Radar_Shape(width, height)` | `hudlayout.h`, `radar.h` | The HUD size in percent (`HudScale`, or the value the Interface page previews), which the layout multiplies into the `Scale` of the elements marked `FollowsHudScale`; and the shape of the radar picture that the modern radar box takes (`HudLayoutInput::MapWidth` and `MapHeight`). |
| `Hud_Rect_Mapped(rect, from, to)` | `hudlayout.h` | A rectangle inside `from` moved and scaled as `from` would be to become `to`. |
| `Hud_Icon_File(name, extension, request)` | `hud.h` | The file of an interface icon sheet for the player's side, with the `~T` hue request the picture loader (`UI_Load_Image`) and the shape loader both read. A request such as `~H42` asks the picture loader for the sheet resized to 42 pixels high, made from the `-large` file beside it ([INGAME_UI.md](INGAME_UI.md#icon-sheets)); any picture name takes it. |
| `UI_Hud_Unit(scale)`, `Hud_Header_Rect(layout)` | `ui/hud/uihud.h`, `hud.h` | The CSS length of one frame pixel in whole window pixels, which a HUD document sets as the font size of its chrome so the rules' em lengths are whole pixels; and the strip behind the build panel's top row of buttons. |
| `Hud_Place(id)`, `HudLayoutClass`, `Hud_Effective_Settings(id)`, `HudLayoutClass::Look(id)`, `Hud_Takes_Settings(id, modern)`, `Hud_Classic_Credits_Slot(sidebar, frame_height)` | `hudlayout.h` | Where an in-game interface element stands, from the HUD element table, with the player's settings and any preview. `Look` gives the opacity and visibility an element is shown with, its parents' included. `Hud_Takes_Settings` tells whether an element takes settings in an interface style, and `Hud_Classic_Credits_Slot` gives the sidebar's top rows that the credits' document shows. Build one `HudLayoutClass` per frame when several elements are needed; see [INGAME_UI.md](INGAME_UI.md#hud-framework). |
| `Hud_Layout_Presets()` | `hudlayout.h` | The layouts the Interface page offers as presets: an interface style with every element at its defaults. |
| `Hud_Element_Label(id)`, `Hud_Settable_Elements()`, `Hud_Setting_Rows(id)`, `Hud_Framework_On()`, `Hud_Settings_Ignored_Reason(id, modern, framework)` | `hudlayout.h`, `hudsettings.h` | What a settings page needs of the HUD element table: an element's label, the elements that take settings, the registry rows of an element's settings, whether the framework is on with any preview, and why an element's settings do nothing. `Hud_Settings_Set(id, settings)` and `Hud_Framework_Set(on)` keep new values and drop the previews of them. The Interface page ([INGAME_UI.md](INGAME_UI.md#the-interface-page)) is built from them. |
| `UI_Hud_Move_Along_Axis(start, length, delta, extent, lines)`, `UI_Hud_Screen_Lines(extent, vertical)`, `UI_Hud_Moved_Along_Axis(start, length, delta, extent, snap)` | `ui/screens/hudsettings/uihudsettings.h` | The offset change that moves a box by a wanted amount along one axis, lined up with the nearest of the lines given (the screen's edges and centre, or the edges of other boxes) within 6 units of a screen line or 4 of another box's and kept partly on screen, with the line it lined up with; the screen's three lines; and the same with only the screen's lines. |
| `MPMode_Is_Cooperative()` | `mpmode.h` | The running match is Cooperative. |
| `house->Player_View()`, `house->Is_Player_View()`, `house->Is_Ally_Of_Player_View()` | `house.h` | The human seat whose view a house feeds, and whether it is one or is allied with one. Every copy of a network game gives the same answers, unlike `PlayerPtr` or `Is_Player_Control()`, so use these in game logic that changes a house's shroud. |
| `house->Owned_Count(type)`, `house->Active_Count(type)` | `house.h` | How many objects of a type the house owns, in limbo or not and Insignificant ones included, or how many it has out of limbo. Each is one counter read, so use them instead of walking `Technos`. |
| `building->Is_Powered_On()`, `house->Has_Working_Building(types)` | `building.h`, `house.h` | Whether a structure is switched on, powered and neither being built nor sold, and whether a house owns such a structure of one of the listed types. |
| `tag->Has_Event(event)` | `tag.h` | Whether a trigger on the tag waits on the event. Offer a new event only to tags that wait on it, so other triggers spring as before. |
| `AdvancedAIForces::Takes_Orders(house, techno)` | `advancedai/forces.h` | Whether an object of the house is on the map and does what it is told. |
| `AdvancedAIForces::Worth_Of(soldiers)`, `Force_Of(soldiers)`, `Middle_Of(soldiers)`, `Count_Near(soldiers, cell, radius)`, `Known_Army_Worth(knowledge)` | `advancedai/forces.h` | Worth, make-up, middle and number of a group of units, and the worth of the enemy army Tactician knows of. |
| `AdvancedAIBlasts::Is_Unwise(shooter, target)` | `advancedai/blast.h` | Whether an area shot would take more from the shooter's own side than the target is worth. |
| `Phobos_Team_Leader(team)`, `Phobos_Is_Available(techno)`, `Phobos_Near_Distance(team)` | `phobosteamtarget.h` | The member that picks a team's targets, whether an object can act on the map, and the distance that counts as near. |

## Client settings

| Helper | File | Use |
|---|---|---|
| `Setting<Owner>`, `Settings_Load`, `Settings_Save`, `Settings_Reset` | `settingregistry.h` | One declaration per `RA2MD.INI` key. [SETTINGS.md](SETTINGS.md) describes how to add one. |
| `Option_Settings()` | `optionsettings.h` | The declared settings of `OptionsClass`. |
| `Option_Setting_Pages()`, `SettingPage` | `optionsettings.h`, `settingregistry.h` | The settings pages made only of declared rows, in tab order. |
| `UI_Declared_Page(settings, page, owner)` | `ui/screens/settingspage/uisettingspage.h` | Builds one declared page's rows with the owner's values, for the generic page's presenter. |
| `UI_Settings_Tab_Bar(pages, offered)`, `UI_Settings_Declared_Tab(index)`, `UI_Tab_Bit(tab)` | `ui/uisettingshost.h`, `ui/uiscreen.h` | The Settings tab bar (built-in tabs, then declared pages), a declared page's tab number, and a tab's bit in an offered mask. |
| `UI_Setting_Rows`, `UI_Setting_Rows_Refresh`, `UI_Setting_Row_Execute`, `UI_Setting_Rows_Reset`, `UI_Setting_Rows_Changed`, `UI_Setting_Rows_Apply`, `UI_Setting_Rows_Set_Outside` | `ui/uisettingrows.h` | The rows a page builds from declarations, with their greying and pending values. `SettingPresetChoice` rows set several rows at once, including rows the page draws by hand (`UISettingOutsideRows`), and `.Fold` hides rows behind a button ([SETTINGS.md](SETTINGS.md#folds-and-presets)). |
| `UI_Rml_Setting_Rows_Bind(model, name, rows)` | `ui/rml/rmlsettingrows.h` | Binds the rows for a page's markup. |
| `UI_Rml_Show_Selection(document, id)` | `ui/rml/rmlsettingrows.h` | Keeps a drop-down's shown text with its chosen option after the presenter moved the option. |
| `UI_Lobby_Mode_Label`, `UI_Lobby_Mode_Tip`, `UI_Net_Fill_Lobby` | `ui/uilobbyrows.h`, `ui/screens/netlobby/uinetlobby.h` | A mode list with its unplayable modes disabled and the line under it, shared by the CnCNet room and the LAN lobby. |
| `Lobby_Map_Name`, `Mod_Lobby_Map_Name` | `lobbymodes.h`, `modlobby.h` | The one format a lobby shows a map's name in. |
| `LobbyDeclarationsClass::Layout(mode, file)`, `LobbyLayoutType`, `Mod_Lobby_Session_Layout()` | `lobbymodes.h`, `modlobby.h` | The seats a mode and a co-op or challenge map fix (computer seats, barred countries and colors, locked teams and starts). The skirmish and LAN lobbies, the CnCNet room and the house assignment read it (LOBBY_MODES.md). |
| `HouseClass::Is_Coop_Partner()`, `Mod_Lobby_Is_Person_Start(start)` | `house.h`, `modlobby.h` | The computer plays a seat that a mod's co-op or challenge map keeps for a person; whether a start is such a seat's, in any kind of session. |
| `Computer_AI_Name(ai)`, `Computer_AI_Key(ai)`, `Computer_AI_From_Key(key, fallback)`, `Computer_AI_From_Number(number)` | `computerai.h` | The word a player sees for a Computer AI choice, and the word and the number for it in rules, launch files, logs and room messages (`Classic`, `Improved`, `Advanced`). An unknown number gives Classic. |
| `HouseClass::Can_Build_By_The_Rules(type)` | `house.h` | Whether a house may start an object under the prerequisites and build limits a person has. `Can_Build` does not hold a computer player to them. |
| `KnowledgeClass` (`Sightings()`, `Looked_At(cell)`) | `advancedai/knowledge.h` | What an advanced computer player has seen of its enemies. Its decisions read this and never the enemies' objects. |
| `AdvancedAIRoles::Damage_Rate`, `Has_Role`, `Trade_Value`, `Odds` | `advancedai/roles.h` | What a type is good for and how two forces compare, from the types' weapons alone. |
| `HomeGroundClass` (`Survey(house)`, `Is_Lane`, `Is_Free`, `Free_Near`, `Open_Place_Near`) | `advancedai/homeground.h` | Which ground around a base must stay clear for harvesters and for what leaves the factories, and where near a cell a group has room. Call `Survey` first. |
| `ComputerAIChoiceType` (`For_Seat(seat)`, `To_Text()`, `From_Text(text)`) | `computerai.h` | The Computer AI of a whole match: one value for all computer players, and a seat's own where it differs. The text is what the rooms send. |
| `ComputerAIChoiceType` (`Style_For_Seat(seat)`, `Set_Style(seat, style)`), `Play_Style_Choice(number)`, `Play_Style_Choice_Key(choice)`, `Play_Style_Choice_From_Key(key)`, `Play_Style_Drawn(choice, seed, seat)` | `computerai.h`, `advancedai/style.h` | The playing style chosen for a seat of the advanced AI, as a number with -1 for Random, its word, and the style a match plays. The draw takes nothing from the game's random numbers. |
| `Computer_Player_Names(ais)`, `Number_Shared_Names(names)` | `computerai.h` | The names of a lobby's computer players, numbered only where an AI is there more than once. The second numbers any list of names that way. |
| `ComputerSeatType`, `Computer_Seats_Text`, `Computer_Seats_From_Text` | `computerseats.h` | A computer player's level, country, color, team and start as a room keeps and sends them. |
| `Room_Computers()`, `Room_Computers_Take`, `Room_Computers_Add`, `Room_Computers_Remove`, `Room_Computers_Settle` | `roomcomputers.h` | The computer players of a network room, read from and written to the session, and what a map or a mode takes from their choices. LAN and CnCNet. |
| `UIRoomState`, `UI_Room_View`, `UI_Room_Window_Execute`, `UI_Room_Settle_Window`, `UI_Room_Pins`, `UI_Room_Teams` | `ui/screens/room/uiroom.h` | The one screen of skirmish setup, LAN rooms and online rooms (`ui/room.rml`). Each lobby's presenter fills the state and passes the window intents on. |
| `UIRoomSetup`, `UI_Room_Option_Columns`, `UI_Room_Option_Execute`, `UI_Room_Options_Reset`, `UI_Room_Changes` | `ui/screens/room/uiroom.h` | The match options of a room: their rows in the options window, a change, Defaults, and the list of what differs. A new option is one entry of `RoomOptions`. |
| `UI_Room_Read_Session`, `UI_Room_Write_Session` | `ui/screens/room/uiroomdlg.h` | Those options read from the session and the rules, and written back. |
| `Mod_Lobby_Settle_Computers`, `UI_Net_Show_Layout`, `UI_Net_Bar_Sides`, `LobbyLayoutType::First_Side` and `First_Color` | `modlobby.h`, `ui/screens/netlobby/uinetlobby.h`, `lobbymodes.h` | The computer count and level a co-op map gives a session, its locked rows and barred countries in a network room, and the first country or color it lets a person take. LAN and CnCNet. |
| `UI_Lobby_Build_Rows`, `UI_Lobby_Take_Rows`, `UI_Lobby_Locked_Tip` | `ui/uilobbyrows.h` | A mod's declared lobby options as setting rows, for the skirmish lobby and the CnCNet room ([LOBBY_MODES.md](LOBBY_MODES.md)). |
| `UINetPlayerRow::Set_Standing(host, ready)` | `ui/screens/netlobby/uinetlobby.h` | The Host, Ready or Not ready status text, with its hover text, for a player row of the LAN room and the CnCNet room. |
| `Mod_Lobby()`, `Mod_Lobby_Network()`, `Mod_Lobby_Map_For_Mode`, `Mod_Lobby_Maps_Offered` | `modlobby.h` | The declared lobby of the mods in force for the skirmish lobby or the room, and the map a mode moves a lobby to. |
| `Mission_List_Load(path)`, `Mission_List_Parse(text)`, `Active_Mission_List_File()` | `missionlist.h`, `mods.h` | A mod's CnCNet client mission list (`INI\Battle.ini`, `INI\BattleClient.ini`): the headings, order, names and long descriptions the mission browser groups by, and the file the active mods give. |
| `Mission_Groups_Load(path)`, `Mission_Groups_Parse(text)`, `Active_Mission_Groups_File()`, `Active_Mission_Epilogues()` | `missionlist.h`, `mods.h` | A mod's own grouping of its missions (`INI\MissionGroups.ini`): the headings, the map each mission sits under and the epilogue maps, which the Movies list offers. |
| `UI_Mission_Browser_Paragraphs(text)` | `ui/screens/missionbrowser/uimissionbrowser.h` | Splits a briefing into trimmed paragraphs at its blank lines. |
| `UI_Briefing_Rows(text)` | `ui/screens/briefing/uibriefing.h` | Splits a briefing into its lines, with the objectives marked. |
| `Enum_Name(table, value, fallback)`, `Enum_From_Name(table, text, fallback)` | `nametable.h` | Name of an enum value from a table of file names, and the reverse. Each also takes a `std::span`. |
| `Setting_Screen_Size(size, smallest, fallback)` | `optionsettings.h` | A screen or window size from the settings file, or the fallback when no screen can have it. |
| `Export_Hotkeys(path, keys)`, `Import_Hotkeys(path, keys)` | `init.h` | Write and read a key bindings file. The import returns what is wrong with the file, or empty. |
| `Hotkey_File_Problem(sections, commands)` | `keybindings.h` | The check behind the import, without the game. |

## Release names

| Helper | Header | Use |
|---|---|---|
| `launcher::Parse_Beta`, `launcher::BetaVersionType`, `launcher::Beta_Label` | `tools/launcher/launcher_core.h` | Parse `betaN` and `betaN.M` into major and hotfix, compare them with `<`, and print "Beta N" or "Beta N.M". The launcher, setup and the in-game update panel all use them. |

## Unit-test harnesses

| Helper | Header | Use |
|---|---|---|
| `TestScratch::Folder(name)`, `TestScratch::File(name)`, `TestScratch::Run_Id()` | `tests/testscratch.h` | A scratch folder or file in the temporary folder that only this run of the harness uses. A harness never names a fixed path in the temporary folder, since ctest runs harnesses side by side and agents run ctest at the same time. |

## Local to one file

These are written once, in a `.cpp`, and nothing else can call them. Move one
to a header when a second file needs it.

| Helper | File | Use |
|---|---|---|
| `For_Technos(filter, action)` | `autotest.cpp` | Runs an action on every techno a filter accepts, re-reading the count each pass. |
| `Run_Start_Cell(cell, step, part_of_run)` | `map.cpp` | First cell of a bridge run. |
| `For_Each_Ring_Offset(ring, visit)` | `slaveman.cpp` | Visits the offsets of one square ring. |
| `Find_Type_In(types, name)`, `Type_Name_At(types, id, none)`, `Named_House(name)` | `autotest.cpp` | Look up a techno type by name or ID, or a house by name (including "player"). |
| `Map.Cross_Bridge_Deck(old, new, bridge_height)` | `map.cpp` | Whether one step dropped onto or rose into a bridge deck. |
| `Mount_If_Available(name)`, `Add_CC_Expansion_Mix(name)`, `Add_Disk_Expansion_Mix(name)` | `init.cpp` | Mount a mixfile only when the game can find it. |
| `foot->Step_Locomotor_At_Once()` | `foot.h` | Runs one locomotor step now, so a move just ordered starts in this frame. Safe while a step is running. |
| `foot->Drop_Step()` | `foot.h` | Drops the step a vehicle is part way through and the rest of its path, so it goes on from wherever it is put next. Release the cell it was entering first, with the locomotor's `Mark_All_Occupation_Bits`. |
| `foot->Carry_Locomotor_In_Teleport()` | `foot.cpp` | Gives a foot a teleport locomotor that carries its own, as a chrono warp or a chrono arrival needs; `Begin_Chrono_Warp` and `Begin_Chrono_Arrival` both use it. |
| `Build_Name_Running()`, `Build_Name_Choose(installed, packaged, baked)`, `Build_Display_Text(...)`, `Game_Folder()`, `Install_Record_Build(folder)` | `buildname.cpp` | The release name of the running build ("Beta 35.2") from the install record, an `OPENYR-BUILD.txt` or the baked-in `OPENTS_BUILD_NAME`; the title-menu version text; the folder of `Game.exe`; the install record's build. `Version_Name()` and the update check use them. |
| `uipaint::Draw_Header`, `Draw_Frame`, `Draw_Button`, `Draw_Check`, `Draw_List_Row`, `Draw_Progress`, `Draw_Field`, `Save_Window_Png`, `Cloak_Window`, `Fit_Client_Size`, `Make_Fonts`, `Palette` | `tools/common/ui_paint.cpp` | The setup and the game files window draw in the style of the game's menus with these; use them for any new launcher or setup window, and `Save_Window_Png` with `Cloak_Window` for pictures that must not show on screen. |
| `Start_Waypoint_Count(declared)`, `Pick_Start_Candidate(candidates, held, min_gap)` | `startspots.cpp` | How many numbered starts a map offers, and the open ground furthest from the starts already held, ore first; the same answer on every machine. |
| `Seat_Counts(starts, extra, rules_players, people, humans_only)`, `Open_Ground_Starts(starts, playing)` | `startspots.cpp` | The seats, added seats and computer players a LAN lobby or a CnCNet room offers, and how many players start on open ground. |
| `Random_Map_Side(players, largest)`, `Random_Map_Fits(width, height)`, `Random_Map_Declared_Starts(players)` | `startspots.cpp` | The size table of the random map generator for 2 to 16 players, the engine's limit on a map's width plus height, and the `StartWaypoints` value a random map writes. |
| `CnCNet_Split_Room_Text(channel, command, text, separator, set)`, `CnCNetRoomPiecesReaderClass` | `cncnet/cncnetroom.cpp` | Splits a room message too long for one chat line into numbered pieces and puts the pieces of a set back together in any order. |
| `RelayLinkClass` | `cncnet/relaylink.h` | A stream of bytes each way over datagrams that can be lost, doubled or reordered, with a limit on the rate. It has no socket and no clock of its own, so a test can drive it. |
| `StreamPackerClass`, `StreamUnpackerClass` | `cncnet/streampack.h` | Deflates and inflates a stream piece by piece, each piece readable as soon as it is there. |
| `CnCNetRelayCheckClass` | `ui/screens/cncnetlobby/uicncnetmatch.h` | Whether this machine may use the tunnel somebody named: it waits for the tunnel list and gives the address or the reason not. |
| `CnCNet_Run_Game_Copy(launch, arguments, serve)` | `ui/screens/cncnetlobby/uicncnetmatch.h` | Starts a second copy of the game with a launch file and returns when it ends, and calls `serve` meanwhile. |
| `GameoptRules::Split_Roster`, `RosterReaderClass` | `gameoptrules.h` | Splits a LAN room's player rows that do not fit in one options packet into a second text, and puts the two together at the guest. |
| `Parse_Mod_List(text, list, error)`, `Newest_List(versions)`, `Mod_Matches_Search(mod, query)`, `Classify_Download(name)`, `DownloadWatchType` | `tools/launcher/launcher_content.cpp`, `launcher_modlist.cpp` | Reads the untrusted mod list, picks the newest copy of it, matches a search, and notices the file a browser has finished downloading. |
| `Lobby_Colors_Widen(wide)` | `lobbycolor.cpp` | Makes a launched match offer all 16 lobby colours; a LAN game always does. |
| `Session.Shown_Name(house)` | `session.cpp` | The name of a house for messages and tables; computer players that share a name are numbered. |
| `UI_Hud_Line(text, rgb)` | `ui/hud/uihudlines.cpp` | A line of HUD text on the plate its color needs over light ground. |
| `Outline_Hud_Readout(surface, well)` | `hud.cpp` | A black outline around what is drawn in a money or power well. |
