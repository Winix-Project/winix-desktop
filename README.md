# Winix Desktop

**Windows-inspired desktop menus, familiar shortcuts and a polished KDE Plasma experience.**

Winix Desktop provides native desktop menus with a bundled Winix appearance, desktop icons and document templates for KDE Plasma 6.

Compatible native Plasma integration components are included and selected automatically.

**Version: 0.1.0 Beta.**

Bring a familiar right-click layout to your desktop, create documents directly from the New menu, and arrange your icons with clear View controls. Winix Desktop works with Plasma's Folder View and keeps file operations, permissions, conflict dialogs and Undo in KDE's hands.

**[Download & install](#download-and-install)** · [Releases](https://github.com/Winix-Project/winix-desktop/releases)

## What you can do

- **Use familiar desktop menus:** reach View, Sort by, Refresh, Paste, Undo, New and desktop settings from an organized right-click menu.
- **Choose your icon layout:** change icon size, horizontal or vertical arrangement, and left or right alignment.
- **Show or hide desktop icons:** keep desktop files in place while controlling their visibility.
- **Create documents directly:** start a folder, text file, Word document, PowerPoint presentation or Excel worksheet.
- **Name new items in place:** type directly on the desktop after creation and use familiar names for same-folder copies.
- **Keep useful shortcuts nearby:** start with This PC, Home folder, Recycle Bin and Settings.
- **Use native file commands:** work with files, folders, links, selections and Trash through their appropriate menus.
- **Restore your previous menu:** enable or disable Winix Desktop through its settings window.

See the [feature guide](features.md) for details.

## A familiar desktop with a Winix appearance

Winix Desktop combines clean menus, bundled shortcut artwork and yellow plain-folder icons with a coordinated desktop item experience. In Dark appearance, translucent item highlights and a blue selection rectangle blend with your wallpaper; rename fields have a clear square frame.

Normal icon colors, folder previews and specialized artwork stay available. Appearance changes apply to Winix Desktop's menus and supported Folder View elements. Your wallpaper, panels, widgets and Plasma-wide palette remain under your control.

### The desktop at a glance

![Winix Desktop with This PC, Home folder, Recycle Bin, Settings and desktop folders](docs/images/screenshots/winix-desktop-overview.jpg)

The screenshots show an example personal desktop. The wallpaper and other desktop customization shown are not installed by Winix Desktop.

## Desktop menus

Right-click the background to reach **View**, **Sort by** and **Refresh**, followed by clipboard commands, **New**, display settings, personalisation and edit mode. Related commands are grouped with thin separators.

File and folder menus follow their own context: open files with an application, navigate folders, rename, copy, move, compress or inspect properties when the corresponding native action is available. Multiple selections, links, Trash and the supplied desktop shortcuts have their own command policies. KDE service actions remain available where applicable.

The same appearance extends to supported background, item, drop and inline-name editing menus. Panel and widget menus retain their desktop appearance.

## View, arrangement and icon visibility

Choose from **seven icon sizes**, then arrange items **Left to Right** or **Top to Bottom** and align them **Left** or **Right**. Arrangement and alignment are independent: changing the flow keeps the selected edge, and changing the edge keeps the flow.

Toggle **Show previews**, **Locked** and **Show Desktop Icons** from the same flat menu. Hiding desktop icons leaves files and widgets intact, and the background right-click menu stays reachable.

### Choose how your desktop is arranged

![Winix Desktop View menu with icon sizes, arrangement, alignment and visibility controls](docs/images/screenshots/winix-desktop-view-menu.jpg)

[View the View menu at full resolution](docs/images/screenshots/winix-desktop-view-menu.jpg)

The initial icon size is **Small**, applied once when the integration first attaches to a desktop. Later size, position and visibility choices persist.

## Create files from the desktop

The **New** menu puts everyday formats together:

- Folder and Text Document.
- Word Document **.docx**.
- PowerPoint Presentation **.pptx**.
- Excel Worksheet **.xlsx**.
- Other supported native templates and link/application commands.

### Folders and Office documents in one menu

![Winix Desktop New menu with folders, text, Word, PowerPoint, Excel and link commands](docs/images/screenshots/winix-desktop-new-menu.jpg)

[View the New menu at full resolution](docs/images/screenshots/winix-desktop-new-menu.jpg)

A new folder or document receives an available default name and immediately opens its in-place name editor. **Enter** accepts the name; **Escape** keeps the newly created item with its default name. Link and application commands retain dialogs when a target or other information is required.

The three blank Office templates are bundled. Creating them does not require an Office editor; opening or editing the resulting document uses an installed compatible application.

## Naming, selection and everyday actions

Copy and paste an item into the same folder to get ** - Copy**, ** - Copy (2)** and subsequent available names. Cut operations and conflicts in another folder keep their native handling.

Rename one item directly, or use KDE's batch rename dialog for several selected items. File creation and renaming remain native KIO operations with Undo. **Alt + double-click** opens the clicked item's Properties dialog.

Full-item highlights and the selection rectangle keep the desktop easy to read. Folder hover arrows, preview popups and item hover tooltips are suppressed while normal selection, opening and context menus remain available.

## Desktop shortcuts

The first setup adds four shortcuts in a left-hand column: **This PC**, **Home folder**, **Recycle Bin** and **Settings**. Later user positioning, renaming and removal are respected.

Recycle Bin switches between its bundled empty and full icons as Trash changes. Home and Trash use KDE handlers; Settings opens KDE System Settings.

This PC opens the drive overview in an installed Winix Explorer. When Explorer is unavailable, it opens the filesystem root in the default file manager. Winix Desktop builds and runs independently of other Winix applications.

The supplied shortcuts offer **Hide** in place of deletion commands. Hide removes the selected shortcut file, leaving its target intact; removed shortcuts are not recreated at every login. Disabling Winix Desktop leaves existing desktop files and shortcuts on disk.

## Download and install

**[Download 0.1.0 Beta](https://github.com/Winix-Project/winix-desktop/releases/tag/v0.1.0-beta)** · [Browse all releases](https://github.com/Winix-Project/winix-desktop/releases)

Choose the package for your distribution below. The same files are listed under **Assets** on the release page.

| Target | Package | Architecture |
| --- | --- | --- |
| Debian 13 and compatible Ubuntu KDE 25.04 or newer systems | [**DEB**](https://github.com/Winix-Project/winix-desktop/releases/download/v0.1.0-beta/winix-desktop_0.1.0.beta_amd64.deb) | amd64 |
| Compatible Fedora KDE 41 or newer systems | [**RPM**](https://github.com/Winix-Project/winix-desktop/releases/download/v0.1.0-beta/winix-desktop-0.1.0-0.1.beta.x86_64.rpm) | x86_64 |

One package per family includes the matching native Plasma adapters and selects them automatically. No compilation takes place on the user's machine. New native-library families are supplied through normal Winix Desktop updates.

See [compatibility](docs/compatibility.md) and the [current Beta validation](docs/release-validation-20261128.md) for exact tested states and limits. This is a Plasma integration; other desktop environments are outside its scope.

### Debian and Ubuntu — DEB

These terminal commands require `curl` and save the installer in your current directory. APT resolves the package's system dependencies.

```sh
curl -fLO https://github.com/Winix-Project/winix-desktop/releases/download/v0.1.0-beta/winix-desktop_0.1.0.beta_amd64.deb
sudo apt install ./winix-desktop_0.1.0.beta_amd64.deb
```

### Fedora — RPM

Download the RPM and install it with DNF so its system dependencies are resolved:

```sh
curl -fLO https://github.com/Winix-Project/winix-desktop/releases/download/v0.1.0-beta/winix-desktop-0.1.0-0.1.beta.x86_64.rpm
sudo dnf install ./winix-desktop-0.1.0-0.1.beta.x86_64.rpm
```

If you downloaded through your browser, open a terminal in the folder containing the package and run the matching install command above.

### Enable or restore

Open **Winix Desktop** from the applications menu, or run:

```sh
winix-desktop
```

Use **Enable Winix Desktop** to apply the integration or restore the previous background menu. A new installation initializes at the first KDE login; later disabled choices survive login and reinstallation.

**Applying an enable or disable change restarts Plasma's shell.** Wallpapers, panels, widgets and the existing file operations are not replaced. The command-line equivalents are:

```sh
winix-desktop --enable
winix-desktop --status
winix-desktop --disable
```

Disable the integration before uninstalling the package. See [installation and restoration](docs/build-and-install.md) for package commands, user-local installations and recovery steps.

## Build and contribute

Install the documented development dependencies, then build from the repository root:

```sh
cmake -S . -B work/build-release -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build work/build-release --parallel 2
```

Read [building and installation](docs/build-and-install.md), [testing](docs/testing.md) and [CONTRIBUTING](CONTRIBUTING.md). Public source checks use Python's standard library:

```sh
python3 -B tools/check-public-source.py
python3 -B -m unittest discover -s tests -p 'test_publication.py' -v
```

[Architecture](docs/architecture.md) · [Full experience reference](docs/desktop-experience.md) · [Changelog](CHANGELOG.md) · [Development log](docs/development-log.md) · [Repository contents](docs/repository-content.md)

## Credits and license

**Founder and developer: JokanderX · Contact: [abrt2551@gmail.com](mailto:abrt2551@gmail.com)**

The combined plugin is distributed under **GPL-3.0-only**. Core and adapted components retain their original GPL/LGPL notices, and bundled artwork retains its GPL-3.0 terms. See the [license map](docs/licensing.md), [provenance](docs/provenance.md) and [LICENSE](LICENSE).

[Winix Project](https://github.com/Winix-Project) · [Source](https://github.com/Winix-Project/winix-desktop) · [Issues](https://github.com/Winix-Project/winix-desktop/issues)
