# funuefi — Roadmap 與實作清單

- **版本**: v0.1
- **日期**: 2026-12-21
- **對應規格**: [spec.md](./spec.md)

---

## 使用方式

- 以里程碑(M1–M5)依序推進,每個里程碑都有 **驗收條件 (Gate)**,未通過不進入下一階段。
- 任務以 `- [ ]` 勾選;完成後改為 `- [x]`。
- **任何動作完成後都要在「進度記錄」留下一筆紀錄**(依使用者要求):日期、變更、驗證結果、決策、已知事項。
- 標記說明:`[M]` 必要、`[S]` 次要、`[C]` 加分。

---

## 里程碑總覽

| 里程碑 | 主題 | 產出 |
| --- | --- | --- |
| M1 | 雙架構 hello world + QEMU 測試 | 可開機的 `BOOTX64.EFI` / `BOOTAA64.EFI` |
| M2 | 建置與 CI 完善 | 雙架構 CI 綠燈 |
| M3 | UEFI 服務層 | 記憶體、檔案系統、GOP、事件 |
| M4 | Loader | 選單、Linux EFI stub、自製 OS ELF boot |
| M5 | 選配 | Secure Boot、圖形選單、網路開機 |
| Backlog | 未來功能 | 實機支援、更多檔案系統等 |

---

## M1 — 雙架構 hello world + QEMU 測試

**目標**:x86_64 與 AArch64 都能在 QEMU 載入並輸出 hello。

**狀態**:✅ 雙架構完成(2026-12-21)

- [x] 建立專案結構(`src`、`build`、`qemu`、`ci`、`docs`)
- [x] 取得 EDK2 MdePkg headers(sparse clone,不入版控)
- [x] x86_64 入口組語(MS x64 ABI、shadow space、16-byte 對齊)
- [x] AArch64 入口組語(AAPCS64、保留 x29/x30)
- [x] `efi_main` hello world(`ConOut->OutputString`)
- [x] freestanding `memcpy`/`memset`/`memmove`/`memcmp`
- [x] Makefile(clang cross target + `lld-link`,PE32+/Subsystem 10)
- [x] QEMU 啟動腳本(OVMF / AAVMF、vvfat ESP)
- [x] CI workflow(ubuntu-24.04,雙架構 QEMU 測試)
- [x] 專案 git repo 與初始 commit
- [x] `docs/ABI.md` 技術筆記

**Gate M1**

- [x] x86_64:QEMU/OVMF serial 出現 `funuefi: Hello from x86_64 UEFI!`
- [x] AArch64:QEMU/AAVMF serial 出現 `funuefi: Hello from aarch64 UEFI!`
- [x] 兩個映像皆為 PE32+、Subsystem 10(EFI application)
- [x] `make clean && make all` 後可重建並通過測試

---

## M2 — 建置與 CI 完善

**目標**:讓 CI 成為可信賴的品質關卡。

- [x] CI 在 GitHub 實際跑過並綠燈(雙架構)
- [x] 加入 `shellcheck`(`make lint` + CI)
- [x] 建置產物上傳(artifact)
- [x] README 補上 CI 狀態徽章
- [x] 版本號機制(`funuefi <version> (git <rev>)` 於開機時輸出)

**Gate M2**

- [x] push 後 GitHub Actions 雙架構測試通過(run `50821648632`)
- [x] 任一架構失敗時 CI 會阻擋(同一 job 任一步驟失敗即失敗;run `50821230083` 已示範)

---

## M3 — UEFI 服務層

**目標**:建立 loader 需要的系統服務抽象。

- [x] `lib/console.c`:ConOut 包裝(Print、Clear、游標)
- [x] `lib/mem.c`:`AllocatePool`/`FreePool`/`AllocatePages` 包裝
- [x] `lib/file.c`:SimpleFileSystem 開檔、讀檔、列目錄
- [x] `lib/event.c`:Timer/Event 包裝(Stall、按鍵等待、逾時)
- [ ] `lib/gfx.c`(選配):GOP 文字渲染

**Gate M3**

- [x] 可在 ESP 上列出目錄、讀取任意檔案並輸出內容
- [ ] 記憶體配置/釋放無洩漏(可用 QEMU 觀察;尚未量測)

---

## M4 — Loader

**目標**:真正的開機載入流程。

- [x] 選單(`ConIn` 鍵盤操作)
- [x] 設定檔解析(`\loader\loader.conf`:timeout / default)
- [x] Linux kernel 載入(`LoadImage` + `StartImage`,EFI stub;以測試 stub 驗證)
- [x] 真實 Linux kernel 開機驗證(Alpine netboot kernel,雙架構)
- [x] 自製 OS backend:ELF 載入、memory map、`ExitBootServices`、跳轉(參考 `aerotensorg1/arceos`)
- [x] `ExitBootServices` 失敗重試流程
- [x] 錯誤處理與回選單
- [x] 選單項目由設定檔定義(`[entry]` 區塊)
- [x] high-half ELF(`load_offset`:載入/entry 使用物理位址)
- [x] ArceOS AArch64 helloworld 開機成功(`bootarg = fdt`,AAVMF 無 FDT table 時傳 0)
- [x] ArceOS x86_64 Multiboot1 handoff(進入 kernel,自有 GDT/IDT/CR3)
- [x] ArceOS x86_64 helloworld 輸出可見

**Gate M4**

- [x] QEMU 上可從選單載入 Linux kernel 並開機(真實 Alpine kernel 雙架構)
- [x] QEMU 上可載入自製 test OS 並取得控制權(可印字)
- [x] 失敗路徑(檔案不存在、錯誤格式)不崩潰,回到選單
- [x] AArch64 可開機 ArceOS(`Hello, world!`)

