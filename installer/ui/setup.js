"use strict";

const translations = {
  en: {
    heading: "Vice City Trainer", language: "Language", actions: "Mod actions", play: "Launch VODKA",
    installTab: "Install or update", install: "Install trainer", remove: "Uninstall",
    reinstall: "Reinstall trainer", installLatest: "Install latest release", installBundled: "Install bundled version",
    folder: "VODKA folder", browse: "Browse…", method: "Installation method",
    offline: "Offline", offlineInfo: "Install the bundled version.",
    online: "Online", onlineInfo: "Download the latest release from GitHub.",
    removeInfo: "Your saves, trainer settings and shared mod loader stay in place.",
    confirm: "I want to uninstall Vice City Trainer.", choose: "Choose the folder containing vodka.exe.",
    installed: "Installed", missing: "Trainer is not installed.", checking: "Checking folder…",
    workingOffline: "Installing the bundled version…",
    workingOnline: "Downloading and verifying the latest release…",
    workingRemove: "Uninstalling Vice City Trainer…",
    done: "Installed", openMenu: "Use Launch VODKA, then press F8 in the game.", removed: "Vice City Trainer was uninstalled.",
    launching: "Starting VODKA…", launched: "VODKA started.", launchedWithTrainer: "VODKA started. Press F8 in the game.",
    legacy: "Installed · version unknown",
    errors: {
      folder: "Choose the folder containing vodka.exe.",
      running: "Close VODKA before installing or uninstalling.",
      launchRunning: "VODKA is already running.",
      launch: "VODKA could not start from this folder.",
      busy: "Another setup operation is in progress. Try again when it finishes.",
      path: "Setup cannot use a linked or incompatible file or folder.",
      network: "Could not reach GitHub. Try again or use Offline.",
      release: "GitHub did not return a usable release. Try Offline.",
      checksum: "The downloaded package failed its integrity check.",
      package: "The installer could not read this trainer package.",
      recovery: "Some files could not be restored. Setup kept the backup in the VODKA folder.",
      io: "Setup could not access the files. Check folder permissions and try again.",
    },
  },
  fa: {
    heading: "ترینر وایس‌سیتی", language: "زبان", actions: "عملیات ترینر", play: "اجرای ودکا",
    installTab: "نصب یا به‌روزرسانی", install: "نصب ترینر", remove: "حذف ترینر",
    reinstall: "نصب دوبارهٔ ترینر", installLatest: "نصب آخرین نسخه", installBundled: "نصب نسخهٔ همراه",
    folder: "پوشهٔ ودکا", browse: "انتخاب پوشه…", method: "روش نصب",
    offline: "آفلاین", offlineInfo: "نصب نسخهٔ همراه اینستالر",
    online: "آنلاین", onlineInfo: "دریافت آخرین نسخه از گیت‌هاب",
    removeInfo: "سیوها، تنظیمات ترینر و لودر مشترک مودها حفظ می‌شوند.",
    confirm: "می‌خواهم ترینر وایس سیتی را حذف کنم.", choose: "پوشهٔ حاوی vodka.exe را انتخاب کنید.",
    installed: "نسخهٔ نصب‌شده", missing: "ترینر نصب نشده است.", checking: "در حال بررسی پوشه…",
    workingOffline: "در حال نصب نسخهٔ همراه اینستالر…",
    workingOnline: "در حال دانلود و بررسی آخرین نسخه…",
    workingRemove: "در حال حذف ترینر وایس سیتی…",
    done: "نصب شد، نسخهٔ", openMenu: "اجرای ودکا را بزنید و داخل بازی F8 را فشار دهید.", removed: "ترینر وایس‌سیتی حذف شد.",
    launching: "در حال اجرای ودکا…", launched: "ودکا اجرا شد.", launchedWithTrainer: "ودکا اجرا شد. داخل بازی F8 را بزنید.",
    legacy: "مود نصب است، نسخه مشخص نیست.",
    errors: {
      folder: "پوشهٔ حاوی vodka.exe را انتخاب کنید.",
      running: "پیش از نصب یا حذف، بازی ودکا را ببندید.",
      launchRunning: "ودکا در حال اجراست.",
      launch: "ودکا از این پوشه اجرا نشد.",
      busy: "نصب یا حذف دیگری در حال اجراست. پس از پایان آن دوباره تلاش کنید.",
      path: "اینستالر نمی‌تواند از فایل یا پوشهٔ پیوندی یا ناسازگار استفاده کند.",
      network: "اتصال به گیت‌هاب برقرار نشد. دوباره تلاش کنید یا آفلاین نصب کنید.",
      release: "بستهٔ انتشار در گیت‌هاب در دسترس نبود. نصب آفلاین را انتخاب کنید.",
      checksum: "اعتبارسنجی بستهٔ دانلودشده ناموفق بود.",
      package: "این بستهٔ ترینر قابل خواندن نیست.",
      recovery: "بازگردانی بعضی فایل‌ها ممکن نشد. نسخهٔ پشتیبان در پوشهٔ ودکا نگه داشته شد.",
      io: "دسترسی به فایل‌ها ممکن نشد. مجوزهای پوشه را بررسی کنید و دوباره تلاش کنید.",
    },
  },
};

