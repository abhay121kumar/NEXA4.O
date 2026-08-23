class VisibleSubject:
    def __init__(self, subject_id: str) -> None:
        self.subject_id = subject_id

    def set_viewpoint(self, orientation: str) -> str:
        return f"{self.subject_id}:{orientation}"


def replay_orientations(subject: VisibleSubject) -> list[str]:
    return [subject.set_viewpoint(value) for value in ("front", "side", "rear")]
