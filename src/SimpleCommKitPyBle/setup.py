"""Build the _SimpleCommKitPyBle extension from the parent CMake project.

The package metadata lives in pyproject.toml. This setup.py only adds a
build_ext hook so ``pip wheel`` / ``pip install -e .`` produce the native
module instead of a pure-Python wheel. The parent SimpleCommKit CMake project
is configured with the BLE module and Python bindings enabled; unrelated
network modules stay disabled so no third-party download is required.
"""

import os
import shutil
import subprocess
import sys
from pathlib import Path

from setuptools import setup
from setuptools.command.build_ext import build_ext
from setuptools.extension import Extension

PACKAGE_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = PACKAGE_DIR.parents[1]
BUILD_DIR = Path(
    os.environ.get("SIMPLECOMMKIT_PYBIND_BUILD_DIR", PROJECT_ROOT / "build" / "pybind-wheel")
)
BUILD_CONFIG = os.environ.get("SIMPLECOMMKIT_PYBIND_BUILD_CONFIG", "Release")
TARGET = "_SimpleCommKitPyBle"
MODULE_GLOBS = (f"{TARGET}*.pyd", f"{TARGET}*.so", f"{TARGET}*.dylib")


class CMakeExtension(Extension):
    def __init__(self, name: str) -> None:
        super().__init__(name, sources=[])


class CMakeBuild(build_ext):
    def build_extension(self, ext: Extension) -> None:
        if ext.name != f"SimpleCommKitPyBle.{TARGET}":
            super().build_extension(ext)
            return

        configure = [
            "cmake",
            "-S",
            str(PROJECT_ROOT),
            "-B",
            str(BUILD_DIR),
            f"-DPython_EXECUTABLE={sys.executable}",
            "-DPYBIND11_FINDPYTHON=ON",
            "-DENABLE_SIMPLECOMMKITPYBIND=ON",
            "-DENABLE_SIMPLECOMMKIT_BLE=ON",
            "-DENABLE_SIMPLECOMMKIT_TCP=OFF",
            "-DENABLE_SIMPLECOMMKIT_UDP=OFF",
            "-DENABLE_SIMPLECOMMKIT_WEBSOCKET=OFF",
            "-DENABLE_SIMPLECOMMKIT_MQTTCLIENT=OFF",
            "-DENABLE_SIMPLECOMMKIT_HTTP=OFF",
            "-DSIMPLECOMMKIT_EXAMPLES=OFF",
            "-DSIMPLECOMMKIT_BLE_TESTS=OFF",
            "-DCMAKE_POSITION_INDEPENDENT_CODE=ON",
        ]
        if sys.platform == "win32" and not os.environ.get("CMAKE_GENERATOR"):
            # The default Visual Studio generator targets Win32 unless told otherwise.
            configure += ["-A", "x64"]
        subprocess.run(configure, check=True)
        subprocess.run(
            [
                "cmake",
                "--build",
                str(BUILD_DIR),
                "--config",
                BUILD_CONFIG,
                "--target",
                TARGET,
            ],
            check=True,
        )

        module_root = BUILD_DIR / "lib" / TARGET
        candidates = []
        for pattern in MODULE_GLOBS:
            candidates.extend(module_root.rglob(pattern))
        if not candidates:
            raise RuntimeError(
                f"CMake did not produce {TARGET} under {module_root}; "
                "check the build output for configuration or compile errors"
            )
        built = max(candidates, key=lambda path: path.stat().st_mtime)
        destination = Path(self.get_ext_fullpath(ext.name))
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(built, destination)


def read_version() -> str:
    version_file = PROJECT_ROOT / "VERSION"
    if version_file.is_file():
        return version_file.read_text(encoding="utf-8").strip()
    return "0.0.0"


setup(
    version=read_version(),
    ext_modules=[CMakeExtension(f"SimpleCommKitPyBle.{TARGET}")],
    cmdclass={"build_ext": CMakeBuild},
)
