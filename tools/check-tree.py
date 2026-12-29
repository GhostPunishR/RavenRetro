"""Contrôles des sources suivies et des nouveaux fichiers non ignorés."""
from pathlib import Path
import re
import subprocess
import sys

patterns = {
    "tiret long": r"[\u2013\u2014]",
    "secret potentiel": (
        r"-----BEGIN (?:[A-Z ]+ )?PRIVATE KEY-----|"
        r"\b(?:gh[pousr]_[A-Za-z0-9]{36,}|AKIA[A-Z0-9]{16}|github_pat_\w{60,})|"
        r"(?i:(?:password|api_key|storePassword)\s*[:=]\s*['\"][^'\"\n]{6,}['\"])"
    ),
}
files = subprocess.check_output(
    ["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"]
)
failed = False
for name in files.decode().split("\0"):
    path = Path(name)
    if not path.is_file() or path.suffix in {".jar", ".png"}:
        continue
    content = path.read_text(encoding="utf-8")
    for label, pattern in patterns.items():
        if re.search(pattern, content):
            print(f"{path} - {label}")
            failed = True
    if path.suffix in {".kt", ".kts", ".cpp", ".h", ".rs", ".py", ".sh", ".yml"}:
        if not content.endswith("\n") or re.search(r"[ \t]+$", content, re.M):
            print(f"{path} - espaces ou fin de fichier")
            failed = True
sys.exit(int(failed))
