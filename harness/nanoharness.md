# nanoharness:單模型工作模式

當環境只有一個模型時,microharness 的「不同模型獨立驗證」不可能成立。nanoharness 不假裝獨立,而是用**三頂帽子、三個 pass、不能跳過的 Gate**,讓同一個模型完成 Plan → Execute → Verify → Review。

- 適用:只有一個模型可用(免費額度、離線、本機小模型)、單一 feature/bug、文件、小型重構。
- 不適用:安全審查、授權、發布/簽章/tag、需要真正第二意見的架構決策。這些走 microharness 或 Human gate。

## 與 microharness 的差異

| 項目 | microharness | nanoharness |
|---|---|---|
| 模型 | 多模型路由 | 只有一個模型 |
| 獨立性 | verifier/reviewer 用不同模型 | **程序距離**:分 pass、重新取證、從 diff 重讀 |
| 角色 | planner/executor/verifier/reviewer 四個 subagent | 同一 session 的三頂帽子(Plan/Execute/Check) |
| 退回上限 | 每個 Gate 2 次 | 每個 Gate 2 次 |
| PASS 的意義 | 獨立驗證者通過 | **self-check 通過(同一模型重跑)**,不得寫成獨立驗證 |
| 不可逆操作 | Human gate | Human gate |

## 不可妥協的規則

1. **一個 pass 只戴一頂帽子**:不邊做邊審;pass 之間停下來寫 artifact。
2. **沒有指令輸出的 PASS 一律視為 REJECT**。
3. **同一個 Gate 最多退回 2 次**;第 3 次停下,升級給 Human 並附診斷。
4. **不可逆操作**(tag/簽章/發布/授權/刪資料/push)一律 Human gate。
5. **V2 從 `git diff` 重新讀**,不看 Pass 2 留下的實作筆記。
6. **誠實標記**:`SELF-CHECK PASS (same model)` 不是 `verifier PASS`,也不是 `reviewer PASS`。
7. 一次一個任務;小 commit;先紅後綠。
8. 不派 subagent:三頂帽子都在同一個 session 完成。

## Pass 1:Plan(planner 帽)

輸入:使用者命令、相關 `spec.md` 章節、FR。

輸出(簡短計畫,留在對話或 scratch 檔):

- 目標與對應 FR
- 要改的檔案清單(新增/修改)
- 有順序的步驟,每一步的驗證指令
- 風險與回滾方式
- 明確的「不做」清單

**Gate V1(self-check)**

- [ ] FR 可驗證,且逐條對應
- [ ] 範圍與檔案清單明確
- [ ] 每一步有驗證指令(`make all`;涉及開機加 `make test`)
- [ ] 不違反 `AGENTS.md` 的架構不變量
- [ ] 沒有需要 Human 的不可逆操作

沒過就修一次;第二次沒過 → 問 Human,不要硬做。

## Pass 2:Execute(executor 帽)

- 先在 QEMU 重現/寫出失敗情境(若適用),再做最小實作。
- 每個 commit 只做一件事;訊息用 `type(scope): ...`。
- 保留每個指令的實際輸出,不要事後憑記憶重寫。
- 遇到需要新依賴、憑證、跨平台實機、產品決策 → 停下,回報 `BLOCKED`。

**Exit gate**:相關測試綠燈、diff 只含計畫內檔案、工作區狀態可解釋。

## Pass 3:Check(verifier 帽 → reviewer 帽)

同一個 pass,先驗證再審查,兩段都要做。

### 3a Verify(V2 self-check)

- [ ] 從 `git diff` 重讀變更,不依賴實作時的說明
- [ ] 自己重跑 `make all`、`make lint`、`make test`;跨專案路徑加跑對應 `ai-demo*`
- [ ] 測試真的測到行為,沒有被弱化、跳過或放寬 marker
- [ ] FR 逐條都有證據(指令輸出、檔案:行號)
- [ ] 文件已同步(spec/roadmap/harness)

### 3b Review(Standards ＋ Spec 兩軸)

- Standards:專案慣例(C17 freestanding、`-Werror`、平台差異只在 `src/arch/`)、模組邊界、可維護性。
- Spec:符合對應 FR,沒有超出範圍。
- findings 依 `blocker`/`major`/`minor` 排序,附 `file:line`。

任何 blocker/major → 回 Pass 2(最多 2 次)。

## Outcome 清單模板

| # | Outcome | 帽子 | 驗收 | 狀態 |
|---|---|---|---|---|
| O1 | 計畫 | planner | self-V1 | pending |
| O2 | 實作＋測試＋證據 | executor | self-V2 | pending |
| O3 | 程式審查 | reviewer | self-review | pending |
| O4 | 文件更新 | executor | self-V2 | pending |

沒有 `PASS` 證據的 outcome 不得標記完成。

## 回報格式

```
STATUS:  PASS | REJECT | BLOCKED
SUMMARY: 一句話
EVIDENCE: 跑過的指令與實際輸出(貼關鍵片段)
FINDINGS: 問題清單(若有,依嚴重度)
NEXT:    建議下一步
SELF-CHECK: 哪些 Gate 是同一模型的自檢,哪些還需要 Human/獨立模型
```

## Context 策略

- 每個 pass 開始前重述 brief:任務、FR、檔案路徑;前一 pass 的結論只留一行。
- 大量搜尋先用 `glob`/`grep` 縮小範圍,不要一次載入整份文件。
- 長輸出先存檔再引用,不貼全文。

## 啟動模板

```
任務:
FR:
範圍:
限制:
驗證:
模式:nano(單模型、三頂帽子、不派 subagent)
```

## 驗證指令

沿用 [verification.md](./verification.md) 的證據階梯與指令(`make verify`;跨專案加 `ai-demo*`)。nanoharness 不降低任何 Gate,只改變由誰來跑。

## 一句話

一個模型也可以有 harness:靠的不是第二個模型,而是不能跳過的 pass、不能造假的證據,和知道什麼時候該停下來問人。
