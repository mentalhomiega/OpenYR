"""
Layer-1 INI key extractor.

Reads the game source and produces a machine-readable database of every INI key
the engine actually looks up: its name, the file and section it lives in, its
value type, a non-authoritative omission candidate, and which object types it applies to.

The output is deliberately MODDER-FACING. Member names, source line numbers and
class names are recorded for validation and provenance only; the renderer is
expected to drop them from published pages.

Usage:
    python manual/tools/extract.py --report
    python manual/tools/extract.py --out <dir>
"""

import os
import re

import json

import section_selectors


def _yaml():
    """pyyaml, imported on demand.

    Only --show and --out serialize, and pyyaml is not installed everywhere. A
    module-scope import made --report and --show fail outright with
    ModuleNotFoundError, which is how the field-comment pass found this: an agent
    documenting animtype.h could not read the INI facts for its members and had to
    re-derive them from Read_INI by hand.
    """
    import yaml
    return yaml

CODE_DIR = os.path.join(os.path.dirname(__file__), "..", "..", "code")
CODE_DIR = os.path.normpath(CODE_DIR)

# Curated verdicts for keys with more than one meaning; survives regeneration
# because the extractor merges it in rather than storing verdicts in its own
# output. See the file's own header comment for the format.
ADJUDICATIONS_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                  "..", "data", "adjudications.yaml")


# ---------------------------------------------------------------------------
# Modder-facing vocabulary
# ---------------------------------------------------------------------------

# Which INI file an accessor receiver reads from. The generic "ini" receiver
# is resolved from the concrete caller context when one is available.
INI_FILES = {
    "ini": None,            # the file passed in -- resolved per class, see TYPE_FILE
    "ArtINI": "art.ini",
    "art": "art.ini",
    "ConfigINI": "ra2md.ini",
    "FSRuleINI": "firestrm.ini",
    "RuleINI": "rules.ini",
    "AI_INI": "ai.ini",
}

# Accessor suffix -> modder-facing value type.
VALUE_TYPES = {
    "Bool": "boolean",
    "Int": "integer",
    "Float": "floating point",
    "Double": "floating point",
    # The readers of phobosbuilding.cpp, which keep a missing key apart from any value.
    "Switch": "boolean",
    "Number": "integer",
    "Decimal": "floating point",
    "String": "string",
    # Get_Point and Get_Offset are overloaded on the default's type, so the
    # accessor suffix alone cannot tell a two- from a three-component read.
    # These are the two-component forms; POINT_DIMENSIONS promotes a read whose
    # default resolves to a three-component member.
    "Point": "point (x,y)",
    "Offset": "offset (x,y)",
    "Rect": "rectangle (x,y,w,h)",
    # Get_Lepton parses the authored value in cells (fractions allowed) and
    # stores it multiplied out to leptons, so the modder-facing unit is cells.
    "Lepton": "distance (cells)",
    "VocType": "sound",
    "VocType_List": "list of sounds",
    "VoxType": "EVA speech",
    "VQType": "movie",
    "RGBClass": "color (R,G,B)",
    "IntList": "list of integers",
    "ArmorType": "ArmorType",
    "CategoryType": "CategoryType",
    "PipScaleType": "PipScaleType",
    "BSizeType": "BSizeType",
    "SuperWeaponType": "SuperWeaponType",
    "TheaterType": "TheaterType",
    "HousesType": "HouseType",
    "RTTIType": "RTTIType",
    "SpeedType": "SpeedType",
    "MPHType": "speed",
    "Side": "Side",
    "ClassID": "Locomotor class identifier",
    "Owners": "list of HouseTypes",
    "Scheme_Index": "color scheme",
    "BuildingType_List": "list of BuildingTypes",
    "Foot_Type": "UnitType, InfantryType or AircraftType",
    "Entry": "string",
    "TextBlock": "text",
    "UUBlock": "binary block",
    "PKey": "public key",
    "Unique_ID": "unique id",
    "Floater_Gravity": "floating point",
    "Speed_Accum": "floating point",
    "Number_Of_Drives": "integer",
    "Color": "color",
    "Color_Scheme": "color scheme",
    "Mission_List": "list of missions",
    "Sequence_List": "list of infantry sequences",
    "Land_Types": "list of land types",
}

# Common C++ section expressions. Reader-specific variables are classified by
# each GLOBAL_UNITS/ADAPTER_UNITS row; nothing unrecognized reaches generated
# output.
SECTION_KINDS = {
    "Name()": section_selectors.identifier("object-type"),
    "IniName": section_selectors.identifier("object-type"),
    "GraphicName": section_selectors.image(),
    "Graphic_Name()": section_selectors.image(),
}

# Concrete type classes -> the modder-facing name for the group they belong to.
CONCRETE_TYPES = {
    "AircraftTypeClass": "AircraftType",
    "BuildingTypeClass": "BuildingType",
    "InfantryTypeClass": "InfantryType",
    "UnitTypeClass": "UnitType",
    "AnimTypeClass": "AnimType",
    "BulletTypeClass": "BulletType",
    "ParticleTypeClass": "ParticleType",
    "ParticleSystemTypeClass": "ParticleSystemType",
    "SmudgeTypeClass": "SmudgeType",
    "TerrainTypeClass": "TerrainType",
    "VoxelAnimTypeClass": "VoxelAnimType",
    "OverlayTypeClass": "OverlayType",
    "IsometricTileTypeClass": "IsometricTileType",
    "WarheadTypeClass": "WarheadType",
    "WeaponTypeClass": "WeaponType",
    "SuperWeaponTypeClass": "SuperWeaponType",
    "HouseTypeClass": "HouseType",
    "TeamTypeClass": "TeamType",
    "TaskForceClass": "TaskForce",
    "ScriptTypeClass": "ScriptType",
    "TriggerTypeClass": "TriggerType",
    "TagTypeClass": "TagType",
    "AITriggerTypeClass": "AITriggerType",
    "TiberiumClass": "Tiberium",
    "CampaignClass": "Campaign",
    "SideClass": "Side",
    "TheaterClass": "Theater",
}

# Which file a given concrete type is read from, when the accessor receiver is
# the generic `ini` parameter.
TYPE_FILE = {
    "AnimTypeClass": "art.ini",
    "IsometricTileTypeClass": "art.ini",
    "TeamTypeClass": "ai.ini or map file",
    "TaskForceClass": "ai.ini or map file",
    "CampaignClass": "battle.ini",
}
DEFAULT_TYPE_FILE = "rules.ini"


# Every direct Read_INI dispatch in RulesClass::Objects.  The collection or
# local pointer identifies the concrete reader; the argument at the call site
# identifies the INI database passed through that reader's inheritance chain.
# Keeping the complete method inventory here makes a new, removed, duplicated,
# or renamed dispatch fail extraction instead of silently changing inherited
# applicability.
RULES_OBJECTS_LOADERS = {
    'HouseTypes': 'HouseTypeClass',
    'Sides': 'SideClass',
    'SuperWeaponTypes': 'SuperWeaponTypeClass',
    'AnimTypes': 'AnimTypeClass',
    'BuildingTypes': 'BuildingTypeClass',
    'AircraftTypes': 'AircraftTypeClass',
    'UnitTypes': 'UnitTypeClass',
    'InfantryTypes': 'InfantryTypeClass',
    'Weapons': 'WeaponTypeClass',
    'BulletTypes': 'BulletTypeClass',
    '::Warheads': 'WarheadTypeClass',
    'TerrainTypes': 'TerrainTypeClass',
    'SmudgeTypes': 'SmudgeTypeClass',
    'OverlayTypes': 'OverlayTypeClass',
    'ParticleTypes': 'ParticleTypeClass',
    'ParticleSystemTypes': 'ParticleSystemTypeClass',
    'VoxelAnimTypes': 'VoxelAnimTypeClass',
    'Tiberiums': 'TiberiumClass',
    'miss': 'MissionControlClass',
}

RULES_OBJECTS_READ_RE = re.compile(
    r'(?P<target>(?:::)?[A-Za-z_]\w*)'
    r'(?:\s*\[[^\]]+\])?\s*->\s*Read_INI\s*\(\s*'
    r'(?P<receiver>[A-Za-z_]\w*)\s*\)'
)


# Keys whose names are BUILT at run time. Discovery follows string literals, so
# a formatted name has no literal to find and the settings would be missing
# from the catalog entirely rather than merely misclassified.
#
# This is a declared supplement rather than a general format-string parser.
# UnitTypeClass::Read_INI formats "BurstDelay%d" once per element of
# BurstDelay[], and TechnoTypeClass::Read_INI formats its numbered weapon list
# and gattling stages, counting from 1. Both the formatting call and the read
# are matched below, so a change to either fails extraction instead of
# publishing keys the engine no longer looks up.
def _numbered(names, count, start=1):
    return [names % (start + i) for i in range(count)]


# BuildingTypeClass::Read_Anim_Slots_INI reads the same settings for every
# animation slot of a building's art, from keys that start with the slot's name.
ANIM_SLOT_KEYS = (
    "ActiveAnim",
    "ActiveAnimTwo",
    "ActiveAnimThree",
    "ActiveAnimFour",
    "SuperAnim",
    "SuperAnimTwo",
    "SuperAnimThree",
    "SuperAnimFour",
    "SpecialAnim",
    "SpecialAnimTwo",
    "SpecialAnimThree",
    "SpecialAnimFour",
    "LowPower",
    "SuperLowPower",
    "ProductionAnim",
    "IdleAnim",
    "PreProductionAnim",
)
ANIM_SLOT_NAMES = {"": "Anim", "Damaged": "AnimDamaged", "Garrisoned": "AnimGarrisoned"}
ANIM_SLOT_SETTINGS = {
    "X": ("Location.X", "Int"),
    "Y": ("Location.Y", "Int"),
    "ZAdjust": ("ZAdjust", "Int"),
    "YSort": ("YSort", "Int"),
    "Powered": ("Powered", "Bool"),
    "PoweredLight": ("PoweredLight", "Bool"),
    "PoweredEffect": ("PoweredEffect", "Bool"),
    "PoweredSpecial": ("PoweredSpecial", "Bool"),
}


def _anim_slot_read(ending, member, suffix, read):
    return {
        "format": r'key\("%s"\)' % ending,
        "read": read,
        "keys": [slot + ending for slot in ANIM_SLOT_KEYS],
        "receiver": "ArtINI",
        "suffix": suffix,
        "section_expr": "Graphic_Name()",
        "member": "AnimData." + member,
        "value_type": VALUE_TYPES[suffix],
        "default_expr": "data." + member,
    }


ANIM_SLOT_READS = [
    _anim_slot_read(ending, member, "String",
                    r'Read_Art_Name\s*\(\s*Graphic_Name\(\)\s*,\s*key\("%s"\)\s*,'
                    r'\s*data\.%s\s*\)' % (ending, member))
    for ending, member in ANIM_SLOT_NAMES.items()
] + [
    _anim_slot_read(ending, member, suffix,
                    r'data\.%s\s*=\s*ArtINI\.Get_%s\s*\(\s*Graphic_Name\(\)\s*,\s*key\("%s"\)\s*,'
                    r'\s*data\.%s\s*\)' % (re.escape(member), suffix, ending, re.escape(member)))
    for ending, (member, suffix) in ANIM_SLOT_SETTINGS.items()
]


