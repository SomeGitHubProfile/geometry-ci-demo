import shutil
from dataclasses import dataclass
from pathlib import Path

from .cmake import read_cmake_build
from .config import load_config
from .gcc import find_gcov_executable
from .inventory import discover_files
from .report import generate_reports, verify_report, write_inventory


@dataclass(frozen = True, slots = True)
class GeneratedReport:
    html_path: Path
    json_path: Path
    inventory_path: Path
    file_count: int


def generate_report(
    build_dir: Path,
    config_path: Path | None = None,
    gcov_override: Path | None = None
) -> GeneratedReport:
    build = read_cmake_build(build_dir.resolve())
    selected_config = config_path or build.source_dir / 'tools' / 'coverage' / 'coverage-config.json'
    config = load_config(selected_config)

    files = discover_files(build.source_dir, config)
    if not files:
        raise RuntimeError('No production files matched report.include')

    gcov_executable = find_gcov_executable(build, gcov_override)
    output_dir = build.build_dir / 'coverage-report'
    if output_dir.exists():
        shutil.rmtree(output_dir)
    output_dir.mkdir(parents = True, exist_ok = True)

    inventory_path = output_dir / 'inventory.json'
    write_inventory(inventory_path, build.source_dir, files)
    generate_reports(build.source_dir, build.build_dir, output_dir, files, gcov_executable)

    json_path = output_dir / 'coverage.json'
    verify_report(json_path, build.source_dir, files)

    return GeneratedReport(
        html_path = output_dir / 'index.html',
        json_path = json_path,
        inventory_path = inventory_path,
        file_count = len(files)
    )
