# Vice City Trainer

[فارسی](README.fa.md) · [Releases](https://github.com/Manixpcshot/vice-city-trainer/releases)

A Windows x64 trainer for GTA VI offline Story Mode through the VODKA compatibility layer. Built for the Xbox Series game build 1.0.2.1.

## Install or uninstall

1. Download `ViceCityTrainer-Setup-<version>.exe` from Releases.
2. Close VODKA and choose the folder containing `vodka.exe`.
3. Choose **Install mod**. **Offline** uses the trainer version embedded in the EXE. **Online** downloads the latest published payload from this repository and verifies its SHA-256 checksum.
4. Start the game and press **F8**. Press **L** while the menu is open to switch between English and Persian.

Choose **Uninstall mod**, select the VODKA folder and confirm to remove the trainer. The setup preserves saves, trainer settings, ViceHook and the XInput loader. It installs bundled copies of missing loader dependencies during installation.

The standard bilingual setup includes the small Microsoft WebView2 bootstrapper. It needs internet for WebView2 only when that runtime is missing. **Setup-Offline** includes Microsoft's full x64 WebView2 runtime for a completely offline first launch. Both EXEs include the trainer for offline installation and removal.

## Armory

Open the **Armory** tab with Tab. Use Left/Right for categories, Up/Down to select, Page Up/Page Down to jump through the list, and Enter to add the selected item without replacing a carried weapon. The catalog lists the entries from the game's weapon table that the running build accepts as weapons. The preview has a built-in illustration for every category. For individual artwork, put a PNG named after the eight-digit uppercase hexadecimal weapon hash in the trainer data folder under `weapon-images` before starting the game.

## Trainer garage

Open **Cars** and choose **Register in Trainer Garage** while seated in a vehicle. The trainer has six persistent slots. Choose one with Left/Right on **Spawn Registered Car** or **Clear Trainer Garage Slot**. Registration includes tracked cars and stores their model, supported preset, and paint. This garage uses the trainer's own data file. For story-mode vehicle ownership and property storage, use the game's registration flow.

## What's in 0.8.0

- **Fix Game → Restore Game** disables active trainer effects, cancels pending tracker changes, turns off saved donor appearances and requests one in-place wardrobe restore for the character you control. It leaves balances and cash settings alone. Wanted, relationship, criminal profile and fitness changes can be rolled back when their original values were recorded in the current trainer session.
- **Outfit → Vicki → Naked Vicki** removes supported clothing and accessories while retaining Lucia's story identity. The trainer no longer rebuilds or automatically reapplies donor models while you switch characters.
- **Profile → Wanted Level** sets 0 to 5 stars within the limit currently allowed by the game. **Lock Wanted** holds the selected level, including zero.
- For recovery, use **Restore Game** in free roam while on foot. Run it as the other protagonist as well if their visible outfit still needs restoring. A completely frozen game cannot receive a menu command. If the in-place restore is unconfirmed, reload a checkpoint.
- Cars still supports tracker removal. Instant garage registration is pending a reliable live-capacity check.

## Build and publish

Install Visual Studio Build Tools with **Desktop development with C++**, the stable Rust MSVC toolchain and PowerShell 7. From the repository root run `pwsh -File scripts/Build-Release.ps1`. Build output lands in `dist`. The build checks the pinned ViceHook distribution's SHA-256 and verifies the Microsoft signature on the WebView2 runtime.

To release an update, bump `VERSION`, commit and push the source, then push a matching tag such as `v0.7.1`. GitHub Actions builds the EXE and payload, checks the embedded payload and publishes the three files on the release.

## Credits

The trainer reuses MIT-licensed code from [Kerosene](https://github.com/ACDevkit/Kerosene). The bundled ViceHook Binaries are from its pinned larp distribution. See [licenses](licenses), including the KLVS and Z-ROX attribution. The setup backdrop is original AI-generated art with a neon Florida setting. The project is independent of Rockstar Games and includes no game files.


## Story Saves

Open **Story saves** in [Vice City Trainer Setup](https://github.com/Manixpcshot/vice-city-trainer/releases/latest). Choose a chapter to visit its publisher's download page. Close VODKA, select its installation folder in Setup, and choose a downloaded ZIP or the extracted folder containing `0` and `1`. Select a manual save, choose **Add to game**, then find the slot in **Load Game**. An occupied slot is protected. If VODKA uses a custom data directory, choose the title folder inside `7952987A/saves/<profile>/` via **Custom save profile**.

The Chapter 4 Company Cars link is a decoded source sample. The source documents conversion to an Xbox-format slot before import. The Chapter 5 link is a post-finale save.

### سیوهای داستان

در برنامهٔ نصب، **سیوهای داستان** را باز و چپتر را انتخاب کنید. ودکا را ببندید و پوشهٔ بازی را انتخاب کنید. بعد ZIP دانلودشده یا پوشهٔ استخراج‌شدهٔ حاوی فایل‌های `0` و `1` را بدهید، سیو موردنظر را انتخاب کنید و **افزودن به بازی** را بزنید. سیو در بخش بارگذاری بازی ظاهر می‌شود. اگر شمارهٔ جایگاه از قبل پر باشد، افزودن متوقف می‌شود. برای مسیر سفارشی ودکا، در **پروفایل سیو سفارشی** پوشهٔ عنوان بازی را داخل `7952987A/saves/<profile>/` انتخاب کنید.

سیو Company Cars چپتر ۴ مثال رمزگشایی‌شده است و قبل از افزودن به تبدیل ایکس‌باکس نیاز دارد. سیو چپتر ۵ مربوط به بعد از پایان داستان است.
