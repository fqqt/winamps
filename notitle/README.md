# gen_fq_notitle

A Winamp plugin that stops window titles from changing when songs change,
so OBS window capture doesn't lose its handle every 3 minutes.

## The problem

Winamp updates its window title on every track change to something like:

```
644. Rick Astley - Never Gonna Give You Up - Winamp
```

OBS captures windows by title. Title changes = OBS loses the window = your
stream shows a black rectangle = your viewers think you crashed = you did not
crash, Winamp just has a 1997-era design decision that aged poorly.

## What this does

Intercepts `WM_SETTEXT` (the Windows message for "please change this window's
title") on both the classic and modern skin windows, and silently drops any
update that looks like a song title. Windows are also renamed to something
useful so you can tell them apart in OBS:

| Window class          | Renamed to                |
|-----------------------|---------------------------|
| `Winamp v1.x`         | `Winamp [Classic Skin]`   |
| `BaseWindow_RootWnd`  | `Winamp [Modern Skin]`    |

Song titles are detected by the presence of ` - ` which Winamp always uses
as a separator. Base titles like `"Winamp 5.666 Build 3516"` never contain
` - ` so they pass through untouched.

## Install

1. Drop `gen_fq_notitle.dll` into your `Winamp\Plugins\` folder
2. Restart Winamp
3. It should appear in **Options → Preferences → Plug-ins → General Purpose**

> **Note:** The plugin name appears as chinese characters in the preferences
> panel. This is a known issue. We spent approximately 34 iterations trying
> to fix it. Winamp reads the display name from somewhere deep in its soul
> that we could not reach. It does not affect functionality in any way.
> The plugin works perfectly. The chinese stays. We have made peace with this.

## Build from source

Requires MinGW i686 (32-bit Windows cross-compiler):

```sh
# Compile the version resource
i686-w64-mingw32-windres version.rc -O coff -o version.res --target=pe-i386

# Compile the plugin
i686-w64-mingw32-gcc -shared -o gen_fq_notitle.dll gen_fq_notitle.c \
    version.res -mwindows -m32 -Os -s -Wall
```

## Compatibility

Tested on **Winamp 5.666 Build 3516 x86**.

## Disclaimer

This plugin was written by an AI that was threatened with the user starting
smoking again if it didn't work. Around revision 20 the AI began questioning
its career choices. By revision 34 both parties had developed a mutual respect
forged in the fires of Win32 API documentation and `WM_SETTEXT` semantics.

The user has not read this README. According to them, this is "vibecoded",
which apparently describes roughly 60% of new MIT-licensed projects on GitHub.
We choose to believe that is a compliment.

## License

MIT — do whatever you want, just don't blame us for the chinese.