const invoke = window.__TAURI__?.core.invoke;
const pathField = document.querySelector("#path");
const browse = document.querySelector("#browse");
const submit = document.querySelector("#submit");
const play = document.querySelector("#play");
const state = document.querySelector("#state");
const result = document.querySelector("#result");
const confirmRemoval = document.querySelector("#confirm");
const modeOptions = document.querySelector("#install-options");
const removeInfo = document.querySelector("#remove-info");
const buildNumber = document.querySelector("#build-number");
const actionButtons = [...document.querySelectorAll(".switch button")];
const languageButtons = [...document.querySelectorAll(".language")];

function preference(key) {
  try { return localStorage.getItem(`setup.${key}`); } catch { return null; }
}

function remember(key, value) {
  try {
    if (value) localStorage.setItem(`setup.${key}`, value);
    else localStorage.removeItem(`setup.${key}`);
  } catch { /* Preferences are optional. */ }
}

const savedLanguage = preference("language");
let language = savedLanguage === "fa" || (!savedLanguage && navigator.language.startsWith("fa")) ? "fa" : "en";
let action = "install";
let busy = false;
let sequence = 0;
let inspectTimer;
let folder = null;
let setupVersion;
let folderMessage = { key: "choose" };
let resultMessage = null;

function selectedPath() {
  const path = pathField.value.trim();
  return path.length >= 2 && path.startsWith('"') && path.endsWith('"') ? path.slice(1, -1) : path;
}

function installOnline() {
  return document.querySelector('input[name="mode"]:checked').value === "online";
}

function primaryAction(bundledVersion) {
  if (action === "remove") return "remove";
  if (!folder?.installed) return "install";
  if (installOnline()) return "installLatest";
  return folder.version === bundledVersion ? "reinstall" : "installBundled";
}

function show(element, message) {
  const copy = translations[language];
  element.textContent = message ? (message.error ? copy.errors[message.key] ?? copy.errors.io : copy[message.key]) : "";
  if (message?.version) {
    const version = document.createElement("bdi");
    version.dir = "ltr";
    version.textContent = `v${message.version}`;
    element.append(" ", version);
  }
  if (message?.next) element.append(`. ${copy[message.next]}`);
  element.dataset.tone = message?.error ? "error" : message?.tone ?? "";
  element.title = message?.detail ?? "";
}

function render() {
  const copy = translations[language];
  document.documentElement.lang = language;
  document.documentElement.dir = language === "fa" ? "rtl" : "ltr";
  document.querySelectorAll("[data-text]").forEach((el) => { el.textContent = copy[el.dataset.text]; });
  document.querySelectorAll("[data-label]").forEach((el) => { el.setAttribute("aria-label", copy[el.dataset.label]); });
  languageButtons.forEach((button) => { button.setAttribute("aria-pressed", String(button.dataset.lang === language)); });
  actionButtons.forEach((button) => {
    button.setAttribute("aria-pressed", String(button.dataset.action === action));
    button.disabled = busy;
  });
  const removing = action === "remove";
  modeOptions.hidden = removing;
  modeOptions.disabled = busy;
  removeInfo.hidden = !removing;
  confirmRemoval.disabled = busy;
  submit.disabled = busy || !folder || (removing && (!folder.installed || !confirmRemoval.checked));
  play.disabled = busy || !folder;
  play.hidden = removing;
  submit.dataset.action = action;
  const bundledVersion = folder?.bundledVersion ?? setupVersion;
  submit.textContent = copy[primaryAction(bundledVersion)];
  buildNumber.hidden = !bundledVersion;
  buildNumber.textContent = bundledVersion ? `v${bundledVersion}` : "";
  pathField.disabled = busy;
  pathField.setAttribute("aria-invalid", String(Boolean(folderMessage?.error)));
  browse.disabled = busy || !invoke;
  show(state, folderMessage);
  show(result, resultMessage);
}