COMPUTED_KEY_READS = {
    ("builtype.cpp", "BuildingTypeClass"): ANIM_SLOT_READS,
    ("unittype.cpp", "UnitTypeClass"): [
        {
            "format": r'sprintf\s*\(\s*buf\s*,\s*"BurstDelay%d"\s*,\s*i\s*\)',
            "read": r'BurstDelay\[i\]\s*=\s*ini\.Get_Int\s*\(\s*Name\(\)\s*,'
                    r'\s*buf\s*,\s*BurstDelay\[i\]\s*\)',
            "keys": ["BurstDelay0", "BurstDelay1", "BurstDelay2", "BurstDelay3"],
            "receiver": "ini",
            "suffix": "Int",
            "section_expr": "Name()",
            "member": "BurstDelay",
            "value_type": "integer",
            "default_expr": "BurstDelay[i]",
        },
    ],
    ("techtype.cpp", "TechnoTypeClass"): [
        {
            "format": r'sprintf\s*\(\s*buf\s*,\s*"Weapon%d"\s*,\s*i\s*\+\s*1\s*\)',
            "read": r'(?<!Elite)Weapons\[i\]\.Weapon\s*=\s*TGet_Class\s*\(\s*ini\s*,\s*Name\(\)\s*,'
                    r'\s*buf\s*,\s*Weapons\[i\]\.Weapon\s*\)',
            "keys": _numbered("Weapon%d", 18),
            "receiver": "ini",
            "suffix": "Class",
            "section_expr": "Name()",
            "member": "Weapons",
            "value_type": "class",
            "default_expr": "Weapons[i].Weapon",
        },
        {
            "format": r'sprintf\s*\(\s*buf\s*,\s*"EliteWeapon%d"\s*,\s*i\s*\+\s*1\s*\)',
            "read": r'EliteWeapons\[i\]\.Weapon\s*=\s*TGet_Class\s*\(\s*ini\s*,\s*Name\(\)\s*,'
                    r'\s*buf\s*,\s*EliteWeapons\[i\]\.Weapon\s*\)',
            "keys": _numbered("EliteWeapon%d", 18),
            "receiver": "ini",
            "suffix": "Class",
            "section_expr": "Name()",
            "member": "EliteWeapons",
            "value_type": "class",
            "default_expr": "EliteWeapons[i].Weapon",
        },
        {
            "format": r'sprintf\s*\(\s*buf\s*,\s*"Stage%d"\s*,\s*i\s*\+\s*1\s*\)',
            "read": r'WeaponStage\[i\]\s*=\s*ini\.Get_Int\s*\(\s*Name\(\)\s*,'
                    r'\s*buf\s*,\s*WeaponStage\[i\]\s*\)',
            "keys": _numbered("Stage%d", 6),
            "receiver": "ini",
            "suffix": "Int",
            "section_expr": "Name()",
            "member": "WeaponStage",
            "value_type": "integer",
            "default_expr": "WeaponStage[i]",
        },
        {
            "format": r'sprintf\s*\(\s*buf\s*,\s*"EliteStage%d"\s*,\s*i\s*\+\s*1\s*\)',
            "read": r'EliteStage\[i\]\s*=\s*ini\.Get_Int\s*\(\s*Name\(\)\s*,'
                    r'\s*buf\s*,\s*EliteStage\[i\]\s*\)',
            "keys": _numbered("EliteStage%d", 6),
            "receiver": "ini",
            "suffix": "Int",
            "section_expr": "Name()",
            "member": "EliteStage",
            "value_type": "integer",
            "default_expr": "EliteStage[i]",
        },
        {
            "format": r'sprintf\s*\(\s*buf\s*,\s*"Weapon%dFLH"\s*,\s*i\s*\+\s*1\s*\)',
            "read": r'(?<!Elite)Weapons\[i\]\.FireFLH\s*=\s*ArtINI\.Get_Point\s*\(\s*Graphic_Name\(\)\s*,'
                    r'\s*buf\s*,\s*Weapons\[i\]\.FireFLH\s*\)',
            "keys": _numbered("Weapon%dFLH", 18),
            "receiver": "ArtINI",
            "suffix": "Point",
            "section_expr": "Graphic_Name()",
            "member": "Weapons",
            "value_type": "point (x,y,z)",
            "default_expr": "Weapons[i].FireFLH",
        },
        {
            "format": r'sprintf\s*\(\s*buf\s*,\s*"EliteWeapon%dFLH"\s*,\s*i\s*\+\s*1\s*\)',
            "read": r'EliteWeapons\[i\]\.FireFLH\s*=\s*ArtINI\.Get_Point\s*\(\s*Graphic_Name\(\)\s*,'
                    r'\s*buf\s*,\s*Weapons\[i\]\.FireFLH\s*\)',
            "keys": _numbered("EliteWeapon%dFLH", 18),
            "receiver": "ArtINI",
            "suffix": "Point",
            "section_expr": "Graphic_Name()",
            "member": "EliteWeapons",
            "value_type": "point (x,y,z)",
            "default_expr": "Weapons[i].FireFLH",
        },
    ],
}


# Missile flight settings are read by one helper, RulesClass::RocketTypeStruct::Read,
# that builds each key name from a prefix at run time. Discovery follows string
# literals, so each call of the helper stands for the helper's keys with the
# prefix put in front. The receivers below are the helper's only callers; one
# that appears more or fewer than once fails extraction.
ROCKET_HELPER = re.compile(r"\bRulesClass::RocketTypeStruct::Read\s*\(")
ROCKET_RECEIVERS = ("V3Rocket", "DMisl", "CMisl", "MissileFlight")
ROCKET_CALL_RE = re.compile(
    r"\b(?P<recv>" + "|".join(ROCKET_RECEIVERS) + r")\.Read\s*\(\s*ini\s*,"
    r"\s*(?P<section>[^,]+?)\s*,\s*\"(?P<prefix>[\w.]*)\"\s*\)")
ROCKET_KEY_RE = re.compile(
    r"(?:ini\.Get_(?P<plain>\w+)|TGet_(?P<typed>\w+))\s*\(\s*(?:ini\s*,\s*)?section\s*,"
    r"\s*key\(\"(?P<key>\w+)\"\)\.c_str\(\)\s*,\s*(?P<member>\w+)\s*\)")


def rocket_helper_keys(code_directory):
    """The (key, accessor suffix, member) of every setting the helper reads."""

    with open(os.path.join(code_directory, "rules.cpp"), encoding="latin-1") as stream:
        text = re.sub(r"//[^\n]*", "", stream.read())
    body, _ = find_body(text, ROCKET_HELPER)
    if body is None:
        raise ValueError("RulesClass::RocketTypeStruct::Read was not found in code/rules.cpp")
    keys = [(m.group("key"), m.group("plain") or m.group("typed"), m.group("member"))
            for m in ROCKET_KEY_RE.finditer(body)]
    if not keys:
        raise ValueError("RulesClass::RocketTypeStruct::Read reads no key the extractor recognises")
    return keys


def rocket_records(code_directory, body, start, stop, line_of, defaults):
    """Records for the helper calls in body[start:stop], one per prefixed key."""

    records = []
    for call in ROCKET_CALL_RE.finditer(body, start, stop):
        for key, suffix, member in rocket_helper_keys(code_directory):
            records.append({
                "key": call.group("prefix") + key,
                "receiver": "ini",
                "suffix": suffix,
                "section_expr": call.group("section"),
                "default_expr": call.group("recv") + "." + member,
                "local_lhs": False,
                "member": call.group("recv") + "." + member,
                "value_type": VALUE_TYPES.get(suffix, suffix.replace("_", " ").lower()),
                "line": line_of(call.start()),
            })
    return records


# Private helpers that a Read_INI calls to read part of its keys. Discovery
# scans only the Read_INI body, so a key read in a helper would be missing from
# the catalog. The helpers listed here are scanned as part of their reader, at
# the place the reader calls them. Each must be defined in the reader's file
# and called exactly once from the Read_INI body, or extraction fails; a helper
# left off the list fails the inventory check instead.
READ_INI_HELPERS = {
    ("builtype.cpp", "BuildingTypeClass"): [
        "Read_Barrel_INI", "Read_Spy_Effect_INI", "Read_Produce_Cash_INI",
        "Read_Secret_Lab_INI", "Read_Rubble_INI", "Read_Building_Art_INI",
        "Read_Anim_Control_INI", "Read_Turret_Anim_INI", "Read_Upgrade_Anims_INI",
        "Read_Anim_Slots_INI",
    ],
    ("techtype.cpp", "TechnoTypeClass"): [
        "Read_General_INI", "Read_Movement_INI", "Read_Abilities_INI",
        "Read_Targeting_INI", "Read_Bounty_INI", "Read_Insignia_INI",
        "Read_Attach_Effect_INI", "Read_AutoDeath_INI", "Read_Interceptor_INI", "Read_Force_Weapon_INI", "Read_Passenger_Deletion_INI", "Read_Attack_Move_INI", "Read_Drain_Display_INI", "Read_Effect_Attach_INI", "Read_Spawns_INI", "Read_Jumpjet_INI",
        "Read_Airstrike_INI", "Read_Destruction_INI", "Read_Weapons_INI",
        "Read_Transport_INI", "Read_Gattling_INI", "Read_Deploy_INI",
        "Read_Turret_INI", "Read_Effects_INI", "Read_Ammo_INI",
        "Read_Production_INI", "Read_AI_INI", "Read_Sounds_INI",
        "Read_Art_INI", "Read_Weapon_FLH_INI",
    ],
    ("weapon.cpp", "WeaponTypeClass"): [
        "Read_Extra_Warheads_INI", "Read_Effect_Attach_INI", "Read_Effect_Requirement_INI",
    ],
    ("animtype.cpp", "AnimTypeClass"): ["Read_Create_Unit_INI"],
    ("side.cpp", "SideClass"): ["Read_Presentation_INI"],
    ("warhead.cpp", "WarheadTypeClass"): [
        "Read_Shield_INI", "Read_Crit_INI", "Read_Effect_Attach_INI", "Read_Launch_SW_INI", "Read_Money_INI",
    ],
}


def reader_pieces(path, cls, text, body, offset):
    """The reader's source in call order, as (body, offset, start, end) spans.

    The Read_INI body is cut at each declared helper call and the helper's own
    body is placed at the cut, so records come out in the order the engine
    reads them. A span indexes into its whole function body so lookbehind and
    #ifdef guards see the full function.
    """

    calls = []
    for name in READ_INI_HELPERS.get((os.path.basename(path), cls), []):
        sites = list(re.finditer(r"(?<![\w:.>])" + re.escape(name) + r"\s*\(", body))
        helper, helper_offset = find_body(
            text, re.compile(r"\b" + re.escape(cls) + r"::" + re.escape(name) + r"\s*\("))
        if len(sites) != 1 or helper is None:
            raise ValueError(
                "INI reader helper %s::%s: expected one call from Read_INI and "
                "one definition in code/%s, found %d call(s)%s; reconcile "
                "READ_INI_HELPERS with the current reader"
                % (cls, name, os.path.basename(path), len(sites),
                   "" if helper is not None else " and no definition"))
        calls.append((sites[0].start(), helper, helper_offset))

    pieces = []
    cursor = 0
    for start, helper, helper_offset in sorted(calls, key=lambda call: call[0]):
        pieces.append((body, offset, cursor, start))
        pieces.append((helper, helper_offset, 0, len(helper)))
        cursor = start
    pieces.append((body, offset, cursor, len(body)))
    return pieces


