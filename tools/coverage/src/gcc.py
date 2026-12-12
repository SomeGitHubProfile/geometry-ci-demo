from pathlib import Path

from .cmake import CMakeBuild


def find_gcov_executable(build: CMakeBuild, override: Path | None = None) -> Path:
    if override is not None:
        gcov = override.resolve()
    else:
        compiler_name = build.compiler.name.casefold()
        if build.compiler_id and build.compiler_id != 'GNU':
            raise ValueError(f'Only GCC is supported currently; CMake compiler ID: {build.compiler_id}')
        if not build.compiler_id and not any(token in compiler_name for token in ('g++', 'gcc')):
            raise ValueError(f'Only GCC is supported currently; compiler: {build.compiler}')

        executable_name = 'gcov.exe' if build.compiler.suffix.casefold() == '.exe' else 'gcov'
        gcov = build.compiler.with_name(executable_name)

    if not gcov.is_file():
        raise FileNotFoundError(
            f'gcov executable not found: {gcov}. '
            'Pass --gcov-executable with the path to the gcov matching this GCC toolchain.'
        )

    return gcov
