import unittest

from synthetic_component import VisibleSubject, replay_orientations


class SyntheticViewpointTest(unittest.TestCase):
    def test_stable_visible_subject_identity(self) -> None:
        subject = VisibleSubject("subject-1")
        self.assertEqual("subject-1", subject.subject_id)
        print("ASSERT-P5A-SUBJECT-IDENTITY PASS")

    def test_user_controlled_viewpoint(self) -> None:
        subject = VisibleSubject("subject-1")
        self.assertEqual("subject-1:side", subject.set_viewpoint("side"))
        print("ASSERT-P5A-VIEWPOINT-CONTROL PASS")

    def test_multiple_orientation_replay(self) -> None:
        subject = VisibleSubject("subject-1")
        self.assertEqual(
            ["subject-1:front", "subject-1:side", "subject-1:rear"],
            replay_orientations(subject),
        )
        print("ASSERT-P5A-MULTIPLE-ORIENTATIONS PASS")
