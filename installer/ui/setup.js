"use strict";

const translations = {
  en: {
    heading: "Mod Setup", subtitle: "Manage Vice City Trainer for VODKA.",
    actions: "Mod actions", install: "Install mod", remove: "Uninstall mod",
    folder: "VODKA folder", browse: "Browse", method: "Installation method",
    offline: "Offline", offlineInfo: "Use the bundled version.",
    online: "Online", onlineInfo: "Get the latest GitHub release.",
    removeInfo: "Your saves, trainer settings and shared mod loader stay in place.",
    confirm: "I want to uninstall Vice City Trainer.", choose: "Choose the folder containing vodka.exe.",
    installed: "Installed", missing: "Mod is not installed.", checking: "Checking folder…",
    workingOffline: "Installing the bundled version…",
    workingOnline: "Downloading and verifying the latest release…",
    workingRemove: "Uninstalling Vice City Trainer…",
    done: "Installed version", removed: "Vice City Trainer was uninstalled.",
    legacy: "Installed · version unknown",
    errors: {
      folder: "Choose the folder containing vodka.exe.",
      running: "Close VODKA before installing or uninstalling.",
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
    heading: "نصب مود", subtitle: "مدیریت ترینر وایس سیتی برای ودکا",
    actions: "عملیات مود", install: "نصب مود", remove: "حذف مود",
    folder: "پوشهٔ ودکا", browse: "انتخاب پوشه", method: "روش نصب",
    offline: "آفلاین", offlineInfo: "نسخهٔ همراه اینستالر، بدون نیاز به اینترنت",
    online: "آنلاین", onlineInfo: "دریافت آخرین نسخه از گیت‌هاب",
    removeInfo: "سیوها، تنظیمات ترینر و لودر مشترک مودها حفظ می‌شوند.",
    confirm: "می‌خواهم ترینر وایس سیتی را حذف کنم.", choose: "پوشهٔ حاوی vodka.exe را انتخاب کنید.",
    installed: "نسخهٔ نصب‌شده", missing: "مود نصب نشده است.", checking: "در حال بررسی پوشه…",
    workingOffline: "در حال نصب نسخهٔ همراه اینستالر…",
    workingOnline: "در حال دانلود و بررسی آخرین نسخه…",
    workingRemove: "در حال حذف ترینر وایس سیتی…",
    done: "نصب شد، نسخهٔ", removed: "ترینر وایس سیتی حذف شد.",
    legacy: "مود نصب است، نسخه مشخص نیست.",
    errors: {
      folder: "پوشهٔ حاوی vodka.exe را انتخاب کنید.",
      running: "پیش از نصب یا حذف، بازی ودکا را ببندید.",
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
const state = document.querySelector("#state");
const result = document.querySelector("#result");
const confirmRemoval = document.querySelector("#confirm");
const modeOptions = document.querySelector("#install-options");
const removeInfo = document.querySelector("#remove-info");
const buildNumber = document.querySelector("#build-number");
const actionButtons = [...document.querySelectorAll(".switch button")];
const languageButtons = [...document.querySelectorAll(".language")];

function storedLanguage() {
  try { return localStorage.getItem("setup.language"); } catch { return null; }
}

let language = storedLanguage() === "fa" || (!storedLanguage() && navigator.language.startsWith("fa")) ? "fa" : "en";
let action = "install";
let busy = false;
let sequence = 0;
let inspectTimer;
let folder = null;
let folderMessage = { key: "choose" };
let resultMessage = null;

function show(element, message) {
  const copy = translations[language];
  element.textContent = message ? (message.error ? copy.errors[message.key] ?? copy.errors.io : copy[message.key]) : "";
  if (message?.version) {
    const version = document.createElement("bdi");
    version.dir = "ltr";
    version.textContent = `v${message.version}`;
    element.append(" ", version);
  }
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
  submit.dataset.action = action;
  submit.textContent = copy[action];
  pathField.disabled = busy;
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
    folderMessage = inspection.installed
      ? { key: inspection.version ? "installed" : "legacy", version: inspection.version, tone: "success" }
      : { key: "missing" };
  } catch (error) {
    if (id !== sequence) return;
    folder = null;
    folderMessage = errorMessage(error);
  }
  render();
}

function checkPath(delay) {
  clearTimeout(inspectTimer);
  const id = ++sequence;
  const path = pathField.value.trim();
  folder = null;
  folderMessage = path ? { key: "checking" } : { key: "choose" };
  render();
  if (path && invoke) inspectTimer = setTimeout(() => inspect(path, id), delay);
}

languageButtons.forEach((button) => button.addEventListener("click", () => {
  language = button.dataset.lang;
  try { localStorage.setItem("setup.language", language); } catch { /* optional preference */ }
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

browse.addEventListener("click", async () => {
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

document.querySelector("#setup").addEventListener("submit", async (event) => {
  event.preventDefault();
  if (submit.disabled) return;
  const path = pathField.value.trim();
  const online = document.querySelector('input[name="mode"]:checked').value === "online";
  const removing = action === "remove";
  busy = true;
  resultMessage = { key: removing ? "workingRemove" : online ? "workingOnline" : "workingOffline" };
  render();
  try {
    if (removing) {
      const removed = await invoke("remove_mod", { path });
      resultMessage = { key: removed ? "removed" : "missing", tone: "success" };
      confirmRemoval.checked = false;
    } else {
      const version = await invoke("install_mod", { path, online });
      resultMessage = { key: "done", version, tone: "success" };
    }
    await inspect(path, ++sequence);
  } catch (error) {
    resultMessage = errorMessage(error);
  } finally {
    busy = false;
    render();
  }
});

render();
if (invoke) {
  invoke("setup_version").then((value) => {
    buildNumber.textContent = `v${value}`;
    buildNumber.hidden = false;
  }).catch((error) => {
    resultMessage = errorMessage(error);
    render();
  });
}