---

## M5(選配) — 進階功能

- [ ] Secure Boot 簽章(`sbsign` 等工具鏈)
- [ ] 圖形化選單(GOP + 字型)
- [ ] 網路開機(PXE / HTTP Boot)

---

## Backlog

- [ ] 實機支援(x86_64 主機板、ARM 開發板)
- [ ] 更多檔案系統(ext4 讀取等)
- [ ] 設定檔 schema 與驗證
- [ ] 多語言選單
- [ ] 開機倒數與上次成功開機記憶(NVRAM)
- [x] 推送 aerotensorg1 `e177d1a`(aerotensor-soc 裝置修正)到遠端
- [x] QEMU NPU 模型:SQE 解析、tile doorbell/status 與 GEMM 引擎
- [x] 以 HBU reduction 路徑驗證 NPU 中斷
- [x] 自訂 QEMU 建置自動化(`make npu-qemu`)與 CI 硬體 demo job
- [x] NPU 模型:非同步完成(CQE 中斷驅動)
- [x] NPU 模型:多 tile 平行與 barrier 同步 ← **認領(nano, O1,SELF-CHECK PASS)**
- [x] NPU 模型:SMMUv3 位址轉換 ← **認領(nano, O2,SELF-CHECK PASS)**
- [ ] NPU 模型:效能 / cycle 模型(目前 cycle_count 為粗估) ← **認領(nano, O3)**
- [ ] GICv3 ITS / MSI 中斷路徑(目前為 GICv2 SPI) ← **認領(nano, O4)**

---

## 風險追蹤

| # | 風險 | 影響里程碑 | 對策 | 狀態 |
| --- | --- | --- | --- | --- |
| R1 | x86_64 ABI 細節(對齊、shadow space) | M1 | 入口組語處理;已通過 QEMU 驗證 | 已驗證 |
| R2 | 本機無 ARM QEMU/韌體 | M1 | 以使用者權限解壓 .deb 至 `~/.local/share/funuefi/arm-tools`;已通過測試 | 已驗證 |
| R3 | PE 重定位 | M1 | position-independent;檢查 `.reloc` | 已驗證(無需重定位) |
| R4 | Linux EFI stub 版本差異 | M4 | 錯誤碼顯示、多 kernel 測試 | 待處理 |
| R5 | `ExitBootServices` race | M4 | 重取 memory map key 重試 | 待處理 |

---

## 進度記錄

### 2026-12-24 — O2:SMMUv3 位址轉換 ✅(SELF-CHECK PASS, same model)

| 項目 | 內容 |
|---|---|
| 里程碑 | M4 延伸(nano O2) |
| 驗證 | `ai-demo-hw` PASS:`SMMU: enabled, faults=0`;`ai-tile-demo`、`ai-irq-demo`、`ai-demo`、`make verify` 無回歸 |
| 回報格式 | nanoharness:self-check,非獨立 verifier/reviewer |

**變更**

- `aerotensor_soc.c`:`REG_SMMU_ENABLE/TABLE/FAULT/IOVA_BASE`、2 MiB 頁表轉換(套用到 SQ/CQ 與 SQE A/B/C)、`MemoryRegionOps.impl.max_access_size = 8`(讓 64-bit 暫存器不被拆寫)。
- `axcompute/device.rs`:`enable_smmu()`、`smmu_faults()`。
- `axcompute/queue.rs`:靜態 2 MiB identity 頁表;guest 只把頁表根與 IOVA base 以實體寫入,其餘維持 IOVA。
- `ai-gemm-demo`:印出 `SMMU: enabled, faults=N`;smoke-test 加上該 marker。

**診斷**

- QEMU 預設 `impl.max_access_size = 4`,把 8-byte 寫拆成兩次 4-byte,`IOVA_BASE` 高 32 位元(`0xffff0000`)落在 `0x13c` 被忽略 → fault。設定 `.impl` 後修正。

**Minor**

- 頁表覆蓋 1024 × 2 MiB = 2 GiB;超出需擴表(留給實機/O3)。

### 2026-12-24 — O1:多 tile 平行與 barrier 同步 ✅(SELF-CHECK PASS, same model)

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M4 延伸(nano O1) |
| 驗證 | `make ai-tile-demo QEMU_NPU=...` PASS(本機與 CI);4 tile CQE、4 completion IRQ、barrier released;`make ai-demo-hw`/`ai-irq-demo`/`make verify` 無回歸 |
| 回報格式 | nanoharness:self-check,非獨立 verifier/reviewer |

**變更**

- `aerotensor_soc.c`:per-tile 提交計數、自由遞增 CQE 計數、`REG_HBU_BARRIER_EPOCH`、barrier 完成 IRQ。
- `axcompute/device.rs`:`barrier_arrive(tile_id, total_nodes)`。
- `aerotensorg1/arceos/examples/ai-multi-tile-demo`:4 tile GEMM + barrier 同步。
- funuefi:`ai-tile-image`/`ai-tile-demo`、`assets/test/loader-mtile.conf`、smoke-test `aarch64:mtile`。

**診斷**

- 最後一個 tile 觸發 reduction 時會清 `status_mask`,原本只輪詢 status bit 會死等;改為等待 status bit **或** `barrier_epoch` 遞增。

**Minor(留給 O3)**

- GEMM 仍在 QEMU 主執行緒依 doorbell 順序計算;「平行」是 per-tile 狀態與 barrier 語義,非多執行緒時序模型。

### 2026-12-24 — nanoharness 認領四項 NPU 模型工作(Pass 1 完成)