def computed_key_records(path, cls, raw, bodies):
    """Expand one declared formatted-name read into ordinary records.

    bodies is the reader's own (body, offset) followed by its declared helpers;
    the formatting call and the read may sit in any one of them.
    """

    records = []
    for supplement in COMPUTED_KEY_READS.get((os.path.basename(path), cls), []):
        for field in ("format", "read"):
            if sum(len(re.findall(supplement[field], body))
                   for body, _ in bodies) != 1:
                raise ValueError(
                    "computed INI key supplement for %s::Read_INI: the %s site "
                    "%r no longer appears exactly once in code/%s; reconcile "
                    "COMPUTED_KEY_READS with the current reader"
                    % (cls, field, supplement[field], os.path.basename(path)))
        body, offset, match = next(
            (body, offset, match)
            for body, offset in bodies
            for match in [re.search(supplement["read"], body)]
            if match)
        line = (raw[:offset].count("\n")
                + body[:match.start()].count("\n") + 1)
        for key in supplement["keys"]:
            records.append({
                "key": key,
                "receiver": supplement["receiver"],
                "suffix": supplement["suffix"],
                "section_expr": supplement["section_expr"],
                "default_expr": supplement["default_expr"],
                "local_lhs": False,
                "member": supplement["member"],
                "value_type": supplement["value_type"],
                "declared_in": cls,
                "guard": guard_of(body, match.start()),
                "line": line,
                "src": os.path.basename(path),
            })
    return records


# ---------------------------------------------------------------------------
# Small C++ helpers
# ---------------------------------------------------------------------------

def strip_comments(text):
    """Remove // and /* */ comments without disturbing line numbering."""
    out = []
    i = 0
    n = len(text)
    while i < n:
        c = text[i]
        if c == '"':
            j = i + 1
            while j < n and text[j] != '"':
                j += 2 if text[j] == '\\' else 1
            out.append(text[i:j + 1])
            i = j + 1
        elif text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i))
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append("".join(ch if ch == "\n" else " " for ch in text[i:j]))
            i = j
        else:
            out.append(c)
            i += 1
    return "".join(out)


def split_args(s):
    """Split a C++ argument list on top-level commas."""
    args, depth, cur, i, n = [], 0, [], 0, len(s)
    while i < n:
        c = s[i]
        if c == '"':
            j = i + 1
            while j < n and s[j] != '"':
                j += 2 if s[j] == '\\' else 1
            cur.append(s[i:j + 1])
            i = j + 1
            continue
        if c in "(<[":
            depth += 1
        elif c in ")>]":
            depth -= 1
        if c == "," and depth == 0:
            args.append("".join(cur).strip())
            cur = []
        else:
            cur.append(c)
        i += 1
    if "".join(cur).strip():
        args.append("".join(cur).strip())
    return args


def match_call(text, start):
    """Given index of the '(' after a call name, return (inner, end_index)."""
    depth, i, n = 0, start, len(text)
    while i < n:
        c = text[i]
        if c == '"':
            i += 1
            while i < n and text[i] != '"':
                i += 2 if text[i] == '\\' else 1
        elif c == "(":
            depth += 1
        elif c == ")":
            depth -= 1
            if depth == 0:
                return text[start + 1:i], i
        i += 1
    return None, start


def find_body(text, header_re):
    """Find a brace-balanced function body whose signature matches header_re."""
    m = header_re.search(text)
    if not m:
        return None, None
    brace = text.find("{", m.end())
    if brace < 0:
        return None, None
    depth, i, n = 0, brace, len(text)
    while i < n:
        c = text[i]
        if c == '"':
            i += 1
            while i < n and text[i] != '"':
                i += 2 if text[i] == '\\' else 1
        elif c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                return text[brace:i + 1], brace
        i += 1
    return None, None


# ---------------------------------------------------------------------------
# Extraction
# ---------------------------------------------------------------------------

# Read_Rules_Single (rules.cpp) wraps Get_Float for the numbers the original keeps in single precision.
SINGLE_READER = "Read_Rules_Single"

GET_CALL_RE = re.compile(
    r"(?:(?P<recv>[A-Za-z_]\w*)\s*\.\s*)?"
    r"(?P<fn>T?Get_[A-Za-z_]\w*|" + SINGLE_READER + r")"
    r"(?:<\s*(?P<targ>[A-Za-z_]\w*)\s*>)?\s*\("
)

# An entry name is whatever stands to the left of '=', and INISection::Find_Entry
# looks it up by the raw bytes of the name, so digits alone are a real name: a
# map file carries its checksum under [Digest] 1. Requiring a leading letter made
# that read invisible to every scanner rather than merely unclassified, so no
# exclusion could be written for it. extract_file, extract_globals.emit and
# ini_inventory.scan_source share this contract and must keep sharing it, or a
# site can be extracted without being inventoried.
KEY_NAME_RE = re.compile(r"\w[\w.]*")


def accessor_suffix(fn):
    """The part of an accessor's name that names the value type: Get_Int and TGet_Int give Int."""
    return "Float" if fn == SINGLE_READER else fn.removeprefix("T").removeprefix("Get_")


CLASS_RE = re.compile(r"^class\s+([A-Za-z_]\w*)\s*:\s*public\s+([A-Za-z_]\w*)", re.M)

# Member declarations whose type fixes how many components a Get_Point or
# Get_Offset read parses. Coord and Point3D both resolve to TPoint3D<int>;
# Cell and Point2D to a two-component base.
POINT_MEMBER_RE = re.compile(
    r"\b(TPoint3D\s*<[^>]*>|TPoint2D\s*<[^>]*>|Point3D|Point2D|Coord|Cell)\s+"
    r"([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*;")


def load_point_dimensions():
    """member name -> 3 or 2, scanned from every header."""
    dims = {}
    for name in sorted(os.listdir(CODE_DIR)):
        if not name.endswith((".h", ".hh")):
            continue
        try:
            with open(os.path.join(CODE_DIR, name), encoding="latin-1") as stream:
                text = stream.read()
        except OSError:
            continue
        for typename, member in POINT_MEMBER_RE.findall(text):
            dim = 2 if ("2D" in typename or typename in ("Point2D", "Cell")) else 3
            # A member declared inconsistently across headers is not a safe
            # signal; drop it rather than guess.
            if dims.get(member, dim) != dim:
                dims[member] = None
            else:
                dims.setdefault(member, dim)
    return {k: v for k, v in dims.items() if v}


POINT_DIMENSIONS = load_point_dimensions()


def point_value_type(suffix, default_expr, member):
    """Promote a Point/Offset read to its three-component form when the
    default argument resolves to a three-component member."""
    noun = "point" if suffix == "Point" else "offset"
    for candidate in (default_expr, member):
        if not candidate:
            continue
        # `Weapons[0].FireFLH` identifies its type by the trailing member.
        trailing = re.sub(r"\[[^\]]*\]", "", str(candidate)).split(".")[-1]
        trailing = re.sub(r"^.*->", "", trailing).strip()
        dim = POINT_DIMENSIONS.get(trailing)
        if dim:
            return "%s (x,y,z)" % noun if dim == 3 else "%s (x,y)" % noun
    return None


def load_hierarchy():
    """class -> base, scanned from every header."""
    tree = {}
    for name in os.listdir(CODE_DIR):
        if not name.endswith((".h", ".hh")):
            continue
        try:
            with open(os.path.join(CODE_DIR, name), encoding="latin-1") as stream:
                text = stream.read()
        except OSError:
            continue
        for cls, base in CLASS_RE.findall(text):
            tree[cls] = base
    return tree


def depth_of(tree, cls):
    """How far cls sits below the root of its hierarchy (base classes read first)."""
    depth, seen = 0, set()
    while cls in tree and cls not in seen:
        seen.add(cls)
        cls = tree[cls]
        depth += 1
    return depth


def descendants(tree, root):
    """Every class that derives from root, plus root itself."""
    out = {root}
    changed = True
    while changed:
        changed = False
        for cls, base in tree.items():
            if base in out and cls not in out:
                out.add(cls)
                changed = True
    return out


def ancestry(tree, cls):
    """Every base class above cls."""
    out, seen = set(), set()
    while cls in tree and cls not in seen:
        seen.add(cls)
        cls = tree[cls]
        out.add(cls)
    return out


def related(tree, a, b):
    """
    Do two reading classes see the SAME member under one name?  Only when one
    is the other or its ancestor -- same-named members on unrelated classes
    (AnimTypeClass::Damage vs ParticleTypeClass::Damage) are distinct settings
    that must never merge into one scope.
    """
    return a == b or a in ancestry(tree, b) or b in ancestry(tree, a)


def discover_rules_objects_loaders(code_dir=CODE_DIR, tree=None):
    '''Return the complete, source-ordered RulesClass::Objects dispatch list.

    The inventory is intentionally closed.  An extractor update must classify
    any added or renamed dispatch, while a removed or duplicated dispatch must
    be reconciled here instead of silently changing inherited key scopes.
    '''
    tree = tree or load_hierarchy()
    path = os.path.join(code_dir, 'rules.cpp')
    try:
        with open(path, encoding='latin-1') as stream:
            raw = stream.read()
    except OSError as error:
        raise ValueError(
            'RulesClass::Objects loader inventory: cannot read code/rules.cpp: %s'
            % error) from error

    text = strip_comments(raw)
    header = re.compile(r'\bbool\s+RulesClass::Objects\s*\(')
    body, offset = find_body(text, header)
    if body is None:
        raise ValueError(
            'RulesClass::Objects loader inventory: function body not found')

    broad_sites = list(re.finditer(r'->\s*Read_INI\s*\(', body))
    matches = list(RULES_OBJECTS_READ_RE.finditer(body))
    errors = []
    if len(matches) != len(broad_sites):
        errors.append(
            '%d Read_INI dispatch(es) could not be classified'
            % (len(broad_sites) - len(matches)))

    seen = {}
    rows = []
    for match in matches:
        target = match.group('target')
        receiver = match.group('receiver')
        line = raw[:offset].count('\n') + body[:match.start()].count('\n') + 1
        if target in seen:
            errors.append(
                'duplicate loader %s at code/rules.cpp:%d (first at line %d)'
                % (target, line, seen[target]))
            continue
        seen[target] = line

        reader = RULES_OBJECTS_LOADERS.get(target)
        if reader is None:
            errors.append(
                'unmapped loader %s at code/rules.cpp:%d' % (target, line))
            continue
        if receiver not in INI_FILES:
            errors.append(
                'unclassified INI receiver %s for %s at code/rules.cpp:%d'
                % (receiver, target, line))
            continue
        rows.append({
            'target': target,
            'class': reader,
            'receiver': receiver,
            'source': 'code/rules.cpp:%d' % line,
        })

    for target in RULES_OBJECTS_LOADERS:
        if target not in seen:
            errors.append('expected loader %s is no longer present' % target)

    object_classes = descendants(tree, 'ObjectTypeClass')
    concrete_rows = [row for row in rows if row['class'] in object_classes]
    missing_public = sorted(
        row['class'] for row in concrete_rows
        if row['class'] not in CONCRETE_TYPES)
    if missing_public:
        errors.append(
            'ObjectType loader classes lack public mappings: %s'
            % ', '.join(missing_public))
    duplicate_classes = sorted({
        row['class'] for row in concrete_rows
        if sum(other['class'] == row['class'] for other in concrete_rows) > 1
    })
    if duplicate_classes:
        errors.append(
            'ObjectType classes have more than one loader: %s'
            % ', '.join(duplicate_classes))

    if errors:
        raise ValueError(
            'RulesClass::Objects loader inventory:\n  - '
            + '\n  - '.join(errors))
    return rows


