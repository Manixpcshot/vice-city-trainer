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
    story: "Story saves", storyCatalog: "Chapter downloads", storyChapter: "Chapter", storyPick: "Save to add",
    storyZip: "Choose ZIP", storyFolder: "Extracted folder", storyProfile: "Custom save profile",
    storyHelp: "Close VODKA, then choose a ZIP or the extracted folder containing files 0 and 1. The save keeps its original slot number.",
    storyEmpty: "No confirmed download for this chapter yet. You can import your own save below.",
    storyPickAvailable: "Choose a save to add.", storyInspect: "Reading the story save…",
    storyAdd: "Add to game", storyWorking: "Adding story save…", storyDone: "Added to Load Game",
    errors: {
      save_format: "No compatible manual Xbox story save was found, or its files did not match.",
      save_profile: "Choose your save-profile folder ending in 7952987a. Start VODKA once if it has no profile.",
      save_occupied: "This save’s original slot is already occupied. Choose a save with a different slot.",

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
    story: "سیوهای داستان", storyCatalog: "دانلود براساس چپتر", storyChapter: "چپتر", storyPick: "سیو برای افزودن",
    storyZip: "انتخاب ZIP", storyFolder: "پوشهٔ استخراج‌شده", storyProfile: "پروفایل سیو سفارشی",
    storyHelp: "ودکا را ببندید و ZIP یا پوشهٔ حاوی فایل‌های ۰ و ۱ را انتخاب کنید. سیو شمارهٔ جایگاه اصلی خودش را نگه می‌دارد.",
    storyEmpty: "دانلود تأییدشده‌ای برای این چپتر در فهرست نیست. می‌توانید سیو خودتان را از پایین اضافه کنید.",
    storyPickAvailable: "سیو مورد نظر را انتخاب کنید.", storyInspect: "در حال خواندن سیو…",
    storyAdd: "افزودن به بازی", storyWorking: "در حال افزودن سیو…", storyDone: "به منوی بارگذاری بازی اضافه شد",
    errors: {
      save_format: "سیو دستی سازگار ایکس‌باکس پیدا نشد یا فایل‌های آن با هم مطابقت ندارند.",
      save_profile: "پوشهٔ پروفایل سیو را که با 7952987a تمام می‌شود انتخاب کنید. اگر پروفایل ندارید، یک بار بازی را اجرا کنید.",
      save_occupied: "جایگاه اصلی این سیو پر است. سیوی با شمارهٔ جایگاه دیگری انتخاب کنید.",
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
const storyOptions = document.querySelector("#story-options");
const storyChoice = document.querySelector("#story-choice");
const storyChoiceLabel = document.querySelector("#story-choice-label");
const storyChapters = document.querySelector("#story-chapters");
const storySources = document.querySelector("#story-sources");
const storyTarget = document.querySelector("#story-target");
const storyPickers = {
  zip: document.querySelector("#story-zip"),
  folder: document.querySelector("#story-folder"),
  profile: document.querySelector("#story-profile"),
};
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
let storyChapter = 1;
let storyCatalog = [];
let storySource = null;
let storyProfile = null;
let storySaves = [];


function show(element, message) {
  const copy = translations[language];
  element.textContent = message ? (message.error ? copy.errors[message.key] ?? copy.errors.io : copy[message.key]) : "";
  if (message?.version) {
    const version = document.createElement("bdi");
    version.dir = "ltr";
    version.textContent = `v${message.version}`;
    element.append(" ", version);
  }
  if (message?.slot) {
    const slot = document.createElement("bdi");
    slot.textContent = message.slot;
    element.append(" ", slot);
  }
  element.dataset.tone = message?.error ? "error" : message?.tone ?? "";
  element.title = message?.detail ?? "";
}

function renderStory(copy) {
  const format = new Intl.NumberFormat(language, { maximumFractionDigits: 2 });
  for (const button of storyChapters.children) {
    const chapter = Number(button.dataset.chapter);
    button.textContent = `${copy.storyChapter} ${format.format(chapter)}`;
    button.setAttribute("aria-pressed", String(chapter === storyChapter));
    button.disabled = busy;
  }
  storySources.replaceChildren();
  storyCatalog.forEach((entry, index) => {
    if (entry.chapter !== storyChapter) return;
    const link = document.createElement("button");
    link.type = "button";
    link.className = "story-source";
    link.disabled = busy;
    link.textContent = entry[language];
    const site = document.createElement("span");
    site.textContent = entry.site;
    link.append(site);
    link.addEventListener("click", async () => {
      try {
        await invoke("open_story_source", { index });
      } catch (error) {
        resultMessage = errorMessage(error);
        render();
      }
    });
    storySources.append(link);
  });
  if (!storySources.children.length) {
    const empty = document.createElement("p");
    empty.className = "story-hint";
    empty.textContent = copy.storyEmpty;
    storySources.append(empty);
  }
  const pickedId = storyChoice.value;
  storyChoice.replaceChildren();
  for (const save of storySaves) {
    const option = document.createElement("option");
    option.value = save.id;
    option.textContent = `${save.title || save.slot} · ${format.format(save.percent)}% · ${save.slot}`;
    storyChoice.add(option);
  }
  if ([...storyChoice.options].some(option => option.value === pickedId)) storyChoice.value = pickedId;
  storyChoiceLabel.hidden = storyChoice.hidden = !storySaves.length;
  storyChoice.disabled = busy;
  storyTarget.hidden = !storyProfile;
  storyTarget.textContent = storyProfile ?? "";
  Object.values(storyPickers).forEach(button => { button.disabled = busy || !invoke; });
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
  const story = action === "story";
  modeOptions.hidden = removing || story;
  storyOptions.hidden = !story;
  if (story) renderStory(copy);
  modeOptions.disabled = busy;
  removeInfo.hidden = !removing;
  confirmRemoval.disabled = busy;
  submit.disabled = busy || !folder || (removing && (!folder.installed || !confirmRemoval.checked)) || (story && !storySaves.length);
  submit.dataset.action = action;
  submit.textContent = story ? copy.storyAdd : copy[action];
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

for (let chapter = 1; chapter <= 5; chapter++) {
  const button = document.createElement("button");
  button.type = "button";
  button.dataset.chapter = chapter;
  button.addEventListener("click", () => { storyChapter = chapter; render(); });
  storyChapters.append(button);
}

Object.entries(storyPickers).forEach(([kind, button]) => button.addEventListener("click", async () => {
  busy = true;
  resultMessage = null;
  render();
  try {
    const path = await invoke("browse_story", { kind, persian: language === "fa" });
    if (!path) return;
    if (kind === "profile") {
      storyProfile = path;
    } else {
      storySource = null;
      storySaves = [];
      resultMessage = { key: "storyInspect" };
      render();
      storySaves = await invoke("list_story", { source: path });
      storySource = path;
      resultMessage = { key: "storyPickAvailable" };
    }
  } catch (error) {
    resultMessage = errorMessage(error);
  } finally {
    busy = false;
    render();
  }
}));

document.querySelector("#setup").addEventListener("submit", async (event) => {
  event.preventDefault();
  if (submit.disabled) return;
  const path = pathField.value.trim();
  const online = document.querySelector('input[name="mode"]:checked').value === "online";
  const removing = action === "remove";
  const story = action === "story";
  busy = true;
  resultMessage = { key: story ? "storyWorking" : removing ? "workingRemove" : online ? "workingOnline" : "workingOffline" };
  render();
  try {
    if (story) {
      const slot = await invoke("import_story", {
        path, profile: storyProfile, source: storySource, choice: Number(storyChoice.value),
      });
      resultMessage = { key: "storyDone", slot, tone: "success" };
    } else if (removing) {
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
  invoke("story_catalog").then(entries => { storyCatalog = entries; render(); }).catch(() => {});
  invoke("setup_version").then((value) => {
    buildNumber.textContent = `v${value}`;
    buildNumber.hidden = false;
  }).catch((error) => {
    resultMessage = errorMessage(error);
    render();
  });
}
