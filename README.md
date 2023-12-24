### ビルド手順

```sh
mkdir build
cd build
cmake -DPICO_BOARD=seeed_xiao_rp2040 ..
make
# 生成されたファイルの中のsh_controller_xiao_rp2040.uf2を書き込む
```

途中からビルドエラーになった場合は build ディレクトリを消してからもう一度ビルドするとうまくいくことがある。

### 書き込み

Boot ボタンを押しながらリセットボタンを押すと USB ストレージとして認識されるので、そのストレージに上記 uf2 ファイルをコピーする

WSL からだと下記のコマンド

```sh
# ストレージをWSLにマウント
# E: /mnt/e の部分は環境に合わせて変更する
sudo mount -t drvfs E: /mnt/e

# 出力したファイルをマウントしたディレクトリにコピー
cp build/sh_controller_xiao_rp2040.uf2 /mnt/e/
```
