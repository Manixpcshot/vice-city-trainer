#![cfg_attr(
    all(not(debug_assertions), target_os = "windows"),
    windows_subsystem = "windows"
)]

mod packages;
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
            "پوشهٔ اجراکنندهٔ بازی را انتخاب کنید"
        } else {
            "Choose your game runner folder"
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
    let path = packages::game_folder(path)?;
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
async fn launch_game(path: String) -> Result<(), SetupError> {
    tauri::async_runtime::spawn_blocking(move || packages::launch(Path::new(&path)))
        .await
        .map_err(task_error)?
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
        [command, path] if command == "--status" => {
            let state = packages::state(Path::new(path))?;
            println!("{}", serde_json::to_string(&state).map_err(task_error)?);
        }
        _ => {
            return Err(SetupError::detail(
                "arguments",
                "Use --verify, or --offline, --online, --remove, or --status with a folder.",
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
            launch_game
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
