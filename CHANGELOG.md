# Changelog

## Unreleased

- Add a standalone Arch recipe for `qadwaitadecorations-qt6` with only Qt 6 dependencies.
- Reload GTK 4 color overrides from `gtk.css` and its local imports while Qt applications are running. Missing or unsupported values use the libadwaita defaults.
- Use `QT_WAYLAND_DECORATION=qadwaitadecorations` to select this plugin on Qt versions that ship a built-in Adwaita decoration.
- Fix builds with Qt 6.10 and later.
- Fix recoloring of symbolic SVG icons that use `currentColor`.
- Make window borders more visible and avoid bright shadows in light mode.

## 0.1.7 (2025-10-03)

- Update the palette to match libadwaita 1.8.
- Fix title-bar button layout parsing and font selection.
- Paint the window border as a single path to avoid overdrawing.

## 0.1.6 (2024-11-28)

- Fix border painting artifacts and align antialiased borders to the pixel grid.

## 0.1.5 (2024-03-20)

- Update the palette and reduce button spacing to match GTK 4.
- Add a pressed state for window buttons and fix title-bar double-click detection.
- Honor bold title-bar font preferences reported by the desktop portal.

## 0.1.4 (2024-01-26)

- Fall back to the Adwaita icon theme when the current theme lacks window control icons.
- Fix button order and left-side spacing.
- Use resize cursors on window edges and render window titles as plain text.

## 0.1.3 (2023-10-16)

- Fix title-bar height on Qt 5 builds without the Qt 6 decoration backports.
- Add a diagnostic logging category.

## 0.1.2 (2023-09-27)

- Support building against Qt 5 without the Qt 6 decoration backports.
- Fix button placement on Qt 5 with the Qt 6 backports.
- Increase the corner radius, soften shadows, and improve symbolic SVG recoloring.

## 0.1.1 (2023-09-11)

- Use symbolic SVG window control icons from the system icon theme.

## 0.1.0 (2023-08-16)

- First release of the Qt Wayland decoration plugin with light and dark libadwaita colors, shadows, and window controls.

See the [upstream release history](https://github.com/FedoraQt/QAdwaitaDecorations/releases) for the tagged releases.
