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

### おやつで太る

トラックパッドで指を動かすと、アザラシがおやつを食べて太ります。指を動かしているあいだは、口を開け閉めしてもぐもぐします。太ると絵が大きくなり、口元に食べカスが付きます。

- 指を動かした量（X と Y の合計）1500 カウントで、おやつを 1 つ食べる
- おやつ 20 個ごとに 1 段階太り、60 個で 3 段階目（いちばん大きい絵）になる。80 個より多くは食べない
- もぐもぐするのは座っているときだけ。キーを打って転がっているあいだは転がる
- 大きくなると、電池の表示に重なる
- 30 秒に 1 つずつ消化して痩せる
- 電源を切ったりリセットしたりすると、痩せた状態に戻る

これらの数は [boards/shields/nice_view_gem/widgets/cat.h](boards/shields/nice_view_gem/widgets/cat.h) の `SEAL_` で始まる値で変えられます。猫のときは太りません。

### ドット絵を直す

ドット絵は [ドット絵エディタ](https://mozumasu.github.io/zmk-keyboard-toucan2/)（[docs/index.html](docs/index.html)）で直せます。

1. エディタでブランチを選んで読み込み、コマを直す
2. 「直したコマを GitHub にコミット」で、GitHub から読み込んだブランチとフォルダにコミットする
   - はじめに「トークンを設定」で GitHub のトークンを入れる。fine-grained のトークンで、このリポジトリだけの Contents に Read and write を許したものにする
   - トークンはブラウザに保存せず、ページを開き直すと消える。このリポジトリに書き込めない人はコミットできない
   - 読み込んだあとに同じファイルを誰かが変えていたら、上書きせずに止まる
   - 読み込んだ絵と大きさの違うコマをファイルから開いたあとは、コミットできない
   - トークンを使わないときは、「直したコマをダウンロード」で `.txt` を保存し、[boards/shields/nice_view_gem/assets/seal/](boards/shields/nice_view_gem/assets/seal/) の同じ名前のファイルを置き換えて push する
3. GitHub Actions ([seal-images.yml](.github/workflows/seal-images.yml)) が `seal_images.h` を作り直してコミットし、ファームウェアをビルドし直す

コピーしたコマは大きさの違うコマにも貼り付けられます。たとえば元の絵（39×39）の `sit.txt` をコピーし、`fat3` を読み込んでから貼り付けると、線をなめらかにしてから 57×57 に拡大して貼ります。

絵のファイルは `#` と `.` で 1 行ずつ描いたテキストファイルです。

- `sit.txt`: 座っている絵。ジャンプのあいだもこの絵を出す
- `roll0.txt`〜`roll7.txt`: 転がるコマ。キー 1 回で 1 コマ進む
- `sleep.txt`: しばらく打たないときの絵
- `eat.txt`: `sit.txt` の口を閉じた絵。指を動かしているあいだ、`sit.txt` と交互に出してもぐもぐさせる
- `fat1/`〜`fat3/`: 太ったときの絵。数字が大きいほど太った絵にする。名前は元の絵と同じにする。1 つのフォルダの中は同じ大きさにし、元の絵（39×39）より小さくしない
  - エディタでは「太り具合」で選んで読み込む。ほかの太り具合の同じコマを薄い緑で重ねて、見比べながら描ける

左向きの絵だけを描きます。右向きの絵は左右を反転して作ります。手元で作り直すときは `python3 scripts/seal_images.py` を実行します。

### 猫に切り替える

[boards/shields/toucan/toucan_left.conf](boards/shields/toucan/toucan_left.conf) で `CONFIG_TOUCAN_MASCOT_CAT=y` にすると、アザラシの代わりに猫が出ます。CI がビルドする `toucan_left_cat` のファームウェアも、猫を出します。

# License

The code in this repo is available under the MIT license.

The included shield nice_view_gem is modified from https://github.com/M165437/nice-view-gem licensed under the MIT License.

The linked trackpad module is based on https://github.com/geeksville/zmk_driver_azoteq

ZMK code snippets are taken from the ZMK documentation under the MIT license.

The embedded font QuinqueFive is designed by GGBotNet, licensed under under the SIL Open Font License, Version 1.1.
