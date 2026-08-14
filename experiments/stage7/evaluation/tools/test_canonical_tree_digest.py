from __future__ import annotations

import hashlib
import tempfile
import unittest
from pathlib import Path

from canonical_tree_digest import canonical_records, digest_tree


class CanonicalTreeDigestTests(unittest.TestCase):
    def test_exact_tab_lf_encoding_and_ordinal_order(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "z.txt").write_bytes(b"z")
            (root / "nested").mkdir()
            (root / "nested" / "a.bin").write_bytes(b"A\x00B")

            a_hash = hashlib.sha256(b"A\x00B").hexdigest().upper()
            z_hash = hashlib.sha256(b"z").hexdigest().upper()
            payload = (
                f"nested/a.bin\t3\t{a_hash}\n"
                f"z.txt\t1\t{z_hash}\n"
            ).encode("utf-8")

            result = digest_tree(root)
            self.assertEqual(result["file_count"], 2)
            self.assertEqual(result["total_bytes"], 4)
            self.assertEqual(
                result["sha256"], hashlib.sha256(payload).hexdigest().upper()
            )

    def test_digest_is_repeatable_and_creates_no_root_output(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "one").write_bytes(b"1")
            before = canonical_records(root)
            first = digest_tree(root)
            second = digest_tree(root)
            after = canonical_records(root)
            self.assertEqual(first, second)
            self.assertEqual(before, after)

    def test_empty_tree_hashes_empty_bytes(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            result = digest_tree(Path(directory))
            self.assertEqual(result["file_count"], 0)
            self.assertEqual(result["total_bytes"], 0)
            self.assertEqual(
                result["sha256"], hashlib.sha256(b"").hexdigest().upper()
            )


if __name__ == "__main__":
    unittest.main()
