# Translucent Windows 11 Context Menus

**Version 1.0** · Windows 11 x64 · [Windhawk](https://windhawk.net/)

This Windhawk mod adds glass to desktop and File Explorer right-click menus in Windows 11. The file commands and the list beneath them share one blurred background. Submenus such as **View** get their own glass with the same tint.

## Screenshots

| Desktop right-click menu | File Explorer folder menu |
| :---: | :---: |
| [![Desktop menu with View, Sort by and Refresh over bamboo wallpaper](screenshots/desktop.png)](screenshots/desktop.png) | [![Folder context menu with Cut, Copy, Rename and Delete above the folder actions](screenshots/explorer.png)](screenshots/explorer.png) |
| [View desktop screenshot](screenshots/desktop.png) | [View File Explorer screenshot](screenshots/explorer.png) |

These light-mode screenshots show an earlier build. **Show menu border** is off by default in 1.0. Enable it to bring back the thin outline.

## Version 1.0

This version handles Explorer windows that previously opened transparent menus without blur. The mod listens for WinUI loads, including indirect dependencies. It tracks size changes on the menu itself and periodically checks for movement while the menu is open. It restores the original menu material on the owning UI thread when disabled.

The mod hides the native border without changing its thickness. This keeps the command strip and list aligned and prevents the blur from blinking in folders such as Pictures. On first open, New, Sort, View and Filter wait briefly for Explorer to position the menu under its button.

## Install

Windhawk lists the mod as **Aero Explorer Menus**. If you already have it installed, the repository rename requires no changes.

1. Install Windhawk and turn on **Settings → Personalization → Colors → Transparency effects**.
2. Open [aero-explorer-menus.wh.cpp](aero-explorer-menus.wh.cpp) and copy the entire file.
3. In Windhawk, select **Create a new mod**, replace the sample code, compile and enable the mod.
4. Right-click a folder in File Explorer. Then right-click an empty area of the desktop and hover over **View**.

Windhawk may need to download WinUI symbols the first time it runs. If the first menu looks ordinary, wait for the download and open it again.

## Settings

| Setting | Effect |
| --- | --- |
| **Show menu border** | Draws a one-pixel outline around the main menu and each submenu. The separator under the command strip stays visible either way. |
| **DWMBlurGlass config.ini** | Enter the full path to the [DWMBlurGlass](https://github.com/Maplespe/DWMBlurGlass) `data\config.ini` file to use its active light and dark blend colors, opacity and accent preference. Leave it blank for built-in tints. Reopen the menu after a color change. |
| **Follow DWMBlurGlass blur radius** | On by default. Turn it off to adjust menu blur independently while keeping tint sync. |
| **Menu blur radius** | Sets the manual and fallback Gaussian blur amount, from 0 to 50. The default is 12. Zero leaves Windows’ underlying backdrop blur in place. |

**How automatic blur works.** In CustomBlur mode, Windows already contributes about 30 units of blur to the host backdrop. The mod adds `sqrt(max(0, customBlurAmount² − 30²))`. At 36 this adds about 19.9. The global slider scales both stages. Below 30, the mod adds no blur and cannot sharpen the existing backdrop. This approximation was measured on Windows 11 with DWMBlurGlass 2.3.2 Beta 3.

AccentBlur uses `blurAmount` when the global override (`customAmount`) is enabled. Other modes and missing or invalid values use **Menu blur radius**. Reopen the menu to pick up changes. DWMBlurGlass controls the Explorer window separately.

The mod reads the DWMBlurGlass configuration without changing it. A separate composition window draws Gaussian blur and one tint layer behind the menu. It adds no noise texture. The desktop menu excludes an empty command strip, and submenus wait for Windows to finish placing them near a screen edge.

## Optional File Explorer Glass preset

[Windows 11 File Explorer Styler](https://windhawk.net/mods/windows-11-file-explorer-styler) can style the command strip and list independently. Aero Explorer Menus places one blur surface behind both popup windows so the background continues across their join. A theme can style both desktop and Explorer menus, but its WindhawkBlur brush samples each composition target independently. Sharing a desktop sample requires a separate window, WinUI hooks, geometry tracking and per-thread cleanup. File Explorer Styler could add this as a native feature. Keeping it separate lets users update or disable the WinUI hooks independently if a Windows update changes popup behavior. The shared menu surface works without a Styler theme and leaves XAML Diagnostics available to the Styler. Explorer Translucent Menus covers classic Win32 menus. This mod targets modern WinUI menus.

The supplied Styler preset styles the Explorer window and clears the toolbar **…** popup using the [WindowGlass selector](https://github.com/ramensoftware/windows-11-file-explorer-styling-guide/blob/main/Themes/WindowGlass/README.md) by Nathaniel4JC. Aero Explorer Menus supplies the blur behind that popup and excludes the extra row WinUI reserves for animation. The mod checks the popup background each time it opens. With a transparent background, clicking **…** again with either mouse button dismisses the open menu. With a stock or tinted background, Explorer keeps its own rendering, animation and input behavior. Remove the `SecondaryItemsControlShadowWrapper` rule if you disable the mod or if **…** opens without blur. Other themes that paint or reposition the menu controls can cover or shift the glass.

1. Save your existing File Explorer Styler settings.
2. Import [explorer-glass.json](explorer-glass.json) into **Windows 11 File Explorer Styler**. A full import replaces existing rules. To keep other customizations, merge the six control styles manually.
3. Leave the Styler’s background effect set to **None** when DWMBlurGlass supplies the window blur. Reopen Explorer.

The preset clears backgrounds behind the selected tab, address and search fields, command bar, Home, Gallery and details pane. It works without ExplorerBlurMica. Remove older rules that paint another menu background, including any rule for `Grid#SecondaryItemsControlShadowWrapper` from versions 0.1.5 or 0.1.6.

For Start, Search, Settings, notifications and taskbar jump lists, see [Windows Aero Glass](https://github.com/stephenrblake/windows-aero-glass).

## Compatibility

The mod depends on WinUI symbols in the Windows App Runtime. If the required symbols are unavailable, Windows keeps its native menus. A Windows update can also change popup dimensions. If the glass no longer fits, disable the mod, remove the optional overflow rule and include the Windows build, display scaling and affected menu in a [bug report](https://github.com/stephenrblake/translucent-win11-context-menus/issues).

## Credits and license

Derived from [Windows 11 File Explorer Styler](https://github.com/ramensoftware/windhawk-mods/blob/main/mods/windows-11-file-explorer-styler.wh.cpp) by [m417z](https://github.com/m417z). The Gaussian blur code credits TranslucentTB. [Explorer Command Bar](https://github.com/ramensoftware/windhawk-mods/blob/main/mods/explorer-command-bar.wh.cpp) documents how to leave XAML diagnostics available to other mods. Distributed under the [GNU GPL v3](LICENSE).
