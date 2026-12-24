use std::fs::{self, File};
use std::io::{self, Cursor, Read, Write};
use std::path::{Path, PathBuf};
use std::time::Duration;

use reqwest::{blocking::Client, redirect::Policy, Url};
use serde::Deserialize;
use sha2::{Digest, Sha256};
use zip::ZipArchive;

const REPOSITORY: &str = "Manixpcshot/vice-city-trainer";
const PAYLOAD_FILE: &str = "ViceCityTrainer-Payload.zip";
const MAX_PAYLOAD_BYTES: usize = 16 * 1024 * 1024;
const TRAINER: &str = "mods/VodkaTrainer.asi";
const INSTALLED_VERSION: &str = "mods/ViceCityTrainerData/install.version";
const FILES: [(&str, bool); 4] = [
    ("mods/ViceHook.dll", true),
    ("xinput1_4.dll", true),
    ("mods/ViceCityTrainerData/LICENSES.txt", false),
    (TRAINER, false),
];
pub const VERSION: &str = env!("VICE_SETUP_VERSION");
pub const BUNDLED: &[u8] = include_bytes!(env!("VICE_SETUP_PAYLOAD"));

#[derive(Debug, serde::Serialize)]
pub struct SetupError {
    pub(crate) code: &'static str,
    detail: String,
}

impl SetupError {
    fn new(code: &'static str) -> Self {
        Self {
            code,
            detail: String::new(),
        }
    }

    pub(crate) fn detail(code: &'static str, detail: impl ToString) -> Self {
        Self {
            code,
            detail: detail.to_string(),
        }
    }
}

type Result<T> = std::result::Result<T, SetupError>;

fn io_error(error: io::Error) -> SetupError {
    SetupError::detail("io", error)
}

#[derive(Clone, Copy, PartialEq, serde::Serialize)]
#[serde(rename_all = "snake_case")]
enum Platform {
    Vodka,
    Larp,
    LarpMoreBetter,
    Victory,
}

const LARP_ENGINES: [&str; 2] = ["bin/larp.exe", "bin/larp-znver5.exe"];
const VICTORY_PROGRAMS: [&str; 3] = ["victory.exe", "foxhound.exe", "OceanDrive.exe"];

struct InstallTarget {
    root: PathBuf,
    platform: Platform,
}

impl InstallTarget {
    fn engines(&self) -> &[&str] {
        match self.platform {
            Platform::Vodka => &["vodka.exe"],
            Platform::Victory => &VICTORY_PROGRAMS,
            _ => &LARP_ENGINES,
        }
    }

    fn launcher(&self) -> Option<PathBuf> {
        let path = self.root.join(match self.platform {
            Platform::Vodka => "vodka.exe",
            Platform::Victory => "victory-launcher.exe",
            _ => "larp-launcher.exe",
        });
        path.is_file().then_some(path)
    }

    fn data_root(&self) -> Result<PathBuf> {
        if self.platform != Platform::Victory {
            return Ok(self.root.clone());
        }
        let local = std::env::var_os("LOCALAPPDATA").map(PathBuf::from)
            .filter(|path| path.is_absolute()).ok_or_else(|| SetupError::new("io"))?;
        let root = local.canonicalize().map_err(io_error)?.join("victory");
        validate_path(&root, true)?;
        Ok(root)
    }
}

fn find_target(path: &Path) -> Result<InstallTarget> {
    let mut root = path.canonicalize().map_err(|_| SetupError::new("folder"))?;
    if !root.is_dir() {
        return Err(SetupError::new("folder"));
    }
    if root.join("vodka.exe").is_file() {
        validate_path(&root.join("vodka.exe"), false)?;
        return Ok(InstallTarget { root, platform: Platform::Vodka });
    }
    for name in ["victory.exe", "victory-launcher.exe"] {
        let executable = root.join(name);
        if executable.is_file() {
            validate_path(&executable, false)?;
            return Ok(InstallTarget { root, platform: Platform::Victory });
        }
    }
    if root.file_name().and_then(|name| name.to_str()).is_some_and(|name| name.eq_ignore_ascii_case("bin")) {
        root.pop();
    }
    validate_path(&root.join("bin"), true)?;
    let mut found_engine = false;
    for engine in LARP_ENGINES.map(|name| root.join(name)) {
        validate_path(&engine, false)?;
        found_engine |= engine.is_file();
    }
    if !found_engine {
        return Err(SetupError::new("folder"));
    }
    let build = root.join("bin/BUILD.txt");
    let mut marker = String::new();
    if validate_path(&build, false).is_ok() {
        if let Ok(file) = File::open(build) {
            let _ = file.take(8192).read_to_string(&mut marker);
        }
    }
    let build_name = marker.to_ascii_lowercase();
    let platform = if root.join("lmb.toml").is_file() || root.join(LARP_ENGINES[1]).is_file() ||
        build_name.contains("larp-more-better") || build_name.contains("larpmorebetter") {
        Platform::LarpMoreBetter
    } else {
        Platform::Larp
    };
    Ok(InstallTarget { root, platform })
}

