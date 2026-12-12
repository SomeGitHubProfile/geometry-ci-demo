from pathlib import Path

from .config import ReportConfig


def discover_files(root: Path, config: ReportConfig) -> tuple[Path, ...]:
    included = {
        path.resolve()
        for pattern in config.include
        for path in root.glob(pattern)
        if path.is_file()
    }
    excluded = {
        path.resolve()
        for pattern in config.exclude
        for path in root.glob(pattern)
        if path.is_file()
    }

    return tuple(sorted(included - excluded, key = lambda path: path.as_posix()))
