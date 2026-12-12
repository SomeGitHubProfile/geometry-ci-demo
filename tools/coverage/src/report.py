import json
import re
import shlex
import subprocess
import sys
from pathlib import Path, PurePosixPath


def write_inventory(path: Path, root: Path, files: tuple[Path, ...]) -> None:
    inventory = {
        'root': str(root),
        'files': [file.relative_to(root).as_posix() for file in files]
    }
    path.write_text(json.dumps(inventory, indent = 4), encoding = 'utf-8')


def generate_reports(
    root: Path,
    build_dir: Path,
    output_dir: Path,
    files: tuple[Path, ...],
    gcov_executable: Path
) -> None:
    html_path = output_dir / 'index.html'
    json_path = output_dir / 'coverage.json'

    command = [
        sys.executable, '-m', 'gcovr',
        '--root', str(root),
        '--html-details', str(html_path),
        '--html-self-contained',
        '--json', str(json_path),
        '--json-pretty',
        '--html-title', 'Coverage',
        '--html-theme', 'github.dark-blue',
        '--txt-summary',
        '--gcov-executable', shlex.quote(str(gcov_executable))
    ]

    relative_files = (file.relative_to(root).as_posix() for file in files)
    file_filter = '^(?:' + '|'.join(
        re.escape(file) for file in relative_files
    ) + ')$'
    command.extend(('--filter', file_filter, '--include', file_filter))
    command.append(str(build_dir))
    subprocess.run(command, cwd = root, check = True)


def verify_report(report_path: Path, root: Path, expected_files: tuple[Path, ...]) -> None:
    raw: object = json.loads(report_path.read_text(encoding = 'utf-8'))
    if not isinstance(raw, dict):
        raise ValueError('Invalid gcovr JSON report')

    report_files = raw.get('files')
    if not isinstance(report_files, list):
        raise ValueError('gcovr JSON report does not contain a files array')

    reported: set[str] = set()
    for item in report_files:
        if not isinstance(item, dict) or not isinstance(item.get('file'), str):
            raise ValueError('Invalid file entry in gcovr JSON report')
        reported.add(_normalize_report_path(item['file']))

    expected = {file.relative_to(root).as_posix() for file in expected_files}
    missing = expected - reported
    unexpected = reported - expected

    if missing or unexpected:
        details: list[str] = ['Coverage report inventory mismatch.']
        if missing:
            details.append('Missing files:\n' + '\n'.join(f'  {name}' for name in sorted(missing)))
        if unexpected:
            details.append('Unexpected files:\n' + '\n'.join(f'  {name}' for name in sorted(unexpected)))
        raise RuntimeError('\n'.join(details))


def _normalize_report_path(file_name: str) -> str:
    return PurePosixPath(file_name.replace('\\', '/')).as_posix()
