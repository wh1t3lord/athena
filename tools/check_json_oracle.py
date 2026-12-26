#!/usr/bin/env python3
import argparse
from pathlib import Path
import subprocess


JSON_REVISION = "926b8eda434bf76d0beb7ab2c49a9102cc60faf9"
DEPENDENCIES = {
    "assert": "e107bd7b556d72ef5273c17f4099198a28edaa4d",
    "charconv": "2d12a305f6e9fbd5ea2112379521c231d2177746",
    "compat": "8af5736633c325fc48720859ce4791c8304fae71",
    "config": "a7d5a9b05d70c9cfea980dc3539ca3d3461411b3",
    "container": "29323399657194e8968656ab85b47139ca722ec2",
    "container_hash": "060d4aea6b5b59d2c9146b7d8e994735b2c0a582",
    "core": "239953da9f0f11883f96548032b13ff0fd6453bb",
    "describe": "ee215421cb33a915620855cd892377e6d16c0fad",
    "endian": "c0b5c80603b8de7eeea8724c9a4f2761c3df06f2",
    "intrusive": "c5f99d6890974c18f847756d52bf9c51e2da572f",
    "move": "754ef1f5ba347603cd2edd2d4659bc7bf978ff31",
    "mp11": "fe7447470d96b80eefed91b6206a4a240b664b73",
    "system": "ddebec7803d73804aa836fc9b4a07424870b2507",
    "throw_exception": "74bea78a391ccbba61d5287925c31a4ead1114d1",
    "variant2": "f267609ad6f5dac4aa2d664d613701b50ede0404",
}


def run(arguments, cwd):
    subprocess.run(arguments, cwd=str(cwd), check=True)


def ensure_repository(name, revision, root):
    destination = root / name
    if not (destination / ".git").is_dir():
        destination.parent.mkdir(parents=True, exist_ok=True)
        run(["git", "clone", "--quiet", "--depth", "1", "--filter=blob:none",
             "--no-checkout", "https://github.com/boostorg/{}.git".format(name),
             str(destination)], root)
    current = subprocess.check_output(
        ["git", "-C", str(destination), "rev-parse", "HEAD"], text=True).strip()
    if current != revision:
        run(["git", "-C", str(destination), "fetch", "--quiet", "--depth", "1",
             "origin", revision], root)
    if current != revision or not (destination / "include").is_dir():
        run(["git", "-C", str(destination), "checkout", "--quiet", "--detach", revision], root)
    verified = subprocess.check_output(
        ["git", "-C", str(destination), "rev-parse", "HEAD"], text=True).strip()
    if verified != revision:
        raise RuntimeError("Boost revision mismatch for {}".format(name))
    return destination


def main():
    parser = argparse.ArgumentParser(description="Build and run the pinned Boost.JSON differential oracle")
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--compiler", default="clang++")
    arguments = parser.parse_args()
    root = arguments.root.resolve()
    dependency_root = root / "build" / "boost-oracle"
    output_root = root / "build" / "json-oracle"
    output_root.mkdir(parents=True, exist_ok=True)
    repositories = {"json": ensure_repository("json", JSON_REVISION, dependency_root)}
    for name, revision in DEPENDENCIES.items():
        repositories[name] = ensure_repository(name, revision, dependency_root)
    provenance = ["{} {}".format(name, revision) for name, revision in
                  sorted(list(DEPENDENCIES.items()) + [("json", JSON_REVISION)])]
    (output_root / "revisions.txt").write_text("\n".join(provenance) + "\n", encoding="utf-8", newline="\n")
    command = [arguments.compiler, "-std=c++20", "-O1", "-g0", "-pthread",
               "-Wall", "-Wextra", "-Wpedantic"]
    for repository in repositories.values():
        command.append("-I{}/include".format(repository))
    command.append("-I{}/test".format(repositories["json"]))
    command.extend([
        str(root / "tests" / "cases" / "001164_stream_json" / "json_oracle.cpp"),
        str(root / "tests" / "support" / "implementation_minimal_cpp11.cpp"),
        str(repositories["charconv"] / "src" / "to_chars.cpp"),
        "-I{}".format(root), "-o", str(output_root / "json_oracle")])
    source_index = command.index(str(root / "tests" / "cases" / "001164_stream_json" / "json_oracle.cpp"))
    adapter_command = command[:]
    adapter_command[source_index] = str(root / "tests" / "cases" / "001167_boost_json_adapter" / "boost_json_adapter_smoke.cpp")
    adapter_command[source_index + 1] = str(root / "tests" / "cases" / "001167_boost_json_adapter" / "implementation_external.cpp")
    adapter_command[-1] = str(output_root / "boost_json_adapter")
    optout_command = command[:]
    optout_command[source_index] = str(root / "tests" / "cases" / "001167_boost_json_adapter" / "boost_json_adapter_optout.cpp")
    del optout_command[source_index + 1]
    optout_command[-1] = str(output_root / "boost_json_adapter_optout")
    run(command, root)
    run(adapter_command, root)
    run(optout_command, root)
    run([str(output_root / "json_oracle")], root)
    run([str(output_root / "boost_json_adapter")], root)
    run([str(output_root / "boost_json_adapter_optout")], root)


if __name__ == "__main__":
    main()
