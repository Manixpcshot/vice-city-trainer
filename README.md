# Vice City Trainer

[فارسی](README.fa.md) · [Releases](https://github.com/Manixpcshot/vice-city-trainer/releases)

A Windows x64 trainer for GTA VI offline Story Mode through VIctory, VODKA, LARP, and LARP More Better. Built for the Xbox Series game build 1.0.2.1.

## Install or uninstall

1. Download `ViceCityTrainer-Setup-<version>.exe` from Releases.
2. Close the game and choose the runner folder. Select the folder containing `vodka.exe` for VODKA, or the folder with `bin/larp.exe` for LARP and LARP More Better.
3. Choose **Install mod**. **Offline** uses the trainer version embedded in the EXE. **Online** downloads the latest published payload from this repository and verifies its SHA-256 checksum.
4. Start the game and press **F7** in VIctory, **F8** in VODKA, or **F4** in either LARP build. Press **L** while the menu is open to switch between English and Persian.

For VIctory, select the folder containing `victory.exe` or `victory-launcher.exe`. Setup installs the trainer in `%LOCALAPPDATA%\victory\mods`. **Open VIctory launcher** appears if the selected folder contains `victory-launcher.exe`. [VIctory mod directory](https://github.com/ACDevkit/Kerosene/blob/main/release/INSTALL.txt)

LARP More Better uses its own mod loader. Setup adds ViceHook and the trainer to `mods`. For plain LARP, it also installs the shared loader in `bin` if it is missing. The **Launch game** button can open the LARP launcher when `larp-launcher.exe` is present. Otherwise, start LARP as usual. [Upstream loader layout](https://github.com/ACDevkit/Kerosene/blob/main/release/INSTALL-larp.txt)

Hold **R3** (click the right stick) by itself for about a second to open the trainer with a controller. Use the D-pad and **A / Cross** to navigate and confirm. Hold D-pad left or right to change tabs. In a submenu, holding left goes back. **B / Circle** closes the panel from any page. In the garage, hold **A / Cross** on a sport build, boat, or favorite to toggle it.

If your VODKA bindings use R3, set `open_button=l3` in `mods/ViceCityTrainerData/trainer_controller.ini` and restart the game. Set `open_button=off` to open only with the keyboard. PlayStation controllers work when the layer exposes them through ViceHook or a remapper presents them as an Xbox controller.

Choose **Uninstall mod**, select the runner folder and confirm to remove the trainer. The setup preserves saves, trainer settings, ViceHook and the XInput loader.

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

Install Visual Studio Build Tools with **Desktop development with C++**, the stable Rust MSVC toolchain and PowerShell 7. From the repository root run `pwsh -File scripts/Build-Release.ps1`. The Rust F8 renderer links into `VodkaTrainer.asi` and draws through the ViceHook adapter. Build output lands in `dist`. The build checks the pinned ViceHook distribution's SHA-256 and verifies the Microsoft signature on the WebView2 runtime.

To release an update, bump `VERSION`, commit and push the source, then push a matching tag. GitHub Actions builds and checks both installer EXEs, then publishes them with the payload ZIP and its checksum.

## Credits

The trainer reuses MIT-licensed code from [Kerosene](https://github.com/ACDevkit/Kerosene). The bundled ViceHook Binaries are from its pinned larp distribution. See [licenses](licenses), including the KLVS and Z-ROX attribution. The setup backdrop is original AI-generated art with a neon Florida setting. The project is independent of Rockstar Games and includes no game files.


## Story Saves

In the game, open **F8 → Fix Game → Story Saves**. Choose a downloaded ZIP, select the manual save with Left or Right, then press Enter on **Add save to game**. You can queue several distinct slots. Once the trainer confirms a save is queued, close VODKA normally. The importer adds it to its original manual slot after the game process exits. Open **Load Game** the next time you launch VODKA, or check **Last save import** in the trainer. Occupied slots are protected.

The ZIP must contain the paired Xbox-format Save Game Data and Save Game Header files, commonly named `0` and `1`. The chapter links open the original publishers. The chapter 4 Company Cars source requires Xbox conversion. The chapter 5 source is a post-finale save.

### سیوهای داستان

داخل بازی مسیر **F8 ← ترمیم بازی ← سیوهای داستان** را باز کنید. ZIP را انتخاب کنید و با چپ و راست سیو دستی را پیدا کنید. روی **افزودن سیو به بازی**، Enter بزنید. بعد از نمایش پیام صف، از ودکا عادی خارج شوید. سیو پس از بسته‌شدن بازی به شمارهٔ جایگاه اصلی خودش اضافه می‌شود. در اجرای بعدی از منوی بارگذاری بازی استفاده کنید یا نتیجه را در **آخرین نتیجهٔ افزودن سیو** ببینید. جایگاه پر محافظت می‌شود.

آرشیو باید جفت فایل سیو ایکس‌باکس را داشته باشد که معمولاً `0` و `1` نام دارند. لینک چپتر ۴ مثال Company Cars است و به تبدیل ایکس‌باکس نیاز دارد. سیو چپتر ۵ مربوط به بعد از پایان داستان است.
