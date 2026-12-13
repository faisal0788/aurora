import unittest
from state_diff import frames, records
from pathlib import Path
from tempfile import TemporaryDirectory

class Audit(unittest.TestCase):
    def test_detect_equal_truncation(self):
        with TemporaryDirectory() as tmp:
            path = Path(tmp)/'audit'
            rows = ''.join(f'Frame {t} 1 1\nHouse 0 1 0 0 0\n0 A 0 1 1 0 42 1 1 0 2 0\n'
                           for t in (1, 30, 60, 90, 120))
            path.write_text(rows)
            self.assertEqual(len(frames(path)),5)
            for broken in (rows+'Frame 120 1 1\n', rows.rsplit('0 A',1)[0],
                           rows+'Frame 180 0 0\n', rows.replace('0 A','1 A')):
                path.write_text(broken)
                with self.assertRaises(SystemExit):
                    frames(path)

    def test_reordered_slots(self):
        self.assertEqual(records(['1 A 0 42','2 B 0 50']),records(['1 B 0 50','2 A 0 42']))

    def test_changed_position(self):
        self.assertNotEqual(records(['1 A 0 42 10 0']),records(['1 A 0 43 10 0']))

    def test_missing_duplicate(self):
        self.assertNotEqual(records(['1 A 0 42','2 A 0 42']),records(['1 A 0 42']))

    def test_house_index_and_selection(self):
        self.assertNotEqual(records(['House 1 100']),records(['House 2 100']))
        self.assertNotEqual(records(['1 A 0 42 1']),records(['1 A 0 42 0']))

if __name__ == '__main__':
    unittest.main()
