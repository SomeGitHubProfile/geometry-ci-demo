import argparse
import subprocess
import sys
import webbrowser
from collections.abc import Sequence
from pathlib import Path

from .generate import generate_report


def create_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description = 'Generate a C++ coverage report.')
    commands = parser.add_subparsers(dest = 'command', required = True)

    generate = commands.add_parser('generate', help = 'Generate HTML and JSON coverage reports.')
    generate.add_argument('--build-dir', type = Path, required = True)
    generate.add_argument('--config', type = Path)
    generate.add_argument('--gcov-executable', type = Path)
    generate.add_argument(
        '--show',
        action = 'store_true',
        help = 'Open the generated HTML report in the default browser.'
    )

    return parser


def main(arguments: Sequence[str] | None = None) -> int:
    parser = create_parser()
    args = parser.parse_args(arguments)

    try:
        result = generate_report(
            build_dir = args.build_dir,
            config_path = args.config,
            gcov_override = args.gcov_executable
        )
    except (OSError, ValueError, RuntimeError, subprocess.CalledProcessError) as error:
        print(f'Coverage generation failed: {error}', file = sys.stderr)
        return 1

    print(f'Production files: {result.file_count}')
    print(f'HTML report: {result.html_path}')
    print(f'JSON report: {result.json_path}')
    print(f'Inventory: {result.inventory_path}')

    if args.show:
        webbrowser.open(result.html_path.resolve().as_uri())

    return 0
