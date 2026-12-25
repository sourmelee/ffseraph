# Fusion Pixel 12

`FusionPixel12-Subset.ttf` is made from Fusion Pixel Font 2026.11.10, 12 px
monospaced, Latin (https://github.com/TakWolf/fusion-pixel-font) by TakWolf,
which joins Ark Pixel Font, Cubic 11 and Galmuri. It is licensed under the
SIL Open Font License 1.1; see `OFL.txt` in this folder, which also has the
licences of the three fonts in it.

It is a **modified version**: only the Latin, Greek and Cyrillic letters,
kana, punctuation and symbols were kept (2,018 of 37,939 characters, 220 KB
instead of 7 MB). The letters themselves are unchanged. Made with fontTools
4.67.0:

```
pyftsubset fusion-pixel-12px-monospaced-latin.ttf --layout-features='' --name-IDs='*'
  --unicodes="U+0020-02FF,U+0300-03FF,U+0400-052F,U+1E00-1FFF,U+2000-26FF,U+3000-30FF,U+FF00-FFEF,U+FFFD"
  --output-file=FusionPixel12-Subset.ttf
```

FFSeraph offers it as the third menu font (Options, Graphics, Font) and uses
it for texts that the chosen font cannot write, such as Greek ones. It has
modern Greek with accents, not the letters of polytonic Greek.
