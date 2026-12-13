use std::fs::File;
use std::io::{self, Read, Seek, SeekFrom, Write};
use std::os::windows::process::CommandExt;
use std::process::Command;

use sha2::{Digest, Sha256};
use windows_sys::Win32::System::Registry::{
    RegGetValueW, HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE, RRF_RT_REG_SZ, RRF_SUBKEY_WOW6432KEY,
};
use windows_sys::Win32::UI::WindowsAndMessaging::{MessageBoxW, MB_ICONERROR, MB_OK};

const TRAILER: &[u8; 8] = b"VCTWV2\x01\0";
const DIGEST: &str = env!("VICE_WEBVIEW_SHA256");

fn wide(text: &str) -> Vec<u16> {
    text.encode_utf16().chain([0]).collect()
}

fn installed() -> bool {
    let subkey =
        wide(r"Software\Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}");
    let name = wide("pv");
    for (hive, view) in [
        (HKEY_LOCAL_MACHINE, RRF_SUBKEY_WOW6432KEY),
        (HKEY_CURRENT_USER, 0),
    ] {
        let mut buffer = [0u16; 64];
        let mut bytes = std::mem::size_of_val(&buffer) as u32;
        let result = unsafe {
            RegGetValueW(
                hive,
                subkey.as_ptr(),
                name.as_ptr(),
                RRF_RT_REG_SZ | view,
                std::ptr::null_mut(),
                buffer.as_mut_ptr().cast(),
                &mut bytes,
            )
        };
        if result == 0 {
            let version = String::from_utf16_lossy(&buffer[..bytes as usize / 2]);
            let version = version.trim_end_matches('\0');
            if version
                .split('.')
                .any(|part| part.parse::<u32>().is_ok_and(|n| n > 0))
            {
                return true;
            }
        }
    }
    false
}

fn invalid() -> io::Error {
    io::Error::new(
        io::ErrorKind::InvalidData,
        "The bundled WebView2 installer is missing or damaged",
    )
}

fn copy_bundle(mut destination: impl Write) -> io::Result<()> {
    let mut setup = File::open(std::env::current_exe()?)?;
    let total = setup.metadata()?.len();
    setup.seek(SeekFrom::End(-16))?;
    let mut trailer = [0u8; 16];
    setup.read_exact(&mut trailer)?;
    let size = u64::from_le_bytes(trailer[..8].try_into().unwrap());
    if &trailer[8..] != TRAILER
        || size < 20 * 1024 * 1024
        || size > 512 * 1024 * 1024
        || size >= total - 16
    {
        return Err(invalid());
    }
    setup.seek(SeekFrom::Start(total - size - 16))?;
    let mut remaining = setup.take(size);
    let mut buffer = vec![0u8; 128 * 1024];
    let mut digest = Sha256::new();
    while remaining.limit() > 0 {
        let count = remaining.read(&mut buffer)?;
        if count == 0 {
            return Err(invalid());
        }
        digest.update(&buffer[..count]);
        destination.write_all(&buffer[..count])?;
    }
    if !format!("{:x}", digest.finalize()).eq_ignore_ascii_case(DIGEST) {
        return Err(invalid());
    }
    destination.flush()
}

pub fn verify() -> io::Result<()> {
    copy_bundle(io::sink())
}

pub fn ensure() -> io::Result<()> {
    if installed() {
        return Ok(());
    }
    let staging = tempfile::Builder::new()
        .prefix("vice-city-webview2-")
        .tempdir()?;
    let path = staging
        .path()
        .join("MicrosoftEdgeWebView2RuntimeInstallerX64.exe");
    copy_bundle(File::create_new(&path)?)?;
    let status = Command::new(&path)
        .args(["/silent", "/install"])
        .creation_flags(0x0800_0000) // CREATE_NO_WINDOW
        .status()?;
    if !installed() {
        return Err(io::Error::other(format!(
            "WebView2 setup returned {status}"
        )));
    }
    Ok(())
}

pub fn show_error(error: &dyn std::fmt::Display) {
    let title = wide("Vice City Trainer");
    let message = wide(&format!(
        "Windows could not open the setup.\r\nویندوز نتوانست برنامهٔ نصب را باز کند.\r\n\r\n{error}"
    ));
    unsafe {
        MessageBoxW(
            std::ptr::null_mut(),
            message.as_ptr(),
            title.as_ptr(),
            MB_OK | MB_ICONERROR,
        )
    };
}
