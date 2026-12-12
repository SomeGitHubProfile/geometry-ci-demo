import json
from dataclasses import dataclass
from pathlib import Path


@dataclass(frozen = True, slots = True)
class ReportConfig:
    include: tuple[str, ...]
    exclude: tuple[str, ...]


def load_config(path: Path) -> ReportConfig:
    raw = json.loads(path.read_text(encoding = 'utf-8'))

    if not isinstance(raw, dict):
        raise ValueError('Coverage configuration must be a JSON object')

    report = raw.get('report')
    if not isinstance(report, dict):
        raise ValueError('Coverage configuration must contain a report object')

    include = _read_patterns(report, 'include')
    exclude = _read_patterns(report, 'exclude')

    if not include:
        raise ValueError("'report.include' must contain at least one glob pattern")

    return ReportConfig(include = tuple(include), exclude = tuple(exclude))


def _read_patterns(mapping: dict[str, object], key: str) -> list[str]:
    value = mapping.get(key, [])

    if not isinstance(value, list) or not all(isinstance(item, str) for item in value):
        raise ValueError(f"'report.{key}' must be a list of strings")

    return value
