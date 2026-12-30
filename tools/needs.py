"""Stand-ins for Python packages that only some tools use, so that building the ROM needs
none of them. Using one says what to install."""
import sys


class Missing:
    def __init__(self, package):
        self.__dict__["package"] = package

    def _stop(self):
        sys.exit(f"This tool needs the Python package {self.package}:  pip install {self.package}\n"
                 f"(MSYS2: pacman -S mingw-w64-x86_64-python-{self.package}). Building the ROM does not.")

    def __call__(self, *args, **kwargs):
        self._stop()

    def __getattr__(self, name):
        self._stop()
