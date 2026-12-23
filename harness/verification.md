# 驗證與證據

## 原則

- **證據優先**:`PASS` 必須附實際指令輸出(或 `build/*.log` 路徑)。
- **獨立**:verifier/reviewer 自己重跑,不採信 executor 的自述。
- **架構強制優先**:能用 `-Werror`、測試、CI 檢查的,不要只寫在文件裡。
- **不造假**:不得弱化測試、跳過 Gate、或重跑到過。
- **全 outcome**:計畫、diff、測試、證據、文件,每一項都要有 verifier 的 PASS;Commander 只維護清單,不自行簽核。

## 證據階梯

| 層 | 內容 | 誰負責 |
|---|---|---|
| L0 | `make all`(雙架構編譯連結)、`make lint`(shellcheck)、編譯警告 | executor |
| L1 | QEMU 煙霧測試 `make test`(4 個 x86_64/aarch64 × linux/elf) | executor → verifier |
| L2 | 跨專案整合:ArceOS 開機、NPU 模型(`ai-demo`、`ai-demo-hw`、`ai-irq-demo`) | executor → verifier |
| L3 | 驗收(`spec.md` §12、`roadmap.md` Gate) | verifier/reviewer |
| L4 | 實機(x86_64 主機板、ARM 開發板) | Human |
| L5 | 發布(tag、Secure Boot 簽章) | Human |

## 指令、範圍與限制

| 指令 | Scope | Timeout | Retry |
|---|---|---|---|
| `make all` | 寫 `build/` | 2 分 | 不需 |
| `make lint` | 唯讀(需 shellcheck) | 1 分 | 不需 |
| `make test` | 寫 `build/`、覆寫 `qemu/esp/loader/loader.conf` | 5 分 | 不需 |
| `make ai-demo` | 需 `AEROTENSOR_ARCEOS`;會建 ArceOS 並覆寫 ESP | 10 分 | 不需 |
| `make ai-demo-hw` | 需 `QEMU_NPU`、`AEROTENSOR_ARCEOS` | 10 分 | 不需 |
| `make ai-irq-demo` | 需 `QEMU_NPU`、`AEROTENSOR_ARCEOS` | 10 分 | 不需 |
| `make npu-qemu` | 寫 `build/qemu-npu`;第一次約 15 分(有快取則增量) | 30 分 | 可(增量) |
| `make clean` | 刪 `build/` | 1 分 | 不需 |

聚合指令(已在 `Makefile`):

```bash
make verify    # all + lint + test
```

跨專案驗證(需另一個 repo):

```bash
make npu-qemu
make ai-demo
make ai-demo-hw QEMU_NPU=$PWD/build/qemu-npu/qemu-src/build/qemu-system-aarch64
make ai-irq-demo QEMU_NPU=$PWD/build/qemu-npu/qemu-src/build/qemu-system-aarch64
```

CI(`.github/workflows/ci.yml`)含三個 job:`build-and-test`、`ai-demo`、`ai-demo-hw`。CI 的 aerotensorg1 版本固定於 `AEROTENSOR_REV`。

## V1:計畫檢查清單

- [ ] 對應 FR 編號(`spec.md` §5)
- [ ] 範圍與檔案清單明確
- [ ] 每一步都有驗證指令
- [ ] 風險與回滾方式
- [ ] 不違反架構不變量(見 `AGENTS.md`)

## V2:成果檢查清單

- [ ] diff 符合 spec,且只動計畫內的範圍
- [ ] 失敗情境先被重現(或說明為何不可)
- [ ] `make all`、`make lint`、`make test` 綠燈
- [ ] 動到跨專案路徑時,`ai-demo`/`ai-demo-hw`/`ai-irq-demo` 對應項綠燈
- [ ] 沒有弱化測試、跳過 Gate、或重跑到過
- [ ] `roadmap.md` 進度記錄更新
- [ ] 雙架構一致(x86_64 與 AArch64 都建置;平台差異只在 `src/arch/`)

## FR 矩陣(spec §5)

狀態以 `roadmap.md` 為準;這裡只追蹤「證據在哪」。

| FR | 內容 | 證據 | 狀態 |
|---|---|---|---|
| FR-BOOT-01 | 掃描 ESP 列出開機項目 | M3 demo、選單 | ✅ |
| FR-BOOT-02 | 文字選單、上下鍵、Enter | `make test` marker | ✅ |
| FR-BOOT-03 | 讀 `loader.conf` | M4、`assets/loader/loader.conf` | ✅ |
| FR-BOOT-04 | Linux EFI stub | 真實 Alpine kernel(雙架構) | ✅ |
| FR-BOOT-05 | 自製 OS ELF + `ExitBootServices` | test OS、ArceOS(雙架構) | ✅ |
| FR-BOOT-06 | 載入失敗回選單 | roadmap M4 | ✅ |
| FR-BOOT-07 | 倒數自動開機 | `timeout`/`default` | ✅ |
| FR-FS-01 | 開啟 ESP 檔案 | M3 | ✅ |
| FR-FS-02 | 目錄列舉 | M3 | ✅ |
| FR-MEM-01 | Pool/Page 配置 | M3 | ✅ |
| FR-MEM-02 | memory map 傳給 OS | M4 boot info | ✅ |
| FR-IO-01 | 文字輸出(ConOut) | M1 | ✅ |
| FR-IO-02 | 鍵盤輸入 | M4 | ✅ |
| FR-IO-03 | 清畫面/游標 | M3 | ✅ |
| FR-IO-04 | GOP 圖形輸出 | 未實作(M5 圖形選單相關) | ❌ |
| FR-ERR-01 | 找不到 ESP/檔案的錯誤 | M4 | ✅ |
| FR-ERR-02 | 格式錯誤不崩潰 | M4 | ✅ |
| FR-ERR-03 | `ExitBootServices` 重試 | M4 | ✅ |

## 里程碑 Gate

- M1–M4:完成;細節與勾選狀態見 `roadmap.md`。
- M2:CI 三個 job 在 GitHub 綠燈。
- M5(選配):未開始(Secure Boot、圖形選單、網路開機)。
- 跨專案延伸:ArceOS 雙架構開機、AeroTensor NPU 模型(GEMM/IRQ/async CQE)完成。

## 已知缺口

- 實機驗證(只有 QEMU/OVMF/AAVMF)。
- Secure Boot 簽章(M5)。
- GOP 圖形輸出與圖形選單(M5)。
- 網路開機(M5)。
- 自訂 QEMU 只存在本機建置,不在 repo;CI 以 `AEROTENSOR_REV` 固定 ArceOS 版本。
- 第三方限制會擋路(例如 axplat 的 16 個記憶體區域上限,已於 2026-12-22 修正)。

## 更新規則

- 每次任務完成後更新對應列。
- 新增自動化證據時,附上檔案路徑或指令。
- 狀態與 `roadmap.md` 衝突時,以 `roadmap.md` 為準並回頭修正本表。
