import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "firmware" / "scripts"))
from check_workflow_action_pins import check_workflows


class WorkflowActionPinTests(unittest.TestCase):
    def check(self, content, name="ci.yml"):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / name).write_text(content, encoding="utf-8")
            return check_workflows(root)

    def test_rejects_mutable_step_refs_in_both_workflow_extensions(self):
        for name in ("ci.yml", "ci.yaml"):
            with self.subTest(name=name):
                failures = self.check("steps:\n  - uses: actions/checkout@v4\n", name)
                self.assertEqual(len(failures), 1)

    def test_accepts_pinned_list_and_mapping_values(self):
        sha = "a" * 40
        content = (
            f"  - uses: actions/checkout@{sha} # v4\n"
            f"    uses: 'owner/action@{sha}'\n"
            "  - uses: ./local-action\n"
        )
        self.assertEqual(self.check(content), [])

    def test_rejects_unpinned_quoted_and_missing_references(self):
        for value in ('"owner/action@main"', "owner/action", ""):
            with self.subTest(value=value):
                self.assertEqual(len(self.check(f"  - uses: {value}\n")), 1)

    def test_fails_when_no_workflows_exist(self):
        with tempfile.TemporaryDirectory() as directory:
            self.assertEqual(len(check_workflows(Path(directory))), 1)


if __name__ == "__main__":
    unittest.main()
