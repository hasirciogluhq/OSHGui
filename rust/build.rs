//! Links OSHGui.
//!
//! `OSHGUI_LIB_DIR` is the `lib` directory of a release archive. Without it the library is built from the sources of
//! this repository, which needs xmake and a C++17 compiler.

use std::env;
use std::path::PathBuf;
use std::process::Command;

fn main() {
    println!("cargo:rerun-if-env-changed=OSHGUI_LIB_DIR");

    let shared = env::var_os("CARGO_FEATURE_SHARED").is_some();
    let lib_dir = match env::var_os("OSHGUI_LIB_DIR") {
        Some(dir) => PathBuf::from(dir),
        None => build(shared),
    };
    assert!(lib_dir.is_dir(), "{} is not a directory", lib_dir.display());

    println!("cargo:rustc-link-search=native={}", lib_dir.display());
    println!("cargo:rustc-link-lib={}=oshgui", if shared { "dylib" } else { "static" });
    if shared {
        return;
    }

    match env::var("CARGO_CFG_TARGET_OS").unwrap().as_str() {
        "windows" => {
            for lib in ["user32", "advapi32", "d3d10", "d3dcompiler"] {
                println!("cargo:rustc-link-lib={lib}");
            }
        }
        "macos" => println!("cargo:rustc-link-lib=c++"),
        _ => println!("cargo:rustc-link-lib=stdc++"),
    }
}

fn build(shared: bool) -> PathBuf {
    // no "..", xmake would put the build into the wrong directory
    let manifest_dir = PathBuf::from(env::var_os("CARGO_MANIFEST_DIR").unwrap());
    let root = manifest_dir.parent().unwrap();
    let out = PathBuf::from(env::var_os("OUT_DIR").unwrap());
    assert!(
        root.join("xmake.lua").exists(),
        "the OSHGui sources are missing, set OSHGUI_LIB_DIR to the lib directory of a release"
    );

    for dir in ["Bindings", "Controls", "Cursor", "Drawing", "Event", "Input", "Misc", "xmake.lua"] {
        println!("cargo:rerun-if-changed={}", root.join(dir).display());
    }

    let (os, arch) = (
        env::var("CARGO_CFG_TARGET_OS").unwrap(),
        env::var("CARGO_CFG_TARGET_ARCH").unwrap(),
    );
    let platform = match os.as_str() {
        "macos" => "macosx",
        other => other,
    };
    let arch = match (os.as_str(), arch.as_str()) {
        ("windows", "x86_64") => "x64",
        ("windows", "x86") => "x86",
        ("linux", "aarch64") => "arm64",
        ("macos", "aarch64") => "arm64",
        (_, other) => other,
    };

    let xmake = |args: &[&str]| {
        let status = Command::new("xmake")
            .arg(args[0])
            .arg("-P")
            .arg(root)
            .args(&args[1..])
            // keep the source directory clean
            .env("XMAKE_CONFIGDIR", out.join("config"))
            .status()
            .expect("xmake is not installed, see https://xmake.io or set OSHGUI_LIB_DIR");
        assert!(status.success(), "xmake {args:?} failed");
    };

    let build_dir = out.join("build");
    let install_dir = out.join("install");
    let kind = if shared { "shared" } else { "static" };
    xmake(&[
        "config", "-y", "-c", "-m", "release", "-k", kind, "-p", platform, "-a", arch, "-o", build_dir.to_str().unwrap(),
    ]);
    xmake(&["build", "-y", "oshgui"]);
    xmake(&["install", "-y", "-o", install_dir.to_str().unwrap(), "oshgui"]);
    install_dir.join("lib")
}