| # | Outcome | 帽子 | 驗收 | 狀態 |
|---|---|---|---|---|
| O1 | 多 tile 平行與 barrier 同步 | executor | self-V2 + self-review | SELF-CHECK PASS (same model) |
| O2 | SMMUv3 位址轉換 | executor | self-V2 + self-review | SELF-CHECK PASS (same model) |
| O3 | 效能 / cycle 模型 | executor | self-V2 + self-review | pending |
| O4 | GICv3 ITS / MSI | executor | self-V2 + self-review | pending |

- 模式:nano(單模型、三頂帽子、不派 subagent);PASS 標記為 `SELF-CHECK PASS (same model)`。
- Gate V1:每項有 QEMU marker 驗證、順序與檔案範圍明確、不違反 `AGENTS.md`、push 列 Human gate。
- 一次一個任務;O1 先做,完成 Pass 3 Check 後再進 O2。

### 2026-12-23 — Harness 導入(microharness + nanoharness)✅

| 項目 | 內容 |
| --- | --- |
| 里程碑 | 流程(M2 延伸) |
| 驗證 | `make verify` PASS(建置雙架構 + shellcheck + 4 個 QEMU smoke test) |
| 參考 | funthumbnail 的 `harness/`(依 funuefi 的 C/UEFI/QEMU 型態改寫,非照抄) |

**變更**

- `harness/`:README(指揮鏈、工作循環)、roles、verification(證據階梯、FR 矩陣)、model-routing、task-prompts、nanoharness、plan(導入計畫與決策 D1–D5)。
- `AGENTS.md`:agent 入口,含常用指令與架構不變量。
- `Makefile`:`make verify` = `all + lint + test`。

**已知事項**

- `.opencode/agents/`、`opencode.jsonc` 權限與 skills 尚未建立(見 `harness/plan.md` 後續)。
- 本機未安裝 shellcheck,`make lint` 會 SKIP;CI 有安裝並通過。

### 2026-12-23 — Review PR #1 合併:CI / 建置 / 測試硬化 ✅

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M2(CI)延伸 |
| 驗證 | PR checks 全綠(`build-and-test`、`ai-demo`、`ai-demo-hw`) |
| 來源 | PR #1 `chore/review-npu-ci-fixes`(已合併) |

**變更**

- 新增 composite action `.github/actions/setup-aerotensor`:以固定 SHA checkout aerotensorg1、安裝相依與 Rust、取 EDK2 headers、建置 `BOOTAA64.EFI`。
- CI 使用的 aerotensorg1 版本由 `AEROTENSOR_REV` 固定,可重現。
- `qemu/run-aarch64.sh` 與 smoke test 支援 `QEMU_BIN`,取代在 PATH 前插目錄。
- Makefile 以 `build-arceos-image` / `run-npu-smoke` 去除重複。
- smoke test marker 加嚴(如 `Output verification PASSED: C[0..256] = 32.0`)。
- `scripts/build-npu-qemu.sh`:multiarch 路徑、pixman 路徑提前設定、patch anchor 找不到時明確失敗。
- `make lint` 納入 `scripts/*.sh`。

**審查結論**

- 無阻擋性問題;本機確認 `make npu-qemu` 可運作、shellcheck 對所有 script 通過。

### 2026-12-22 — NPU 非同步完成:CQE 中斷驅動 ✅

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M4 延伸(NPU async CQE) |
| 驗證 | `make ai-demo-hw` PASS:`Completion IRQs: 1`;`wait_complete` 以 `wfe` 等待,不再 busy-wait |
| 回歸 | `make ai-demo`(軟體)、`make ai-irq-demo`(HBU IRQ)皆 PASS |

**變更**

- 裝置:GEMM 完成並寫入 CQE 後拉高 tile IRQ;讀取 `STATUS` 應答。
- axcompute:16 個 tile IRQ handler(讀 `STATUS` 應答、遞增完成計數)、`wait_complete`/`is_token_done`/`poll_cqe` 改用中斷發布的計數、硬體模式 `push_sqe` 立即返回。
- funuefi:aigemm 以 `FEATURES=irq` 建置;`aigemm-hw` marker 加上 `Completion IRQs: 1`。

**已知事項**

- IRQ handler 以全域原子計數發布 CQE;多 tile 平行仍需 per-tile 狀態。

### 2026-12-22 — 項目 2:NPU GEMM 引擎模型,GEMM 在裝置上執行 ✅

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M4 延伸(NPU GEMM) |
| 驗證 | `make ai-demo-hw` PASS:`Compute path: AeroTensor hardware`,`Output verification PASSED`,guest 端軟體 GEMM 未執行 |
| 回歸 | `make ai-demo`(軟體路徑)、`make ai-irq-demo`(HBU IRQ)仍 PASS |

**變更**

- `aerotensorg1/qemu/hw/misc/aerotensor_soc.c`:新增 SQ/CQ 基底、深度、magic 暫存器與 tile doorbell/status;SQE 解析、FP16 GEMM(含 ReLU)、CQE 回寫(DMA)。
- `aerotensorg1/arceos/modules/axcompute`:偵測裝置 magic、設定隊列基底、SQE 位址轉實體位址、等待裝置完成;無裝置時維持軟體路徑。
- `ai-gemm-demo`:輸出 `Compute path: AeroTensor hardware` / `software emulation`。
- funuefi:smoke-test 新增 `aarch64:aigemm-hw`,`ai-demo-hw` 改用它;CI 新增 `ai-demo-hw` job(建置自訂 QEMU、跑硬體與中斷 demo,快取 `build/qemu-npu`)。

