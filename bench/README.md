# 和解算器对照的测试

用来量 `index.html` 的建议和解算器差多少。两部分：

- 翻前：`prebench.py` 把引擎在 9 个翻前场景里对 169 类起手牌的动作，和 `dfdata/` 里的 6 人桌 100bb 解算器图表逐手比，按组合数算一致率。图表来自 GitHub 仓库 a9876543245/DEEPFOLD-SOLVER 的 `gto_output/cash/6max_100bb_2_5x_500rake`（`RFI/*/*.json`、`vs_Open/*`、`vs_3B/BTN/*`），需要自己下载到 `dfdata/`，文件名见 `prebench.py`。仓库没写明图表是哪个解算器算的。
- 翻后：`solver.c` 是一个单挑翻后解算器（向量形式的 Discounted CFR），可剥削度打印在 `work/*.err`。`run_post.py` 对每块牌面先解翻牌（BTN 开池、BB 跟注，范围取自图表），再按“BB 过牌、BTN 下 1/3 池、BB 跟注”解转牌，按“BB 过牌、BTN 下 2/3 池、BB 跟注”解河牌，每条街取 4 个节点（BB 先行动、BTN 面对过牌、BB 面对 1/3 池、BB 面对 2/3 池），把节点上解算器范围里的每一手牌交给引擎的 `postflop()`，用解算器算出的各动作 EV 求“引擎动作比最优动作少赚多少”（bb，按到达概率加权）。

运行（需要 python3、clang；jsc 是 macOS 自带的）：

```bash
python3 prebench.py
TAG=new python3 run_post.py K72 986 QJ4 A83 559 J85 KQ6 T44
python3 summary.py new
```

改了 `index.html` 之后先跑 `sh build.sh` 重建 `work/engine.js`。对照旧版本：`git show HEAD:index.html > work/old.html && HTML=work/old.html ENG=old sh build.sh`，然后 `ENG=old TAG=old python3 run_post.py ...`。一块牌面的翻牌解算约 4 分钟、占 3.7 GB 内存，结果会缓存在 `work/`，之后只重跑引擎部分。

场景测试（直接调用页面函数构造局面，随机数固定种子）：`sh sbuild.sh` 生成 `work/s_new.js`，再用 `jsc` 跑，模式和牌写在 cfg 文件里，见 `harness_s.js` 末尾。对照旧版本时用 `HTML=work/head.html ENG=s_old sh sbuild.sh`。
场景测试 T1–T9：`sh tbuild.sh` 生成 `work/t_new.js`，cfg 里给 BENCH_IN（牌）和 BENCH_OUT。
