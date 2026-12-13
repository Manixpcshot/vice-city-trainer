fn main() {
    println!("cargo:rerun-if-env-changed=VICE_SETUP_PAYLOAD");
    let payload = std::env::var("VICE_SETUP_PAYLOAD")
        .expect("Build the embedded payload via scripts/Build-Release.ps1");
    let payload = std::path::Path::new(&payload)
        .canonicalize()
        .expect("Embedded payload ZIP not found");
    println!("cargo:rerun-if-changed={}", payload.display());
    println!("cargo:rustc-env=VICE_SETUP_PAYLOAD={}", payload.display());
    println!("cargo:rerun-if-changed=../../VERSION");
    let version = std::fs::read_to_string("../../VERSION").expect("Read VERSION");
    println!("cargo:rustc-env=VICE_SETUP_VERSION={}", version.trim());
    tauri_build::build();
}
