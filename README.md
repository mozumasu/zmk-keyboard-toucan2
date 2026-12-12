# ZMK config for beekeeb Toucan2 Keyboard

[The beekeeb Toucan2 Keyboard](https://beekeeb.com/introducing-toucan2/) is a wireless split 42-key column‑stagger keyboard that a display and a trackpad, with an aggressive stagger on the pinky columns.

## Keymap

![Toucan2 keymap](keymap-drawer/toucan.svg)

`config/toucan.keymap` の変更を main に push すると、GitHub Actions ([draw-keymaps.yml](.github/workflows/draw-keymaps.yml)) が上図を自動更新します。

# Customizations

- **Keymap**: [config/toucan.keymap](config/toucan.keymap)
- **General configs**: [boards/shields/toucan/toucan_left.conf](boards/shields/toucan/toucan_left.conf) and [boards/shields/toucan/toucan_right.conf](boards/shields/toucan/toucan_right.conf)
- **Swipe shortcuts**: the `swipe_button_mapper` node in [boards/shields/toucan/toucan.dtsi](boards/shields/toucan/toucan.dtsi)
- **Invert scroll / trackpad settings**: the `tps43_trackpad` node in [boards/shields/toucan/toucan_right.overlay](boards/shields/toucan/toucan_right.overlay)
- **Display character**: see [液晶のキャラクター](#液晶のキャラクター)

## 液晶のキャラクター

液晶には、キーを打つと丸まって転がるアザラシが出ます。

### ドット絵を直す

ドット絵は [ドット絵エディタ](https://mozumasu.github.io/zmk-keyboard-toucan2/)（[docs/index.html](docs/index.html)）で直せます。

1. エディタでブランチを選んで読み込み、コマを直す
2. 「直したコマをダウンロード」で `.txt` を保存する
3. [boards/shields/nice_view_gem/assets/seal/](boards/shields/nice_view_gem/assets/seal/) の同じ名前のファイルを置き換えて push する
4. GitHub Actions ([seal-images.yml](.github/workflows/seal-images.yml)) が `seal_images.h` を作り直してコミットし、ファームウェアをビルドし直す

絵のファイルは `#` と `.` で 1 行ずつ描いたテキストファイルです。

- `sit.txt`: 座っている絵。ジャンプのあいだもこの絵を出す
- `roll0.txt`〜`roll7.txt`: 転がるコマ。キー 1 回で 1 コマ進む
- `sleep.txt`: しばらく打たないときの絵

左向きの絵だけを描きます。右向きの絵は左右を反転して作ります。手元で作り直すときは `python3 scripts/seal_images.py` を実行します。

### 猫に切り替える

[boards/shields/toucan/toucan_left.conf](boards/shields/toucan/toucan_left.conf) で `CONFIG_TOUCAN_MASCOT_CAT=y` にすると、アザラシの代わりに猫が出ます。CI がビルドする `toucan_left_cat` のファームウェアも、猫を出します。

# License

The code in this repo is available under the MIT license.

The included shield nice_view_gem is modified from https://github.com/M165437/nice-view-gem licensed under the MIT License.

The linked trackpad module is based on https://github.com/geeksville/zmk_driver_azoteq

ZMK code snippets are taken from the ZMK documentation under the MIT license.

The embedded font QuinqueFive is designed by GGBotNet, licensed under under the SIL Open Font License, Version 1.1.
