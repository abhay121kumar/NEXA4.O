# NEXA knowledge from documents, step 3: the pages cut into passages a model can read, each with an id that says where
# it is (source:page:n), and a word index to find the passages about a part.
#
# A passage is a paragraph or a numbered clause of a page, joined up to ~900 characters. The index is TF-IDF over words
# and word pairs (scikit-learn, already installed with C:\Python313). Reads the pages from, and writes passages.jsonl and
# passages.index.pkl into, builds/knowledge/document-text/. Usage: python build_passages.py
import json
import pickle
import re
from pathlib import Path

from sklearn.feature_extraction.text import TfidfVectorizer

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / "builds" / "knowledge" / "document-text"


def split_page(text):
    text = text.replace("\u00ad", "").replace("\ufb01", "fi").replace("\ufb02", "fl")
    blocks = [b.strip() for b in re.split(r"\n\s*\n|\n(?=\d{1,2}\.\d{1,3}\s)|\n(?=[a-z]\.\s)", text) if b.strip()]
    out, cur = [], ""
    for b in blocks:
        b = " ".join(b.split())
        if len(cur) + len(b) < 900:
            cur = (cur + " " + b).strip()
        else:
            if cur:
                out.append(cur)
            cur = b[:1800]
    if cur:
        out.append(cur)
    return [p for p in out if len(p) > 60]


def main():
    passages = []
    for f in sorted(SRC.glob("*.pages.jsonl")):
        for line in f.read_text(encoding="utf-8").splitlines():
            page = json.loads(line)
            for n, text in enumerate(split_page(page["text"]), 1):
                passages.append({"id": f"{page['source']}:{page['page']}:{n}", "source": page["source"], "page": page["page"], "text": text})
    with open(SRC / "passages.jsonl", "w", encoding="utf-8", newline="\n") as out:
        for p in passages:
            out.write(json.dumps(p, ensure_ascii=False) + "\n")
    vec = TfidfVectorizer(lowercase=True, ngram_range=(1, 2), min_df=1, max_df=0.5, sublinear_tf=True, stop_words="english")
    matrix = vec.fit_transform([p["text"] for p in passages])
    with open(SRC / "passages.index.pkl", "wb") as f:
        pickle.dump({"vectorizer": vec, "matrix": matrix, "ids": [p["id"] for p in passages]}, f)
    by = {}
    for p in passages:
        by[p["source"]] = by.get(p["source"], 0) + 1
    print(f"{len(passages)} passages: {by}")


if __name__ == "__main__":
    main()
