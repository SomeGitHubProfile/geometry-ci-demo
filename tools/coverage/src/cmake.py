import re
from dataclasses import dataclass
from pathlib import Path


@dataclass(frozen=True, slots=True)
class CMakeBuild:
    build_dir: Path
    source_dir: Path
    compiler: Path
    compiler_id: str


def read_cmake_build(build_dir: Path) -> CMakeBuild:
    cache_path = build_dir / 'CMakeCache.txt'
    if not cache_path.is_file():
        raise FileNotFoundError(f'CMakeCache.txt not found in build directory: {build_dir}')

    cache: dict[str, str] = {}
    for line in cache_path.read_text(encoding='utf-8').splitlines():
        if not line or line.startswith(('#', '//')):
            continue

        key, separator, value = line.partition('=')
        if not separator:
            continue

        name, _, _ = key.partition(':')
        cache[name] = value

    source_dir_value = cache.get('CMAKE_HOME_DIRECTORY')
    compiler_value = cache.get('CMAKE_CXX_COMPILER')

    if source_dir_value is None:
        raise ValueError('CMAKE_HOME_DIRECTORY is missing from CMakeCache.txt')
    if compiler_value is None:
        raise ValueError('CMAKE_CXX_COMPILER is missing from CMakeCache.txt')

    source_dir = Path(source_dir_value).resolve()
    compiler = Path(compiler_value).resolve()

    if not source_dir.is_dir():
        raise FileNotFoundError(f'CMake source directory does not exist: {source_dir}')
    if not compiler.is_file():
        raise FileNotFoundError(f'C++ compiler does not exist: {compiler}')

    compiler_id = cache.get('CMAKE_CXX_COMPILER_ID') or _read_compiler_id(build_dir)

    return CMakeBuild(
        build_dir=build_dir.resolve(),
        source_dir=source_dir,
        compiler=compiler,
        compiler_id=compiler_id
    )


def _read_compiler_id(build_dir: Path) -> str:
    compiler_files = sorted((build_dir / 'CMakeFiles').glob('*/CMakeCXXCompiler.cmake'))

    for compiler_file in compiler_files:
        content = compiler_file.read_text(encoding='utf-8')
        match = re.search(
            r'^set\(CMAKE_CXX_COMPILER_ID "([^"]+)"\)',
            content,
            flags=re.MULTILINE
        )
        if match is not None:
            return match.group(1)

    return ''
