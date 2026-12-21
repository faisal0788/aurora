"""Synthetic cases only. All CSV fixtures stay in memory."""
import csv
import io
import unittest

if __package__:
    from . import score
else:
    import score


def cohort():
    return [dict(participant=pid, first_play="yes", coached="no", status="complete",
                 deploy_s="0", income_s="180.5", counter_s="300",
                 defeat_source="own", defeat_answer="Synthetic, test only", explains_defeat="yes")
            for pid in score.IDS]


def parse(records):
    data = io.StringIO()
    writer = csv.DictWriter(data, fieldnames=score.FIELDS)
    writer.writeheader()
    writer.writerows(records)
    data.seek(0)
    return score.read_sheet(data)


class ScoringTests(unittest.TestCase):
    def test_blank_is_not_failure(self):
        rows = parse([{"participant": pid} for pid in score.IDS])
        self.assertEqual({score.classify(row) for row in rows.values()}, {"missing"})
        self.assertIn("INCOMPLETE", score.report(rows))

    def test_inclusive_cutoff_and_eight_same_players(self):
        records = cohort()
        records[0]["income_s"] = "300.001"
        records[1]["deploy_s"] = "miss"
        rows = parse(records)
        self.assertEqual(score.classify(rows["P01"]), "fail")
        self.assertEqual(score.classify(rows["P02"]), "fail")
        self.assertEqual(score.classify(rows["P03"]), "pass")
        self.assertIn("Phase 10 first play  MET", score.report(rows))

    def test_per_task_majorities_are_insufficient(self):
        records = cohort()
        for i, key in enumerate(score.TIMES):
            records[i][key] = "miss"
        result = score.report(parse(records))
        self.assertIn("NOT MET", result)
        self.assertIn("7/10", result)

    def test_no_pass_for_unfinished_cohort_even_with_nine_successes(self):
        for key in ("first_play", "coached", "status", *score.TIMES):
            with self.subTest(key=key):
                records = cohort()
                records[-1][key] = ""
                self.assertIn("INCOMPLETE", score.report(parse(records)))

    def test_missing_defeat_interview_cannot_change_timed_target(self):
        records = cohort()
        for row in records:
            row.update(defeat_source="", defeat_answer="", explains_defeat="")
        records[0]["deploy_s"] = "miss"
        records[1]["counter_s"] = "301"
        result = score.report(parse(records))
        self.assertIn("Phase 10 first play  MET", result)
        self.assertIn("8/10", result)
        self.assertIn("yes 0   no 0   unrated 0   missing 10", result)

    def test_defeat_ratings_require_a_recorded_answer(self):
        records = cohort()
        records[0].update(defeat_answer="")
        records[1].update(explains_defeat="")
        records[2].update(explains_defeat="no")
        result = score.report(parse(records))
        self.assertIn("10/10", result)
        self.assertIn("yes 7   no 1   unrated 1   missing 1", result)

    def test_stopped_preserves_denominator(self):
        records = cohort()
        for row in records[:3]:
            row.update(status="stopped", defeat_answer="", explains_defeat="")
        rows = parse(records)
        self.assertEqual(score.classify(rows["P01"]), "stopped")
        self.assertIn("NOT MET", score.report(rows))
        self.assertIn("7/10", score.report(rows))

    def test_ineligible_participant_blocks_claim(self):
        for key, value in (("first_play", "no"), ("coached", "yes")):
            records = cohort()
            records[0][key] = value
            rows = parse(records)
            self.assertEqual(score.classify(rows["P01"]), "ineligible")
            self.assertIn("INCOMPLETE", score.report(rows))

    def test_reference_and_follow_up(self):
        records = cohort()
        records[0].update(defeat_source="reference", route_readable="no", loss_readable="no",
                          muted_alert="yes", alert_s="1.25")
        records[1].update(muted_alert="no")
        records[2].update(muted_alert="unavailable")
        result = score.report(parse(records))
        self.assertIn("10/10", result)
        self.assertIn("yes 1   no 1   unavailable 1   blank 7", result)

    def test_reject_bad_entries(self):
        for key, value in (("first_play", "maybe"), ("counter_s", "-1"), ("income_s", "NaN"),
                           ("deploy_s", "5:00"), ("alert_s", "12"), ("participant", "P10"),
                           ("participant", "P11")):
            records = cohort()
            records[0][key] = value
            with self.subTest(key=key, value=value), self.assertRaises(ValueError):
                parse(records)
        with self.assertRaises(ValueError):
            parse(cohort()[:-1])


if __name__ == "__main__":
    unittest.main()
