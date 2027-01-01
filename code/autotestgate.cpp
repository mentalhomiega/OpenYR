/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "autotestgate.h"

#include <unordered_map>

// The class of every step in autotest.cpp's Step_Handlers table. A step missing from all three lists
// is refused in a network game; tests/autotestgate checks that the lists cover the table.

static std::string_view const VIEW_STEPS[] = {
	"cameopcx", "graphic", "lighting", "maphelp", "scenarios", "seatflh", "presentdigest", "drawdigest",
	"gpureplay", "gpucheck", "drawkeycheck", "drawpurecheck", "renderitemcheck", "renderscene", "uploadcheck", "exactvoxelcheck", "exactvoxels", "keptgroundcheck", "keptground", "heldmessagescheck", "heldmessages",
	"maskcheck", "maskprobe", "gpushadowcount", "gpudrawcount", "gpuatlas", "gpuarena", "gpucullcheck", "gpubatchcheck",
	"keptdrawcheck", "drawprobe", "hutaction", "weapons", "weaponkeys", "weaponinfo", "weaponrange", "typedump", "shape",
	"shapechanges", "canbuild", "bridgeoptions", "hotkey", "binding", "scheme", "textcolor", "bind", "camera", "tab", "modes",
	"sidebarbuttons", "planplaces", "radarscan", "housenames", "placement", "placementmarks", "modsig", "findscenario", "hostmap", "stockcheck", "previewtime", "packstate",
	"psoffset", "particlepalette", "triggerlog", "dumpfile", "mixof", "superbar", "sidecounters", "planning",
	"planstate", "select", "selectadd", "selectany", "view", "panview", "windowmove", "windowresize", "windowwheel",
	"shroudhash", "shotlog", "follow", "ini", "speak", "speaknow", "speakas", "stopspeaking", "evalines",
	"evafile", "evatypes", "evavoice", "musicstage", "musicscan", "musicmode", "musiclist", "musicopen", "maps", "inifile", "pcxcameo",
	"truecolour", "truecolourdir", "extract", "exportshape", "exportpal", "versus", "typesounds",
	"cratesounds", "pickable", "helptext", "cellpixel", "previewcell", "radarcell", "overlayradarcolors",
	"dirtyarea", "hoverat", "pips", "pickat", "schemes", "lobbycolors", "detaillog", "cameos", "queuestate",
	"prereqs", "selected", "fullname", "combatfirst", "record", "film", "fps", "sounds", "firelog", "logicailog", "audiocapture",
	"audiodump", "volume", "soundmix", "duckeffects", "playsound", "music", "movie", "radarmovie", "ranking", "skipscore",
	"zoomlevel", "carriedover", "gpumemory", "layercheck", "layerpaint", "layerpainted", "layerdrop", "layerkeep", "gpufallbacks", "devicelost", "devicestate", "minimised", "texturecheck", "mapbuffers",
	"spareplanes", "zoom", "interfacescale", "wheel", "viewstate", "shellmaps", "options", "windowshot",
	"blendshot", "blendprobe", "drawnpath", "windowcompare", "windowdark", "windowred", "laserpin", "glideclock",
	"overlaypresent", "scriptedzoom", "defencerange", "flyingtexts", "insignia", "objectpips", "objectdraw", "sidebarcounters", "supportpowerstab", "cameoplates",
	"supertab", "interfacestyle", "existflags", "tabfit", "sidebarrows", "msgpanel", "superlabel",
	"scriptzoom", "cinematic", "typecrc", "hashparts", "perflog", "perfoverlay", "perfwindow", "slowdraws", "drawstats", "drawevents", "missiontext", "glyphs",
	"showfps", "skiprender", "slowframe", "fpslayout", "fpscolumn", "msgedge", "pace", "paceprobe", "uploadverify", "keyrect",
	"stretchprobe", "hash", "hashcheck", "statecrc", "objectcrcs", "log", "searchdir", "loadshot", "loadsteps", "loadpace", "framedump",
	"typesread", "desynctest", "every", "quit",
	"cameradir", "commandbuttons", "commanddisable", "gpurefuse", "hudart", "hudclasses", "hudfont", "hudframework", "hudlayout", "hudmove", "hudpreview",
	"replayskip", "watchpage", "watchview", "watchmenu", "watchscroll", "watchstats",
	"debugconsole", "debugview", "debugparts", "hudrevert", "hudtexts", "chatshow", "message", "messageboard", "messageclose", "messageedit", "messagelines", "minimap", "panelframes", "panelparts",
	"powerbar", "radaranim", "radarping", "radarbox", "radarwell", "reducemotion", "sidebarstate", "timerlines", "tooltip", "tooltips",
};

