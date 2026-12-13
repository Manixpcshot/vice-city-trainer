#![cfg_attr(
    all(not(debug_assertions), target_os = "windows"),
    windows_subsystem = "windows"
)]

mod packages;
mod story_saves;
mod webview;

use std::path::Path;
use std::process::ExitCode;

use packages::{InstalledState, SetupError, BUNDLED, VERSION};
use tauri_plugin_dialog::DialogExt;

#[tauri::command]
fn setup_version() -> &'static str {
    VERSION
}

#[tauri::command]
async fn browse_folder(app: tauri::AppHandle, persian: bool) -> Result<Option<String>, SetupError> {
    tauri::async_runtime::spawn_blocking(move || {
        let title = if persian {
            "پوشهٔ ودکا را انتخاب کنید"
        } else {
            "Choose your VODKA folder"
        };
        app.dialog()
            .file()
            .set_title(title)
            .blocking_pick_folder()
            .and_then(|path| path.into_path().ok())
            .map(|path| path.to_string_lossy().into_owned())
    })
    .await
    .map_err(task_error)
}

#[tauri::command]
async fn inspect(path: String) -> Result<InstalledState, SetupError> {
    tauri::async_runtime::spawn_blocking(move || packages::state(Path::new(&path)))
        .await
        .map_err(task_error)?
}

fn install(path: &Path, online: bool) -> Result<String, SetupError> {
    let path = packages::vodka_folder(path)?;
    if online {
        packages::install(&path, &packages::latest_payload()?)
    } else {
        packages::install(&path, BUNDLED)
    }
}

#[tauri::command]
async fn install_mod(path: String, online: bool) -> Result<String, SetupError> {
    tauri::async_runtime::spawn_blocking(move || install(Path::new(&path), online))
        .await
        .map_err(task_error)?
}

#[tauri::command]
async fn remove_mod(path: String) -> Result<bool, SetupError> {
    tauri::async_runtime::spawn_blocking(move || packages::uninstall(Path::new(&path)))
        .await
        .map_err(task_error)?
}

#[tauri::command]
async fn browse_story(app: tauri::AppHandle, kind: String, persian: bool) -> Result<Option<String>, SetupError> {
    tauri::async_runtime::spawn_blocking(move || {
        let title = match (kind.as_str(), persian) {
            ("zip", true) => "فایل ZIP سیو را انتخاب کنید",
            ("zip", false) => "Choose the story save ZIP",
            ("profile", true) => "پوشهٔ پروفایل سیو ودکا را انتخاب کنید",
            ("profile", false) => "Choose the VODKA save-profile folder",
            (_, true) => "پوشهٔ فایل‌های ۰ و ۱ سیو را انتخاب کنید",
            (_, false) => "Choose the folder containing save files 0 and 1",
        };
        let picker = app.dialog().file().set_title(title);
        let picked = if kind == "zip" {
            picker.add_filter("ZIP", &["zip"]).blocking_pick_file()
        } else {
            picker.blocking_pick_folder()
        };
        picked.and_then(|path| path.into_path().ok()).map(|path| path.to_string_lossy().into_owned())
    }).await.map_err(task_error)
}

#[tauri::command]
async fn list_story(source: String) -> Result<Vec<story_saves::SaveChoice>, SetupError> {
    tauri::async_runtime::spawn_blocking(move || story_saves::choices(Path::new(&source)))
        .await.map_err(task_error)?
}

#[tauri::command]
async fn import_story(path: String, profile: Option<String>, source: String, choice: usize) -> Result<String, SetupError> {
    tauri::async_runtime::spawn_blocking(move || {
        story_saves::add(Path::new(&path), profile.as_deref().map(Path::new), Path::new(&source), choice)
    }).await.map_err(task_error)?
}

#[tauri::command]
fn story_catalog() -> Result<serde_json::Value, SetupError> {
    serde_json::from_str(include_str!("../../ui/story-catalog.json")).map_err(task_error)
}

#[tauri::command]
fn open_story_source(index: usize) -> Result<(), SetupError> {
    let catalog = story_catalog()?;
    let url = catalog.get(index).and_then(|entry| entry["url"].as_str())
        .ok_or_else(|| SetupError::detail("save_format", "Unknown story catalog entry"))?;
    #[cfg(windows)]
    {
        use windows_sys::Win32::UI::Shell::ShellExecuteW;
        let url: Vec<u16> = url.encode_utf16().chain([0]).collect();
        let result = unsafe {
            ShellExecuteW(std::ptr::null_mut(), std::ptr::null(), url.as_ptr(),
                std::ptr::null(), std::ptr::null(), 1)
        };
        if result as isize <= 32 {
            return Err(SetupError::detail("io", "Could not open source in the browser"));
        }
    }
    #[cfg(not(windows))]
    std::process::Command::new("xdg-open").arg(url).spawn().map_err(task_error)?;
    Ok(())
}

fn task_error(error: impl std::fmt::Display) -> SetupError {
    SetupError::detail("io", error)
}

fn cli(args: &[std::ffi::OsString]) -> Result<(), SetupError> {
    match args {
        [command] if command == "--verify" => {
            webview::verify().map_err(task_error)?;
            let version = packages::verify(BUNDLED)?;
            if version != VERSION {
                return Err(SetupError::detail(
                    "package",
                    "Bundled version does not match setup",
                ));
            }
        }
        [command, path] if command == "--offline" || command == "--online" => {
            println!("{}", install(Path::new(path), command == "--online")?);
        }
        [command, path] if command == "--remove" => {
            println!("{}", packages::uninstall(Path::new(path))?);
        }
        [command, source] if command == "--list-saves" => {
            println!("{}", serde_json::to_string(&story_saves::choices(Path::new(source))?).map_err(task_error)?);
        }
        [command, path, source, choice] if command == "--add-save" => {
            let choice = choice.to_string_lossy().parse().map_err(task_error)?;
            println!("{}", story_saves::add(Path::new(path), None, Path::new(source), choice)?);
        }
        [command, path] if command == "--status" => {
            let state = packages::state(Path::new(path))?;
            println!("{}", serde_json::to_string(&state).map_err(task_error)?);
        }
        _ => {
            return Err(SetupError::detail(
                "arguments",
                "Use --verify, --offline, --online, --remove, --status, --list-saves or --add-save.",
            ))
        }
    }
    Ok(())
}

fn main() -> ExitCode {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if !args.is_empty() {
        return match cli(&args) {
            Ok(()) => ExitCode::SUCCESS,
            Err(error) => {
                eprintln!("{error:?}");
                ExitCode::FAILURE
            }
        };
    }

    if let Err(error) = webview::ensure() {
        webview::show_error(&error);
        return ExitCode::FAILURE;
    }

    match tauri::Builder::default()
        .plugin(tauri_plugin_dialog::init())
        .invoke_handler(tauri::generate_handler![
            setup_version,
            browse_folder,
            inspect,
            install_mod,
            remove_mod,
            browse_story,
            list_story,
            import_story,
            story_catalog,
            open_story_source
        ])
        .run(tauri::generate_context!())
    {
        Ok(()) => ExitCode::SUCCESS,
        Err(error) => {
            webview::show_error(&error);
            ExitCode::FAILURE
        }
    }
}