def object_type_loader_contexts(code_dir=CODE_DIR, tree=None):
    '''Return concrete ObjectType readers and their actual INI receivers.'''
    tree = tree or load_hierarchy()
    object_classes = descendants(tree, 'ObjectTypeClass')
    return [
        {
            **row,
            'applies_to': CONCRETE_TYPES[row['class']],
        }
        for row in discover_rules_objects_loaders(code_dir, tree)
        if row['class'] in object_classes
    ]


def parse_ctor_defaults(text, cls):
    """member -> default expression, from the constructor initialiser list."""
    defaults = {}
    for m in re.finditer(re.escape(cls) + r"::" + re.escape(cls) + r"\s*\(", text):
        inner, end = match_call(text, m.end() - 1)
        if inner is None:
            continue
        params = {p.split("=")[0].split()[-1].lstrip("*&")
                  for p in split_args(inner) if p.split("=")[0].split()}
        brace = text.find("{", end)
        colon = text.find(":", end)
        if colon < 0 or (brace >= 0 and colon > brace):
            continue
        init = text[colon + 1:brace]
        for item in split_args(init):
            im = re.match(r"^([A-Za-z_]\w*)\s*\((.*)\)$", item, re.S)
            if im and im.group(1) not in ("BASECLASS",):
                expr = " ".join(im.group(2).split())
                # A bare constructor parameter is a passthrough, not a default.
                if expr in params:
                    continue
                defaults.setdefault(im.group(1), expr)
    return defaults



def guard_of(text, pos):
    """Nearest enclosing #ifdef at a source position, if any."""
    guard, depth = None, 0
    for m in re.finditer(r"^\s*#\s*(ifdef|ifndef|if|endif)\b[ \t]*(\S*)", text[:pos], re.M):
        kind, arg = m.group(1), m.group(2)
        if kind == "endif":
            depth = max(0, depth - 1)
            if depth == 0:
                guard = None
        else:
            depth += 1
            if depth == 1 and kind == "ifdef":
                guard = arg
    return guard


def extract_file(path, cls, tree):
    """Pull every key read by cls::Read_INI out of one translation unit."""
    with open(path, encoding="latin-1") as stream:
        raw = stream.read()
    text = strip_comments(raw)

    header = re.compile(r"\bbool\s+" + re.escape(cls) + r"::Read_INI\s*\(")
    body, offset = find_body(text, header)
    if body is None:
        return [], {}

    defaults = parse_ctor_defaults(text, cls)
    pieces = reader_pieces(path, cls, text, body, offset)
    functions = list(dict.fromkeys((piece[0], piece[1]) for piece in pieces))
    records = computed_key_records(path, cls, raw, functions)
    for piece in pieces:
        records.extend(_literal_records(path, cls, raw, *piece))
    return records, defaults


def _literal_records(path, cls, raw, body, offset, start, stop):
    """Records for the typed literal reads in body[start:stop]."""

    records = []
    for m in GET_CALL_RE.finditer(body, start, stop):
        inner, end = match_call(body, m.end() - 1)
        if inner is None:
            continue
        args = split_args(inner)
        if not args:
            continue

        recv, fn, targ = m.group("recv"), m.group("fn"), m.group("targ")
        suffix = accessor_suffix(fn)

        # Free-function forms take the INI object as their first argument.
        if recv is None:
            if not args or not re.match(r"^[A-Za-z_]\w*$", args[0]):
                continue
            recv, args = args[0], args[1:]
        # Get_BuildingType_List(ini, section, ...) passes the file twice.
        if args and args[0] in INI_FILES:
            args = args[1:]

        # Every accessor spells the section first and the entry second, so a
        # literal further along the list is a default, a scratch buffer, or a
        # size -- never an entry name.
        if len(args) < 2 or not args[1].startswith('"'):
            continue
        key = args[1][1:-1]
        if not KEY_NAME_RE.fullmatch(key):
            continue

        section = args[0]
        default = args[2] if len(args) > 2 else None
        # Get_String's "default" slot is a scratch buffer; the real default is
        # the destination member, which the caller pre-loads.
        if suffix == "String" and len(args) > 3:
            default = args[3]

        lhs = None
        local_lhs = False
        pre = body[max(0, m.start() - 120):m.start()]
        # An intervening C cast (`X = (AddonType)ini.Get_Int(...)`) must not
        # hide the assignment target.
        lm = re.search(
            r"([A-Za-z_][\w\[\]\.\->]*)\s*=\s*(?:\(\s*[A-Za-z_]\w*\s*\*?\s*\)\s*)?$",
            pre)
        if lm:
            lhs = lm.group(1)
            # A type token directly before the target means a fresh LOCAL
            # (`int delay = ini.Get_Int(..., -1)`): the sentinel-staging
            # idiom, whose default argument is NOT the key's default.
            local_lhs = re.search(r"\w[\w:<>]*[ \t]+$", pre[:lm.start(1)]) is not None

        member = lhs or (default if default and re.match(r"^[A-Za-z_]\w*$", default or "") else None)
        member = re.sub(r"\[\d+\].*$", "", member) if member else None

        value_type = VALUE_TYPES.get(suffix)
        if suffix in ("Point", "Offset"):
            value_type = point_value_type(suffix, default, member) or value_type
        if value_type is None and targ:
            value_type = "list of %ss" % CONCRETE_TYPES.get(targ, targ)
        if value_type is None:
            value_type = suffix.replace("_", " ").lower()
        if fn.startswith("TGet_") and targ and "list" not in value_type.lower():
            value_type = "%s" % CONCRETE_TYPES.get(targ, targ)

        records.append({
            "key": key,
            "receiver": recv,
            "suffix": suffix,
            "section_expr": section,
            "default_expr": default,
            "local_lhs": local_lhs,
            "member": member,
            "value_type": value_type,
            "declared_in": cls,
            "guard": guard_of(body, m.start()),
            "line": raw[:offset].count("\n") + body[:m.start()].count("\n") + 1,
            "src": os.path.basename(path),
        })

    for record in rocket_records(
            os.path.dirname(path), body, start, stop,
            lambda pos: raw[:offset].count("\n") + body[:pos].count("\n") + 1, None):
        record.update({"declared_in": cls, "guard": None, "src": os.path.basename(path)})
        records.append(record)

    return records


# ---------------------------------------------------------------------------
# Assembly
# ---------------------------------------------------------------------------

SECTION_CONST_RE = re.compile(
    r"(?:static\s+)?char\s+const\s*\*\s*(?:const\s+)?([A-Z_][A-Z0-9_]*)\s*=\s*\"([^\"]+)\"")


# Reads of the form Read_X(ini, section, "Key", member), which leave the member
# alone while the key is missing (code/optionalkeys.h and the Read_* helpers of
# the files that hold Phobos keys). The member's declaration gives the value type.
MEMBER_READ_RE = re.compile(
    r'\b(?:OptionalKeys::)?(?P<fn>Read(?:_[A-Z]\w*)?)\(\s*(?P<recv>ini|art|ArtINI)\s*,'
    r'\s*(?P<section>[A-Za-z_]\w*|"[^"]+")\s*,\s*"(?P<key>[^"]+)"\s*,\s*'
    r'(?P<member>[\w.\->\[\]]+)')
MEMBER_READ_TYPES = {
    "bool": "boolean",
    "int": "integer",
    "unsigned": "string",
    "double": "floating point",
    "RGBClass": "color (R,G,B)",
    "TPoint2D<int>": "point (x,y)",
    "TPoint3D<int>": "point (x,y,z)",
    "std::string": "string",
    "FrameRange": "list of integers",
}
MEMBER_READ_FUNCTIONS = {
    "Read_Leptons": "distance (cells)",
    "Read_Cells": "distance (cells)",
    "Read_Text": "string",
    "Read_Types": "list of types",
    "Read_Any_Types": "list of types",
    "Read_Type_Of_Kind": "type name",
}


def member_read_type(header, fn, member):
    """Name the value type of a Read_X read from its helper or its member."""
    if fn in MEMBER_READ_FUNCTIONS:
        return MEMBER_READ_FUNCTIONS[fn]
    name = re.split(r"[.>]", member)[-1]
    declared = re.search(
        r"(?:std::optional<(.+?)>|\b(\w[\w:]*))\s+" + re.escape(name) + r"\b\s*(?:=[^;]*)?;", header)
    return MEMBER_READ_TYPES.get(declared and (declared.group(1) or declared.group(2)), "string")


def extract_globals(path, cls, methods, opts=None):
    """
    Pull keys out of non-hierarchy readers: the global rules sections
    ([General], [AudioVisual], ...), scenario/map readers, ra2md.ini readers,
    per-entry sound/theme readers.

    Typed Get_* accessor calls are the source of truth for public settings.

    opts:
        file         -- INI file label when the receiver doesn't decide it
        section_vars -- {C++ expression: public selector object}
        group        -- applies_to label for these records

    A method spelling may carry the opening of its parameter list --
    ``":MultiMission(INIClass"`` -- to pick one overload out of several
    definitions that share a name. Overloads are separate readers with separate
    public scopes, so each is registered as its own unit rather than merged.
    """
    opts = opts or {}
    with open(path, encoding="latin-1") as stream:
        raw = stream.read()
    text = strip_comments(raw)
    sections = dict(SECTION_CONST_RE.findall(text))
    defaults = parse_ctor_defaults(text, cls)
    header_path = os.path.splitext(path)[0] + ".h"
    header_text = ""
    if os.path.exists(header_path):
        with open(header_path, encoding="latin-1") as stream:
            header_text = strip_comments(stream.read())
    records = []

    for method in methods:
        if "::" in method:
            owner, name = method.split("::")
        elif method[0] == ":":            # ":Free_Function"
            owner, name = None, method[1:]
        else:
            owner, name = cls, method
        name, _, signature = name.partition("(")
        pat = (re.escape(owner) + r"::" if owner else "") + re.escape(name)
        header = re.compile(
            r"^[A-Za-z_][^\n;{}]*?\b" + pat + r"\s*\(\s*"
            + r"\s+".join(re.escape(token) for token in signature.split()),
            re.M)
        body, offset = find_body(text, header)
        if body is None:
            continue

        def emit(recv, suffix, section_expr, key, member, pos,
                 default_expr=None, local_lhs=False):
            if not KEY_NAME_RE.fullmatch(key or ""):
                return
            line = raw[:offset].count("\n") + body[:pos].count("\n") + 1
            section = section_selectors.classify(
                section_expr,
                constants=sections,
                variables=opts.get("section_vars"),
                default_identifier=opts.get(
                    "default_section_source", "object-type"),
                context="code/%s:%d key %r" % (
                    os.path.basename(path), line, key),
            )
            records.append({
                "key": key,
                "receiver": recv,
                "suffix": suffix,
                "section_expr": section,
                "default_expr": default_expr if default_expr is not None else member,
                "local_lhs": local_lhs,
                "member": member,
                "value_type": VALUE_TYPES.get(suffix, suffix.replace("_", " ").lower()),
                "declared_in": cls,
                "guard": guard_of(body, pos),
                "line": line,
                "src": os.path.basename(path),
                "group": opts.get("group", "global rules"),
                "file_hint": opts.get("file"),
            })

        for record in rocket_records(
                os.path.dirname(path), body, 0, len(body),
                lambda pos: raw[:offset].count("\n") + body[:pos].count("\n") + 1, None):
            emit(record["receiver"], record["suffix"], record["section_expr"],
                 record["key"], record["member"], 0, default_expr=record["default_expr"])
            records[-1]["line"] = record["line"]

        # Typed accessor reads in the selected bodies.
        for m in GET_CALL_RE.finditer(body):
            inner, _ = match_call(body, m.end() - 1)
            if inner is None:
                continue
            args = split_args(inner)
            recv, fn = m.group("recv"), m.group("fn")
            if recv is None:
                if not args or args[0] not in INI_FILES:
                    continue
                recv, args = args[0], args[1:]
            # Get_VocType_List(ini, section, ...) passes the file twice.
            if args and args[0] in INI_FILES:
                args = args[1:]
            suffix = accessor_suffix(fn)
            # The entry is always the argument after the section, whether the
            # section is a literal -- Get_X("Options", "GameSpeed", ...) -- or a
            # variable. A literal past that position is a default value.
            if len(args) < 2 or not args[1].startswith('"'):
                continue
            section_expr, key = args[0], args[1][1:-1]
            default_expr = args[2] if len(args) > 2 else None
            pre = body[max(0, m.start() - 120):m.start()]
            lm = re.search(
                r"([A-Za-z_]\w*)(?:\.\w+)?\s*=\s*(?:\(\s*[A-Za-z_]\w*\s*\*?\s*\)\s*)?$",
                pre)
            local_lhs = bool(
                lm and re.search(r"\w[\w:<>]*[ \t]+$", pre[:lm.start(1)]))
            emit(recv, suffix, section_expr, key,
                 lm.group(1) if lm else None, m.start(),
                 default_expr=default_expr, local_lhs=local_lhs)

        # Keys that the reader puts together from a literal and a prefix or ending.
        for key, suffix in (opts.get("built_keys") or {}).items():
            at = body.find('"%s"' % key)
            if at < 0:
                raise ValueError("code/%s: %s no longer names %r" % (os.path.basename(path), name, key))
            emit("ini", suffix, "section", key, None, at)

        for m in MEMBER_READ_RE.finditer(body):
            emit(m.group("recv"), m.group("fn"), m.group("section"), m.group("key"),
                 m.group("member"), m.start())
            if records and records[-1]["key"] == m.group("key"):
                records[-1]["value_type"] = member_read_type(header_text, m.group("fn"), m.group("member"))

    return records, defaults


