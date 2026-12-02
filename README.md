# ScriptBots

Andrej Karpathy 与 Casey Link 的人工生命模拟。原版署名与操作说明见 [README.txt](README.txt)。Licence: BSD。翻新：Rose-MYS。[原仓库](https://github.com/karpathy/scriptsbots)

## 网页版

用鼠标拖动观察窗、滚轮缩放，点击虫子可查看它的属性、25 路大脑输入和 9 路输出。可以暂停、单步、加速，或用同一种子重看一次演化。曲线按模拟步数记录草食和肉食的数量。

The browser runs the original C++ simulation in WebAssembly. Pan, zoom and select an agent to inspect its live sensors and outputs. Use the same seed to replay the same world. Once built, the page works offline through a local HTTP server.

在 Linux 或 WSL 的成品目录运行以下命令。需要 GCC、GNU Make 4.3 或更新版、Emscripten（实测 3.1.69）、Node.js 和 Python 3。

```sh
make -j4 test
make -j4 web
make web-test
python3 -m http.server 8000 --bind 127.0.0.1 --directory web
```

打开 [本机观察台](http://127.0.0.1:8000/)。网页脚本和 Wasm 由本地构建生成。Node 会加载同一份 Wasm，与 Linux 无画面程序逐步比较三个种子各 2000 步的结果。固定数学函数移植自 [musl 1.1.18](https://musl.libc.org/releases/musl-1.1.18.tar.gz)，相关许可随网页分发。[许可说明](web/NOTICE.txt)