### 2026-12-22 — 項目 3:HBU 中斷經 GIC 送達並被 guest 處理 ✅

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M4 延伸(NPU IRQ) |
| 驗證 | `make ai-irq-demo QEMU_NPU=...` PASS;guest 收到 IRQ,`reduce_cmd = 0x40000000`,handler 應答後 `status_mask = 0` |
| 文件 | `docs/a2-npu-qemu.md`(HBU 中斷驗證一節) |

**變更**

- `aerotensorg1/qemu/hw/misc/aerotensor_soc.c`:IRQ 改為保持電平、讀 `STATUS_MASK` 應答;移除脈衝式觸發。
- `aerotensorg1/arceos/examples/ai-npu-irq-demo`:新增,註冊 GIC SPI handler、觸發 HBU reduction、檢查完成位元。
- funuefi:`ai-irq-image` / `ai-irq-demo` target、`assets/test/loader-npuirq.conf`、smoke-test `aarch64:npuirq`。

**發現**

- QEMU virt platform bus 的 IRQ 從 SPI 112 起 → tile 0 = GIC ID 144(G1 晶片規劃為 SPI 64–79,兩者不同)。
- GIC 對 level-triggered SPI 不保留短脈衝,裝置需保持電平直到 guest 應答。
- TCG 下 virt 為 GICv2,guest 需以 `FEATURES=irq` 建置。

### 2026-12-22 — 項目 4+1:QEMU 建置自動化,裝置修正已推送 ✅

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M4 延伸(A2 收尾) |
| 驗證 | `make npu-qemu` 從零建置成功;`e177d1a` 已推上 aerotensorg1 |
| 產物 | `scripts/build-npu-qemu.sh`(QEMU clone、本機相依、裝置接入、configure、編譯) |

### 2026-12-22 — A2:自訂 QEMU NPU 裝置,doorbell 到達裝置 ✅

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M4 延伸(AI demo / A2) |
| 驗證 | 自訂 `qemu-system-aarch64` 9.2.0 含 `aerotensor-soc`;`make ai-demo-hw` PASS;guest doorbell 寫入到達裝置 |
| 證據 | `aerotensor-soc: write offset=0x100004 value=0x1`(`-d guest_errors`) |
| 文件 | `docs/a2-npu-qemu.md`(逐項指令) |

**變更**

- QEMU v9.2.0(本機建置,不入版控):`hw/misc/meson.build` 加入裝置;`hw/arm/virt.c` 加入 dynamic sysbus 允許清單;`hw/core/sysbus-fdt.c` 加入 `no_fdt_node` binding。
- aerotensorg1 `qemu/hw/misc/aerotensor_soc.c`:`addr` property + `sysbus_mmio_map`、`user_creatable`、未建模暫存器的 guest-error log。
- funuefi:`ai-demo-image` / `ai-demo-hw` target(`QEMU_NPU=`)、`ci/smoke-test.sh` 支援 `QEMU_ARGS`。

**已知事項**

- 裝置只建模 HBU 暫存器;GEMM 仍為 axcompute 軟體模擬,硬體矩陣引擎尚未建模。

### 2026-12-22 — Phase A:funuefi → AeroTensor-G1 ArceOS 完整鏈路 ✅

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M4 延伸(AI demo) |
| 驗證 | `make ai-demo` PASS:aigemm 在 AArch64 QEMU 開機,GEMM 輸出驗證通過(`C[0..256] = 32.0`);GitHub Actions `ai-demo` job 綠燈(run `50965577011`) |
| 證據 | `docs/logs/aigemm-aarch64.txt`、`docs/images/aigemm-aarch64.png` |

**變更(funuefi)**

- `make ai-demo`:建 AeroTensor ArceOS(ai-gemm-demo)→ 放入 ESP → funuefi 開機 → marker 檢查。
- `assets/test/loader-aigemm.conf`(`bootarg = fdt`、`load_offset = 0xffff000000000000`)。
- `ci/smoke-test.sh`:新增 `aarch64:aigemm` 模式;marker 改用固定字串比對(`grep -F`)。
- CI 新增 `ai-demo` job(clone aerotensorg1、安裝 Rust toolchain 與 `cargo-axplat`)。

**變更(aerotensorg1/arceos `examples/ai-gemm-demo`)**

- 補 `extern crate axstd`:否則 axruntime/entry 被 linker GC,ELF 為空。
- 移除自訂 `#[panic_handler]`(與 axruntime 的 lang item 衝突)。
- 直接寫 PL011 實體位址 `0x09000000` 改走 axstd console(高半區沒有 identity mapping,原本會 Data Abort)。
- 移除 syscon poweroff,改為 `main` 返回後由 ArceOS 關機。

**已知事項**

- NPU 運算目前走 axcompute 的軟體模擬(`process_in_flight`);自訂 QEMU `aerotensor-soc` 尚未建置,硬體路徑未驗證。

### 2026-12-21 — ArceOS x86_64 開機畫面圖(文件)

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M4(文件) |
| 變更 | `docs/images/arceos-x86_64-hello.png`:真實 serial 輸出渲染成終端機樣式,README「驗證畫面」引用 |
| 驗證 | 圖中文字取自實際開機 log,未修改內容 |

### 2026-12-21 — Repo 推上 GitHub,CI 雙架構綠燈 ✅(M2 完成)

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M2 |
| 變更 | `origin` = https://github.com/tony126051/funuefi;首次 push |
| CI | 第一次 run `50821230083` 在 `make lint` 失敗;修正後 run `50821648632` 全綠 |
| 修正 | `ci/smoke-test.sh`:`qemu=qemu-system-x86_64` → `qemu="qemu-system-$arch"`(值相同,避開 shellcheck 0.9.0 的 SC2100 誤判) |
| 其他 | README 加上 CI badge |