pub fn game_folder(path: &Path) -> Result<PathBuf> {
    Ok(find_target(path)?.root)
}

pub(crate) fn default_save_data(path: &Path) -> Result<PathBuf> {
    let target = find_target(path)?;
    let variable = if target.platform == Platform::Victory { "VICTORY_DATA_DIR" } else { "LARP_DATA_DIR" };
    if let Some(data) = std::env::var_os(variable).filter(|value| !value.is_empty()) {
        return Ok(PathBuf::from(data));
    }
    Ok(target.data_root()?.join("data"))
}

#[cfg(windows)]
fn is_reparse(metadata: &fs::Metadata) -> bool {
    use std::os::windows::fs::MetadataExt;
    metadata.file_attributes() & 0x400 != 0
}

#[cfg(not(windows))]
fn is_reparse(metadata: &fs::Metadata) -> bool {
    metadata.file_type().is_symlink()
}

pub(crate) fn validate_path(path: &Path, expect_dir: bool) -> Result<()> {
    match fs::symlink_metadata(path) {
        Ok(metadata) if is_reparse(&metadata) || metadata.is_dir() != expect_dir => {
            Err(SetupError::detail("path", path.display()))
        }
        Ok(_) => Ok(()),
        Err(error) if error.kind() == io::ErrorKind::NotFound => Ok(()),
        Err(error) => Err(io_error(error)),
    }
}

fn validate_mod_paths(root: &Path) -> Result<()> {
    validate_path(&root.join("mods"), true)?;
    validate_path(&root.join("mods/ViceCityTrainerData"), true)?;
    Ok(())
}

#[derive(serde::Serialize)]
#[serde(rename_all = "camelCase")]
pub struct InstalledState {
    pub installed: bool,
    pub version: Option<String>,
    pub bundled_version: &'static str,
    platform: Platform,
    can_launch: bool,
}

pub fn state(path: &Path) -> Result<InstalledState> {
    let target = find_target(path)?;
    let root = target.data_root()?;
    validate_mod_paths(&root)?;
    validate_path(&root.join(TRAINER), false)?;
    let installed = root.join(TRAINER).is_file();
    let version = if installed && validate_path(&root.join(INSTALLED_VERSION), false).is_ok() {
        read_version_file(&root.join(INSTALLED_VERSION))
    } else {
        None
    };
    Ok(InstalledState {
        installed,
        version,
        bundled_version: VERSION,
        platform: target.platform,
        can_launch: target.launcher().is_some(),
    })
}

fn read_version_file(path: &Path) -> Option<String> {
    let mut buffer = String::new();
    File::open(path)
        .ok()?
        .take(65)
        .read_to_string(&mut buffer)
        .ok()?;
    version_string(&buffer).ok()
}

fn version_string(raw: &str) -> Result<String> {
    let trimmed = raw.trim();
    let mut parts = trimmed.split('.');
    let valid = (0..3).all(|_| {
        parts
            .next()
            .is_some_and(|p| !p.is_empty() && p.bytes().all(|b| b.is_ascii_digit()))
    });
    if !valid || parts.next().is_some() || trimmed.len() > 40 {
        return Err(SetupError::new("package"));
    }
    Ok(trimmed.to_owned())
}

fn archive(payload: &[u8]) -> Result<ZipArchive<Cursor<&[u8]>>> {
    if payload.is_empty() || payload.len() > MAX_PAYLOAD_BYTES {
        return Err(SetupError::new("package"));
    }
    ZipArchive::new(Cursor::new(payload)).map_err(|error| SetupError::detail("package", error))
}

