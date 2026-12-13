use std::fs::{self, File};
use std::io::{self, Read};
use std::path::{Path, PathBuf};

use serde::Serialize;

use crate::packages::{self, SetupError};

const TITLE: &str = "00000000-0000-0000-0000-00007952987a";
const MAX_BLOB: u64 = 32 * 1024 * 1024;
const MAX_ENTRIES: usize = 4096;
const HEADER: usize = 0x170;
const SAVE_DATA: &str = "Save Game Data";
const SAVE_HEADER: &str = "Save Game Header";
type Result<T> = std::result::Result<T, SetupError>;

#[derive(Serialize)]
pub struct SaveChoice {
    pub id: usize,
    pub slot: String,
    pub title: String,
    pub percent: f32,
}

fn invalid(error: impl ToString) -> SetupError {
    SetupError::detail("save_format", error)
}

fn io_error(error: io::Error) -> SetupError {
    SetupError::detail("io", error)
}

fn word(bytes: &[u8], offset: usize) -> u32 {
    u32::from_le_bytes(bytes[offset..offset + 4].try_into().unwrap())
}

fn hash(bytes: impl IntoIterator<Item = u8>, seed: u32) -> u32 {
    let mut v = seed;
    for byte in bytes {
        v = v.wrapping_add(byte as i8 as i32 as u32);
        v = v.wrapping_add(v << 10);
        v ^= v >> 6;
    }
    v = v.wrapping_add(v << 3);
    v ^= v >> 11;
    v.wrapping_add(v << 15)
}

fn describe(bytes: &[u8], id: usize) -> Result<SaveChoice> {
    if bytes.len() < HEADER || &bytes[..4] != b"ASAV"
        || word(bytes, 4) != 2 || word(bytes, 8) != 1
        || word(bytes, 0x0c) != 3 || word(bytes, 0x10) != 0x180
        || word(bytes, 0x14) as usize != HEADER
    {
        return Err(invalid("Expected an Xbox-format story save"));
    }
    let slot = word(bytes, 0x15c);
    let name = format!("SARC{slot:04}");
    let percent = f32::from_bits(word(bytes, 0x158));
    let expected_hash = hash(
        bytes[..HEADER].iter().enumerate().map(|(i, b)| if (0x160..0x164).contains(&i) { 0 } else { *b }),
        0x4bf6_72ed,
    );
    if slot > 14 || word(bytes, 0x150) != 0 || !bytes[0x128..0x150].starts_with(name.as_bytes())
        || bytes[0x130] != 0 || word(bytes, 0x160) != expected_hash
        || !percent.is_finite() || !(0.0..=100.0).contains(&percent)
    {
        return Err(invalid("Invalid or autosave slot"));
    }
    let title: Vec<_> = bytes[0x28..0x128].chunks_exact(2)
        .map(|pair| u16::from_le_bytes([pair[0], pair[1]]))
        .take_while(|&unit| unit != 0)
        .collect();
    Ok(SaveChoice { id, slot: name, title: String::from_utf16_lossy(&title), percent })
}

fn verify_pair(data: &[u8], sidecar: &[u8]) -> Result<()> {
    if data.len() < HEADER + 48 || word(data, 0x168) as usize != data.len()
        || (data.len() - HEADER - 32) % 16 != 0 || sidecar.len() != 0x128
        || word(sidecar, 0) != 6 || word(sidecar, 4) as usize != data.len()
        || sidecar[0x10..0x18] != data[0x20..0x28] || sidecar[0x18..0x1c] != data[0x154..0x158]
        || sidecar[0x1c..0x24] != data[0x18..0x20] || sidecar[0x24..0x124] != data[0x28..0x128]
        || word(sidecar, 8) != hash(data.iter().copied(), 0)
    {
        return Err(invalid("Save Game Data and Save Game Header do not match"));
    }
    let chain = [(0x10, 0x18), (0x24, 0x124), (0x18, 0x1c), (0x1c, 0x20), (0x20, 0x24), (8, 0xc)]
        .iter().fold(0, |v, &(lo, hi)| hash(sidecar[lo..hi].iter().copied(), v));
    if word(sidecar, 0xc) != chain {
        return Err(invalid("Save Game Header checksum mismatch"));
    }
    Ok(())
}

