import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import tag_progress  # noqa: E402

SOURCE = '''
void Read(INIClass & ini) {
    Speed = ini.Get_Float(Name(), "BuildTime.Speed", Speed);
    char c = '"';
    sprintf(entry, "Versus.%s", armor);
    sprintf(entry, "%s", name);
    Note("Escaped \\" quote", "Insignia.Rookie");
    Flight.Read(ini, Name(), "Missile.");
    PauseFrames = ini.Get_Int(section, key("PauseFrames").c_str(), PauseFrames);
}
'''


class TagProgressTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.code = Path(self.tmp.name) / "code"
        self.code.mkdir()
        (self.code / "read.cpp").write_text(SOURCE, encoding="latin-1")
        self.reader = tag_progress.Reader(self.code)

    def tearDown(self):
        self.tmp.cleanup()

    def test_exact_literal(self):
        self.assertTrue(self.reader.reads("buildtime.speed"))
        self.assertTrue(self.reader.reads("Insignia.Rookie"))
        self.assertFalse(self.reader.reads("BuildTime.Cost"))

    def test_format_literal(self):
        self.assertTrue(self.reader.reads("Versus.heavy"))
        self.assertTrue(self.reader.reads_name("Versus.<x>"))

    def test_prefix_literal(self):
        self.assertTrue(self.reader.reads("Missile.PauseFrames"))
        self.assertFalse(self.reader.reads("Missile.TurnRate"))

    def test_bare_placeholder_matches_nothing(self):
        self.assertFalse(self.reader.reads("Anything.At.All"))

    def test_family_matcher(self):
        match = tag_progress.name_matcher("Versus.<x>.Retaliate")
        self.assertTrue(match("versus.heavy.retaliate"))
        self.assertFalse(match("versus.heavy"))
        self.assertTrue(tag_progress.name_matcher("Survivor.Side")("survivor.side2"))

    def test_tick_table(self):
        table = Path(self.tmp.name) / "tags.md"
        table.write_text("| `BuildTime.Speed` | a |\n| ✔ `BuildTime.Cost` | b |\n| `Other` | c |\n", encoding="utf-8")
        doubtful = tag_progress.tick_table(table, ["BuildTime.Speed", "BuildTime.Cost"], self.reader)
        lines = table.read_text(encoding="utf-8").splitlines()
        self.assertEqual(lines[0], "| ✔ `BuildTime.Speed` | a |")
        self.assertEqual(lines[2], "| `Other` | c |")
        self.assertEqual(doubtful, ["BuildTime.Cost"])

    def test_numbers_places_and_not_needed(self):
        (self.code / "mapnumbers.h").write_text("""
	inline constexpr RangeType PhobosActions[] = {
		{501, 503, RUNS, "Edit"},
		{800, 800, MISSING, "Create Banner"},
	};
	inline constexpr RangeType PhobosScriptLines[] = {
		{10000, 10017, RUNS, "Attack"},
	};
""", encoding="latin-1")
        places = {"Deploy search": ("code/read.cpp", "Flight.Read(ini"), "Gone": ("code/read.cpp", "No_Such_Call("),
                  "BuildTime.Speed": (tag_progress.UNFINISHED, "only for units")}
        reader = tag_progress.Reader(self.code, places, {"deadkey"})
        self.assertTrue(reader.reads_name("Trigger action 502 (Generate random number)"))
        self.assertFalse(reader.reads_name("Trigger action 800 (Display Banner (local variable))"))
        self.assertFalse(reader.reads_name("Trigger event 501 (Local variable <)"))
        self.assertTrue(reader.reads_name("Script action 10017"))
        self.assertTrue(reader.reads_name("Deploy search"))
        self.assertFalse(reader.reads_name("Gone"))
        self.assertFalse(reader.reads_name("BuildTime.Speed"))
        self.assertTrue(reader.reads_name("DeadKey"))


if __name__ == "__main__":
    unittest.main()
