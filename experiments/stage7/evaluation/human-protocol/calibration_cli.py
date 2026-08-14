"""Foreground-only CLI for the public, content-blind calibration interface."""

from __future__ import annotations

import argparse
import os
from typing import Callable

from calibration_interface import CalibrationSession, PanelReference, load_public_config
from review_timing import Judgment, ReviewIntegrityError, TimingFlagPolicy


class PanelLaunchError(ReviewIntegrityError):
    """Raised when the operating system did not accept a viewer launch."""


def default_panel_launcher(panel_path: str) -> None:
    """Ask Windows to open an opaque path without inspecting the referenced file."""

    startfile = getattr(os, "startfile", None)
    if os.name != "nt" or startfile is None:
        raise PanelLaunchError("Windows default-viewer launch is unavailable")
    try:
        startfile(panel_path)
    except OSError as exc:
        raise PanelLaunchError(f"default viewer launch failed: {exc}") from exc


def launch_and_record_source(
    session: CalibrationSession,
    panel_path: str,
    *,
    launcher: Callable[[str], None] = default_panel_launcher,
) -> None:
    """Record source-open only after the injected launcher returns successfully."""

    try:
        launcher(panel_path)
    except PanelLaunchError:
        raise
    except Exception as exc:
        raise PanelLaunchError(f"default viewer launch failed: {exc}") from exc
    session.mark_source_opened()


def _policy(raw: dict) -> TimingFlagPolicy:
    return TimingFlagPolicy(**raw)


def run(
    config_path: str,
    output_path: str,
    *,
    launcher: Callable[[str], None] = default_panel_launcher,
) -> int:
    raw = load_public_config(config_path)
    session = CalibrationSession(
        reviewer_id=raw["reviewer_id"],
        session_id=raw["session_id"],
        panels=(PanelReference(**item) for item in raw["panels"]),
        timing_policy=_policy(raw["timing_policy"]),
        fresh_workload_consent=raw.get("fresh_workload_consent") is True,
    )
    print("Reference-only calibration; panel bytes are handled only by the Windows viewer.")
    for panel in session.panels:
        input(f"Press Enter to deliver and open {panel.panel_id}: {panel.panel_path}\n")
        session.open_panel(panel.panel_id)
        source_opened = False
        try:
            launch_and_record_source(session, panel.panel_path, launcher=launcher)
            source_opened = True
        except PanelLaunchError as exc:
            print(f"Launch failed; no source-open event recorded: {exc}")
        while True:
            command = input(
                "Command [source/open | pause REASON | resume | PASS REASON | FIX REASON | HOLD REASON | abort]: "
            ).strip()
            name, _, argument = command.partition(" ")
            normalized = name.upper()
            if normalized in {"SOURCE", "OPEN"} and not argument:
                try:
                    launch_and_record_source(session, panel.panel_path, launcher=launcher)
                    source_opened = True
                except PanelLaunchError as exc:
                    print(f"Launch failed; no source-open event recorded: {exc}")
            elif normalized == "PAUSE" and argument.strip():
                session.pause(argument.strip())
            elif normalized == "RESUME" and not argument:
                session.resume()
            elif normalized == "ABORT" and not argument:
                print("Calibration aborted; no output was written.")
                return 3
            elif normalized in {item.value for item in Judgment} and argument.strip():
                if not source_opened:
                    print("A successful viewer launch is required before judgment lock.")
                    continue
                session.lock_judgment(Judgment(normalized), argument.strip())
                break
            else:
                print("Invalid command or missing reason.")
    session.complete()
    written = session.export(output_path)
    print(f"Locked canonical session exported to {written}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--config", required=True)
    parser.add_argument("--output", required=True)
    args = parser.parse_args()
    try:
        return run(args.config, args.output)
    except (KeyError, TypeError, ValueError, ReviewIntegrityError) as exc:
        parser.error(str(exc))
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
