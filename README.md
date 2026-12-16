# Aero Explorer Menus

A Windhawk mod for Windows 11 x64 that gives the modern desktop and File Explorer right-click menus a blurred background. The command strip, menu list and submenus such as **View** share a tint, even when focus moves between them.

The **…** menu on the Explorer toolbar keeps its native Windows appearance. When upgrading from version 0.1.5 or 0.1.6, remove any custom control styles that target `Grid#SecondaryItemsControlShadowWrapper`.

## Screenshots

| Desktop | File Explorer |
| :---: | :---: |
| ![Desktop context menu over green bamboo wallpaper](screenshots/desktop.png) | ![Folder context menu with Cut, Copy, Rename and Delete above the menu items](screenshots/explorer.png) |

These screenshots show an earlier build in light mode. The tint follows your DWMBlurGlass settings.

## Shared menu glass

The file commands and the menu list use a single DWM blur surface behind both Windows popups. The mod checks their alignment and shadow margins before switching from the separate WinUI backdrops. Submenus keep their own glass. If the popups do not match, the original backdrops stay in use.

To return to separate blur regions, turn on **Use separate context menu backdrops**. Close open menus before changing settings. The shared surface uses a Gaussian blur with no added noise texture. A single DWMBlurGlass tint covers both sections. One rounded outline follows the outer edge, with a thin separator between visible sections. When Windows reserves an empty command row, the glass stops at the menu list. Submenus start with the configured tint.

## Install

1. Install [Windhawk](https://windhawk.net/) on Windows 11 x64 and enable Windows transparency effects.
2. Create a new mod from [aero-explorer-menus.wh.cpp](aero-explorer-menus.wh.cpp), compile it and enable it. Close any open context menus before updating.
3. Right-click a file, then right-click the desktop and open **View**. The first menu may appear before Windhawk finishes fetching WinUI symbols. Reopen it after the download.

Version 0.4 separates the menu code from Explorer window styling. The mod looks for WinUI flyout presenters in Explorer and leaves the XAML Diagnostics connection free for [Windows 11 File Explorer Styler](https://windhawk.net/mods/windows-11-file-explorer-styler). It relies on Windows App Runtime symbols, which can change between Windows builds. If required hooks are unavailable, Windows keeps its native menus.

## Optional Explorer Glass preset

The [Explorer Glass preset](explorer-glass.json) belongs to Windows 11 File Explorer Styler. It selects Mica for the whole window and clears the tab, address bar, search box, command bar, Home, Gallery and details backgrounds. The stock styler controls native separators and column highlighting. Aero Explorer Menus does not change those elements.

To use the preset, install Windows 11 File Explorer Styler and save a copy of its settings. Import the preset into **that mod**. Importing a full preset replaces existing rules. To preserve a customized setup, merge the five control styles manually and leave out any previous menu rules that would paint a second background. The preset does not require ExplorerBlurMica.

## Match DWMBlurGlass

Set **DWMBlurGlass config.ini** to the full path of the DWMBlurGlass configuration file. Reopen the menu after changing the colors. The mod reads the active light or dark blend color, the accent option and the configured opacity. Separate acrylic backdrops also read the luminosity setting. The mod does not write to this file.

## Credits and license

Derived from [Windows 11 File Explorer Styler](https://github.com/ramensoftware/windhawk-mods/blob/main/mods/windows-11-file-explorer-styler.wh.cpp) by m417z. The Gaussian effect code credits TranslucentTB. [Explorer Command Bar](https://github.com/ramensoftware/windhawk-mods/blob/main/mods/explorer-command-bar.wh.cpp) documents the compatibility approach of leaving XAML Diagnostics to other mods. Distributed under the [GNU GPL v3](LICENSE).
