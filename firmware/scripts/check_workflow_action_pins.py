#!/usr/bin/env python3
"""Fail when a workflow uses a mutable GitHub Action ref."""

from __future__ import annotations

import re
import sys
from pathlib import Path

WORKFLOW_DIR = Path(__file__).resolve().parents[2] / ".github" / "workflows"
USES_LINE = re.compile(r"^\\s*uses:\\s*([^\\s#]+)")
COMMIT_SHA = re.compile(r"[0-9a-f]{40}")


def check_workflows() -> list[str]:
    failures: list[str] = []
    workflow_files = sorted(WORKFLOW_DIR.glob("*.yml"))
    if not workflow_files:
        return [f"No workflow files found in {WORKFLOW_DIR}"]

    for workflow in workflow_files:
        for line_number, line in enumerate(
            workflow.read_text(encoding="utf-8").splitlines(), start=1
        ):
            match = USES_LINE.match(line)
            if match is None:
                continue
            action_ref = match.group(1)
            if action_ref.startswith(("./", "docker://")):
                continue
            if "@" not in action_ref:
                failures.append(
                    f"{workflow}:{line_number}: action reference has no immutable SHA"
                )
                continue
            _, revision = action_ref.rsplit("@", maxsplit=1)
            if COMMIT_SHA.fullmatch(revision) is None:
                failures.append(
                    f"{workflow}:{line_number}: expected a 40-character lowercase commit SHA"
                )
    return failures


def main() -> int:
    failures = check_workflows()
    if failures:
        print("\\n".join(failures), file=sys.stderr)
        return 1
    print(f"Immutable action pins verified in {WORKFLOW_DIR}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