fn read_entry(
    archive: &mut ZipArchive<Cursor<&[u8]>>,
    name: &str,
    limit: usize,
) -> Result<Vec<u8>> {
    let entry = archive
        .by_name(name)
        .map_err(|error| SetupError::detail("package", error))?;
    if !entry.is_file() || entry.size() == 0 || entry.size() > limit as u64 {
        return Err(SetupError::new("package"));
    }
    let mut data = Vec::with_capacity(entry.size() as usize);
    entry
        .take(limit as u64 + 1)
        .read_to_end(&mut data)
        .map_err(|error| SetupError::detail("package", error))?;
    if data.len() > limit {
        return Err(SetupError::new("package"));
    }
    Ok(data)
}

fn package_version(archive: &mut ZipArchive<Cursor<&[u8]>>) -> Result<String> {
    let raw = read_entry(archive, "VERSION", 64)?;
    version_string(std::str::from_utf8(&raw).map_err(|_| SetupError::new("package"))?)
}

pub fn verify(payload: &[u8]) -> Result<String> {
    let mut archive = archive(payload)?;
    let version = package_version(&mut archive)?;
    for (name, _) in FILES {
        read_entry(&mut archive, name, MAX_PAYLOAD_BYTES)?;
    }
    Ok(version)
}

fn trusted(url: &Url) -> bool {
    url.scheme() == "https"
        && url.port_or_known_default() == Some(443)
        && url.username().is_empty()
        && url.password().is_none()
        && url.host_str().is_some_and(|host| {
            host == "github.com"
                || host == "api.github.com"
                || host.ends_with(".githubusercontent.com")
        })
}

#[derive(Deserialize)]
struct GitHubRelease {
    assets: Vec<GitHubAsset>,
}

#[derive(Deserialize)]
struct GitHubAsset {
    name: String,
    browser_download_url: String,
}

fn asset_url(release: &GitHubRelease, name: &str) -> Result<Url> {
    let asset = release
        .assets
        .iter()
        .find(|asset| asset.name == name)
        .ok_or_else(|| SetupError::new("release"))?;
    let url = Url::parse(&asset.browser_download_url).map_err(|_| SetupError::new("release"))?;
    let prefix = format!("/{REPOSITORY}/releases/download/");
    if !trusted(&url) || url.host_str() != Some("github.com") || !url.path().starts_with(&prefix) {
        return Err(SetupError::new("release"));
    }
    Ok(url)
}

fn download(client: &Client, url: Url, limit: usize) -> Result<Vec<u8>> {
    if !trusted(&url) {
        return Err(SetupError::new("release"));
    }
    let response = client
        .get(url)
        .send()
        .and_then(|response| response.error_for_status())
        .map_err(|error| {
            SetupError::detail(
                if error.status().is_some_and(|status| status.as_u16() == 404) {
                    "release"
                } else {
                    "network"
                },
                error,
            )
        })?;
    if response
        .content_length()
        .is_some_and(|bytes| bytes > limit as u64)
    {
        return Err(SetupError::new("package"));
    }
    let mut data = Vec::new();
    response
        .take(limit as u64 + 1)
        .read_to_end(&mut data)
        .map_err(|error| SetupError::detail("network", error))?;
    if data.len() > limit {
        return Err(SetupError::new("package"));
    }
    Ok(data)
}

pub fn latest_payload() -> Result<Vec<u8>> {
    let client = Client::builder()
        .user_agent("ViceCityTrainer-Setup/2")
        .timeout(Duration::from_secs(30))
        .redirect(Policy::custom(|attempt| {
            if attempt.previous().len() >= 5 || !trusted(attempt.url()) {
                attempt.error("Unexpected download redirect")
            } else {
                attempt.follow()
            }
        }))
        .build()
        .map_err(|error| SetupError::detail("network", error))?;

    let endpoint = Url::parse(&format!(
        "https://api.github.com/repos/{REPOSITORY}/releases/latest"
    ))
    .map_err(|_| SetupError::new("release"))?;
    let raw = download(&client, endpoint, 1024 * 1024)?;
    let release: GitHubRelease =
        serde_json::from_slice(&raw).map_err(|error| SetupError::detail("release", error))?;
    let checksum_url = asset_url(&release, &format!("{PAYLOAD_FILE}.sha256"))?;
    let checksum = download(&client, checksum_url, 512)?;
    let checksum = std::str::from_utf8(&checksum).map_err(|_| SetupError::new("checksum"))?;
    let hash = checksum.split_whitespace().next().unwrap_or_default();
    if hash.len() != 64 || !hash.bytes().all(|byte| byte.is_ascii_hexdigit()) {
        return Err(SetupError::new("checksum"));
    }

    let payload = download(
        &client,
        asset_url(&release, PAYLOAD_FILE)?,
        MAX_PAYLOAD_BYTES,
    )?;
    let actual = format!("{:x}", Sha256::digest(&payload));
    if !actual.eq_ignore_ascii_case(hash) {
        return Err(SetupError::new("checksum"));
    }
    Ok(payload)
}

