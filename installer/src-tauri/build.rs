fn main() {
    println!("cargo:rerun-if-env-changed=VICE_WEBVIEW_SHA256");
    let runtime_hash = std::env::var("VICE_WEBVIEW_SHA256")
        .expect("Build the offline WebView2 package via scripts/Build-Release.ps1");
    assert!(runtime_hash.len() == 64 && runtime_hash.bytes().all(|b| b.is_ascii_hexdigit()));
    println!("cargo:rustc-env=VICE_WEBVIEW_SHA256={runtime_hash}");
    println!("cargo:rerun-if-env-changed=VICE_WEBVIEW_BOOTSTRAP_SHA256");
    let bootstrap_hash = std::env::var("VICE_WEBVIEW_BOOTSTRAP_SHA256")
        .expect("Build the WebView2 bootstrapper via scripts/Build-Release.ps1");
    assert!(bootstrap_hash.len() == 64 && bootstrap_hash.bytes().all(|b| b.is_ascii_hexdigit()));
    println!("cargo:rustc-env=VICE_WEBVIEW_BOOTSTRAP_SHA256={bootstrap_hash}");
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