### 2026-12-21 — ArceOS x86_64 helloworld 由 funuefi 開機成功 ✅

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M4(ArceOS x86_64) |
| 驗證 | serial 出現 `Hello, world!`,guest 正常關機(QEMU exit 0) |
| 根因 | Multiboot mmap 碎片過多,超過 axplat-x86-pc 的 `MAX_REGIONS = 16` |

**根因分析**

- axplat-x86-pc `mem::init` 把 mmap 中所有 available 區域 push 進 `heapless::Vec<_, 16>`;UEFI 512M 記憶體地圖轉出 114 筆 available 區域,第 17 筆 `push().unwrap()` panic。
- panic 訊息不可見:發生在 log 初始化之前(`error!` 無 logger),且 `system_off`(port 0x604)立即關機,UART FIFO 未送出的位元組全部遺失;serial 只看到最前面的 `TSC frequency: 4000 MHz`。
- 另一發現:原始 UEFI 地圖超過 `FUNUEFI_MULTIBOOT_MAX_MMAP`(128)筆而被截斷,尾端記憶體會漏掉。

**修正**

- `src/loader/multiboot.c`:輸出 mmap 時合併相鄰同類型區域。合併後 128 筆 → 21 筆,available 114 筆 → 9 筆(≤ 16)。截斷上限如今作用於合併後的筆數。

**診斷方法**

- gdb 硬體斷點:斷在 `system_off` 時呼叫堆疊在 `main` 之前;斷在 `main` 則從未命中。
- 在 `init_early` 讀取 Multiboot info 並 dump mmap(`rsi` = info 指標),確認 flags=0x245、mmap 128 筆、available 114 筆。
- 驗證:ArceOS helloworld 重建後在 funuefi 下開機,`Hello, world!` 出現;funuefi `make test` 四項(雙架構 linux/elf smoke test)全數 PASS。

### 2026-12-21 — ArceOS x86_64:kernel 完整初始化,輸出未見(調查中)

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M4(ArceOS x86_64) |
| 現狀 | ArceOS 在 funuefi 下完成初始化,`rust_main` 執行到結尾(`system_off`) |
| 證據 | gdbstub backtrace:`#0 system_off()`;monitor:GDT/IDT/CR3 皆為 ArceOS 自有;serial 有 `TSC frequency: 4000 MHz` |
| 未解 | `Hello, world!` 與自加的裸 COM1 marker 都沒出現在 serial |

**調查紀錄**

- 在 helloworld `main` 暫時加入裸 COM1 輸出(`out dx, al`),確認 ELF 內有 52 個 `out` 指令;原始檔備份於 `/tmp/opencode/helloworld-main.rs.bak`。
- Cargo 第一次沒有重建(只有 `cp` 更新 mtime);`touch` 後確認出現 `Compiling arceos-helloworld`。
- Multiboot mmap 改為把 kernel 載入區間也標成 reserved(避免 kernel 重用自身映像);問題仍在。
- 原生 QEMU multiboot 在此環境無法啟動(`fread() failed`),無法做基準比較。

**目前假設**

- `main` 已執行且返回(才會走到 `system_off`),問題縮小到「main 內的輸出為何不可見」。
- 待確認:COM1 是否在後期被重新設定、marker 是否被編譯到實際執行路徑、或以其他 marker(非 console)驗證。

### 2026-12-21 — Multiboot1 handoff(x86_64):ArceOS 進入 kernel

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M4(ArceOS x86_64) |
| 驗證 | serial 出現 `TSC frequency: 4000 MHz`;monitor 顯示 ArceOS 自有 GDT/IDT/CR3、CPU 在 idle `HLT` |
| Commit | `eb4d943` |

**實作**

- `bootarg = multiboot`:ELF backend 建 Multiboot1 info(mmap、mem_lower/upper、boot loader name)。
- `src/arch/x86_64/multiboot.S`:64-bit → 32-bit protected mode trampoline(依序清 `CR0.PG`、`EFER.LME`、`CR4.PAE`),`EAX=0x2BADB002`、`EBX=info`。
- info/mmap 緩衝區在 UEFI memory map 中標為 reserved,避免被目標 kernel 覆寫。

**診斷**

- ArceOS x86_64 ELF 為 high-half(`_start = 0xffff800000200000`),以 `load_offset = 0xffff800000000000` 載入至 `0x200000`。
- Multiboot header flags `0x10002`(memory info + a.out kludge),entry `0x200000`。
- 原生 QEMU multiboot 在此環境無法啟動(`fread() failed`),無法做基準比較。

**已知事項**

- `Hello, world!` 尚未出現在 serial;CPU 最後進入 ArceOS idle。可能是 console 或 task 排程問題。
- 需要額外 marker 才能確認 helloworld app 是否執行。

### 2026-12-21 — ArceOS AArch64 由 funuefi 開機成功 ✅

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M4(high-half / ArceOS handoff) |
| 驗證 | serial 在 `ExitBootServices` 後出現 `Hello, world!` |
| 設定 | `load_offset = 0xffff000000000000`、`bootarg = fdt` |
| Commit | `c20291e`(`load_offset`) |

**過程**

- ArceOS ELF 為 high-half(`_start = 0xffff000040200000`,`p_paddr = p_vaddr`)。
- 先嘗試 identity-mapped 重建(`kernel-base-vaddr = 0x40200000`)→ 開 MMU 後存取 UART `0x09000044` 發生 Data Abort(`ESR 0x96000044`,translation fault);推測與 ArceOS 的 TTBR0/TTBR1 假設衝突。
- 改為在 funuefi 實作 `load_offset`:segment 與 entry 都減去 offset → 載入至 `0x40200000`、跳到物理 entry,由 ArceOS 自行建立 high-half page table。
- `bootarg = fdt`:AAVMF 沒有 FDT configuration table,找不到時傳 0;ArceOS 仍可正常開機。

