from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "native" / "src" / "animation_workspace.cpp"


class AnimationWorkspaceAccessibilityTests(unittest.TestCase):
    def test_generated_action_buttons_are_reachable_and_named(self) -> None:
        source = SOURCE.read_text(encoding="utf-8")
        self.assertIn("button->setFocusPolicy(Qt::StrongFocus);", source)
        self.assertIn("button->setAccessibleName(qString(control.caption));", source)
        self.assertIn("button->setAccessibleDescription(qString(control.tooltip));", source)

    def test_generated_action_buttons_meet_target_size(self) -> None:
        source = SOURCE.read_text(encoding="utf-8")
        self.assertIn("button->setMinimumHeight(44);", source)
        self.assertNotIn("button->setMinimumHeight(42);", source)
        self.assertNotIn("button->setMinimumHeight(34);", source)


if __name__ == "__main__":
    unittest.main()
