# microharness(funuefi)

Agent 在這個 repo 協作開發的規則。這裡不是產品的一部分。

只有一個模型可用時,改用 [nanoharness](./nanoharness.md):三頂帽子、三個 pass,不派 subagent。

## 指揮鏈

```
你(Human / 最終決策)
 │ 直接命令
 ▼
Commander(主 agent)
 │
 ├─ planner ──▶ 計畫 ──▶ 【V1 驗計畫】─ PASS ─┐
 │                          └ REJECT ─▶ Commander(改派/修計畫)
 │
 ├─ executor ─▶ 實作+測試+證據 ──▶ 【V2 驗成果】─ PASS ─┐
 │                                     └ REJECT ─▶ Commander(退回 executor)
 │
 ├─ reviewer ─▶ 程式碼審查 ── PASS ──▶ Commander 回報使用者
 │                 └ REJECT ─▶ Commander(退回 executor 或升級給使用者)
 │
 └─ 不可逆操作(tag/簽章/發布/push 到保護分支)──▶ 停下來問使用者
```

- 有 outcome 就要驗:計畫、程式、測試、證據、文件。
- verifier 在 V1 與 V2 是同一個角色。
- reviewer 必須與 executor 使用不同模型。
- planner/verifier/executor/reviewer 四個角色都是 `mode: subagent`(Commander 是 primary),且各自 deny 再開 subagent(扁平組織)。

## 角色速查

| 角色 | 一句話 | 契約 |
|---|---|---|
| Commander | 接命令、派發、彙整、對使用者回報 | [roles.md#commander](./roles.md#commander) |
| planner | 產出可執行的計畫 | [roles.md#planner](./roles.md#planner) |
| verifier | 獨立驗證每個 outcome | [roles.md#verifier](./roles.md#verifier) |
| executor | 實作、跑測試、產出證據 | [roles.md#executor](./roles.md#executor) |
| reviewer | 獨立審查程式與規格符合度 | [roles.md#reviewer](./roles.md#reviewer) |
| Human | 不可逆決策 | [roles.md#human](./roles.md#human) |

模型與輕重分級見 [model-routing.md](./model-routing.md)。

## 工作循環

### 1. Plan

- 讀對應的 `spec.md` 章節與 `roadmap.md` 里程碑。
- 確認 FR 編號、範圍、要改的檔案。
- 派 planner 產出計畫;brief 必須自包含。

### 2. Execute

- 寫檔由 executor 負責;Commander 只在必要時做文件性修改,且不得驗收自己的產出。
- 測試先行:先在 QEMU 上重現或寫出失敗情境,再修到綠。
- 一個分支一個主題(`feat/…`、`fix/…`),小 commit。

### 3. Observe

- 跑指令並保留輸出:`make all`、`make lint`、`make test`;跨專案路徑另跑 `make ai-demo`、`make ai-demo-hw`、`make ai-irq-demo`(需 `QEMU_NPU`)。
- 結果以 `build/*.log` 與指令輸出為準,不以記憶重寫。

### 4. Verify

- V1:verifier 驗計畫(範圍、FR、步驟、風險)。
- V2:verifier 驗成果(diff、測試、證據、文件)。
- Review:reviewer 以 Standards＋Spec 兩軸審查。
- 詳細檢查清單與證據階梯見 [verification.md](./verification.md)。

### 5. Recover

- 失敗先分類:編譯/連結、PE 格式、QEMU marker、跨專案(ArceOS)建置、環境(韌體/工具鏈)。
- 同一 gate 最多退回 2 次;第 3 次停下,升級給使用者並附診斷(重現、假設、證據)。
- 不得重跑到過、不得停用測試、不得跳過 Gate。

## Commander 的責任

- 使用者的命令優先於任何 subagent 建議。
- 每個 brief 必須包含:任務、背景檔案路徑、FR、限制、必須執行的驗證、輸出格式。
- Subagent 在背景執行,完成後回報;Commander 負責判斷下一步,不是 subagent。
- 不替 subagent 驗收,也不採信沒有指令輸出的自述。
- 維護 outcome 清單(見下方模板);Commander 只彙整,不是驗收者。
- 不可逆操作一律停下詢問使用者。

### Outcome 清單模板

| # | Outcome | 產出者 | 驗收者 | 狀態 |
|---|---|---|---|---|
| O1 | 計畫 | planner | verifier(V1) | pending |
| O2 | 實作＋測試＋證據 | executor | verifier(V2) | pending |
| O3 | 程式審查 | reviewer | Commander／Human | pending |
| O4 | 文件更新(spec／roadmap／harness) | executor | verifier | pending |

沒有任何 outcome 可以在未經 verifier PASS 的情況下標記完成。

## Context 策略

- 先讀 `spec.md` 的單一章節與 `roadmap.md` 的單一里程碑。
- 大量搜尋先以 `glob`／`grep` 縮小範圍;需要大範圍蒐集時,派唯讀的 `planner` 整理,不要在主 context 掃整棵樹。
- `roadmap.md` 很長:用 grep 找關鍵字再讀附近段落。
- 跨專案整合時,只讀 `AEROTENSOR_ARCEOS` 需要的檔案,不要整份 clone 讀完。
- 文件是單一來源:harness 只放規則,不複製 spec/roadmap 內容。

## 文件索引

| 文件 | 內容 |
|---|---|
| [plan.md](./plan.md) | harness 導入計畫與決策紀錄 |
| [roles.md](./roles.md) | 各角色的權限、brief、輸出契約 |
| [verification.md](./verification.md) | 證據階梯、FR 矩陣、指令 |
| [model-routing.md](./model-routing.md) | 角色 → 模型(含輕重)、任務分級 |
| [task-prompts.md](./task-prompts.md) | 怎麼交付任務:最短格式、標準 brief、範例與反例 |
| [nanoharness.md](./nanoharness.md) | 單模型工作模式:三頂帽子、三個 pass、self-check 規則 |

## 修改規則

- 改 harness 規則時,同步更新本目錄相關文件與 `roadmap.md` 的進度記錄。
- 權限的實際設定在 `opencode.jsonc`;本目錄只描述政策。
- Agent 定義在 `.opencode/agents/`;指令在 `.opencode/commands/`;skills 在 `.opencode/skills/`。本目錄描述契約。
- 專案層級的入口是 repo 根目錄的 `AGENTS.md`。
