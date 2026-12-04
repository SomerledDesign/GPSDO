import os
import sys

Import("env")

project_dir = env["PROJECT_DIR"]
project_name = os.path.basename(project_dir.rstrip(os.sep))
home_dir = os.path.expanduser("~")

if sys.platform.startswith("win"):
    base_dir = os.path.join(home_dir, "AppData", "Local", "PlatformIO", project_name)
elif sys.platform == "darwin":
    base_dir = os.path.join(home_dir, "Library", "Caches", "PlatformIO", project_name)
else:
    base_dir = os.path.join(home_dir, ".cache", "platformio", project_name)

build_dir = os.path.join(base_dir, "build")
libdeps_dir = os.path.join(base_dir, "libdeps")

os.makedirs(build_dir, exist_ok=True)
os.makedirs(libdeps_dir, exist_ok=True)

env.Replace(PROJECT_BUILD_DIR=build_dir)
env.Replace(PROJECTBUILD_DIR=build_dir)
env.Replace(LIBDEPS_DIR=libdeps_dir)
env.Replace(PROJECT_LIBDEPS_DIR=libdeps_dir)

try:
    config = env.GetProjectConfig()
    config.set("platformio", "libdeps_dir", libdeps_dir)
    config.set("platformio", "build_dir", build_dir)
except Exception as exc:
    sys.stderr.write("pio_paths: could not override project config: %s\n" % exc)
