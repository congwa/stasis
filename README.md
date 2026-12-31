# Stasis

English | [简体中文](README.zh-Hans.md)

Stasis is a screenshot tool that lives in the macOS menu bar or the Windows system tray. It’s written in C++ with Qt 6. It runs on Apple silicon Macs with macOS 15.2 or later, and on 64-bit Windows 10 (version 2004 or later) and Windows 11. The interface is available in English and Simplified Chinese, see [Language](#language).

The current version (1.19.0) captures an area, the full screen, or a scrolling page, takes delayed captures, detects windows, picks colors, reads text and QR codes, and records the screen. You can add text and numbered steps to a screenshot, draw freehand, and draw arrows, lines, rectangles, ellipses, spotlights, and highlights. Copy the result to the clipboard, save it as PNG, WebP, JPG, or AVIF, or pin it to the screen. Finished screenshots stay in the screenshot history, where you can find them and copy them again, and the most recent ones can still be edited. Images copied from other apps can be pinned too. You can also put several images together in a collage, and merge overlapping screenshots into one long image.

![A screenshot with numbers, a highlight, an arrow, a rectangle, and text drawn on it. The toolbar and the arrow options are below the selection](resources/screenshots/en/annotate.webp)

## At a glance

| Detect windows and elements, pick colors | Smart redact |
|:---:|:---:|
| ![A blue frame around a chart on a web page. The magnifier next to the mouse shows coordinates and a color](resources/screenshots/en/pick-window.webp) | ![The email, phone number, address, and other details in a customer profile are covered with blocks](resources/screenshots/en/smart-mosaic.webp) |
| **Spotlight** | **Scrolling capture** |
| ![A dimmed screenshot with only two areas left bright](resources/screenshots/en/spotlight.webp) | ![Scrolling a web page inside the selection. The preview on the right shows the long image so far](resources/screenshots/en/long-capture.webp) |

See [Appearance](#appearance) for the toolbar, tool options, and settings in light and dark. The rest of the interface is shown in [Screen recording](#screen-recording), [Pinned images](#pinned-images), and [Image collage](#image-collage).

## Install

Download the installer from [GitHub Releases](https://github.com/lainbo/stasis/releases/latest). After that, Stasis downloads and installs new versions by itself, see [Updates](#updates).

**macOS**: Download the `.dmg`, open it, drag Stasis to “Applications”, and open it from there. Stasis isn’t notarized by Apple, so macOS blocks it the first time. Go to “System Settings → Privacy & Security” and click “Open Anyway”.

**Windows**: Download the `-Setup.exe` and double-click it. It installs for the current user only and doesn’t need administrator rights. The installer is in Chinese or English, depending on your Windows display language. Stasis isn’t signed, so SmartScreen blocks the installer the first time. Click “More info”, then “Run anyway”. Quit Stasis before you upgrade with a newer installer or uninstall it. To uninstall, go to “Settings → Apps → Installed apps”. Your Stasis settings are kept.

## Usage

This section describes the macOS version. Keys and a few features are different on Windows, see [Differences on Windows](#differences-on-windows).

Press `Ctrl+Opt+A` (Control + Option + A), or click the Stasis icon in the menu bar and choose “Take screenshot”. The screen freezes, and you can do the things below. The shortcuts listed here are the defaults, and most of them can be changed, see [Shortcuts](#shortcuts).

| Action | How |
|---|---|
| Select an area | Hold the left mouse button and drag. You can drag from one screen to another. A screenshot that spans several screens is put together the way the screens are arranged, and places without a screen are black. If the screens have different scale factors, the largest one is used and the other screens are scaled up to match. The toolbar appears on the screen the mouse is on |
| Pick a window or an element | Before you select an area, a blue frame shows what is under the mouse: a window, or a button, text, or image inside it. Click to select it, or double-click to copy it right away. The position of its top-left corner and its size are shown next to the frame, in pixels. Where there is no window, the frame covers the whole screen. Scroll up with the wheel or trackpad to go out one level, and down to go in one level. Press `Tab` (you can change this) to detect whole windows only. Detecting elements needs an extra permission, see [Detect elements in windows](#detect-elements-in-windows) |
| Restore the last selection | Press Space (you can change this) to select exactly the same place and size as last time. This is handy for taking several screenshots of the same window. It also works when you already have a selection. Your annotations stay on the content they were drawn on, and those outside the new selection are hidden until you make it larger. It doesn’t work with a scrolling capture. Only screenshots you copied, saved, or pinned count. If that display is disconnected, or its position or resolution has changed, an earlier screenshot is used. The selection is forgotten when you quit or restart Stasis |
| Check pixels, pick a color | While you select, a magnifier at the lower right of the mouse shows the pixels around it, with the coordinates (in pixels) and the color under the mouse. It moves to the other side when there is no room. Press `C` to copy the color, which also closes the screenshot. Press `Shift` to switch between `#530a5b` and `rgb(83, 10, 91)`. Press `P` to count coordinates from the top-left corner of the main screen or of the screen the mouse is on. With one screen they are the same. Both choices are remembered. The magnifier disappears once an area is selected, and comes back while you drag an edge or corner of the selection |
| Move the mouse with the keyboard | Press `W`, `A`, `S`, `D`, or the arrow keys to move the mouse by 1 pixel (2 physical pixels on a Retina screen, the smallest step the mouse can make). Hold a key to keep moving, or hold two to move diagonally. This also works while you hold the left mouse button, so you can place things precisely when you select an area, draw, or drag the handles of an annotation, the ends of a scrolling capture, the edges of a recording area, or a pinned image. When the mouse button isn’t held, keys go to the text or number field you are typing in, and the arrow keys adjust the slider you just used |
| Adjust the selection | Drag an edge or corner, even while an annotation tool is open. With no tool open, drag inside the selection to move it. Both work across screens |
| Type the width and height | Click the width or height shown at the top left of the selection and type a number. Press Return or `Tab`, or click elsewhere to apply it, or press `Esc` to cancel. The unit is pixels, and the image has exactly as many as you type, odd numbers included. The top-left corner stays where it is, and the selection moves back only when it doesn’t fit on the right or at the bottom. A number that is too large turns red, with the largest one allowed next to it, and the selection doesn’t change. You can’t type while you drag the selection, or after you stop a scrolling capture |
| Keep a fixed aspect ratio | Click “Free” to the right of the width and height, and choose `1:1`, `4:3`, `3:2`, `16:9`, `3:4`, or `9:16`. The width stays the same and the height follows at once. The selection shrinks if it doesn’t fit. The ratio is kept when you drag an edge or corner or select a new area, and when you type the width or height, the other is worked out for you. It applies only to this screenshot |
| Copy to the clipboard | Click the copy button on the toolbar, press `Cmd+C` or Return, or double-click the selection |
| Save as an image | Click the save button on the toolbar, or press `Cmd+S`, and choose a folder and a format in the dialog, see [File formats](#file-formats). Clicking “Cancel” takes you back to the selection with your annotations still there. You can also skip the dialog and save straight to a folder, see [Save directly](#save-directly) |
| Copy recognized text | Click the button with a T inside four corners, or press `O`. The screenshot closes right away, and the text is copied to the clipboard. A dozen lines take about 0.3 seconds, forty long lines about 1.5 seconds, and a full screen of small text several seconds. Scrolling captures work too. It reads Chinese, English, Japanese, and 46 other languages that use the Latin alphabet, and runs on your computer. Redacted text isn’t read. If no text is found, Stasis tells you and leaves the clipboard as it was |
| Show the mouse pointer | Press `` ` `` (left of the `1` key) to show the mouse pointer in the screenshot, with the position and shape it had when you took it. Press again to hide it. This works before and after you select an area. Annotations are drawn above the pointer, and Redact covers it too. It is always hidden at first, and isn’t available for scrolling captures and recordings |
| Read a QR code | When there is a QR code in the selection, a blue dot appears in the middle of it. Move the mouse onto the dot to see the content, and click “Copy” to copy it. If it is a link that starts with `http://` or `https://`, you can also click “Open link” to open it in your default browser. The screenshot then closes. The dot is hidden while an annotation tool is open. It also works in a scrolling capture once you stop scrolling. Codes are read on your computer |
| Draw an arrow or a line | Click the first button on the toolbar to open the tool. Click the small arrow on its right to switch between “Arrow” and “Line”. Click the button again to close the tool. Anything drawn outside the selection is hidden until you make the selection larger |
| Draw a rectangle or an ellipse | Click the shape button on the toolbar to open the tool. Click the small arrow on its right to switch between “Rectangle”, “Ellipse”, and “Spotlight”. Drag from one corner to the opposite one. Hold `Shift` to draw a square or a circle. The line is drawn inside the area you drag, so the outer edge is exactly that area. When the line is so thick that there is no gap left, the shape looks filled. Shapes less than 3 pixels wide or high are treated as an accidental click and removed |
| Point something out with a spotlight | Click the small arrow next to the shape button, choose “Spotlight”, and drag. When you draw the first one, the whole selection is dimmed except the area you drag. You can draw several, and they share the same dimming. Arrows, highlights, and other annotations are above the dimming and keep their colors. The dimming goes away when you delete the last spotlight |
| Add text | Click the text button on the toolbar, then click where you want to write, and the box grows as you type. Or drag out a box, and the text wraps at its edge and the box gets taller when it is full. Press Return for a new line. Press `Esc` or click an empty spot to finish. The box stays inside the selection while you place it and type. At the right edge it moves left first, and only wraps when it is about ten times as wide as the font size. At the bottom edge it moves up |
| Edit text | Click the text to select it, then click it again to edit, or just double-click it. Once selected, drag it to move it. Drag the left or right side or a corner to change where lines wrap, and the top or bottom to change the height of the box. While editing, you can also hold the edge of the box to move it. While editing, `Cmd+C` copies the characters you selected, or the screenshot if none are selected |
| Choose a font | Click the font box in the tool options to see your installed fonts, and type a few letters to filter them. For example, `helneu` finds Helvetica Neue. The closest match comes first. Move with `↑` and `↓`, and press Return or click to choose. Press `Esc` or click elsewhere to close the list and keep the current font. When your system language is Chinese, fonts that have a Chinese name are listed under it, with the English name on the right, and you can type either one |
| Adjust the text outline | Rest the mouse on the outline icon in the tool options to open a small menu with the outline’s width (1 to 10 pixels) and color. It closes when you move the mouse away. The menu opens below, or above when there is no room. If “Plain text” is selected, changing the width or color turns the outline on |
| Number the steps | Click the circled 1 on the toolbar. Each click on the screenshot places a number that is 1 higher than the last. Hold and drag to place it precisely. “Next” in the tool options is the number your next click places. You can set it from 0 to 999, and counting continues from there. Numbers already placed don’t change, and your next screenshot starts from 1 again. The menu next to it sets the style: `1.2.3`, `I.II.III`, `a.b.c`, `A.B.C`, or `一.二.三`. When you delete a number in the middle, the ones that follow it move down by 1. If you changed the next number along the way, each part is counted separately |
| Draw freehand | Click the pen button on the toolbar and drag. The line follows the mouse, and curves are smoothed. Hold `Shift` for a straight line in any direction, and release it to go on freehand. You can switch as often as you like within one stroke. While the pen is open, starting on an existing annotation also draws a new stroke |
| Highlight text | Click the highlighter button on the toolbar and drag from one end to the other. Light backgrounds are colored, and dark text stays clear |
| Smart redact | Click the redact button on the toolbar, then the checkered button with a star in the tool options. It covers phone numbers, emails, Chinese ID numbers, bank card numbers, Chinese license plates, addresses, IP addresses, access keys, passwords, and QR codes, using the current style. Click a line of text it missed to cover the whole line, then drag the handles at both ends to adjust its length, or drag out a rectangle yourself. The covered areas work like rectangles you drew: you can move, resize, and delete them, and one undo removes them all. Text is read on your computer. This also works in scrolling captures and pinned images. For passwords and ID numbers, use noise or barcode. To cover employee IDs, names, and so on, write your own rules, see [Smart redact rules](#smart-redact-rules) |
| Pixelate | Click the redact button on the toolbar, choose “Pixelate” in the tool options, and drag out a rectangle, or switch to the brush and paint. When you cover text, Stasis reads it on your computer after you release the mouse, usually in 0.1 to 0.2 seconds, or longer for large areas. The blocks then get random shades that keep only the colors of the background and the text, and have nothing to do with what was written. If you copy or save before that is done, Stasis waits for it. Where there is no text, blocks mix the original colors, so you can roughly tell what was there. Text that is very small or blurry may not be found, so use noise or barcode for passwords and ID numbers |
| Redact with a barcode | Click the redact button on the toolbar, choose “Barcode” in the tool options, and drag out a rectangle. The stripes are random and have nothing to do with what they cover, so the original can’t be recovered. The color between the stripes is worked out from the background around the rectangle, and blends into solid colors and gradients. On a patterned background you get a smooth color without the pattern. When it covers the whole selection, the color between the stripes is white. A barcode is always a rectangle with square corners, and can’t be painted with the brush |
| Draw horizontal, vertical, or 45° lines | Hold `Shift` while you draw an arrow, a line, or a highlight. This also works when you drag an end later |
| Change the style | When a tool is open, its options appear below the toolbar. Arrows can be even or tapered, lines straight or wavy, rectangles and ellipses outlined or filled, and text outlined or plain, with a box to choose the font. Numbers can be a filled circle, a double circle, an outlined circle, the number only, or a filled square. Drag the slider to change the line width or font size. Filled shapes have no line width. Spotlights can be rectangular or elliptical, and the “Dimming” slider sets how dark the rest is, from 0 (not dimmed) to 100 (black). Redact can be pixelate, noise, or barcode. Click a color to use it. The color wheel on the far right opens a panel where you can pick any color, or type a value such as `#d84a2e` or `216, 74, 46` and press Return. Custom colors you have used are listed under “Recent” at the bottom of the panel. Changes apply to the selected annotation and to what you draw next. To change only what you draw next, click an empty spot first to clear the selection |
| Round the corners of a rectangle | Type a radius in “Corners” in the tool options, or select the rectangle and drag the round handles with a dot inside its corners. All four corners change together. A radius of more than half the shorter side is drawn as half. When the shorter side is less than 40 pixels, there is no room for these handles, and you can only type the radius |
| See the current width and color | With the arrow, line, pen, or highlighter open, the mouse pointer turns into a crosshair wherever you can draw. The dot in the middle has the width and color of the line. The highlighter’s dot is see-through, so you can read the text below. While you draw, only four short lines are shown, and you see the width and color in the line itself. For rectangles, ellipses, and spotlights the pointer is a cross, and its center is where the shape starts. It is also a cross for numbers, and its center is the center of the number. In these cases, check the width and color in the tool options |
| Change the width by scrolling | With a tool open, turn the mouse wheel or swipe up and down with two fingers on the trackpad. Up makes it thicker, down thinner. The selected annotation changes, and what you draw next uses the same width. Filled shapes don’t change. For text and numbers this changes the size, and for spotlights the dimming |
| Fine-tune with the arrow keys | After you drag the slider or scroll, press `↑` or `→` to add 1, and `↓` or `←` to subtract 1. This works for widths and for the dimming of spotlights. After you click the screenshot or close the tool, the arrow keys move the mouse again |
| Edit an annotation | An annotation is selected when you finish drawing it. You can also click an existing one to select it. Its outline and handles are then shown. Drag the two ends of an arrow, line, or highlight to move them. Pen strokes have no handles, and their shape can’t be changed. Drag the handles on the corners and sides of a rectangle, ellipse, or spotlight to resize it, and hold `Shift` at a corner to make a square or a circle. Drag the line to move the whole annotation. You can drag a filled shape from anywhere inside it. Click the edge of a spotlight to select it, because the bright area is left free for other annotations. With the spotlight tool open, you can drag the bright area to move it. While the pen is open, close it or switch to another tool before you select anything. When a tool is open, it switches to the type and style of the annotation you select, and you can change it in the tool options |
| Rotate a rectangle, ellipse, or spotlight | Select it and move the mouse just outside a corner. When the pointer turns into a double arrow bent at a right angle, drag to rotate the shape around its center |
| Delete an annotation | Select it and press `delete` |
| Undo and redo | Click the undo or redo button on the toolbar, or press `Cmd+Z` or `Cmd+Shift+Z`. You can undo drawing, moving, resizing, rotating, changing the style, and deleting. Pen and brush strokes are removed one at a time. Dragging a slider once, or scrolling without a break, counts as one step. While you type, undo first applies to the text, then to earlier annotations. Once you draw something new after an undo, you can’t redo. Changes to the selection aren’t included. Selecting a new area starts over |
| Extend the selection | Click outside the selection to extend it to that point. Clicking to the left or right changes only the width, above or below only the height, and diagonally both. This works with annotations too. If an annotation tool is open, close it first |
| Select a new area | Hold the left mouse button outside the selection and drag. If an annotation tool is open, close it first. When there are annotations, delete them before you select a new area |
| Take a scrolling capture | Select an area, click the scrolling capture button on the toolbar or press `L`, and scroll the page inside the selection, up or down. Everything you scroll past is joined into one long image. The preview next to it updates as you scroll, with the size of the image in pixels below. It scrolls up and down by default. Click “Horizontal” to scroll left and right. Switching starts over from what is on screen now. If Stasis says you scrolled too fast, go back a little and continue |
| Fine-tune the ends of a long image | The wheel scrolls several lines at a time, so use the mouse for the rest. Drag the handles on the edges of the selection outward to add content from outside it, or inward to cut content off. When the selection is at the edge of the screen and there is no room to drag outward, scroll too far first, then drag inward |
| Annotate a long image | Click an annotation tool while you scroll, or click the scrolling capture button again, to stop and see the long image. Use the wheel or trackpad to move through it, or click or drag in the preview. Annotation works as in a normal screenshot, except that you change the width with the slider and the arrow keys only. Click the scrolling capture button again to keep scrolling. Your annotations stay on the content they were drawn on |
| Record the screen | Select an area and click the record button on the toolbar, or press `R`. See [Screen recording](#screen-recording) |
| Pin to screen | Click the pushpin button on the toolbar, press `F`, or click the middle mouse button. Annotations are pinned with the image, and scrolling captures can be pinned too. See [Pinned images](#pinned-images) |
| Edit a past screenshot | Press `<` to open the previous screenshot. Everything looks as it did then, including the screen, the selection, and all annotations, and all of it can still be edited. You can even drag the selection to places that weren’t in it. Press `<` again for an earlier one. Press `>` for the next one, until you are back at the current screen with your selection and annotations as you left them. `<` and `>` are the `,` and `.` keys, with or without `Shift`. They also work before you select an area, and you can change them. Only screenshots you copied, saved, or pinned are kept, the last 3 by default, see [Edit past screenshots](#edit-past-screenshots) |
| Find a finished screenshot | Press `Ctrl+Opt+H` in any app, without taking a screenshot first. A row of your past screenshots appears at the top of the screen. Click one to copy it again. See [Screenshot history](#screenshot-history) |
| Go back a step, or exit | Right-click to go back a step. If there is a selection, it is dropped and you can pick a window again. If there is none, the screenshot closes. A right-click never discards a selection with annotations or a scrolling capture you have already scrolled. During a scrolling capture, it stops scrolling and keeps the long image. Press `Esc` to exit right away |

Stasis remembers the color, width, style, and corners of each tool, the font, size, and outline of text, and the dimming of spotlights for your next screenshot. It also remembers the last 8 custom colors, shared by all tools and the text outline. Arrows, lines, the pen, rectangles, ellipses, and text start in `#d84a2e`, and the highlighter in `#ffff00`. The other colors are orange `#ff7d00`, green `#00b42a`, blue `#165eff`, white `#ffffff`, and black `#000000`. The highlighter has no white or black. Text uses the system font at size 20 by default, with a white outline of 2 pixels.

After you copy, save, or pin, the screenshot closes and you are back in the app you were using, so you can paste right away. The save dialog opens in the folder you last saved to (the desktop the first time), and files are named like `Screenshot 2026-12-21 09.30.15.png`.

The menu of the Stasis icon in the menu bar also has “Image collage…”, “Trim video…”, “Screenshot history…”, “Settings…”, “Restart Stasis”, and “Quit Stasis”. See [Image collage](#image-collage), [Screen recording](#screen-recording), and [Screenshot history](#screenshot-history).

### Delayed capture

Use this for things that disappear when you move the mouse, such as an open menu. Select an area, press `T`, choose 3, 5, 10, or 30 seconds in the row below, and click “Start”. It is 5 seconds the first time, and your last choice after that. Its button isn’t on the toolbar by default, but you can [add it](#customize-the-toolbar).

The screenshot disappears and the countdown starts. The area to capture has a blue frame, and a small square next to it shows the seconds left. You can use other apps as usual, and open the menu you want to capture. When the time is up, Stasis captures the area again and brings the screenshot back, so you can annotate, copy, or save it. Annotations drawn before the countdown aren’t kept.

Move the mouse onto the square and the number turns into a cross. Click it, or press `Esc`, to cancel. During the countdown `Esc` only cancels, and other apps don’t receive it.

### Capture full screen

Set a shortcut for “Capture full screen” in settings. It has none by default. When you press it, the whole screen the mouse is on is already selected. Press Return to copy it, or annotate it or adjust the selection first.

### Move the toolbar

If the toolbar is in your way, for example because the selection is almost as tall as the screen, drag it somewhere else on the same screen by the six dots on its left. You can also drag it by the space between the buttons. It stays there while you switch tools and adjust the selection, and goes back next to the selection when you select a new area or take another screenshot.

You can drag it the same way when you annotate [pinned images](#pinned-images), and it follows the image when you move it.

### Customize the toolbar

You decide which buttons are on the toolbar that appears after you select an area. Click the Stasis icon in the menu bar, choose “Settings…”, then “Toolbar” on the left. Changes apply to your next screenshot.

- **Remove**: Click a button under “On the toolbar”, or drag it out. “Copy” and “Exit screenshot” can be moved but not removed.
- **Add**: Click a button under “More buttons” to add it to the end, or drag it to where you want it.
- **Reorder**: Drag a button. A blue line shows where it will go.
- **Separator**: Add, move, and remove separators like buttons. You can add as many as you like.
- **Restore defaults**: Click “Restore defaults” in the top-right corner. It takes effect right away, without asking.

This only removes the button. Its shortcut keeps working. If the scrolling capture button isn’t on the toolbar, press `L` to start a scrolling capture, and the buttons to stop and to change direction appear while you scroll.

### Shortcuts

After you select an area, press a shortcut once to open a tool or do something, and press it again to close the tool. Restoring the last selection, showing the mouse pointer, and editing past screenshots work as soon as you start a screenshot, before you select an area. “Detect windows only” has to be used before you select an area. Rest the mouse on a toolbar button to see its current shortcut.

| Action | Default shortcut |
|---|---|
| Take screenshot (works in any app) | `Ctrl+Opt+A` |
| Capture full screen (works in any app) | Not set |
| Pin copied image (works in any app) | `Ctrl+Opt+V` |
| Screenshot history (works in any app) | `Ctrl+Opt+H` |
| Restore last selection | Space |
| Detect windows only | `Tab` |
| Show mouse pointer | `` ` `` |
| Edit previous screenshot | `<` |
| Edit next screenshot | `>` |
| Arrow, Line, Rectangle, Ellipse, Spotlight, Text, Number, Highlighter, Redact | `1` to `9`, in this order |
| Pen | `0` |
| Scrolling capture | `L` |
| Record screen | `R` |
| Delayed capture | `T` |
| Pin to screen | `F` |
| Copy recognized text | `O` |
| Save | `Cmd+S` |
| Copy | `Cmd+C` |

To change a shortcut, click the Stasis icon in the menu bar, choose “Settings…”, find the action under the “Screenshots” or “Annotation” tab, click the field on its right, and press the new shortcut. It works right away. Press `Esc` to cancel. If you don’t want a shortcut, click the field, then “Clear”.

- Shortcuts that work in any app need `Cmd`, `Ctrl`, or `Opt`, or a function key such as `F1`. Otherwise they would interfere with typing in other apps.
- A key can only be used once. Settings tells you what it is already used for.
- When the keys for “Edit previous screenshot” and “Edit next screenshot” don’t include `Cmd`, `Ctrl`, or `Opt`, they work with and without `Shift`, so neither version can be used for anything else.
- These keys can’t be changed: `W`, `A`, `S`, `D`, and the arrow keys move the mouse, `Esc` exits, Return copies, `delete` deletes an annotation, and `Cmd+Z` and `Cmd+Shift+Z` undo and redo.
- The shortcuts for tools also work when you annotate pinned images.

### Screenshot history

Screenshots you copy, save, or pin are stored automatically, including scrolling captures, and are still there after you quit Stasis or restart your computer. The finished image is stored, with annotations and redaction already drawn on it.

Press `Ctrl+Opt+H`, or click the Stasis icon in the menu bar and choose “Screenshot history…”. A row of thumbnails appears at the top of the screen the mouse is on, newest on the left, each with its width, height, and the time you took it. If they don’t all fit, scroll sideways with the wheel or trackpad.

Click one to copy it to the clipboard, and the row closes. The app you are using stays in front, so you can paste right away. Pressing `Esc`, clicking elsewhere, or pressing `Ctrl+Opt+H` again also closes it.

If you need several in a row, for example to send a different image to each of a few people, click the upright pushpin in the top-right corner first. Now clicking an image only copies it and shows “Copied” on it, and the row stays open when you switch apps or click elsewhere. Click the pushpin again to go back to normal, or the close button next to it to close the row. The pushpin is off each time you open it.

Rest the mouse on an image to see three buttons:

| Button | What it does |
|---|---|
| Pin to screen | Puts the image in the middle of this screen, see [Pinned images](#pinned-images) |
| Save as a file | Works like saving during a screenshot. If “Save directly, without a dialog” is on, you don’t choose a place |
| Delete from history | Deletes it right away, without asking |

Screenshots are kept for 7 days, up to 100 of them, and older or extra ones are deleted automatically. To change this, click the Stasis icon in the menu bar, choose “Settings…”, then “Screenshots” on the left. Under “Screenshot history” you can choose 1 to 365 days and 1 to 500 screenshots. If you lower them, the extra ones are deleted right away. To stop storing screenshots, turn off “Keep screenshots you copy, save, or pin”. “Screenshot history…” isn’t shown in the menu while it is off, and the ones already stored stay until they expire. To delete them all right away, click “Clear screenshot history…”.

The images stay on this computer, as PNG files that aren’t encrypted, in the folder `~/Library/Application Support/Stasis/History`. Deleting Stasis doesn’t delete them, so clear the history first if you stop using Stasis.

### Edit past screenshots

In the screenshot history, annotations are part of the image and can’t be changed. To change the annotations or the selection, press `<` during your next screenshot to open the previous one, and `>` to open the next one. The last 3 are kept by default. To change this, click the Stasis icon in the menu bar, choose “Settings…”, then “Screenshots” on the left, and set “Screenshots to keep” under “Edit past screenshots” from 1 to 20. If you lower it, the extra ones are removed right away.

Stasis keeps the whole screen as it was before redaction, in temporary files on disk, so it doesn’t use memory. Each one takes about 56 MB on a 5K screen, times the number of screens you have, and more for scrolling captures. They are deleted when you quit or restart Stasis. On Windows, if Stasis didn’t quit normally, they are deleted the next time it opens.

### Save directly

If you don’t want to choose a folder every time, click the Stasis icon in the menu bar, choose “Settings…”, then “Screenshots” on the left. There are two options under “Save screenshots”, both off by default. Once you turn one on, you can click “Change…” to choose another folder. Both options use the same one, which is your “Pictures” folder by default.

| Option | What it does |
|---|---|
| Save directly, without a dialog | The save button, `Cmd+S`, “Save image” on a pinned image, and “Save image” in the image collage window all save straight to this folder |
| Also save when copying | When you copy a screenshot with the copy button, `Cmd+C`, Return, or a double-click on the selection, it is copied to the clipboard and also saved |

The screenshot closes right away and the file is written in the background, which takes up to about 2 seconds for a full 5K screen. You can take another screenshot in the meantime. You aren’t told when it is done. If a file with the same name exists, a number such as `(2)` is added to the name. If Stasis can’t write to the folder, for example because an external drive was unplugged, it tells you and lets you choose another place.

### File formats

The save dialog starts with the default format. You can choose another one there, just for this time. Saving directly uses the default format. It is PNG at first. To change it, click the Stasis icon in the menu bar, choose “Settings…”, then “Screenshots” on the left, and pick one under “Default format”.

Once you choose where to save, the screenshot closes right away and the file is written in the background. It appears in the folder when it is complete, and you can take another screenshot in the meantime. If Stasis can’t write to that place, right away or later in the background, it tells you and lets you choose another one. If you quit Stasis before it is done, it finishes writing first.

| Format | Notes |
|---|---|
| PNG | Lossless, opens anywhere |
| WebP | Lossless and smaller than PNG, several times smaller for screenshots with a lot of text and solid colors. If careful compression takes more than 2 seconds, for example for a full 5K screen with many photos, Stasis switches to a faster one. Files with only photos are then about 10% larger, and files that mix text and photos can be more than twice as large. WebP doesn’t store the scale factor, so Retina screenshots look twice as large in Preview. Width and height are limited to 16383 pixels. Longer scrolling captures can’t use it, and are saved as PNG if WebP is your default |
| JPG | Slight quality loss, opens anywhere. For screenshots with a lot of text, JPG files are larger than PNG. Width and height are limited to 65500 pixels |
| AVIF | Slight quality loss, smallest when there are many photos. The edges of small colored text get slightly blurry. Older software may not open it. Images wider than 16384 or taller than 8704 pixels don’t open in the software that comes with Windows, and above 32768 pixels they don’t open in browsers either |

### Smart redact rules

Click the Stasis icon in the menu bar, choose “Settings…”, then “Smart redact” on the left. Each rule has its own row. It works as soon as you type it, along with the built-in rules. There is one example to start with, which you can change or delete. Until you change the rules, the example follows the interface language: `Employee ID:\s*(\w+)` in English and `工号[:：]\s*(\w+)` in Chinese.

Rules are PCRE regular expressions. Common ones are written the same way as in JavaScript:

- Type text as is. For example, `Alice|Bob` covers these two names.
- `EMP-\d{6}` covers `EMP-` and the 6 digits after it.
- If there are parentheses, only the part inside them is covered. For example, `Employee ID:\s*(\w+)` only covers the ID after the colon. Write `(?:…)` for parentheses that only group.
- Leave out the slashes `/` around the rule and flags such as `i` and `g` at the end. Case is ignored. To make it matter, start the rule with `(?-i)`.
- Each line of text is matched on its own, and so are pieces of text that are far apart on the same line. This means a rule can’t span lines.

A rule with a mistake doesn’t work, and the reason is shown below it. The text is read from an image, so the letter `O` may be read as the digit `0`, and spaces may be added or lost. A slightly looser rule misses less.

### Appearance

Click the Stasis icon in the menu bar, choose “Settings…”, then “Appearance” on the left. You can choose “Match system”, “Light”, or “Dark”. The default is “Match system”. It applies right away to settings, alerts, and the toolbars and menus for screenshots and recordings.

The screenshot toolbar and the options of each tool, light on the left and dark on the right:

![The toolbar in light and dark, with the options for arrow, rectangle, text, highlighter, redact, and spotlight](resources/screenshots/en/menus.webp)

The settings window, with “Toolbar” in light on the left and “Shortcuts” in dark on the right:

![The settings window in light and dark](resources/screenshots/en/settings.webp)

### Language

Click the Stasis icon in the menu bar, choose “Settings…”, then “General” on the left, and choose a “Language”. The default is “Match system”: Stasis goes through the languages in your system settings in order and uses the first one it has. If it has none of them, it uses English. If your system is in Traditional Chinese, you see Simplified Chinese.

Your choice applies right away to settings, the menu of the menu bar icon, and the right-click menu of pinned images. Files you save after that are named in the new language too. If the image collage window is already open, close it and open it again to see the change.

To add a language or improve a translation, see [Translating](#translating).

### Launch at login

Click the Stasis icon in the menu bar, choose “Settings…”, then “General” on the left, and turn on “Launch at login”. It is off by default. After you log in, only the icon appears in the menu bar, and no window opens.

You can also manage this in “System Settings → General → Login Items & Extensions”. Both places stay in sync. If you turned it off there, you may have to allow it there before you can turn it on again. Stasis tells you when that happens, and “Open system settings” takes you to that page.

### Screen recording

Select an area and click the record button. The screenshot closes and the screen is live again. The area to record has a blue frame, with the recording toolbar next to it. Before you start, you can still drag the four sides or corners of the frame to adjust the area. Choose from the options below, then click “Start recording” or press Return. The frame turns red, and the middle of the Stasis icon in the menu bar turns into a red dot while it records. You can use everything inside and outside the frame as usual, and drag other windows into it. The frame and the toolbar aren’t recorded. Pinned images are.

![Before recording starts, the window to record has a blue frame, and the recording toolbar is at its lower right](resources/screenshots/en/recording.webp)

| Option | Notes |
|---|---|
| Selection, Full screen | Record only the selected area, or the whole screen it is on. With several screens, only that one is recorded |
| MP4 | Plays right in chat apps such as WeChat. 30 frames per second, up to 3840×2160. Larger screens are scaled down |
| WebM | Smaller files, often half the size of MP4, good for sending as an attachment. Opens in Chrome, Edge, Firefox, IINA, and VLC, but not in QuickTime. 30 frames per second, up to about 2560×1440 |
| GIF | An animated image without sound, 12 frames per second. Good for a few seconds. Up to about 1 million pixels, for example 1364×768 |
| System audio | Also records the sound your computer plays. Needs no extra permission |
| Microphone | Also records your voice. macOS asks for permission the first time. When you record it together with system audio, the two are mixed. Wear headphones, or the microphone picks up the sound from the speakers again |
| Ripple, Dent | When you click the mouse, a ripple spreads out in the recording, or the picture dents like springy glass and bounces back. You can choose one of them, and click it again to turn it off. You don’t see the effect on screen, only in the recording |
| Keystrokes | Shows the keys you press in the bottom-left corner of the recording, such as `Cmd+C`. Needs an extra permission, see [Show keystrokes in recordings](#show-keystrokes-in-recordings) |

These options are remembered for next time, except for “Selection” and “Full screen”. Click the record button on the far left to go back to the screenshot. The selection is the area you adjusted, and your annotations are still there. Annotations aren’t recorded.

While recording, the toolbar shows how long it has been running. If it is in your way, for example in the lower-right corner when you record the full screen, drag it by the time to somewhere else on the same screen. Click “Pause” to pause. The time stops, and the frame and the dot in the menu bar icon turn blue. Click “Resume” in the same place to continue in the same file. The picture, sound, clicks, and keystrokes during the pause aren’t recorded.

Click “Done” to stop and save. The folder then opens. Click the trash can to discard the recording. Both also work while paused. If you quit or restart Stasis during a recording, it stops and saves first. Recordings are saved to your “Movies” folder. To change this, click the Stasis icon in the menu bar, choose “Settings…”, then “Recordings” on the left. If Stasis can’t write to that folder, for example because an external drive was unplugged, it lets you choose another place. Files are named like `Recording 2026-12-21 09.30.15.mp4`. If you don’t want the folder to open after saving, clear “Open the folder when a recording is saved” under “Recordings” in settings.

When recording an MP4, click “Done and trim” to stop, save, and open the trim window to cut off what you don’t need. This also works while paused. You can also click the Stasis icon in the menu bar and choose “Trim video…” anytime to drag in or pick any MP4, MOV, or M4V video, or click “Open last recording” when a recent recording is available. WebM and GIF files can’t be trimmed.

On the timeline, drag the ends to cut off the beginning and end, down to 0.01-second precision. Drag across a part in the middle and release to cut it out. Drag the edges of a cut to adjust it, click “Restore” to bring it back, or press `Cmd+Z` to undo. Press Space to play the result, drag the playhead track along the bottom (below the waveform) or click the timeline to see that frame, and press the left or right arrow key to move by one frame. “Save” writes a new MP4 copy next to the original without changing it, named like `Recording 2026-12-21 09.30.15 trimmed 20261221-093512.mp4`, and keeps the window open so you can export more versions from the same video. Saving compresses the video again, which takes about 5 seconds for one minute at 1080p (on an Apple M6).

If you only want to send the recording and not save it, click “Copy” to stop, then paste it into a chat app or Finder. The file is in the system’s temporary folder, and the system deletes it after a few days.

### Pinned images

The image stays where the selection was, above all other windows, even when you switch desktops. You can pin several, and they appear in your later screenshots. An image from a screenshot that spans screens is placed on one of them. An image larger than the screen is first scaled down so you can see all of it.

![Two screenshots pinned above a document window, one of them being annotated](resources/screenshots/en/pins.webp)

You can also copy first and pin later. Copy a screenshot, do something else, and press `Ctrl+Opt+V` when you need it. The image appears where you selected it. It doesn’t matter if you copied text in between, you still get the last screenshot you copied. Stasis remembers it until you quit or restart.

`Ctrl+Opt+V` also pins images you copied in other apps, such as a browser or a chat app. They appear at the mouse. One pixel of the image is one physical pixel on the screen, so on a Retina screen an image may look smaller than on the web page. Drag a side or a corner to enlarge it. If you copied an image file, the image in the file is pinned. If you copied several files, the first image is pinned. For animated images, only the first frame is pinned. When there is such an image on the clipboard, it is pinned instead of the last screenshot you copied.

If the image is already pinned, pressing the shortcut again doesn’t add another one. After you close it, you can pin it again.

| Action | How |
|---|---|
| Move | Drag the image |
| Resize | Drag one of the four sides or corners. The proportions stay the same. Hold `Shift` to change the width and height separately |
| Move or resize precisely | Hold the image, or one of its sides or corners, and press `W`, `A`, `S`, `D`, or the arrow keys. Each press is 1 pixel |
| Change the opacity | Scroll up with the wheel or trackpad to make it more solid, and down to make it more transparent, to 10% at the lowest. The current value is shown at the top left and disappears after 2 seconds |
| Copy or save | Right-click and choose “Copy image” or “Save image…”. When [saving directly](#save-directly) is on, it says “Save image” and no dialog opens. Annotations are included. Resizing in proportion and changing the opacity don’t affect the image you get. If you changed the proportions with `Shift`, the image has the shape you see |
| Add to a collage | Right-click and choose “Add to collage” to put it together with other images, see [Image collage](#image-collage). Annotations are included |
| Flip or rotate | Right-click and choose “Flip horizontally”, “Flip vertically”, “Rotate left 90°”, or “Rotate right 90°”. You can do this several times in a row |
| Annotate | Right-click and choose “Annotate”. A toolbar with all annotation tools appears next to the image, whatever you chose in [Customize the toolbar](#customize-the-toolbar). You can keep using other windows. With no tool open, you can still move and resize the image. When you are done, click “Done annotating” on the toolbar or in the right-click menu, or press Return or `Esc`. You can come back and make changes at any time, even after you flip, rotate, or resize the image |
| Close | Double-click the image |

### Image collage

Put several images together into one, and [merge overlapping screenshots into a long image](#merge-screenshots-into-a-long-image). Click the Stasis icon in the menu bar and choose “Image collage…” to open an empty collage. Or right-click a pinned image and choose “Add to collage” to start with that image. If the window is already open, the image is added to the end.

![The image collage window, with the list of images on the left, three phone screenshots side by side in the middle, and the settings on the right](resources/screenshots/en/collage.webp)

The list of images is on the left, the canvas with the result is in the middle, and the settings are on the right. The size of the result is shown below the canvas, in pixels.

| Action | How |
|---|---|
| Add images | Click “Add images…” and choose one or more files, press `Cmd+V` to paste an image or image files, or drag images anywhere into the window. When the window turns blue, release the mouse to add them. If some files can’t be opened, Stasis lists them and adds the rest |
| Choose a layout | Choose “Column”, “Row”, or “Free” on the right. In a column or row, images keep their original size. In the free layout, you can put them anywhere, and they can overlap. Images further down the list are on top. If you made adjustments and then switch to column or row, Stasis asks first, because the images have to be rearranged |
| Align images | When the images have different sizes, choose an “Alignment”: left, center, or right for a column, and top, center, or bottom for a row |
| Change the order | Drag a row in the list on the left up or down. In a column or row, you can also drag images on the canvas, and gaps you adjusted yourself stay where they are. Near an edge, the view scrolls by itself |
| Remove an image | Move the mouse over its row in the list and click the `×` in the top-right corner. Or click the image and press `Delete` |
| Change the spacing | Type a number on the right to change the distance between all images. To change only one, drag the gap between those two images on the canvas. After that, it no longer changes with the others. To make them all the same again, click “Set all to 10 px” on the right (the number is the current spacing) |
| Move or resize | In the free layout, drag an image to move it, or click it and drag one of its corners to resize it. Hold `Shift` while you drag to stretch it |
| Snap | On by default. In the free layout, images line up with the edges and center lines of other images and the canvas when you drag them close. When you drag a gap, it snaps to 0 and to the spacing on the right. For a very small gap, zoom in on the canvas before you drag, or turn this off |
| Fix the canvas size | Normally the canvas grows and shrinks with the images. Turn on “Fixed width” or “Fixed height” and type a number up to 20000, for example 100 wide and 4000 high. Images are scaled to fit without distortion, and empty space shows the background color |
| Margins and background color | Margins change on all sides together. Turn off “Same on all sides” to set each one. The background can be transparent, white, black, or another color. Save a transparent one as PNG, WebP, or AVIF, because JPG can’t have transparent parts |
| Zoom | Click the buttons below the canvas, pinch with two fingers, or hold `Cmd` and scroll. “Fit” shows the whole collage, and “1:1” its actual size. This only changes what you see, not the image you get |
| Undo and redo | Click the buttons below the canvas, or press `Cmd+Z` or `Cmd+Shift+Z` |
| Copy or save | Click “Copy image” or “Save image…” at the bottom right, or press `Cmd+C` or `Cmd+S`. The format and folder are the same as for screenshots. When [saving directly](#save-directly) is on, no dialog opens |

#### Merge screenshots into a long image

If you took several screenshots of the same page while scrolling, just add them all. There’s no need to line them up yourself. Stasis compares each image with the next one, and when they share some content, a message appears at the top of the window: “Images 1 and 2 overlap and can be merged into one”. Click “Merge” to join them, with the shared part only once. If more images can be merged, Stasis goes on to the next two, until you have one long image.

- Click “Not now” to hide the message. You can still click “Merge” between the two images on the left later.
- It works for screenshots scrolled up and down or left and right, and either image can come first.
- Some images aren’t recognized, for example those saved as JPG or resized, see [Known limitations](#known-limitations).

#### Close the window

Press `Cmd+W` or click the close button to close the window. If the collage hasn’t been saved, or has changed since, Stasis asks whether to save it. It also asks when you quit or restart Stasis.

### Updates

Stasis checks for a new version when it starts, and once a day after that. You can also check at any time with “Check for updates” under “Updates” in settings. What happens when it finds one depends on the two options there, which are both on by default:

| Option | When it is on |
| --- | --- |
| Download updates automatically | Downloads a new version in the background as soon as it is found. Turning this off also turns off “Install updates automatically” |
| Install updates automatically | After the download, waits until you haven’t taken a screenshot or recorded for 5 minutes, with no settings, image collage or trimming window, screenshot history, or pinned images open. Then replaces Stasis and restarts it |

If you don’t want to wait, or turned automatic updates off, click the Stasis icon in the menu bar and choose the item that looks like “Update to 0.2.0…”. It opens “Updates” in settings, with the release notes and a button for this version:

| Button | When it is shown | What it does |
| --- | --- | --- |
| Restart to update | The new version is already downloaded | Restarts right away with the new version |
| Update now | The new version isn’t downloaded yet, is downloading automatically, or the last update failed | Downloads it if needed, then restarts |

Pinned images aren’t kept after the restart. If a collage hasn’t been saved, Stasis asks first. Click “Cancel” to keep working on it, and Stasis restarts after you close the image collage window. During a screenshot or a recording, it waits until you are done.

Whether an update is installed automatically or by you, Stasis checks once more before it installs. If an even newer version has come out, it downloads and installs that one. If this check fails, for example because you are offline, an automatic update tries again a few minutes later, and an update you started installs the version already found.

Your permissions, settings, and screenshot history are kept after an update. As with any restart, past screenshots can no longer be edited, and the last screenshot you copied can no longer be pinned where you took it.

- New versions are downloaded from this project’s [GitHub Releases](https://github.com/lainbo/stasis/releases), using the system’s proxy settings. The macOS version checks the signature, and doesn’t install anything signed differently from the Stasis you have.
- If an update fails, the reason is shown under “Updates” in settings. If a version was installed once and the old one is still running, it is no longer installed automatically, and you have to click “Update now”.
- A copy of Stasis opened straight from the disk image can’t update. Drag it to “Applications” first.
- If your account isn’t allowed to change the “Applications” folder, Stasis can’t update. Use an administrator account.

### About

Click the Stasis icon in the menu bar, choose “Settings…”, then “About” on the left. It shows your version, and has links to the project on GitHub, the license, and the list of open-source software Stasis uses.

### Differences on Windows

- **Keys**: Use `Ctrl` for `Cmd`. For example, `Ctrl+C` copies and `Ctrl+S` saves. `Ctrl+Y` or `Ctrl+Shift+Z` redoes. By default, `Ctrl+Alt+A` takes a screenshot, `Ctrl+Alt+V` pins the copied image, and `Ctrl+Alt+H` opens the screenshot history.
- **The icon is in the system tray**: Click it to take a screenshot, and right-click it for the menu. If you don’t see it, click `^` on the taskbar.
- **No permissions needed**: Screenshots, recordings, detecting elements in windows, and showing keystrokes all work right away. Only the microphone needs permission, in the system settings that let desktop apps use it.
- **Detecting elements in windows**: For apps that run as administrator, only whole windows are detected.
- **Selecting across screens**: This only works when the screens have the same display scale. Between screens with different scales, the selection stays on the one where you started. If the last selection was on another screen, delete your annotations before you restore it.
- **Scrolling capture**: The app below doesn’t receive middle or right clicks while you scroll.
- **Recording**: Recordings are saved to your “Videos” folder. When keystrokes are shown, they include what you type in password fields. Keys pressed while an app that runs as administrator is in front aren’t received.
- **Screenshot history**: Images are stored in the folder `%LOCALAPPDATA%\Stasis\History`. Before Windows 11 22H2, the background isn’t blurred glass.
- **AVIF**: Width and height are limited to 8704 pixels. Longer scrolling captures can’t use it, and are saved as PNG if AVIF is your default.
- **Updates**: Stasis quits during the installation and opens again when it is done, without showing progress. The installer isn’t signed, so only the checksum from GitHub is verified. If Stasis wasn’t installed with the installer, it can’t update.

### Known limitations

- Elements in windows are detected from what each app reports about itself. For apps that report nothing, only the whole window is detected. If an app is busy and doesn’t answer within 0.25 seconds, Stasis starts with the whole window.
- After elements on a web page have been detected, the browser keeps its accessibility support on and uses some more memory until you quit it.
- Scrolling captures and recordings work on one screen only. When the selection spans screens, these two buttons are disabled until you make it fit on one screen.
- If another app was hiding the mouse pointer when you took the screenshot, `` ` `` has no pointer to show. A pointer that only disappears while you type is fine.
- Once you stop a scrolling capture, you can’t adjust the selection. Click the scrolling capture button to go back to scrolling first.
- A collage isn’t kept after you close its window, and you can’t open it again.
- Two images in a collage can only be merged if every pixel of the shared part is the same. Images merged top to bottom must have the same width, and images merged side by side the same height. Images saved as JPG or resized may not be recognized.
- Scroll bars that show while you scroll, and videos that are playing, end up in a scrolling capture. If the whole screen is blank, or every line looks the same, Stasis can’t tell how far you scrolled.
- When text is extracted, text on the same line is joined with spaces, so select columns one at a time. You can’t start another screenshot until it is done, which takes several seconds for a very long image.
- Smart redact can miss things or cover too much, so check before you share. It doesn’t detect faces or names. For names you want to cover, write a rule.
- A single “1” or “一”, and short lines that are exactly aligned and very close together, may not be read. Vertical and slanted text isn’t supported.
- Text can’t be rotated. If it is taller than the selection, the part below the bottom edge is hidden until you make the selection larger.
- Global shortcuts are registered by the position of the keys on an ANSI keyboard. On other layouts, the key you have to press may differ from the one shown in settings.
- When a global shortcut is also used by another app or the system, macOS usually doesn’t tell Stasis, so settings can’t warn you. If a new shortcut does nothing, or another app responds too, try a different one.
- When you edit a past scrolling capture, you can’t go on scrolling. If the display with the selection has been disconnected, or its position or resolution has changed, that screenshot is skipped.
- You can’t take a screenshot while you record. End the recording first.
- If a video plays in full screen, a WebM recording may not reach 30 frames per second. Record an MP4 in this case.
- Pinned images aren’t kept when you quit or restart Stasis.
- If you click the middle or right mouse button during a scrolling capture, the app below receives the click too. A middle click on a link may open it in the browser. A menu opened by a right-click closes right away, but some terminals are set to paste on a right-click, and still do.
- Pinned images don’t appear in scrolling captures. They don’t scroll with the page and would cover the content.

## Build

You need:

- A Mac with Apple silicon and macOS 15.2 or later
- Xcode Command Line Tools 26 or later (`xcode-select --install`). The full Xcode isn’t needed
- Homebrew

Install the dependencies (cmake, ninja, qtbase, qtimageformats, qtsvg):

```bash
brew bundle
```

Create a signing certificate for local development. You only need to do this once:

```bash
./scripts/create-local-signing-identity.sh
```

Build and run all checks:

```bash
cmake --workflow --preset debug
```

The first build downloads the text recognition models from Hugging Face (31 MB) and ONNX Runtime, which runs them, from GitHub (33 MB). It also downloads and compiles the source code of SVT-AV1 and libwebm for recording WebM, ZXing-C++ for QR codes, libwebp for saving WebP, and libavif for saving AVIF. Every download is verified.

The checks cover the code conventions (`scripts/lint.py`), end-to-end tests of the interface (`tests/e2e`), and whether the tests run all of the interface code (`tests/coverage.py`). The end-to-end tests also check that the text fits in every language. They run in the background, without using your screen or changing your clipboard and saved settings.

Run it:

```bash
open build/debug/Stasis.app
```

### Build the installers

```bash
./scripts/package.sh
```

This creates `build/Stasis-<version>.dmg` with all the libraries it needs. It runs on other Apple silicon Macs with macOS 15.2 or later, without Homebrew. The first run downloads the official Qt (32 MB). The script doesn’t run the checks in `cmake --workflow --preset debug`, so run them before you publish.

The Windows installer has to be built on Windows. You need the Visual Studio 2022 Build Tools (with “Desktop development with C++”), CMake, Ninja, PowerShell 7, and the official Qt 6.12.1 (MSVC 2022 64-bit, with Qt Image Formats). Open “x64 Native Tools Command Prompt for VS 2022”, go to the project folder, and change the first line to your own Qt folder:

```bat
set CMAKE_PREFIX_PATH=C:\Qt\6.12.1\msvc2022_64
pwsh scripts\package.ps1
```

This creates `build\Stasis-<version>-Setup.exe`, which runs on 64-bit Windows 10 (version 2004 or later) and Windows 11. The first run downloads Inno Setup, which makes the installer (14 MB).

Sign every macOS release with the same certificate. If the certificate changes, installed copies of Stasis refuse the update, and users have to download the new version themselves and grant the screen recording permission again. The certificate and its private key are only in the login keychain of the Mac that created them, so keep a backup.

### Publish a new version

Once a version is on GitHub Releases, users’ copies of Stasis find it within a day, and download and install it automatically by default. For example, to publish 0.2.0:

1. Change the version in `project(Stasis VERSION 0.1.0 …)` in `CMakeLists.txt` to `0.2.0`, along with the current version at the top of each README.
2. Run `cmake --workflow --preset debug`. When everything passes, run `./scripts/package.sh` to create `build/Stasis-0.2.0.dmg`. Run the checks and `scripts\package.ps1` on Windows too, and copy `Stasis-0.2.0-Setup.exe` to `build` on the Mac. If you don’t have a Windows computer at hand, do step 3 first, then [build it on GitHub](#build-the-windows-installer-on-github).
3. Commit and push to GitHub. The next step creates the tag `v0.2.0` automatically, on the latest commit of `main`.
4. Create the release and upload the installers:

```bash
gh release create v0.2.0 build/Stasis-0.2.0.dmg build/Stasis-0.2.0-Setup.exe --title "Stasis 0.2.0" --notes "- What changed in this version"
```

The release notes are shown as they are in users’ settings. Everyone who sees them has Stasis installed, so only write what changed, not how to install it. Write them in Markdown, and use `--notes-file <file>` when there is a lot to say.

- The tag is `v` plus the version, the same as in `CMakeLists.txt`. Don’t rename the installers the scripts create.
- The new version has to be higher than the last one, or users won’t get the update.
- Put the installers for both systems in the same release. If one is missing, users on that system don’t get the update until you add it with `gh release upload v0.2.0 <installer>`.
- Drafts and pre-releases aren’t sent to users, so you can use them to try out the installers.

### Build the Windows installer on GitHub

A Windows machine on GitHub builds everything from scratch, runs the same checks, and creates the installer. It uses the code on `main`, so push first.

```bash
gh workflow run windows.yml
```

The command prints the address of the run, which ends in its ID. Wait for it with `gh run watch <run-id>`, then download the installer to `build`:

```bash
gh run download <run-id> -n windows-setup -D build
```

The checks and the installer run at the same time. If a check fails, the run is marked as failed. Don’t publish the installer then, even if there is one. GitHub keeps it for 7 days.

### Signing certificate and screen recording permission

macOS ties the “Screen & System Audio Recording” permission to an app’s code signature. Builds are signed with the “Stasis Local Development” certificate in your keychain, so the signature stays the same and the permission still works after you build again.

If the certificate isn’t found, or the login keychain can’t be read (for example in the sandbox of an AI coding tool), the build stops with an error, and the existing `Stasis.app` isn’t changed. Build from a terminal on your Mac instead.

If you only want to build and run the tests, and don’t need `Stasis.app`, you can use an ad hoc signature. It changes with every build, and the screen recording permission stops working, so use a separate build folder:

```bash
cmake --preset debug -B build/adhoc -DSTASIS_CODESIGN_IDENTITY=-
```

Stasis asks for the permission the first time you take a screenshot. Click “Open system settings”, turn on Stasis under “Privacy & Security → Screen & System Audio Recording”, then quit and reopen Stasis when macOS prompts you.

To test this from the start again, remove the permission:

```bash
tccutil reset ScreenCapture com.stasis.Stasis
```

### Detect elements in windows

Detecting whole windows only needs the screen recording permission. To detect buttons, text, and images inside them, Stasis also has to be allowed to read the interface of other apps. Click the Stasis icon in the menu bar and choose “Allow detecting buttons and images in windows…”. The item isn’t shown if Stasis already has the permission.

- macOS 27.3 and later: Add Stasis under “Privacy & Security → System & App Protection Override”. We suggest “Choose Apps”, with only the apps you need, set to “Always”. “Override System Protections” lets Stasis control the whole Mac and isn’t needed.
- Earlier versions: Turn on Stasis under “Accessibility” in “Privacy & Security”. On macOS 27.0 to 27.2, it is called “Device Control and Data Access”.

### Show keystrokes in recordings

To show keystrokes in a recording, Stasis has to know which keys you press. It asks the first time you turn on “Keystrokes”. Click “Open system settings”, turn on Stasis under “Privacy & Security → Input Monitoring”, then reopen Stasis when macOS prompts you. Stasis only listens while it records with this option on, and the keys only appear in the recording. macOS doesn’t report the keys you press in password fields.

## Translating

Translations are welcome, and you don’t need to know how to code. All the text in the interface is in `translations/`, one JSON file per language. The English `en.json` is the reference.

1. Copy `translations/en.json` and name the copy after your language tag (BCP 47), for example `fr.json` for French or `zh-Hant.json` for Traditional Chinese. If there is already a file for your language, edit that one.
2. Translate only the text to the right of the colon. Don’t change the keys on the left. The first line, `language.name`, is the name of the language in that language, for example `Français`. It appears under “Language” in settings.
3. Keep placeholders such as `%1` and `%2`. Stasis replaces them with shortcuts, numbers, file names, and so on. You can move them around in the sentence.
4. Delete the lines you haven’t translated. Stasis shows them in English. Always keep `language.name`.
5. Install what you need as described in [Build](#build), and run `cmake --workflow --preset debug`. It checks the JSON format, keys, and placeholders, then opens the interface in every language and looks for text that doesn’t fit or is cut off. If something doesn’t fit, try a shorter wording first.
6. Open a pull request. If you can’t build Stasis, open one anyway and mention that you haven’t run the checks.

To see the result, build Stasis, run `open build/debug/Stasis.app`, and choose your language under “General” in settings.

You can also translate this README. Copy `README.md` to `README.<language tag>.md`, and add a link to the line at the top of every README. Keep the heading levels, code blocks, and images in the same order as in English. You can use the English images at first. Then, in the JSON file for your language, change `settings.about.openSource.file` to the license section of your README, for example `README.fr.md#licence`, and the link under “About” in settings opens it. If you don’t translate the README, delete that line.

## Troubleshooting

- Crash reports are in `~/Library/Logs/DiagnosticReports/`. Their names start with `Stasis-`.
- To see the warnings and logs from Qt, run `build/debug/Stasis.app/Contents/MacOS/Stasis` in a terminal.
- If a global shortcut isn’t working, Stasis tells you when it starts and lists every one that isn’t. Click “Open Stasis settings” to choose a different one. You can still take screenshots from the Stasis icon in the menu bar.

## License

Stasis is released under the [MIT License](LICENSE). It links dynamically to Qt 6, which is used under the LGPLv3. Text recognition uses the PP-OCRv6 models from [PaddleOCR](https://github.com/PaddlePaddle/PaddleOCR) (Apache-2.0) and [ONNX Runtime](https://github.com/microsoft/onnxruntime) (MIT). Recording WebM uses [SVT-AV1](https://gitlab.com/AOMediaCodec/SVT-AV1) (BSD-3-Clause-Clear) and [libwebm](https://github.com/webmproject/libwebm) (BSD-3-Clause), and the Windows version also uses [Opus](https://opus-codec.org) (BSD-3-Clause). Reading QR codes uses [ZXing-C++](https://github.com/zxing-cpp/zxing-cpp) (Apache-2.0). Saving WebP uses [libwebp](https://chromium.googlesource.com/webm/libwebp) (BSD-3-Clause), and saving AVIF uses [libavif](https://github.com/AOMediaCodec/libavif) (BSD-2-Clause) and SVT-AV1.
