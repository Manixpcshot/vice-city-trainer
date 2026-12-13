#![cfg_attr(target_os = "windows", windows_subsystem = "windows")]

#[allow(dead_code)]
#[path = "../packages.rs"]
mod packages;
#[path = "../story_saves.rs"]
mod story_saves;

use std::ffi::{OsStr, OsString};
use std::fs::{self, OpenOptions};
use std::io::Write;
use std::path::Path;
use std::process::ExitCode;

use packages::SetupError;
use windows_sys::Win32::Foundation::{CloseHandle, HANDLE, WAIT_OBJECT_0};
use windows_sys::Win32::System::Threading::{OpenProcess, WaitForSingleObject, INFINITE};
use windows_sys::Win32::UI::Controls::Dialogs::{
    CommDlgExtendedError, GetOpenFileNameW, OFN_FILEMUSTEXIST, OFN_NOCHANGEDIR, OFN_PATHMUSTEXIST,
    OPENFILENAMEW,
};

type Result<T> = std::result::Result<T, SetupError>;

fn io(error: impl ToString) -> SetupError {
    SetupError::detail("io", error)
}

fn write(path: &Path, body: impl AsRef<[u8]>) -> Result<()> {
    fs::write(path, body).map_err(io)
}

fn display(value: &str) -> String {
    value.chars().map(|ch| if ch.is_control() { ' ' } else { ch }).collect()
}

fn scan(source: &Path, reply: &Path) -> Result<()> {
    let choices = story_saves::choices(source)?;
    let mut result = format!("ok\n{}\n", source.display());
    for save in choices {
        result.push_str(&format!("{}\t{}\t{:.1}%\t{}\n", save.id, save.slot, save.percent, display(&save.title)));
    }
    write(reply, result)
}

fn pick(persian: bool) -> Result<Option<OsString>> {
    use std::os::windows::ffi::OsStringExt;
    let mut buffer = vec![0u16; 32768];
    let filters: Vec<_> = "Story save ZIP\0*.zip\0\0".encode_utf16().collect();
    let title: Vec<_> = if persian { "انتخاب فایل ZIP سیو\0" } else { "Choose the story save ZIP\0" }
        .encode_utf16().collect();
    let mut dialog = OPENFILENAMEW {
        lStructSize: std::mem::size_of::<OPENFILENAMEW>() as u32,
        lpstrFilter: filters.as_ptr(),
        lpstrFile: buffer.as_mut_ptr(),
        nMaxFile: buffer.len() as u32,
        lpstrTitle: title.as_ptr(),
        Flags: OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
        ..Default::default()
    };
    if unsafe { GetOpenFileNameW(&mut dialog) } == 0 {
        let error = unsafe { CommDlgExtendedError() };
        return if error == 0 { Ok(None) } else { Err(io(error)) };
    }
    let end = buffer.iter().position(|&unit| unit == 0).unwrap_or(buffer.len());
    Ok(Some(OsString::from_wide(&buffer[..end])))
}

struct GameHandle(HANDLE);
impl Drop for GameHandle {
    fn drop(&mut self) {
        unsafe { CloseHandle(self.0) };
    }
}

fn number<T: std::str::FromStr>(input: &OsStr) -> Result<T> {
    input.to_str().and_then(|v| v.parse().ok()).ok_or_else(|| io("Invalid arguments"))
}

fn add_after_exit(root: &Path, source: &Path, index: usize, pid: u32, ack: &Path, log: &Path) -> Result<()> {
    let handle = GameHandle(unsafe { OpenProcess(0x0010_0000, 0, pid) });
    if handle.0.is_null() {
        return Err(io("Could not watch the running game"));
    }
    let root = packages::vodka_folder(root)?;
    let prepared = story_saves::prepare(source, index)?;
    story_saves::available(&root, &prepared.slot)?;
    write(ack, b"queued\n")?;
    let status = if unsafe { WaitForSingleObject(handle.0, INFINITE) } == WAIT_OBJECT_0 {
        match story_saves::add(&root, prepared) {
            Ok(slot) => format!("ok\t{slot}"),
            Err(error) => format!("error\t{}", error.code),
        }
    } else {
        "error\tio".into()
    };
    let mut file = OpenOptions::new().create(true).append(true).open(log).map_err(io)?;
    file.write_all(format!("{status}\n").as_bytes()).map_err(io)
}

fn report(reply: &Path, result: Result<()>) -> ExitCode {
    if let Err(failure) = result {
        let _ = write(reply, format!("error\t{}\n", failure.code));
        ExitCode::FAILURE
    } else {
        ExitCode::SUCCESS
    }
}

fn main() -> ExitCode {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    match args.as_slice() {
        [command, lang, reply] if command == "--pick" => {
            let reply = Path::new(reply);
            report(reply, pick(lang == "fa").and_then(|picked| match picked {
                Some(path) => scan(Path::new(&path), reply),
                None => write(reply, b"cancel\n"),
            }))
        }
        [command, source, reply] if command == "--scan" => {
            let reply = Path::new(reply);
            report(reply, scan(Path::new(source), reply))
        }
        [command, root, source, row, pid, reply, log] if command == "--queue" => {
            let reply = Path::new(reply);
            report(reply, number(row).and_then(|row| number(pid).and_then(|pid| {
                add_after_exit(Path::new(root), Path::new(source), row, pid, reply, Path::new(log))
            })))
        }
        _ => ExitCode::FAILURE,
    }
}