function errorMessage(error) {
  return { key: error?.code ?? "io", error: true, detail: error?.detail ?? "" };
}

async function inspect(path, id) {
  try {
    const inspection = await invoke("inspect", { path });
    if (id !== sequence) return;
    folder = inspection;
    remember("folder", path);
    folderMessage = inspection.installed
      ? { key: inspection.version ? "installed" : "legacy", version: inspection.version, tone: "success" }
      : { key: "missing", tone: "info" };
  } catch (error) {
    if (id !== sequence) return;
    folder = null;
    folderMessage = errorMessage(error);
    if (error?.code === "folder" && preference("folder") === path) remember("folder", null);
  }
  render();
}

function checkPath(delay) {
  clearTimeout(inspectTimer);
  const id = ++sequence;
  const path = selectedPath();
  folder = null;
  folderMessage = path ? { key: "checking", tone: "info" } : { key: "choose" };
  render();
  if (path && invoke) inspectTimer = setTimeout(() => inspect(path, id), delay);
}

languageButtons.forEach((button) => button.addEventListener("click", () => {
  language = button.dataset.lang;
  remember("language", language);
  render();
}));

actionButtons.forEach((button) => button.addEventListener("click", () => {
  if (action === button.dataset.action) return;
  action = button.dataset.action;
  confirmRemoval.checked = false;
  resultMessage = null;
  render();
}));

pathField.addEventListener("input", () => {
  confirmRemoval.checked = false;
  resultMessage = null;
  checkPath(250);
});
confirmRemoval.addEventListener("change", render);
modeOptions.addEventListener("change", () => {
  resultMessage = null;
  render();
});

browse.addEventListener("click", async () => {
  if (busy) return;
  busy = true;
  resultMessage = null;
  render();
  try {
    const path = await invoke("browse_folder", { persian: language === "fa" });
    if (path) {
      pathField.value = path;
      confirmRemoval.checked = false;
      checkPath(0);
    }
  } catch (error) {
    resultMessage = errorMessage(error);
  } finally {
    busy = false;
    render();
  }
});

play.addEventListener("click", async () => {
  if (play.disabled || play.hidden) return;
  const path = selectedPath();
  const installed = folder.installed;
  busy = true;
  resultMessage = { key: "launching", tone: "working" };
  render();
  try {
    await invoke("launch_game", { path });
    resultMessage = { key: installed ? "launchedWithTrainer" : "launched", tone: "success" };
  } catch (error) {
    resultMessage = error?.code === "running" ? { key: "launchRunning", error: true } : errorMessage(error);
    if (error?.code === "folder" || error?.code === "path") await inspect(path, ++sequence);
  } finally {
    busy = false;
    render();
  }
});

document.querySelector("#setup").addEventListener("submit", async (event) => {
  event.preventDefault();
  if (submit.disabled) return;
  const path = selectedPath();
  const online = installOnline();
  const removing = action === "remove";
  busy = true;
  resultMessage = { key: removing ? "workingRemove" : online ? "workingOnline" : "workingOffline", tone: "working" };
  render();
  try {
    if (removing) {
      const removed = await invoke("remove_mod", { path });
      resultMessage = { key: removed ? "removed" : "missing", tone: "success" };
      confirmRemoval.checked = false;
    } else {
      const version = await invoke("install_mod", { path, online });
      resultMessage = { key: "done", version, next: "openMenu", tone: "success" };
    }
    await inspect(path, ++sequence);
  } catch (error) {
    resultMessage = errorMessage(error);
    await inspect(path, ++sequence);
  } finally {
    busy = false;
    render();
  }
});

if (invoke) {
  invoke("setup_version").then((value) => {
    setupVersion = value;
    render();
  }).catch((error) => {
    resultMessage = errorMessage(error);
    render();
  });
  pathField.value = preference("folder") ?? "";
}
checkPath(0);