GLOBAL_UNITS = [
    ("rules.cpp", "RulesClass", [
        "General", "Audio_Visual_Rules", "AI", "Combat_Damage", "Radiation", "Elevation_Model", "IQ",
        "MPlayer", "Crate_Rules", "Jumpjet_Controls", "Heap_Maximums",
        "Difficulty_Rules", "Land_Characteristics",
    ], None),
    ("scenario.cpp", "ScenarioClass", [
        "Read_INI", "Read_Global_INI", "Read_Local_INI", "Read_Waypoints",
        ":Read_Scenario_INI", ":Read_Scenario",
    ], {"file": "map file", "group": "scenarios"}),
    ("scenario.cpp", "ScenarioClass", ["Read_Ranking"],
     {"file": "map file", "group": "scenarios",
      "section_vars": {"section": section_selectors.literal("Ranking")},
      "built_keys": {"ParTimeEasy": "String", "ParTimeMedium": "String", "ParTimeHard": "String",
                     "UnderParTitle": "String", "UnderParMessage": "String",
                     "OverParTitle": "String", "OverParMessage": "String"}}),
    ("phobosinsignia.cpp", "InsigniaSet", ["Read"],
     {"group": ("AircraftType", "BuildingType", "InfantryType", "UnitType"),
      "section_vars": {"section": section_selectors.identifier("object-type")},
      "built_keys": {"Insignia": "String", "InsigniaFrame": "Int", "InsigniaFrames": "String"}}),
    ("special.cpp", "SpecialClass", ["Read_INI"],
     {"file": "map file", "group": "scenarios"}),
    ("house.cpp", "HouseClass", ["Read_INI"],
     {"file": "map file", "group": "House (per-scenario)",
      "section_vars": {"hname": section_selectors.identifier("house")}}),
    ("session.cpp", "SessionClass", ["Read_MultiPlayer_Settings"],
     {"file": "ra2md.ini", "group": "multiplayer settings"}),
    # Only the loose *.YRM and *.MPR directory scan reads settings here. The
    # packet paths above it build each entry through MultiMission's own
    # constructor, which reads a different section from a different file and
    # is enrolled as its own adapter unit.
    ("session.cpp", "SessionClass", [":User_Map_Info"],
     {"file": "map file (.yrm, .mpr)", "group": "multiplayer maps"}),
    ("options.cpp", "OptionsClass", ["Load_Settings", "Load_Screen_Size", "Load_Menu_Style", "Load_Interface_Style", "Load_Interface_Scale", "Load_HDR_Output", "Load_Seen_Movies"],
     {"group": "client settings"}),
    # Every sound section and [Defaults] go through the same free functions,
    # with the section as a parameter; [General] is read with a literal.
    ("vocini.cpp", "VocClass",
     [":Read_Sounds", ":Read_Keys", "Read_Channels", "Read_Mix_Choices"],
     {"file": "sound01.ini", "group": "Sounds",
      "section_vars": {"section": section_selectors.identifier("sound")}}),
    ("themeini.cpp", "ThemeClass", ["Read_General"],
     {"file": "theme01.ini", "group": "Themes"}),
    # Each Phobos laser trail type's art section, named by [LaserTrailTypes].
    ("lasertrail.cpp", "LaserTrailTypeClass", ["Read_INI"],
     {"file": "art.ini", "group": "LaserTrailType",
      "section_vars": {"section": section_selectors.identifier("object-type")}}),
    # Each Phobos shield type's section, named by [ShieldTypes] or a ShieldType key.
    ("shieldtype.cpp", "ShieldTypeClass", ["Read_INI"],
     {"group": "ShieldType",
      "section_vars": {"section": section_selectors.identifier("object-type")}}),
    # The [AudioVisual] keys that shield types without their own values follow.
    ("shieldtype.cpp", "ShieldDefaults", ["Read_INI"], None),
    # Each Phobos attached effect type's section, named by [AttachEffectTypes] or an AttachEffect.*Types key.
    ("effecttype.cpp", "EffectTypeClass", ["Read_INI"],
     {"group": "AttachEffectType",
      "section_vars": {"section": section_selectors.identifier("object-type")}}),
    # The Phobos keys of superweapon and structure types, which their Read_INI hands to these readers.
    ("suprphobos.cpp", "PhobosSuperKeys", ["Read"],
     {"group": "SuperWeaponType",
      "section_vars": {"section": section_selectors.identifier("object-type")}}),
    ("typeconvert.cpp", "TypeConvertRules", ["Read"],
     {"group": "SuperWeaponType",
      "section_vars": {"section": section_selectors.identifier("object-type")}}),
    ("phobosbuilding.cpp", "PhobosBuildingKeys", ["Read"],
     {"group": "BuildingType",
      "section_vars": {"section": section_selectors.identifier("object-type")}}),
    ("phobosbuilding.cpp", "PhobosBuildingKeys", ["Read_Art"],
     {"file": "art.ini", "group": "BuildingType",
      "section_vars": {"section": section_selectors.identifier("object-type")}}),
    ("phobosglobals.cpp", "PhobosGlobalKeys", ["Read"], None),
    # The Phobos keys of weapons and projectiles, which their Read_INI hands to these readers, and the values all of them follow.
    ("weaponkeys.cpp", "WeaponKeys", ["Read_INI"],
     {"group": "WeaponType",
      "section_vars": {"section": section_selectors.identifier("object-type")}}),
    ("weaponkeys.cpp", "WeaponDefaults", ["Read_Audio_Visual"],
     {"section_vars": {"section": section_selectors.literal("AudioVisual")}}),
    ("weaponkeys.cpp", "WeaponDefaults", ["Read_Combat"],
     {"section_vars": {"section": section_selectors.literal("CombatDamage")}}),
    ("weaponkeys.cpp", "WeaponDefaults", ["Read_General"],
     {"section_vars": {"section": section_selectors.literal("General")}}),
    ("projectilekeys.cpp", "ProjectileKeys", ["Read_INI"],
     {"group": "BulletType",
      "section_vars": {"section": section_selectors.identifier("object-type")}}),
    ("projectilekeys.cpp", "ProjectileKeys", ["Read_Art_INI"],
     {"file": "art.ini", "group": "BulletType",
      "section_vars": {"section": section_selectors.identifier("object-type")}}),
    ("projectilekeys.cpp", "ProjectileDefaults", ["Read_CombatDamage"],
     {"section_vars": {"section": section_selectors.literal("CombatDamage")}}),
    ("projectilekeys.cpp", "ProjectileDefaults", ["Read_General"],
     {"section_vars": {"section": section_selectors.literal("General")}}),
    ("trajectory.cpp", "TrajectoryRules", ["Read_INI", "Read_Straight", "Read_Bombard", "Read_Parabola"],
     {"group": "BulletType",
      "section_vars": {"section": section_selectors.identifier("object-type")}}),
    ("phobosdraw.cpp", "ExtraTurretKeys", ["Read"],
     {"file": "art.ini", "group": "TechnoType",
      "section_vars": {"section": section_selectors.identifier("object-type")}}),
    ("radtype.cpp", "RadiationTypes", ["Read"], None),
    ("phobosgeneral.cpp", "PhobosGeneralKeys", ["Read_Kind", "Read_Before_Types", "Read"], None),
    # The Phobos keys of units, infantry, aircraft and structures, and the values all of them follow.
    ("phobostechno.cpp", "PhobosTechnoKeys", ["Read"],
     {"group": "TechnoType",
      "section_vars": {"section": section_selectors.identifier("object-type")}}),
    ("phobostechno.cpp", "OreEaterKeys", ["Read"],
     {"group": "TechnoType",
      "section_vars": {"section": section_selectors.identifier("object-type")}}),
    ("phobostechno.cpp", "PhobosTechnoGlobals", ["Read"], None),
    ("phobosinfantry.cpp", "PhobosTechnoKeys", [":Read_Infantry_Art"],
     {"file": "art.ini", "group": "InfantryType",
      "section_vars": {"section": section_selectors.identifier("object-type")}}),
    ("terrainkeys.cpp", "TerrainGlobalKeys", ["Read"], None),
    # Each Phobos banner type's section, named by [BannerTypes].
    ("phobosbanner.cpp", "PhobosBannerType", ["Read"],
     {"group": "BannerType",
      "section_vars": {"section": section_selectors.identifier("object-type")}}),
    ("themeini.cpp", "ThemeControl", ["Fill_In"],
     {"file": "theme01.ini", "group": "Themes",
      "section_vars": {"Name": section_selectors.identifier("theme"),
                       "Name()": section_selectors.identifier("theme"),
                       "IniName": section_selectors.identifier("theme")}}),
]


UNITS = [
    ("abstype.cpp", "AbstractTypeClass"),
    ("objtype.cpp", "ObjectTypeClass"),
    ("techtype.cpp", "TechnoTypeClass"),
    ("builtype.cpp", "BuildingTypeClass"),
    ("airctype.cpp", "AircraftTypeClass"),
    ("infatype.cpp", "InfantryTypeClass"),
    ("unittype.cpp", "UnitTypeClass"),
    ("animtype.cpp", "AnimTypeClass"),
    ("bullettype.cpp", "BulletTypeClass"),
    ("overtype.cpp", "OverlayTypeClass"),
    ("smudtype.cpp", "SmudgeTypeClass"),
    ("terrtype.cpp", "TerrainTypeClass"),
    ("ptype.cpp", "ParticleTypeClass"),
    ("psystype.cpp", "ParticleSystemTypeClass"),
    ("houstype.cpp", "HouseTypeClass"),
    ("suprtype.cpp", "SuperWeaponTypeClass"),
    ("isotype.cpp", "IsometricTileTypeClass"),
    ("vanimtype.cpp", "VoxelAnimTypeClass"),
    ("weapon.cpp", "WeaponTypeClass"),
    ("warhead.cpp", "WarheadTypeClass"),
    ("tiberium.cpp", "TiberiumClass"),
    ("teamtype.cpp", "TeamTypeClass"),
    ("taskforc.cpp", "TaskForceClass"),
    ("campaign.cpp", "CampaignClass"),
]


