# 任務交付格式

## 最短格式(輕任務)

```
<指令>,驗證:<指令>
```

例:

```
把 README 的目錄結構補上 scripts/,驗證:make lint
```

## 標準 brief(給 subagent)

```
任務:
背景(檔案路徑/spec 章節):
FR:
限制(不得碰的區域、已知風險):
必須執行的驗證:
輸出格式(角色契約):
```

## 範例:好

```
任務:修正 AArch64 smoke test 在 timeout 時殘留 QEMU 程序
背景:ci/smoke-test.sh:54-73;spec.md §11
FR:FR-ERR-02
限制:不改 marker 定義;不動 build/
必須執行的驗證:make lint;make test
輸出格式:roles.md 的共用 envelope
```

## 範例:壞

```
任務:修一下 QEMU 的問題
```

問題:沒有檔案路徑、沒有 FR、沒有驗證指令、範圍不明。

## 反模式

- 「順便」加入 brief 外的重構 → 退回。
- 把多個不相關的修正包成一個任務 → 拆開。
- 只給結論不给證據的 PASS → 視為 REJECT。
- 要求 agent 自行 push/tag/簽章 → Human gate。

## 跨專案任務

aerotensorg1 的改動要另外標:

```
任務(次專案):aerotensorg1/arceos/examples/...
驗證:在 funuefi 端用 make ai-demo-hw QEMU_NPU=...
```

兩個 repo 的 commit 分開,並在 roadmap 進度記錄寫清楚。