**環境變更**

- 在 `aerotensorg1/arceos` 建置(Rust nightly、`cargo-axplat` 安裝至 `~/.cargo/bin`)。
- 曾建立 `configs/custom/aarch64-qemu-virt-identity.toml`(identity 實驗用;最終成功的是原始 high-half 設定)。
- arceos `target/`、`.axconfig.toml`、`examples/helloworld/*.elf|.bin` 為建置產物(不入 funuefi 版控)。

**變更**

- `config`:`load_offset`(支援 hex)。
- `elf_boot`:載入位址與 entry 套用 offset。
- `qemu/run-aarch64.sh`:`QEMU_CPU` 可覆寫(ArceOS 使用 `cortex-a72`)。

**已知事項**

- AAVMF 不提供 FDT table,`x0` 目前是 0(不是 DTB)。
- ArceOS x86_64 需要 multiboot handoff,尚未支援。

### 2026-12-21 — M4 真實 Linux kernel 驗證 + 失敗回選單(雙架構 ✅)

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M4 |
| 驗證 | Alpine netboot `vmlinuz-virt`(x86_64 13MB、aarch64 11MB,下載到 `/tmp`,不入版控)於兩個架構開機成功;`make test` 4 模式 PASS |
| Commit | `1c0c48d` |

**過程**

- 本機 `/boot/vmlinuz-*` 大多無讀取權限;找到可讀的 6.14 後仍無 serial 輸出。
- 以 QEMU monitor(`info registers`)觀察:RIP 在高位址 `ffffffff...`、`CR3` 已載入、CPL=0 → kernel 其實已進入 high-half 執行。
- 查 Linux `efi_convert_cmdline`:LoadOptions 是 UCS-2 字串,沒有 4-byte 長度前綴;移除前綴後 `console=` / `earlycon=` 生效。

**驗證輸出**

- x86_64:`Linux version 7.3.9-0-virt ...`、`earlycon: uart8250 I/O:0x3f8`、`Kernel panic - not syncing: VFS: Unable to mount root fs`(無 initrd/rootfs,預期)。
- aarch64:`earlycon: pl11 MMIO:0x09000000`、同樣的 VFS panic。

**失敗回選單**

- `path = \kernel\missing.efi` → `boot returned: 800000000000000e` → `boot failed, returning to menu`;第二次選單不倒數。

**已知事項**

- Kernel 映像不進版控;需要時重新下載並放到 ESP。
- 完整 Linux 使用者空間開機(initrd/rootfs)不在 M4 範圍。

### 2026-12-21 — M4 ELF64 backend + ExitBootServices(雙架構 ✅)

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M4(自製 OS backend) |
| 參考 | `aerotensorg1/arceos`(ELF 佈局概念;該 snapshot 為 QEMU `-kernel`,無 UEFI boot path) |
| 驗證 | `make test` 4 種模式 PASS(x86_64/aarch64 × linux/elf,約 30 秒) |
| Commit | `4b34b51` |

**變更**

- `include/funuefi/bootinfo.h`:OS handoff 結構(magic/version/memory map/ACPI RSDP/FDT)。
- `src/loader/elf_boot.c`:ELF64 `ET_EXEC` 驗證與 `PT_LOAD` 載入(`p_paddr` 優先,否則 `p_vaddr`);整段 page span 一次 `AllocateAddress`,避免 segment 共用頁面衝突;`ExitBootServices` 重試(memory map key 更新)。
- `src/arch/{x86_64,aarch64}/jump.S`:跳轉 trampoline(x86_64 `RDI`、AArch64 `X0` = boot info)。
- `test/test_os.c` + linker scripts:bare-metal test OS,直接寫 serial(COM1 / PL011),驗證 `ExitBootServices` 後取得控制權與 boot info。
- `assets/test/loader-elf.conf`;`ci/smoke-test.sh` 增加 `linux|elf` 模式,並在 marker 出現後立即停止 QEMU。
- `.NOTPARALLEL`:測試共用 `qemu/esp`。

**驗證輸出**

- x86_64:`entry 10000000` → `test OS running after ExitBootServices`、`boot info OK, mmap size=0x1830 rsdp=...`
- aarch64:`entry 48000000` → 同上,`mmap size=0x630`

**已知事項**

- 僅支援 `ET_EXEC`、無 relocation;entry 必須可在 identity mapping 下執行(high-half kernel 需 OS 自行建立 MMU)。
- 測試 OS 結束後停在迴圈,由煙霧測試偵測 marker 後終止 QEMU。
- 平行執行多個測試會共用 ESP(曾因此讓 x86 讀到 ARM 的 testos.elf);已加 `.NOTPARALLEL`,跨 make process 仍需自行避免。

### 2026-12-21 — M4 Linux EFI stub backend(機制 ✅,真實 kernel 待驗)

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M4(Linux backend) |
| 驗證 | `make test` 雙架構 PASS:選單 → `Loading \kernel\vmlinuz` → `test kernel stub running` → `kernel returned: 0` |
| Commit | `2d539fa` |

**變更**