# Tables of one-entry-per-key client settings (code/settingregistry.h). Each
# entry is read like a typed accessor call, so its key reaches the catalog
# with the same section, value type and default as a ConfigINI read.
DECLARED_SETTING_TABLES = [
    ("optionsettings.cpp", "OptionsClass", {"group": "client settings"}),
]

DECLARED_SETTING_RE = re.compile(
    r'\.Section\s*=\s*"(?P<section>[^"]+)"\s*,\s*\.Key\s*=\s*"(?P<key>[^"]+)"')

# The HUD element table (code/hudelements.cpp) gives each element that takes
# settings its own section, from the rows of code/hudlayout.cpp. The keys are
# generated at run time, so the catalog reads the two tables the same way.
GENERATED_SETTING_TABLES = [
    ("hudlayout.cpp", "hudelements.cpp", "HudElementSettings", {"group": "client settings"}),
]

GENERATED_ROW_RE = re.compile(
    r'\.Key\s*=\s*"(?P<key>[^"]+)"\s*,\s*\.(?P<kind>Number|Flag)\s*=\s*&\s*\w+::(?P<member>\w+)'
    r'\s*,\s*\.Default\s*=\s*(?P<default>[^,}]+?)\s*[,}]')
GENERATED_ELEMENT_RE = re.compile(
    r'\.Name\s*=\s*"(?P<name>[^"]+)".*?(?:\.Settings\s*=\s*(?P<settings>\w+))?\s*,?\s*\.Layer\b', re.S)


# Structures whose keys are listed in a static Each(self, visit) of their header (code/keytable.h), which reads them all.
# The options are those of GLOBAL_UNITS, with the section the keys are read from under "section" unless it is the
# object's own, and under "without" the keys that another reader of the same section already lists.
KEY_TABLES = [
    ("radtype.h", "RadiationTypeKeys", {"section": "Radiation", "without": (
        "RadDurationMultiple", "RadApplicationDelay", "RadLevelMax", "RadLevelDelay", "RadLightDelay",
        "RadLevelFactor", "RadLightFactor", "RadTintFactor", "RadColor", "RadSiteWarhead")}),
    ("radtype.h", "RadiationTypeKeys", {"group": "RadiationType"}),
    ("warheadkeys.h", "WarheadCombatDefaults", {"section": "CombatDamage"}),
    ("warheadkeys.h", "WarheadGeneralDefaults", {"section": "General"}),
    ("warheadkeys.h", "WarheadVisualDefaults", {"section": "AudioVisual"}),
    ("warheadkeys.h", "WarheadKeys", {"group": "WarheadType"}),
    ("warheadkeys.h", "WarheadEffectKeys", {"group": "WarheadType"}),
    ("warheadkeys.h", "WarheadKillKeys", {"group": "WarheadType"}),
    ("warheadkeys.h", "WarheadBlastKeys", {"group": "WarheadType"}),
    ("warheadkeys.h", "DebrisKeys", {"group": "WarheadType"}),
    ("warheadkeys.h", "DebrisKeys", {"group": "TechnoType"}),
    ("warheadkeys.h", "WarheadHoldKeys", {"group": "WarheadType"}),
    ("warheadkeys.h", "WarheadShotKeys", {"group": "WarheadType"}),
    ("warheadkeys.h", "WarheadVictimKeys", {"group": "TechnoType"}),
    ("animkeys.h", "AnimVisibilityKeys", {"group": "AnimType", "file": "art.ini"}),
    ("animkeys.h", "AnimCombatDefaults", {"section": "CombatDamage"}),
    ("animkeys.h", "AnimGeneralDefaults", {"section": "General"}),
    ("animkeys.h", "AnimDamageKeys", {"group": "AnimType", "file": "art.ini"}),
    ("animkeys.h", "AnimImpactKeys", {"group": "AnimType", "file": "art.ini"}),
    ("animkeys.h", "AnimFireKeys", {"group": "AnimType", "file": "art.ini"}),
    ("animkeys.h", "AnimPlaceKeys", {"group": "AnimType", "file": "art.ini"}),
    ("unitkeys.h", "UnitGeneralDefaults", {"section": "General"}),
    ("unitkeys.h", "UnitCombatDefaults", {"section": "CombatDamage"}),
    ("unitkeys.h", "UnitVisualDefaults", {"section": "AudioVisual"}),
    ("unitkeys.h", "UnitControlDefaults", {"section": "GlobalControls"}),
    ("unitkeys.h", "UnitJumpjetDefaults", {"section": "JumpjetControls"}),
    ("unitkeys.h", "PlaneKeys", {"group": "TechnoType"}),
    ("unitkeys.h", "DropPodKeys", {"group": "TechnoType"}),
    ("unitkeys.h", "MotionKeys", {"group": "TechnoType"}),
    ("unitkeys.h", "DeployKeys", {"group": "TechnoType"}),
    ("unitkeys.h", "ArmamentKeys", {"group": "TechnoType"}),
    ("unitkeys.h", "ServiceKeys", {"group": "TechnoType"}),
    ("unitkeys.h", "TeleportKeys", {"group": "TechnoType"}),
    ("phobosdraw.h", "DrawGeneralKeys", {"section": "General"}),
    ("phobosdraw.h", "DrawVisualKeys", {"section": "AudioVisual"}),
    ("phobosdraw.h", "TechnoDrawKeys", {"group": "TechnoType"}),
    ("phobosdraw.h", "TechnoDrawArtKeys", {"group": "TechnoType", "file": "art.ini"}),
]

KEY_TABLE_VISIT_RE = re.compile(r'visit\("(?P<key>[^"]+)",\s*self\.(?:\w+\.)?(?P<member>\w+)\)')
KEY_TABLE_TYPES = {
    "bool": "boolean",
    "int": "integer",
    "double": "floating point",
    "RGBClass": "color (R,G,B)",
    "TargetFlags": "affected targets",
    "HouseFlags": "affected houses",
    "Sound": "sound",
    "vector<int>": "list of integers",
    "vector<double>": "percent list",
    "Keyframes": "integer",
    "MaybeHouses": "affected houses",
    "Distance": "floating point",
    "Speed": "integer",
    "Mission": "string",
    "LandFlags": "string",
    "ShapeName": "string",
    "TPoint2D<int>": "point (x,y)",
    "ExtraTurretKeys": "integer",
}


def key_table_type(declared):
    """The value type of a member of a key table, from its C++ type."""
    name = re.sub(r"\b(?:std|KeyTable)::", "", declared).strip()
    while name.startswith("optional<"):
        name = name[len("optional<"):-1].strip()
    if name in KEY_TABLE_TYPES:
        return KEY_TABLE_TYPES[name]
    if name.startswith("TypeList<"):
        return "list of %ss" % re.search(r"(\w+)Class", name).group(1)
    if name.startswith(("Choice<", "Choices<")):
        return "string"
    if name.endswith("*") or name.startswith("Named<"):
        return "class"
    raise ValueError(f"key table member of unknown type {declared!r}")


def extract_key_table(path, struct, opts):
    """Pull the keys of one key table; a default is the initializer of its member."""
    with open(path, encoding="latin-1") as stream:
        text = strip_comments(stream.read())
    found = re.search(r"\bstruct\s+" + struct + r"\s*\{(.*?)\n\};", text, re.S)
    if not found:
        raise ValueError(f"code/{os.path.basename(path)}: no structure {struct}")
    body = found.group(1)
    members = {
        match.group("name"): match for match in re.finditer(
            r"^\t{1,2}(?P<type>[\w:][\w:<>,&* ]*?[>*\w]) ?(?<![<,])\b(?P<name>[A-Za-z]\w*)(?:\s*=\s*(?P<default>[^;]+)|\{(?P<braced>[^;]*)\})?;",
            body, re.M)}
    records = []
    defaults = {}
    for visit in KEY_TABLE_VISIT_RE.finditer(body):
        key, member = visit.group("key"), visit.group("member")
        if key in opts.get("without", ()):
            continue
        line = text[:found.start(1) + visit.start()].count("\n") + 1
        if member not in members:
            raise ValueError(f"code/{os.path.basename(path)}:{line}: no member {member} for key {key!r}")
        value_type = key_table_type(members[member].group("type"))
        default = members[member].group("default")
        if default and value_type in ("boolean", "integer", "floating point"):
            defaults[member] = default.strip()
        section = opts.get("section")
        records.append({
            "key": key,
            "receiver": "ini",
            "suffix": "Entry",
            "section_expr": section_selectors.classify(
                f'"{section}"' if section else "Name()",
                context=f"code/{os.path.basename(path)}:{line} key {key!r}",
                variables=SECTION_KINDS),
            "default_expr": None,
            "local_lhs": False,
            "member": member,
            "value_type": value_type,
            "declared_in": struct,
            "guard": None,
            "line": line,
            "src": os.path.basename(path),
            "group": opts.get("group", "global rules"),
            "file_hint": opts.get("file"),
        })
    return records, defaults


def declared_record(path, cls, opts, line, key, section, suffix, member, default_expr):
    """One catalog record for a declared setting of the client settings file."""
    return {
        "key": key,
        "receiver": "ConfigINI",
        "suffix": suffix,
        "section_expr": section_selectors.classify(
            f'"{section}"',
            context=f"code/{os.path.basename(path)}:{line} key {key!r}"),
        "default_expr": default_expr,
        "local_lhs": False,
        "member": member,
        "value_type": VALUE_TYPES[suffix],
        "declared_in": cls,
        "guard": None,
        "line": line,
        "src": os.path.basename(path),
        "group": opts.get("group", "client settings"),
        "file_hint": opts.get("file"),
    }


def hud_section_name(name):
    """The section of an element's settings, such as HudTimers for "timers"; hudlayout.cpp's Section_Name."""
    return "Hud" + "".join(part[:1].upper() + part[1:] for part in name.split("-"))


