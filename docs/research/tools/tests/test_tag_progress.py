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


if __name__ == "__main__":
    unittest.main()