- `include/funuefi/loader.h`、`src/loader/loader.c`(backend dispatch)、`src/loader/linux_efi.c`。
- `config`:支援 `[entry]` 區塊(`id`/`title`/`loader`/`path`/`options`),自動補預設 title/loader 並丟棄不完整 entry。
- `src/lib/{string,guids}.c`:CHAR16 字串工具與 protocol GUID 定義(原本 GUID 在 `file.c`)。
- `src/main.c`:選單由 config entries + 內建動作(services/reboot/shutdown)組成;boot dispatch。
- `test/kernel_stub.c` + Makefile:建置 `kernel_stub_{x86_64,aarch64}.efi`,測試時放到 `\kernel\vmlinuz`。
- `assets/loader/loader.conf`:加入 linux entry 範例。
- 煙霧測試新增 `test kernel stub running` marker。
- 修正:AArch64 連結 `__chkstk` 未定義(大堆疊框)→ 大型結構改 static。

**已知事項**

- 本機 `/boot/vmlinuz-*` 無讀取權限,無法用真實 Linux kernel 驗證;x86 LoadOptions 的 4-byte 長度前綴依 Linux EFI stub 慣例實作。
- ELF backend 尚未實作;將參考 `aerotensorg1/arceos`。

### 2026-12-21 — M4 選單完成(雙架構 ✅)

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M4(選單 + `loader.conf` 解析) |
| 驗證 | `make test` 雙架構 PASS;手動送入「↓ + Enter」→ `M4 menu selected reboot (1)` |
| Commit | `fde2c46` |

**變更**

- `include/funuefi/{config,menu}.h`。
- `src/loader/config.c`:`key = value` 解析(`timeout` / `default`、`#` 註解、未知 key 忽略、timeout 上限 3600)。
- `src/loader/menu.c`:畫面重繪、倒數、上下鍵移動、Enter 確認、預設項目解析(數字或 id 字串)。
- `src/main.c`:選單 dispatch(services demo / reboot / shutdown)。
- `assets/loader/loader.conf`:更新為 `timeout` / `default` 說明。
- `ci/smoke-test.sh`:新增 `M4 menu selected` marker。

**已知事項**

- Linux kernel 與自製 OS 載入尚未實作;選單項目目前是 demo 動作。
- 倒數每秒重繪,serial log 會包含 ANSI escape codes。

### 2026-12-21 — 新增互動式 QEMU 執行目標

| 項目 | 內容 |
| --- | --- |
| 里程碑 | 工具鏈(輔助 M4 開發) |
| 變更 | run scripts 支援 `QEMU_DISPLAY`(預設 `none`);新增 `make run-x86_64` / `run-aarch64` / `run`,以 gtk 視窗啟動並加 `-no-shutdown` 保留最後畫面 |
| 驗證 | `QEMU_DISPLAY=none ... -no-shutdown`:guest 關機後 QEMU 仍存活(exit 124),serial 有 `M3 services OK`;`make test` 雙架構 PASS |
| 已知 | GUI 視窗需在桌面環境使用;自動測試仍固定 `-display none` |

### 2026-12-21 — x86_64 測試偶發失敗:根因與修正

| 項目 | 內容 |
| --- | --- |
| 現象 | 在互動式終端機執行 `make test` 時,x86_64 失敗且 `build/qemu-x86_64.log` 為 0 bytes |
| 根因 | QEMU `-serial stdio`:當 **stdin 是 TTY、stdout 被重導到檔案** 時,QEMU 卡住且無任何輸出 |
| 驗證 | pty + stdout→檔案:0 bytes;pty + stdin `/dev/null`:605 bytes |
| 修正 | `ci/smoke-test.sh` 啟動 QEMU 時固定 `</dev/null` |
| 結果 | 在 pty 下 `make test` → `PASS: x86_64`、`PASS: aarch64` |

### 2026-12-21 — x86_64 測試偶發失敗(無法重現)

| 項目 | 內容 |
| --- | --- |
| 現象 | 使用者執行 `make test` 時,x86_64 煙霧測試失敗;`build/qemu-x86_64.log` 為 0 bytes,完全沒有 serial 輸出 |
| 追查 | 直接執行 `qemu/run-x86_64.sh` 正常;`make test-x86_64` 連續 3 次皆 PASS |
| 判定 | 暫時性問題(QEMU/OVMF/vvfat 或當下環境),無法重現 |
| 後續 | 若再次發生:分開捕捉 QEMU stdout/stderr,必要時在煙霧測試加入一次重試 |

### 2026-12-21 — AArch64 執行驗證通過(本機 QEMU/AAVMF)

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M1 Gate(AArch64)+ M3(AArch64) |
| 限制 | `sudo` 需要密碼,無法 `apt install` |
| 做法 | `apt-get download qemu-system-arm qemu-efi-aarch64` → `dpkg -x` 到 `~/.local/share/funuefi/arm-tools` → symlink `~/.local/bin/qemu-system-aarch64` |
| 大小 | 下載 11 MB + 4 MB;解壓後約 59 MB + 330 MB |
| 版本 | QEMU 8.2.2、AAVMF 2024.02 |
| 驗證 | `make test-aarch64` ✅(約 7 秒) |
| 輸出 | `funuefi 0.1.0 (git 11944b2)`、`Hello from aarch64 UEFI!`、ESP 目錄、`loader.conf (130 bytes)`、`M3 services OK` |

**變更**

- `qemu/run-aarch64.sh` 新增 `$HOME/.local/share/funuefi/arm-tools/usr/share/AAVMF/` 的搜尋路徑。
- 未變更系統套件;只寫入使用者目錄並在 `~/.local/bin` 建立 symlink。

**已知事項**

- 此為使用者空間安裝,非系統套件;換機器需重做(或改由 CI 執行)。
- 使用的 `AAVMF_CODE.fd` 指向 `AAVMF_CODE.no-secboot.fd`(Secure Boot 關閉)。