def extract_generated_settings(rows_path, table_path, cls, opts):
    """Pull the keys the HUD element table generates.

    Each row of Setting_Rows is a key every element offers whose Settings
    field holds the row's bit (Setting_Row_Bits); ALL_SETTINGS holds them all.
    """
    with open(rows_path, encoding="latin-1") as stream:
        rows_text = strip_comments(stream.read())
    with open(table_path, encoding="latin-1") as stream:
        table_text = strip_comments(stream.read())

    rows_block = re.search(r"Setting_Rows\[\]\s*=\s*\{(.*?)\n\};", rows_text, re.S)
    bits_block = re.search(r"Setting_Row_Bits\[\]\s*=\s*\{(.*?)\};", rows_text, re.S)
    if not rows_block or not bits_block:
        raise ValueError(f"code/{os.path.basename(rows_path)}: Setting_Rows or Setting_Row_Bits not found")
    rows = list(GENERATED_ROW_RE.finditer(rows_block.group(1)))
    bits = re.findall(r"HUD_SETTING_\w+", bits_block.group(1))
    if len(rows) != len(bits):
        raise ValueError("Setting_Rows and Setting_Row_Bits differ in length")
    all_bits = set(re.findall(r"HUD_SETTING_\w+", re.search(
        r"ALL_SETTINGS\s*=([^;]*);", table_text).group(1)))

    records = []
    defaults = {}
    row_line = rows_text[:rows_block.start()].count("\n") + 1
    for chunk in table_text.split(".Id = ")[1:]:
        name = re.search(r'\.Name\s*=\s*"([^"]+)"', chunk)
        settings = re.search(r"\.Settings\s*=\s*([\w| ]+?)\s*,", chunk)
        if not name or not settings:
            continue
        held = set(re.findall(r"HUD_SETTING_\w+", settings.group(1)))
        if "ALL_SETTINGS" in settings.group(1):
            held |= all_bits
        section = hud_section_name(name.group(1))
        for row, bit in zip(rows, bits):
            if bit not in held:
                continue
            suffix = "Bool" if row.group("kind") == "Flag" else "Int"
            member = row.group("member")
            defaults[member] = row.group("default").strip()
            records.append(declared_record(
                rows_path, cls, opts, row_line, row.group("key"), section, suffix, member, None))
    return records, defaults


def extract_declared_settings(path, cls, opts):
    """Pull the keys of one declared-settings table.

    A Flag member reads as a boolean, a Number with Names as a named string
    whose default is the name of its Default value, and any other Number as an
    integer. Defaults come from the table entry instead of a constructor.
    """
    with open(path, encoding="latin-1") as stream:
        raw = stream.read()
    text = strip_comments(raw)
    records = []
    defaults = {}
    matches = list(DECLARED_SETTING_RE.finditer(text))
    for index, match in enumerate(matches):
        end = matches[index + 1].start() if index + 1 < len(matches) else len(text)
        entry = text[match.end():end]
        flag = re.search(r"\.Flag\s*=\s*&\s*\w+::(\w+)", entry)
        number = re.search(r"\.Number\s*=\s*&\s*\w+::(\w+)", entry)
        default = re.search(r"\.Default\s*=\s*([^,}]+?)\s*,", entry)
        names = re.search(r"\.Names\s*=\s*\w+", entry)
        if not default or bool(flag) == bool(number):
            raise ValueError(
                f"code/{os.path.basename(path)}: setting {match.group('key')!r} "
                "needs a Default and exactly one of Flag and Number")
        key = match.group("key")
        line = text[:match.start()].count("\n") + 1
        default_expr = default.group(1).strip()
        member = (flag or number).group(1)
        if names:
            suffix = "String"
            name = re.search(
                r'\{\s*"([^"]+)"\s*,\s*' + re.escape(default_expr) + r"\s*\}", text)
            default_expr = f'"{name.group(1)}"' if name else None
            member = None
        elif flag:
            suffix = "Bool"
            defaults[member] = default_expr
            default_expr = None
        else:
            suffix = "Int"
            defaults[member] = default_expr
            default_expr = None
        records.append(declared_record(
            path, cls, opts, line, key, match.group("section"), suffix, member, default_expr))
    return records, defaults


def resolve_default(rec, all_defaults, tree):
    """Find a constructor candidate on the declaring class or its base chain.

    Several unrelated readers use the same member spelling. Searching every
    constructor map can therefore manufacture a plausible but false value. At
    each ancestry level, accept the expression only when every matching reader
    agrees; otherwise leave the editorial candidate unknown.
    """
    member = rec["member"]
    cls = rec["declared_in"]
    seen = set()
    while cls and cls not in seen:
        seen.add(cls)
        matches = {
            defaults[member]
            for reader, defaults in all_defaults.items()
            if reader.split("/", 1)[0] == cls and member in defaults
        } if member else set()
        if len(matches) == 1:
            return matches.pop()
        if len(matches) > 1:
            return None
        cls = tree.get(cls)
    # No constructor default -- a LITERAL default argument in the read itself
    # is authoritative (`Get_Int(hname, "Credits", 0)`) UNLESS the read stages
    # into a fresh local, where the literal is usually a sentinel the code
    # tests before applying (`int delay = Get_Int(..., -1)`). A mixed-case
    # identifier is the current-value idiom and an expression is opaque;
    # neither is a reliable omission candidate.
    if rec.get("local_lhs"):
        return None
    expr = rec.get("default_expr")
    if expr and re.match(
            r'^(-?[\d.]+f?|"[^"]*"|[A-Z][A-Z0-9_]*|true|false)$', expr):
        return expr
    return None


# Code constants translated to a possible modder-facing omission candidate --
# each spelling verified against the parser that reads the key
# (Get_SourceType/Get_BSizeType/... parse these names; plain-integer keys get
# the enum's numeric value). An unmapped constant yields no candidate rather
# than leaking code-speak into editorial review evidence.
KNOWN_DEFAULTS = {
    "NULL": "none",
    "MPH_IMMOBILE": "0",
    "BSIZE_11": "1x1",
    "BSIZE_FIRST": "1x1",
    "SOURCE_NORTH": "North",
    "CRATE_MONEY": "Money",
    "CRATE_HEAL_BASE": "HealBase",
    "LAND_CLEAR": "Clear",
    "MZONE_NORMAL": "Normal",
    "PIP_GREEN": "green",
    "DIFF_NORMAL": "1",
    "DIR_N": "0",
    "CALL_WAIT_CUSTOM": "3",
    "MAX_NETWORK_PLAYERS": "8",
    "ClassID_TeleportLocomotion": "the Teleport locomotor",
    "CELL_LEPTON_W": "256",
    "4*CELL_LEPTON_W": "1024",
    "9*CELL_LEPTON_W": "2304",
    "CELL_LEPTON": "256",
    "CELL_LEPTON/2": "128",
    "3*CELL_LEPTON/2": "384",
    "2*CELL_LEPTON": "512",
    "5*CELL_LEPTON/2": "640",
    "6*CELL_LEPTON": "1536",
    "32*CELL_LEPTON": "8192",
    "FACING_COUNT": "8",
    "2*TICKS_PER_SECOND": "30",
    "4*TICKS_PER_SECOND": "60",
    "20*TICKS_PER_SECOND": "300",
    "M_PI/2": "1.5708",
    "1.0/60.0": "0.0167",
}


def prettify_default(expr, value_type):
    if expr is None:
        return None
    e = " ".join(expr.split())
    # A quoted string literal is already exactly what the modder would write.
    if len(e) >= 2 and e.startswith('"') and e.endswith('"'):
        return e[1:-1]
    if value_type == "boolean":
        if e in ("false", "0"):
            return "no"
        if e in ("true", "1"):
            return "yes"
    if e == "false":
        return "0"
    if e == "true":
        return "1"
    if e.startswith("Point2D(") or e.startswith("Coord("):
        e = e[e.index("(") + 1:-1]
    e = e.replace(" ", "")
    if e in KNOWN_DEFAULTS:
        return KNOWN_DEFAULTS[e]
    if re.match(r"^[A-Z][A-Z0-9_]*_NONE$", e):
        return "none"
    if re.match(r"^-?0[xX][0-9A-Fa-f]+$", e):
        return str(int(e, 16))
    if re.match(r"^-?[\d.]+f?$", e):
        return e.rstrip("f")
    if re.match(r"^(-?[\d.]+f?,)+-?[\d.]+f?$", e):
        return e.rstrip("f").replace("f,", ",")
    if re.match(r"^(0[xX][0-9A-Fa-f]+,)+0[xX][0-9A-Fa-f]+$", e):
        return ",".join(str(int(p, 16)) for p in e.split(","))
    # An unrecognized identifier or expression is code, not an omission value a
    # modder could type -- retain no candidate rather than something confusing.
    if re.match(r"^[A-Za-z_0-9*/+.()-]+$", e):
        return None
    return expr.strip()


# Readers whose art reads have nothing to fall back to when Image= is absent.
# ObjectTypeClass::Read_INI passes the current GraphicName as its default and
# keeps it, so an art read under GraphicName lands on the object's own entry.
# BulletTypeClass::Read_INI reads Image= a second time with an empty default,
# which wipes that name before its own art reads run.
IMAGE_WITHOUT_FALLBACK_READERS = frozenset({'BulletTypeClass'})


def _section_variables(declared_in):
    # CampaignClass::Read_INI reads its own section, or the unlisted one Stray_Section finds for it.
    if declared_in == 'CampaignClass':
        return {'section': section_selectors.identifier('campaign')}
    if declared_in not in IMAGE_WITHOUT_FALLBACK_READERS:
        return None
    return {
        'GraphicName': section_selectors.image(None),
        'Graphic_Name()': section_selectors.image(None),
    }


def _scope_identity(scope):
    provenance = scope['_provenance']
    return '%s::%s' % (provenance['declared_in'], provenance['member'])


def _route_slug(text):
    return re.sub(r'^-|-+$', '', re.sub(r'[^a-z0-9]+', '-', str(text).lower()))


def _scope_order_signature(scope):
    """Stable ordering for scopes that would share one public route id.

    Route ids come from applies_to, so two scopes of one key with the same
    applicability are told apart only by their position in this list. Position
    is an extraction artifact -- unit order, then discovery order, then source
    order -- so a reader added anywhere earlier would silently swap two
    published routes. Order them by their own recorded content instead. The
    member name is the last resort because a read that names its destination is
    the one the catalog already identifies (adjudications key on
    declared_in::member); an anonymous read sorts behind it.
    """

    provenance = scope['_provenance']
    member = provenance['member']
    return (
        provenance['declared_in'] or '',
        scope['file'],
        scope['value_type'],
        json.dumps(scope['section'], sort_keys=True, separators=(',', ':')),
        json.dumps(sorted(scope['applies_to']), separators=(',', ':')),
        scope.get('note') or '',
        scope.get('precedence') or '',
        member is None,
        member or '',
    )


def _order_shared_route_scopes(key, scopes):
    """Sort only the scopes that collide on one route id, in place of position."""

    groups = {}
    for index, scope in enumerate(scopes):
        base = _route_slug(scope['applies_to'][0]) if scope['applies_to'] else ''
        groups.setdefault(base, []).append(index)

    ordered = list(scopes)
    for base, indices in groups.items():
        if len(indices) < 2:
            continue
        ranked = sorted(
            (scopes[index] for index in indices), key=_scope_order_signature)
        signatures = [_scope_order_signature(scope) for scope in ranked]
        if len(set(signatures)) != len(signatures):
            raise ValueError(
                '%s: two scopes share the public route id %r and every recorded '
                'field, so their published routes would depend on extraction '
                'order; distinguish the reads or adjudicate one away'
                % (key, base))
        for slot, scope in zip(indices, ranked):
            ordered[slot] = scope
    return ordered


def _same_reader_family(left, right, tree):
    left_provenance = left['_provenance']
    right_provenance = right['_provenance']
    return (
        left_provenance['member'] == right_provenance['member']
        and related(
            tree,
            left_provenance['declared_in'],
            right_provenance['declared_in'],
        )
    )