static std::string_view const EVENT_STEPS[] = {
	"hutclick", "wpsend", "cursor", "stop", "strikeobj", "groupmove", "groupstrike", "key", "hold", "release", "winkey", "wintype",
	"alliance", "sell", "repairon", "superbarclick", "superbarfire", "poweroff", "rally", "rallyclick",
	"beacon", "primary", "command", "produce", "place", "placeat", "move", "order", "attack", "strike",
	"moveonto", "attackmoveobject", "attackmovecell", "planmove", "planguard", "forceattack", "click", "windowclick", "commandbutton",
	"windowdouble", "windowpress", "windowrelease", "windowcell", "windowobject", "xbutton", "mapclick", "spy", "fire",
	"clickcell", "clickcameo", "cameopress", "rightdrag",
	"hudclick", "huddrag", "windowrightclick", "takeover", "closewindow", "matchsave", "matchload",
};

static std::string_view const STATE_STEPS[] = {
	"aistrike", "pathahead", "cellattack", "wrench", "radial", "radialtype", "canmove", "attackvoice", "exp", "fall", "flash",
	"forceshield", "link", "lose", "paralyze", "tilecells", "shield", "bridge", "bridgecensus", "wallcensus", "clearwalls",
	"bridgearea", "bridgeunit", "bridgeobj", "repairbridge", "bridgehit", "bridgehut", "bridgedecks",
	"concretehit", "bridgefix", "passable", "targetaction", "enemystrike", "enemymove", "cloudcheck",
	"crushcheck", "settarget", "threat", "hutc4", "c4watch", "airborne", "rocket", "spawns", "setammo", "waypoint",
	"wpstate", "padstate", "wpcell", "wpset", "swaim", "speed", "sample", "sampletrace", "sampletarget",
	"samplechanges", "samplevisible", "spawntrack", "sampleprod", "samplevet", "samplesuper", "samplebullets", "sampleslaves",
	"samplecrates", "sampleai", "sampleharvest", "scatter", "chrono", "liveanims", "animcolors", "animkeys", "typeart", "killanims", "landed",
	"vanims", "movesounds", "particles", "veinholes", "treehit", "trees", "randommap", "terrainonore", "terrainat", "terrainstate", "oreslopes", "overlaypack",
	"triggercoverage", "trigaction", "tagactions", "tagevent", "tagtype", "trigactionline", "spyon", "infiltrate", "iq",
	"crate", "crateat", "cratecensus", "occupy", "rank", "veterancy", "credits", "weeds", "levellight", "uimd", "ally", "transfer",
	"beacontext", "savefields", "factories", "psychic", "psychiclines", "produceai", "findpath",
	"enemyfindpath", "cellthreat", "cellwalk", "removecrate", "entergrid", "cmove", "crowd", "hunt", "idle", "givemission", "repairmission",
	"harvestmission", "plantbomb", "plantbombany", "enemybomb", "bombseen", "lineoffire", "embark", "counts", "kills", "missiontimer", "allies",
	"listhouse", "soldierwatch", "loadwatch", "allhunt", "enemies", "threatscan", "neutralstrike", "bunkers", "owners",
	"beams", "lasers", "animemissive", "animpalette", "buildingpalette", "voxelfile", "cell", "gapcells", "offmapcell", "objectpalette",
	"water", "terrain", "raise", "landscan", "enter", "grinder", "teamspy", "unload", "garrisons", "radar",
	"radarall", "radarblip", "stripfill", "spawn", "grantunit", "houseunit", "airraid", "own", "neutral", "enemy", "face",
	"turretface", "pitch", "barrelpitch", "voxelshade", "hurt", "hurtany", "hurtat", "warpout", "cover", "hiddenmarker",
	"reveal", "grant", "supercameo", "enable", "grantai", "chargeai", "timers", "nukeflash", "aimcell",
	"aimpick", "aimattacked", "rules", "reload", "art", "damage", "damageany", "hollow", "rule", "rulevalue", "iniwait", "disguise", "disguiseas", "action",
	"clickon", "hit", "elite", "load", "longsave", "usersettings", "loadgems", "canrepair", "candemolish",
	"overpower", "reaction", "tickedoff", "radarevents", "ruleanims", "canfire", "cloakcell", "blast", "detonate", "shake",
	"screen", "kill", "sinkrow", "ironcurtain", "setlocal", "setglobal", "variables", "anger", "killhouse", "deleteinside",
	"mpainodes", "seat", "killtag", "price", "buildtime", "highcell", "teamini", "reinforce", "runtrigger", "restart",
	"trackers", "detachlists", "triggers", "planes", "inrange", "elevation", "types", "typecounts", "capture",
	"aiscan", "lockscan", "gattling", "animlog", "shroudholes", "tilecheck", "settile", "rallyof", "lift",
	"spots", "airstrike", "mapobjects", "where", "wherewalk", "queued", "canload", "turretcoord", "recoil", "unitrecoil", "rock",
	"heights", "settilt", "statics", "enterprobe", "supers", "tabflash", "ambient", "trails", "ammo", "houses", "killcounts",
	"powerreadout", "country", "census", "count", "owns", "sensors", "partsys", "bullets", "bulletrange", "bulletpalette", "radbeams",
	"radlevel", "quantity", "effects", "effectheld", "seq", "plan", "aisummary", "aiscore", "aiunits", "aiorder", "aiknows", "aistyle", "startcheck", "team", "teamtrace", "damagetrace", "animtrace", "fieldclear", "fielddisarm", "fieldstrike", "fieldstate",
	"buildtrace", "basenodecell", "teams", "banims", "banimstate", "poweronline", "bshape", "bshadow", "infstate", "unitstate",
	"rockerlink", "playanim", "animon", "forgetarmors", "blackout", "emp", "defeat", "giveup", "houseobjects", "shortgame", "computerai", "aidefense", "airteams", "groundteams", "losslog", "matchoptions",
	"observer", "anims", "alphashapes", "leftovers", "selectowners", "wall", "ewall", "holdmove", "dump", "lansession", "orphanload", "sceneheight", "statedump", "globals", "saveparts", "savetime",
	"gamespeed", "speedorder", "classicspeeds", "framelength", "syncrec", "stall", "stallbusy", "loadstall", "exitstall", "rounding",
	"skipids", "ordercount", "loseorders", "desynccontinue", "oldsave", "refusedload", "campaign", "receivemap", "timedsave", "loadfile", "missionsave", "savetrip", "smudgeline",
};


static std::unordered_map<std::string_view, AutoTestStepClass> const & Step_Classes(void)
{
	static std::unordered_map<std::string_view, AutoTestStepClass> const classes = [] {
		std::unordered_map<std::string_view, AutoTestStepClass> table;
		for (std::string_view const name : VIEW_STEPS) {
			table.emplace(name, AutoTestStepClass::VIEW);
		}
		for (std::string_view const name : EVENT_STEPS) {
			table.emplace(name, AutoTestStepClass::EVENT);
		}
		for (std::string_view const name : STATE_STEPS) {
			table.emplace(name, AutoTestStepClass::STATE);
		}
		return(table);
	}();
	return(classes);
}


bool AutoTest_Step_Class(std::string_view command, AutoTestStepClass & step_class)
{
	auto const & classes = Step_Classes();
	auto const found = classes.find(command);
	if (found == classes.end()) {
		return(false);
	}
	step_class = found->second;
	return(true);
}


bool AutoTest_Step_Refused(std::string_view command, bool network_game, bool peers_run_harness)
{
	if (!network_game || peers_run_harness) {
		return(false);
	}
	AutoTestStepClass step_class;
	return(!AutoTest_Step_Class(command, step_class) || step_class == AutoTestStepClass::STATE);
}