### 2026-12-21 — M3 服務層完成(x86_64 ✅)

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M3(與 M2 部分項目) |
| 驗證 | `make all` ✅ 雙架構;`make test-x86_64` ✅(QEMU/OVMF);`make lint` SKIP(本機無 shellcheck) |
| Commit | `183bbcd` M3 實作 |

**變更**

- `include/funuefi/{uefi,console,mem,file,event}.h` 與對應 `src/lib/*.c`。
- `uefi.c`:全域 `gST`/`gBS`/`gRT`/`gImageHandle` 與 `FunInitialize`。
- `console.c`:`FunPrint`(`%s`/`%a`/`%c`/`%d`/`%u`/`%x`/`%X`/`%p`/`%%`)、清除畫面、游標定位。
- `file.c`:`FunOpenRoot`(LoadedImage → DeviceHandle → SFS)、`FunOpenFile`、`FunReadFile`、`FunListDirectory`。
- `event.c`:`FunStall`、`FunReadKey`、`FunWaitForKey`(timer event + `WaitForEvent`)。
- `mem.c`:新增 pool/page 配置與釋放包裝。
- `assets/loader/loader.conf`:由 `make esp` / `make test` 佈署到 ESP。
- Makefile:版本與 git revision 以 generated header 嵌入;`lint` target;ESP 檔案規則。
- CI:加入 shellcheck 與 artifact 上傳。
- `ci/smoke-test.sh`:同時檢查 hello 與 `M3 services OK` marker。

**QEMU 驗證輸出(x86_64)**

- 版本列:`funuefi 0.1.0 (git ...)`
- ESP 根目錄:`EFI [dir]`、`loader [dir]`
- `loader.conf (130 bytes)` 完整內容
- `funuefi: M3 services OK`

**問題與修正**

- `%a` 原本使用 128 字元暫存緩衝,超過 127 字元的字串被截斷(loader.conf 只印到 `default = lin`);改為 63 字元分段輸出後完整印出 130 bytes。

**已知事項**

- AArch64 仍只完成建置與靜態檢查,執行測試待 CI。
- `FunWaitForKey` 尚無 QEMU 互動測試(M4 選單會用到)。
- 記憶體洩漏尚未量測。

### 2026-12-21 — 專案啟動與 M1 完成(x86_64 ✅ / AArch64 建置 ✅)

| 項目 | 內容 |
| --- | --- |
| 里程碑 | M1 |
| 專案位置 | `/home/tony/repo/projects/funuefi` |
| 驗證 | `make all` ✅(雙架構);`make test-x86_64` ✅(OVMF,約 6 秒);AArch64 執行測試 SKIP(本機無 `qemu-system-aarch64`/AAVMF) |
| 映像檢查 | `PE32+`,Subsystem 10,`0x8664`/`0xAA64`,`llvm-objdump -p` 驗證 |
| Commit | `ce0e86b` M1 初始實作 |

**變更**

- 建立專案目錄與 git repo(`main`)。
- EDK2 `MdePkg/Include` 以 `git clone --filter=blob:none --sparse` 取得(`third_party/`,不入版控)。
- `src/arch/x86_64/entry.S`:`subq $40` 保留 32-byte shadow space + 對齊,呼叫 `efi_main`。
- `src/arch/aarch64/entry.S`:`stp x29, x30` 保存 LR,`bl efi_main`。
- `src/main.c`:`efi_main` 以 `ConOut->OutputString` 輸出架構字串,`Stall` 後 `ResetSystem(EfiResetShutdown)`。
- `src/lib/mem.c`:freestanding `memcpy`/`memset`/`memmove`/`memcmp`(compiler 可能自動產生呼叫)。
- `Makefile`:`headers`/`all`/`esp`/`test`/`clean` targets;clang cross + `lld-link`。
- `qemu/run-x86_64.sh`、`qemu/run-aarch64.sh`:pflash 韌體 + vvfat ESP。
- `ci/smoke-test.sh`:serial marker 比對,timeout 保護。
- `.github/workflows/ci.yml`:ubuntu-24.04,安裝 clang/lld/QEMU/OVMF/AAVMF 後建置與雙架構測試。
- `docs/ABI.md`、`README.md`、`spec.md`、`roadmap.md`。
- `docs/PLAN.md` 內容併入 `roadmap.md` 後移除,避免重複維護。
- OpenCode session 工作目錄由 `/home/tony/repo/projects/funthumbnail` 移至本專案 `/home/tony/repo/projects/funuefi`,使路徑與專案名稱一致。

**決策與調整**

- 使用 clang 的 `*-windows-gnu` target:`EFIAPI` 在 EDK2 header 中為空,Windows target 預設就是 MS ABI(x86_64)與 AAPCS64(aarch64),不需 `ms_abi` attribute。
- 不走 EDK2 BaseTools,自製 Makefile;需要時再升級為 EDK2 package。
- M1 app 印完訊息後直接關機,讓 QEMU 結束,測試時間由 90 秒降至約 6 秒。
- ESP 以 QEMU vvfat(`fat:rw:qemu/esp`)掛載,省去製作分割映像。
- 映像無 base relocation(`.reloc` 大小 0):程式碼全為 PC-relative,可在任意位址載入。
- 本機缺少 ARM QEMU/AAVMF 且 sudo 需要密碼 → ARM 執行驗證交由 CI。

**已知事項**

- AArch64 尚未在本機實際開機;僅完成建置與靜態檢查(entry 組語、PE header)。
- `third_party/edk2` 不進版控,新環境需先 `make headers`(需網路)。
- CI 尚未在 GitHub 實際執行。