fn archive(path: &Path) -> Result<zip::ZipArchive<File>> {
    packages::validate_path(path, false)?;
    let file = File::open(path).map_err(io_error)?;
    let zip = zip::ZipArchive::new(file).map_err(invalid)?;
    if zip.len() > MAX_ENTRIES {
        return Err(invalid("Archive contains too many entries"));
    }
    Ok(zip)
}

fn extracted(path: &Path) -> Result<(File, File)> {
    packages::validate_path(path, true)?;
    for (data, header) in [("0", "1"), (SAVE_DATA, SAVE_HEADER)] {
        let data = path.join(data);
        let header = path.join(header);
        if data.is_file() && header.is_file() {
            packages::validate_path(&data, false)?;
            packages::validate_path(&header, false)?;
            return Ok((File::open(data).map_err(io_error)?, File::open(header).map_err(io_error)?));
        }
    }
    Err(invalid("Choose the extracted folder containing files 0 and 1"))
}

fn read_choice(mut source: impl Read, id: usize) -> Result<SaveChoice> {
    let mut bytes = [0; HEADER];
    source.read_exact(&mut bytes).map_err(invalid)?;
    describe(&bytes, id)
}

fn companion_name(name: &str) -> Option<String> {
    let (parent, leaf) = name.rsplit_once('/').unwrap_or(("", name));
    let companion = match leaf {
        "0" => "1",
        SAVE_DATA => SAVE_HEADER,
        _ => return None,
    };
    Some(if parent.is_empty() { companion.to_owned() } else { format!("{parent}/{companion}") })
}

pub fn choices(path: &Path) -> Result<Vec<SaveChoice>> {
    if path.is_dir() {
        return Ok(vec![read_choice(extracted(path)?.0, 0)?]);
    }
    let mut zip = archive(path)?;
    let mut list = Vec::new();
    for index in 0..zip.len() {
        let Ok(file) = zip.by_index(index) else { continue };
        if !file.is_file() || file.is_symlink() || file.enclosed_name().is_none() || file.size() > MAX_BLOB {
            continue;
        }
        let Some(companion) = companion_name(file.name()) else { continue };
        if let Ok(choice) = read_choice(file, index) {
            if zip.by_name(&companion).is_ok_and(|f| f.is_file() && !f.is_symlink() && f.size() == 0x128) {
                list.push(choice);
            }
        }
        if list.len() >= 128 { break; }
    }
    if list.is_empty() {
        return Err(invalid("No Xbox-format manual saves in this ZIP"));
    }
    Ok(list)
}

fn bounded(source: impl Read, limit: u64) -> Result<Vec<u8>> {
    let mut bytes = Vec::new();
    source.take(limit + 1).read_to_end(&mut bytes).map_err(invalid)?;
    if bytes.len() as u64 > limit {
        return Err(invalid("Save file exceeds the supported size"));
    }
    Ok(bytes)
}

fn source_pair(path: &Path, id: usize) -> Result<(Vec<u8>, Vec<u8>)> {
    if path.is_dir() && id == 0 {
        let (data, header) = extracted(path)?;
        return Ok((bounded(data, MAX_BLOB)?, bounded(header, 0x128)?));
    }
    let mut zip = archive(path)?;
    let entry = zip.by_index(id).map_err(invalid)?;
    if !entry.is_file() || entry.is_symlink() || entry.enclosed_name().is_none() {
        return Err(invalid("Invalid ZIP save entry"));
    }
    let companion = companion_name(entry.name()).ok_or_else(|| invalid("Save companion path missing"))?;
    let data = bounded(entry, MAX_BLOB)?;
    let header = zip.by_name(&companion).map_err(invalid)?;
    if !header.is_file() || header.is_symlink() {
        return Err(invalid("Invalid ZIP save header"));
    }
    Ok((data, bounded(header, 0x128)?))
}