#[cfg(windows)]
fn game_running(target: &InstallTarget) -> bool {
    use windows_sys::Win32::Foundation::{CloseHandle, HANDLE, INVALID_HANDLE_VALUE};
    use windows_sys::Win32::System::Diagnostics::ToolHelp::{
        CreateToolhelp32Snapshot, Process32FirstW, Process32NextW, PROCESSENTRY32W,
        TH32CS_SNAPPROCESS,
    };
    use windows_sys::Win32::System::Threading::{
        OpenProcess, QueryFullProcessImageNameW, PROCESS_QUERY_LIMITED_INFORMATION,
    };

    struct Handle(HANDLE);
    impl Drop for Handle {
        fn drop(&mut self) {
            unsafe { CloseHandle(self.0) };
        }
    }

    unsafe {
        let snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if snapshot == INVALID_HANDLE_VALUE {
            return true;
        }
        let snapshot = Handle(snapshot);
        let mut entry = PROCESSENTRY32W {
            dwSize: std::mem::size_of::<PROCESSENTRY32W>() as u32,
            ..std::mem::zeroed()
        };
        let mut more = Process32FirstW(snapshot.0, &mut entry);
        while more != 0 {
            let length = entry
                .szExeFile
                .iter()
                .position(|&c| c == 0)
                .unwrap_or(entry.szExeFile.len());
            let name = String::from_utf16_lossy(&entry.szExeFile[..length]);
            if let Some(engine) = target.engines().iter().find(|engine| {
                engine.rsplit('/').next().is_some_and(|base| base.eq_ignore_ascii_case(&name))
            }) {
                // These runners all load from the same per-user mods directory.
                if target.platform == Platform::Victory {
                    return true;
                }
                let handle = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, 0, entry.th32ProcessID);
                if handle.is_null() {
                    return true;
                }
                let handle = Handle(handle);
                let mut path = vec![0u16; 32768];
                let mut length = path.len() as u32;
                if QueryFullProcessImageNameW(handle.0, 0, path.as_mut_ptr(), &mut length) == 0 {
                    return true;
                }
                let process = PathBuf::from(String::from_utf16_lossy(&path[..length as usize]));
                let same = process.canonicalize().ok().is_some_and(|p| {
                    let expected = target.root.join(engine);
                    p.to_string_lossy().replace('/', "\\")
                        .eq_ignore_ascii_case(&expected.to_string_lossy().replace('/', "\\"))
                });
                if same {
                    return true;
                }
            }
            more = Process32NextW(snapshot.0, &mut entry);
        }
    }
    false
}

#[cfg(not(windows))]
fn game_running(_: &InstallTarget) -> bool {
    false
}

fn checked_target(path: &Path) -> Result<InstallTarget> {
    let target = find_target(path)?;
    if game_running(&target) {
        return Err(SetupError::new("running"));
    }
    validate_mod_paths(&target.data_root()?)?;
    Ok(target)
}

pub(crate) fn ready_for_change(path: &Path) -> Result<PathBuf> {
    Ok(checked_target(path)?.root)
}

struct Change {
    target: PathBuf,
    backup: Option<PathBuf>,
    installed: bool,
}

#[cfg(windows)]
struct OperationLock(windows_sys::Win32::Foundation::HANDLE);

#[cfg(windows)]
impl OperationLock {
    fn acquire() -> Result<Self> {
        use windows_sys::Win32::Foundation::{WAIT_ABANDONED, WAIT_OBJECT_0, WAIT_TIMEOUT};
        use windows_sys::Win32::System::Threading::{CreateMutexW, WaitForSingleObject};
        let name: Vec<_> = "Local\\Manixpcshot.ViceCityTrainer.Setup"
            .encode_utf16()
            .chain([0])
            .collect();
        let mutex = unsafe { CreateMutexW(std::ptr::null(), 0, name.as_ptr()) };
        if mutex.is_null() {
            return Err(io_error(io::Error::last_os_error()));
        }
        let result = unsafe { WaitForSingleObject(mutex, 0) };
        if matches!(result, WAIT_OBJECT_0 | WAIT_ABANDONED) {
            return Ok(Self(mutex));
        }
        let error = if result == WAIT_TIMEOUT {
            SetupError::new("busy")
        } else {
            io_error(io::Error::last_os_error())
        };
        unsafe { windows_sys::Win32::Foundation::CloseHandle(mutex) };
        Err(error)
    }
}

