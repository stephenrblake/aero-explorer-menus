# Aero Explorer Menus

A Windhawk mod for Windows 11 x64 that gives the modern desktop and File Explorer right-click menus a blurred background. The command strip, menu list and submenus such as **View** share a tint, even when focus moves between them.

The **…** menu on the Explorer toolbar keeps its native Windows appearance. When upgrading from version 0.1.5 or 0.1.6, remove any custom control styles that target `Grid#SecondaryItemsControlShadowWrapper`.

## Shared menu glass

The file commands and the menu list use a single DWM blur surface behind both Windows popups. The mod checks their alignment and shadow margins before switching from the separate WinUI backdrops. Submenus keep their own glass. If the popups do not match, the original backdrops stay in use.

To return to separate blur regions, turn on **Use separate context menu backdrops**. Close open menus before changing settings. The shared surface uses a Gaussian blur with no added noise texture. A single DWMBlurGlass tint covers both sections. One rounded outline follows the outer edge, with a thin separator at the join.

## Install

1. Install [Windhawk](https://windhawk.net/). Enable **Transparency effects** in Windows Settings under **Personalization → Colors**.
2. If you use **Windows 11 File Explorer Styler**, save your settings and disable it before enabling this fork. Both use the same Explorer XAML diagnostics connection.
3. In Windhawk, choose **Create a new mod**, replace the template with the complete [source file](aero-explorer-menus.wh.cpp), then compile and enable it.
4. Right-click the desktop and open **View** to check both menu levels.

## Use Explorer Glass

For menus alone, keep **Theme** set to **None**. To give folder windows the same glass treatment, select **Explorer Glass**, set **Translucent background effect** to **Default for the selected theme**, and choose **Entire window**.

This preset uses standard Mica, clears the backgrounds behind the active tab, toolbar, address field, search box, Home, Gallery and scrollbars, and draws a translucent divider beside the navigation pane. It leaves file selection and text rendering to Explorer and the underlying styler.

The preset corresponds to [ExplorerBlurMica](https://github.com/Maplespe/ExplorerBlurMica)'s Mica mode with `clearAddress`, `clearBarBg`, `clearWinUIBg` and `showLine` enabled. It uses the styler's own rendering code. No ExplorerBlurMica DLL is required. If switching from ExplorerBlurMica, unregister it and restart Explorer once to unload it. Running both can interfere with menu and toolbar styling.

## Match DWMBlurGlass

In the mod settings, set **DWMBlurGlass config.ini** to the full path of your DWMBlurGlass `data\config.ini`. Apply the setting once. After changing colors in DWMBlurGlass, close and reopen the menu.

The mod follows the Windows app theme and reads `activeBlendColor` in light mode and `activeBlendColorDark` in dark mode from the local file. With `useAccentColor=true`, it uses the Windows accent and keeps the configured opacity. Separate acrylic backdrops also read `luminosityOpacity` when present. The mod never writes to the file. The File Explorer window itself uses the original File Explorer Styler background effect selected in settings.

If you prefer DWMBlurGlass to supply the window glass directly, choose **None** for the translucent background effect and **Entire window** for the region. This overrides the preset's Mica backdrop. In light mode, the mod draws the context menu tint over the blur and uses a translucent white highlight for column headings. Windows desktop acrylic adds its own luminosity and texture, so the same tint can look different over different backgrounds.

A blank path, missing file or invalid color uses the built-in tint of white at 23% opacity or black at 27%. DWMBlurGlass and [Windows Aero Glass](https://github.com/stephenrblake/windows-aero-glass) are optional.

## Scope and troubleshooting

- The mod runs in `explorer.exe`. Other Explorer flyouts using the same controls may also change. Classic **Show more options** menus, Start, Notifications and Quick Settings use different styling.
- File Explorer Styler themes and custom rules remain available. The default menu rules leave folder views and toolbars alone.
- Other Explorer customization tools can compete for the XAML connection. If Home, Gallery or the toolbar turns opaque over an existing glass background, try **Background=Transparent** on each of these targets in **Control styles**.

```text
Grid#HomeViewRootGrid
FileExplorerExtensions.GalleryViewControl#GalleryViewControl > Grid
Microsoft.UI.Xaml.Controls.Grid#GalleryRootGrid
FileExplorerExtensions.CommandBarControl_Wave1 > Grid, Grid#CommandBarControlRootGrid
CommandBar#FileExplorerCommandBar
Grid#NavigationBarControlGrid
```

Close open menus before updating. To revert, disable this mod and re-enable your previous styler if you used one.

## Credits and license

Based on [Windows 11 File Explorer Styler 1.7.2 by m417z](https://github.com/ramensoftware/windhawk-mods/blob/main/mods/windows-11-file-explorer-styler.wh.cpp). This fork adds native desktop acrylic controllers, transparent menu backgrounds and DWMBlurGlass tint support. Distributed under the [GNU GPL v3](LICENSE).
