#!/usr/bin/env python
import json
import os
import sys

from methods import print_error


libname = "octopath_gond"
projectdir = "project"

localEnv = Environment(tools=["default"], PLATFORM="")

# Build profiles can be used to decrease compile times.
# You can either specify "disabled_classes", OR
# explicitly specify "enabled_classes" which disables all other classes.
# Modify the example file as needed and uncomment the line below or
# manually specify the build_profile parameter when running SCons.

# localEnv["build_profile"] = "build_profile.json"

customs = ["custom.py"]
customs = [os.path.abspath(path) for path in customs]

opts = Variables(customs, ARGUMENTS)
opts.Update(localEnv)

Help(opts.GenerateHelpText(localEnv))

env = localEnv.Clone()

if not (os.path.isdir("godot-cpp") and os.listdir("godot-cpp")):
    print_error("""godot-cpp is not available within this folder, as Git submodules haven't been initialized.
Run the following command to download godot-cpp:

    git submodule update --init --recursive""")
    sys.exit(1)

minimum_api = (4, 7)
env = SConscript("godot-cpp/SConstruct", {"api_version": "4.7", "env": env, "customs": customs})

custom_api = env.get("custom_api_file")
if not custom_api and env.get("gdextension_dir"):
    custom_api = os.path.join(env["gdextension_dir"], "extension_api.json")

if custom_api:
    with open(os.path.join(Dir("#").abspath, custom_api), encoding="utf-8") as api_file:
        header = json.load(api_file)["header"]
    api_version = (header["version_major"], header["version_minor"])
else:
    api_version = tuple(map(int, env["api_version"].split(".")))

if api_version < minimum_api:
    print_error("Octopath Gond requires Godot API 4.7 or later.")
    Exit(1)

# Keep the upstream compiler flags on the godot-cpp targets.
env = env.Clone()
cpp_standard = "/std:c++23" if env.get("is_msvc", False) else "-std=c++23"
env.Replace(CXXFLAGS=[
    flag for flag in env["CXXFLAGS"] if not flag.startswith(("-std=", "/std:"))
] + [cpp_standard])

env.Append(CPPPATH=["src/"])
sources = Glob("src/*.cpp")
sources += Glob("src/diagnostics/*.cpp")
sources += Glob("src/example/*.cpp")
sources += Glob("src/geometry/*.cpp")
sources += Glob("src/generators/building/*.cpp")
sources += Glob("src/generators/building/envelope/*.cpp")
sources += Glob("src/generators/building/resources/*.cpp")
sources += Glob("src/materials/*.cpp")
sources += Glob("src/materials/resources/*.cpp")
sources += Glob("src/scene/*.cpp")
sources += Glob("src/validation/*.cpp")

if env["target"] in ["editor", "template_debug"]:
    doc_data = env.GodotCPPDocData("src/gen/doc_data.gen.cpp", source=Glob("doc_classes/*.xml"))
    sources.append(doc_data)

# .dev doesn't inhibit compatibility, so we don't need to key it.
# .universal just means "compatible with all relevant arches" so we don't need to key it.
suffix = env['suffix'].replace(".dev", "").replace(".universal", "")
if env["platform"] == "macos":
    # The macOS descriptor uses one filename for native and universal builds.
    suffix = suffix.replace("." + env["arch"], "")

lib_filename = "{}{}{}{}".format(env.subst('$SHLIBPREFIX'), libname, suffix, env.subst('$SHLIBSUFFIX'))

library = env.SharedLibrary(
    "bin/{}/{}".format(env['platform'], lib_filename),
    source=sources,
)

copy = env.Install("{}/bin/{}/".format(projectdir, env["platform"]), library)

default_args = [library, copy]
Default(*default_args)