def _record_contexts(rec, tree, loader_contexts, extraction_unit):
    if rec.get('group'):
        return [{
            'class': None,
            'applies_to': list(rec['group']) if isinstance(rec['group'], tuple) else [rec['group']],
            'loader_receiver': None,
            'file_class': extraction_unit,
            'applicability_family': None,
        }]

    declared_in = rec['declared_in']
    object_reader = (
        declared_in == 'ObjectTypeClass'
        or 'ObjectTypeClass' in ancestry(tree, declared_in)
    )
    if object_reader:
        contexts = [
            {
                'class': context['class'],
                'applies_to': [context['applies_to']],
                'loader_receiver': context['receiver'],
                'file_class': context['class'],
                'applicability_family': 'object',
            }
            for context in loader_contexts
            if (
                declared_in == context['class']
                or declared_in in ancestry(tree, context['class'])
            )
        ]
        # Keep rules-backed contexts together and ahead of the AnimType art
        # context so scope and fragment ordering remain deterministic.
        return sorted(
            contexts,
            key=lambda context: (
                context['loader_receiver'] != 'ini',
                context['applies_to'],
            ),
        )

    # Preserve the historical single descendant scope for every unrelated
    # reader.  Only ObjectTypeClass and its derived readers are caller-expanded.
    return [{
        'class': None,
        'applies_to': sorted({
            CONCRETE_TYPES[concrete]
            for concrete in descendants(tree, declared_in)
            if concrete in CONCRETE_TYPES
        }),
        'loader_receiver': None,
        'file_class': extraction_unit,
        'applicability_family': ('legacy', extraction_unit),
    }]


def _scope_file(rec, context):
    receiver = rec['receiver']
    if receiver == 'ini' and context.get('loader_receiver'):
        receiver = context['loader_receiver']
    ini_file = INI_FILES.get(receiver)
    if ini_file is None:
        concrete = context.get('file_class') or rec['declared_in']
        ini_file = (
            rec.get('file_hint')
            or TYPE_FILE.get(concrete, DEFAULT_TYPE_FILE)
        )
    return ini_file


def _fold_supersedes(scope, previous):
    """Which of two identical reads owns the scope they fold into.

    Two readers can make the same read for the same concrete type -- a derived
    Read_INI re-reading a setting its base already read, or one class reading
    one scenario entry from two of its own methods. Keeping whichever arrived
    first made the surviving declaration, and whether the type stayed inside its
    family's scope at all, depend on the order the units happened to be visited
    in, so a unit added to either list could split or merge a published scope.

    Settle it on recorded content: cite where the setting is introduced, which
    is the shallowest declaring class -- the one whose scope covers the widest
    family -- and then that class's earliest read. A repeat of the same read
    into the same member is a re-application, not a second setting, so the later
    site is the weaker citation: PrimaryFireFLH is applied to the elite weapon
    slot after the primary one, and Image is re-read by BulletTypeClass after
    ObjectTypeClass has already read it for every type.
    """

    return scope['_order'] < previous['_order']


def _chain_signature(chain):
    return tuple(
        (
            _scope_identity(scope),
            scope['_provenance']['source'],
            # Provenance cites a file, so the read position distinguishes two
            # reads of one key in one file.
            scope['_order'],
            scope['file'],
            json.dumps(scope['section'], sort_keys=True, separators=(',', ':')),
            scope['value_type'],
        )
        for scope in chain
    )


def build(records_by_cls, defaults_by_cls, tree, loader_contexts=None):
    '''Build one generated entry per key from concrete reader call chains.'''
    if loader_contexts is None:
        loader_contexts = object_type_loader_contexts(tree=tree)

    keys = {}
    applicability_lists = {}

    def shared_applicability(values, family):
        values = sorted(values)
        if family is None:
            return list(values)
        identity = (family, tuple(values))
        return applicability_lists.setdefault(identity, list(values))

    for extraction_unit, records in records_by_cls.items():
        for rec in records:
            default_section_source = (
                'campaign'
                if rec.get('declared_in') == 'CampaignClass'
                else 'object-type'
            )
            section = section_selectors.classify(
                rec['section_expr'],
                variables=_section_variables(rec.get('declared_in')),
                default_identifier=default_section_source,
                context='code/%s:%d key %r' % (
                    rec['src'], rec['line'], rec['key']),
            )
            default_candidate = prettify_default(
                resolve_default(rec, defaults_by_cls, tree), rec['value_type'])

            entry = keys.setdefault(rec['key'], {
                'key': rec['key'],
                'scopes': [],
            })
            for context in _record_contexts(
                    rec, tree, loader_contexts, extraction_unit):
                ini_file = _scope_file(rec, context)
                if section['kind'] == 'image' and ini_file == DEFAULT_TYPE_FILE:
                    ini_file = 'art.ini'
                scope = {
                    'applies_to': shared_applicability(
                        context['applies_to'],
                        context['applicability_family'],
                    ),
                    'file': ini_file,
                    # Concrete caller clones are separate public scopes. Keep
                    # their selector objects independent; read-chain entries
                    # below still share the winning selector as before.
                    'section': dict(section),
                    'value_type': rec['value_type'],
                    'status': 'generated',
                    '_provenance': {
                        'default_candidate': default_candidate,
                        'declared_in': rec['declared_in'],
                        'member': rec['member'],
                        'source': 'code/%s' % rec['src'],
                        'guard': rec['guard'],
                    },
                    '_context': tuple(context['applies_to']),
                    '_applicability_family': context['applicability_family'],
                    '_order': (
                        depth_of(tree, rec['declared_in']),
                        rec['line'],
                    ),
                }

                # A discovered source site is expanded once per concrete caller.
                # Repeated enrollment of that same site must not duplicate a read.
                duplicate = next((
                    previous for previous in entry['scopes']
                    if (
                        previous['_context'] == scope['_context']
                        and _same_reader_family(previous, scope, tree)
                        and previous['file'] == scope['file']
                        and previous['section'] == scope['section']
                        and previous['value_type'] == scope['value_type']
                    )
                ), None)
                if duplicate is None:
                    entry['scopes'].append(scope)
                elif _fold_supersedes(scope, duplicate):
                    duplicate.clear()
                    duplicate.update(scope)

    for entry in keys.values():
        context_chains = []
        for scope in entry['scopes']:
            for chain in context_chains:
                if (
                    chain[0]['_context'] == scope['_context']
                    and _same_reader_family(chain[0], scope, tree)
                ):
                    chain.append(scope)
                    break
            else:
                context_chains.append([scope])

        resolved = []
        for chain in context_chains:
            chain.sort(key=lambda scope: scope['_order'])
            winner = dict(chain[-1])
            winner['_chain'] = list(chain)
            winner['_chain_signature'] = _chain_signature(chain)
            if len(chain) > 1:
                winner['read_from'] = [
                    {
                        'file': scope['file'],
                        'section': scope['section'],
                        'value_type': scope['value_type'],
                        'applies_to': list(scope['applies_to']),
                    }
                    for scope in chain
                ]
                if len({
                    (scope['file'], scope['value_type']) for scope in chain
                }) > 1:
                    winner['precedence'] = (
                        'read more than once -- the %s value is applied last and '
                        'overrides the others' % winner['file']
                    )
                else:
                    winner['precedence'] = (
                        'accepted under more than one entry heading; the last one '
                        'the engine reads wins'
                    )
            resolved.append(winner)

        coalesced = []
        for scope in resolved:
            previous = next((
                candidate for candidate in coalesced
                if candidate['_chain_signature'] == scope['_chain_signature']
            ), None)
            if previous is None:
                coalesced.append(scope)
                continue
            previous['applies_to'] = sorted(set(
                previous['applies_to'] + scope['applies_to']))

        for scope in coalesced:
            family = scope.get('_applicability_family')
            if family == 'object':
                family = 'object-result'
            scope['applies_to'] = shared_applicability(
                scope['applies_to'], family)
            if scope.get('read_from'):
                for read in scope['read_from']:
                    read['applies_to'] = scope['applies_to']

        families = []
        for scope in coalesced:
            for family in families:
                if _same_reader_family(family[0], scope, tree):
                    family.append(scope)
                    break
            else:
                families.append([scope])
        if len(families) > 1:
            for scope in coalesced:
                scope['status'] = 'needs_review'

        for scope in coalesced:
            scope.pop('_context', None)
            scope.pop('_applicability_family', None)
            scope.pop('_order', None)
            scope.pop('_chain', None)
            scope.pop('_chain_signature', None)
        entry['scopes'] = _order_shared_route_scopes(entry['key'], coalesced)

    # Entry lookup compares the raw bytes of the name (INISection::Find_Entry, code/ini.cpp).
    # INI keys are case-sensitive, so near-miss spellings remain distinct and
    # cross-reference one another as a modding warning.
    by_lower = {}
    for name in keys:
        by_lower.setdefault(name.lower(), []).append(name)
    for names in by_lower.values():
        if len(names) > 1:
            for name in names:
                keys[name]['case_collides_with'] = sorted(
                    other for other in names if other != name)
    return keys


def load_adjudications():
    if not os.path.exists(ADJUDICATIONS_PATH):
        return {}
    with open(ADJUDICATIONS_PATH, encoding="utf-8") as fh:
        return _yaml().safe_load(fh) or {}


def apply_adjudications(keys, adjudications):
    '''Merge curated collision verdicts into every matching caller context.

    Stable reader/member identities may now produce more than one scope when
    concrete callers use different files or selectors.  One verdict covers all
    such clones.  A `specializes` relation is the only operation allowed to
    subtract a derived scope from broader applicability, and only after proving
    that both scopes use the same file and section selector.
    '''
    stale = []
    for key, verdicts in adjudications.items():
        entry = keys.get(key)
        if entry is None:
            stale.append('%s: key no longer extracted' % key)
            continue
        verdicts = verdicts or {}

        def scopes_for(identity):
            return [
                scope for scope in entry['scopes']
                if _scope_identity(scope) == identity
            ]

        # Absorption removes every context clone of the duplicate identity.
        for ident, verdict in verdicts.items():
            verdict = verdict or {}
            if not scopes_for(ident):
                stale.append('%s: scope %s not found' % (key, ident))
                continue
            for victim_id in verdict.get('absorbs', []):
                victims = scopes_for(victim_id)
                if not victims:
                    stale.append(
                        '%s: absorbed scope %s not found' % (key, victim_id))
                    continue
                entry['scopes'] = [
                    scope for scope in entry['scopes']
                    if _scope_identity(scope) != victim_id
                ]

        # A derived interpretation specializes a broad interpretation only in
        # the identical public lookup context.  Different files or selectors
        # remain additive even when applicability is a strict subset.
        for ident, verdict in verdicts.items():
            verdict = verdict or {}
            target_id = verdict.get('specializes')
            if not target_id:
                continue
            specialists = scopes_for(ident)
            targets = scopes_for(target_id)
            if not specialists:
                # The missing identity was already reported above.
                continue
            if not targets:
                stale.append(
                    '%s: specialization target %s not found for %s'
                    % (key, target_id, ident))
                continue

            for specialist in specialists:
                narrow = set(specialist['applies_to'])
                candidates = [
                    target for target in targets
                    if (
                        target['file'] == specialist['file']
                        and target['section'] == specialist['section']
                        and narrow < set(target['applies_to'])
                    )
                ]
                if len(candidates) != 1:
                    stale.append(
                        '%s: %s specializes %s only when exactly one broader '
                        'same-file/same-section scope matches (found %d)'
                        % (key, ident, target_id, len(candidates)))
                    continue
                target = candidates[0]
                target['applies_to'] = sorted(
                    set(target['applies_to']) - narrow)
                target['shares_name_with'] = (
                    specialist['_provenance']['member'])

        for ident, verdict in verdicts.items():
            verdict = verdict or {}
            matches = scopes_for(ident)
            if not matches:
                # Missing identities were reported during structural handling.
                continue
            for scope in matches:
                if scope.get('status') == 'needs_review':
                    scope['status'] = 'reviewed'
                if verdict.get('note'):
                    scope['note'] = verdict['note']
    return stale