#[cfg(windows)]
impl Drop for OperationLock {
    fn drop(&mut self) {
        use windows_sys::Win32::Foundation::CloseHandle;
        use windows_sys::Win32::System::Threading::ReleaseMutex;
        unsafe {
            ReleaseMutex(self.0);
            CloseHandle(self.0);
        }
    }
}

fn rollback(changes: &[Change]) -> bool {
    let mut success = true;
    for change in changes.iter().rev() {
        if change.installed && fs::remove_file(&change.target).is_err() {
            success = false;
        }
        if let Some(backup) = &change.backup {
            if fs::rename(backup, &change.target).is_err() {
                success = false;
            }
        }
    }
    success
}

pub fn install(path: &Path, payload: &[u8]) -> Result<String> {
    #[cfg(windows)]
    let _operation = OperationLock::acquire()?;
    let target = checked_target(path)?;
    let root = target.data_root()?;
    let mut archive = archive(payload)?;
    let version = package_version(&mut archive)?;
    fs::create_dir_all(&root).map_err(io_error)?;
    let staging = tempfile::Builder::new()
        .prefix(".vice-setup-")
        .tempdir_in(&root)
        .map_err(io_error)?;
    let mut files = Vec::new();
    for (name, preserve) in FILES {
        let destination = if name == "xinput1_4.dll" {
            match target.platform {
                Platform::Vodka => name,
                Platform::Larp => "bin/xinput1_4.dll",
                Platform::LarpMoreBetter | Platform::Victory => continue,
            }
        } else {
            name
        };
        files.push((
            destination,
            preserve,
            read_entry(&mut archive, name, MAX_PAYLOAD_BYTES)?,
        ));
    }
    files.push((INSTALLED_VERSION, false, version.as_bytes().to_vec()));
    let mut changes = Vec::new();
    let apply = (|| {
        for (index, (name, preserve, bytes)) in files.into_iter().enumerate() {
            let target = root.join(name);
            validate_path(&target, false)?;
            if preserve && target.exists() {
                continue;
            }

            let fresh = staging.path().join(format!("{index}.new"));
            File::create(&fresh)
                .and_then(|mut file| file.write_all(&bytes))
                .map_err(io_error)?;
            fs::create_dir_all(target.parent().expect("fixed destination has a parent"))
                .map_err(io_error)?;
            let backup = if target.exists() {
                let backup = staging.path().join(format!("{index}.old"));
                fs::rename(&target, &backup).map_err(io_error)?;
                Some(backup)
            } else {
                None
            };
            changes.push(Change {
                target,
                backup,
                installed: false,
            });
            let change = changes.last_mut().expect("just pushed");
            fs::rename(fresh, &change.target).map_err(io_error)?;
            change.installed = true;
        }
        Ok(())
    })();
    if let Err(error) = apply {
        if !rollback(&changes) {
            return Err(SetupError::detail("recovery", staging.keep().display()));
        }
        return Err(error);
    }
    Ok(version)
}

pub fn uninstall(path: &Path) -> Result<bool> {
    #[cfg(windows)]
    let _operation = OperationLock::acquire()?;
    let root = checked_target(path)?.data_root()?;
    let trainer = root.join(TRAINER);
    let version = root.join(INSTALLED_VERSION);
    validate_path(&trainer, false)?;
    validate_path(&version, false)?;
    if !trainer.is_file() {
        return Ok(false);
    }
    fs::remove_file(trainer).map_err(io_error)?;
    // The version marker is only read when the ASI is present.
    let _ = fs::remove_file(version);
    Ok(true)
}

pub fn launch(path: &Path) -> Result<()> {
    #[cfg(windows)]
    let _operation = OperationLock::acquire()?;
    let target = checked_target(path)?;
    let exe = target.launcher().ok_or_else(|| SetupError::new("launch"))?;
    validate_path(&exe, false)?;
    std::process::Command::new(exe)
        .current_dir(target.root)
        .spawn()
        .map_err(|error| SetupError::detail("launch", error))?;
    Ok(())
}