fn destination(root: &Path, custom: Option<&Path>) -> Result<PathBuf> {
    let data = std::env::var_os("LARP_DATA_DIR").filter(|p| !p.is_empty())
        .map(PathBuf::from).unwrap_or_else(|| root.join("data"));
    let store = data.join("7952987A").join("saves");
    let problem = || SetupError::detail("save_profile", "Choose the VODKA save-profile folder");
    if let Some(path) = custom {
        for component in path.ancestors().take(6) {
            packages::validate_path(component, true)?;
        }
        if path.file_name().and_then(|n| n.to_str()) != Some(TITLE)
            || path.ancestors().nth(2).and_then(Path::file_name).and_then(|n| n.to_str()) != Some("saves")
            || path.ancestors().nth(3).and_then(Path::file_name).and_then(|n| n.to_str()) != Some("7952987A")
            || !path.is_dir()
        {
            return Err(problem());
        }
        return Ok(path.to_owned());
    }
    for dir in [&data, &data.join("7952987A"), &store] {
        packages::validate_path(dir, true)?;
    }
    let mut profiles = Vec::new();
    for entry in fs::read_dir(store).map_err(|_| problem())? {
        let entry = entry.map_err(io_error)?;
        let profile = entry.path();
        if !entry.file_type().map_err(io_error)?.is_dir() { continue; }
        packages::validate_path(&profile, true)?;
        let title = profile.join(TITLE);
        packages::validate_path(&title, true)?;
        if title.is_dir() {
            profiles.push(title);
        }
    }
    if profiles.len() != 1 { return Err(problem()); }
    Ok(profiles.pop().unwrap())
}

pub struct PreparedSave {
    pub slot: String,
    data: Vec<u8>,
    sidecar: Vec<u8>,
}

pub fn prepare(source: &Path, id: usize) -> Result<PreparedSave> {
    let (data, sidecar) = source_pair(source, id)?;
    let choice = describe(&data, id)?;
    verify_pair(&data, &sidecar)?;
    Ok(PreparedSave { slot: choice.slot, data, sidecar })
}

pub fn available(root: &Path, slot: &str) -> Result<PathBuf> {
    let dest = destination(root, None)?;
    let slot_prefix = slot.to_ascii_lowercase();
    for entry in fs::read_dir(&dest).map_err(io_error)? {
        let entry = entry.map_err(io_error)?;
        let name = entry.file_name().to_string_lossy().to_ascii_lowercase();
        if name == slot_prefix || name.starts_with(&format!("{slot_prefix}~")) {
            return Err(SetupError::detail("save_occupied", slot));
        }
    }
    Ok(dest)
}

pub fn add(game: &Path, save: PreparedSave) -> Result<String> {
    let root = packages::ready_for_change(game)?;
    let PreparedSave { slot: name, data, sidecar } = save;
    let dest = available(&root, &name)?;
    let bucket = name.bytes().fold(0xcbf2_9ce4_8422_2325, |value, byte| {
        (value ^ u64::from(byte)).wrapping_mul(0x0000_0100_0000_01b3)
    });
    let staging = tempfile::Builder::new().prefix(".vice-story-").tempdir_in(&dest).map_err(io_error)?;
    let slot = staging.path().join("slot");
    let version = slot.join("v1");
    fs::create_dir_all(&version).map_err(io_error)?;
    let mut manifest = Vec::new();
    for value in [name.as_str(), name.as_str(), SAVE_DATA, SAVE_HEADER] {
        manifest.extend_from_slice(&(value.len() as u32).to_le_bytes());
        manifest.extend_from_slice(value.as_bytes());
    }
    for (name, bytes) in [("0", data.as_slice()), ("1", sidecar.as_slice()), ("manifest", manifest.as_slice()),
        ("blobs", &[2, 0, 0, 0])] {
        fs::write(version.join(name), bytes).map_err(io_error)?;
    }
    packages::ready_for_change(&root)?;
    available(&root, &name)?;
    let target = dest.join(format!("{}~{bucket:016x}", name));
    fs::rename(slot, target).map_err(|error| {
        if error.kind() == io::ErrorKind::AlreadyExists {
            SetupError::detail("save_occupied", &name)
        } else {
            io_error(error)
        }
    })?;
    Ok(name)
}
