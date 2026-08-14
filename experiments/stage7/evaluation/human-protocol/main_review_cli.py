"""Foreground-only resumable CLI for the public content-blind main review."""

from __future__ import annotations

import argparse
from typing import Callable
from uuid import uuid4

from calibration_cli import PanelLaunchError, default_panel_launcher
from main_review import MainReviewStore, load_main_review_config
from review_timing import Judgment, LimitState, ReviewIntegrityError


def _launch(action: Callable[[Callable[[str], None]], None], launcher, label: str) -> bool:
    try:
        action(launcher)
        return True
    except Exception as exc:
        error = exc if isinstance(exc, PanelLaunchError) else PanelLaunchError(str(exc))
        print(f"{label} launch failed; no source-open event recorded: {error}")
        return False


def run(config_path: str, checkpoint_path: str, output_path: str, *, launcher=default_panel_launcher) -> int:
    config = load_main_review_config(config_path)
    store = MainReviewStore(config, checkpoint_path)
    print(
        f"Resumable content-blind review: {store.locked_panel_count}/75 panels and "
        f"{store.locked_count}/105 rows locked."
    )
    while not store.complete:
        panel = store.next_panel
        assert panel is not None
        input(f"Press Enter to open neutral panel {panel.panel_id}.\n")
        transaction = store.begin_next_panel(f"MAIN-REVIEW-{uuid4()}")
        neutral_opened = _launch(transaction.launch_neutral, launcher, "Neutral panel")
        while not neutral_opened:
            command = input("Command [open/retry | abort]: ").strip().upper()
            if command in {"OPEN", "RETRY"}:
                neutral_opened = _launch(transaction.launch_neutral, launcher, "Neutral panel")
            elif command == "ABORT":
                print("Review stopped; last atomic checkpoint remains authoritative.")
                return 3

        panel_segment = None
        for row_number, _ in enumerate(panel.rows, start=1):
            row = transaction.open_next_row()
            print(f"Linked row {row.row_id} ({row_number}/{len(panel.rows)}).")
            if row.case_id in {"NCR-0941", "NCR-0896"}:
                while True:
                    establishes = input("Independently, what does the neutral evidence establish? ").strip()
                    does_not = input("Independently, what does it not establish? ").strip()
                    state_raw = input("State [SUPPORTED | CONTRADICTED | HOLD]: ").strip().upper()
                    try:
                        transaction.lock_limit_first(
                            establishes=establishes, does_not_establish=does_not,
                            state=LimitState(state_raw),
                        )
                        break
                    except (ValueError, ReviewIntegrityError) as exc:
                        print(f"Limit-first response was not locked: {exc}")
                candidate_opened = _launch(
                    transaction.reveal_and_launch_candidate, launcher, "Candidate boundary"
                )
                while not candidate_opened:
                    command = input("Command [open/retry | abort]: ").strip().upper()
                    if command in {"OPEN", "RETRY"}:
                        candidate_opened = _launch(
                            transaction.reveal_and_launch_candidate, launcher, "Candidate boundary"
                        )
                    elif command == "ABORT":
                        print("Review stopped; current uncommitted panel will be replayed.")
                        return 3

            while True:
                command = input(
                    "Command [open | pause REASON | resume | PASS REASON | FIX REASON | HOLD REASON | abort]: "
                ).strip()
                name, _, argument = command.partition(" ")
                normalized = name.upper()
                if normalized == "OPEN" and not argument:
                    action = (transaction.reveal_and_launch_candidate
                              if row.case_id in {"NCR-0941", "NCR-0896"}
                              else transaction.launch_neutral)
                    _launch(action, launcher, "Source")
                elif normalized == "PAUSE" and argument.strip():
                    try:
                        transaction.pause(argument.strip())
                    except ReviewIntegrityError as exc:
                        print(f"Pause not recorded: {exc}")
                elif normalized == "RESUME" and not argument:
                    try:
                        transaction.resume()
                    except ReviewIntegrityError as exc:
                        print(f"Resume not recorded: {exc}")
                elif normalized == "ABORT" and not argument:
                    print("Review stopped; current uncommitted panel will be replayed.")
                    return 3
                elif normalized in {item.value for item in Judgment} and argument.strip():
                    try:
                        panel_segment = transaction.finish_row(
                            Judgment(normalized), argument.strip()
                        )
                    except ReviewIntegrityError as exc:
                        print(f"Judgment was not locked: {exc}")
                    else:
                        break
                else:
                    print("Invalid command or missing reason.")

        assert panel_segment is not None
        store.commit_panel(panel_segment)
        print(
            f"Atomic panel checkpoint committed: {store.locked_panel_count}/75 panels, "
            f"{store.locked_count}/105 rows."
        )

        if not store.complete and input("Continue? [Y/n]: ").strip().upper() == "N":
            print("Review stopped; resume from the current atomic checkpoint.")
            return 0

    written = store.export_complete(output_path)
    print(f"Completeness gate passed: 105/105. Canonical export: {written}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--config", required=True)
    parser.add_argument("--checkpoint", required=True)
    parser.add_argument("--output", required=True)
    args = parser.parse_args()
    try:
        return run(args.config, args.checkpoint, args.output)
    except (KeyError, TypeError, ValueError, ReviewIntegrityError) as exc:
        parser.error(str(exc))
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
