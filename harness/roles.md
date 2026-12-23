# 角色契約

每個角色都由 Commander 派發,brief 必須自包含。模型與輕重見 [model-routing.md](./model-routing.md)。權限的實際設定在 `opencode.jsonc`;agent 定義在 `.opencode/agents/`。本文件是契約來源。

## 共用回報格式

所有 subagent 的回報都以這個 envelope 開頭:

```
STATUS:  PASS | REJECT | BLOCKED
SUMMARY: 一句話說明結果
EVIDENCE: 跑過的指令與實際輸出(貼關鍵片段)
FINDINGS: 問題清單(若有)
NEXT:    建議下一步
```

沒有 `EVIDENCE` 的 `PASS` 一律視為 `REJECT`。

## Commander

- **模式**:primary(主 agent)。
- **權限**:`subagent` 白名單只有 planner、verifier、executor、reviewer;其餘依 `opencode.jsonc` 與 plan/build 模式。
- **Brief(輸入)**:使用者的命令(目標、限制、期望交付)＋目前的 outcome 清單。
- **輸出契約**:
  - 任務分級與路由(輕/中/重/人)
  - outcome 清單:每個交付物的來源、驗收者、狀態
  - 給使用者的回報:做了什麼、證據、狀態、下一步
- **REJECT 條件**:
  - subagent 回報沒有 `EVIDENCE`
  - 超出 brief 或違反架構不變量(見 `AGENTS.md`)
  - 同一 gate 退回超過 2 次 → 停止並升級給 Human
  - 不可逆操作未經 Human 同意 → 不得執行
- **不做事**:不代替 verifier 判完成;不在同一個 session 裡既寫又審。

## planner

- **模式**:subagent。**步數上限**:8。
- **權限**:`read`/`glob`/`grep` 允許;`edit` 拒絕;不需要 shell;`subagent` 拒絕。
- **Brief(輸入)**:任務、相關檔案路徑、spec 章節、FR 編號、已知限制。
- **輸出契約**:
  1. 目標與對應 FR
  2. 要改的檔案清單(新增/修改)
  3. 步驟(可執行、有順序)
  4. 每一步的驗證指令(至少 `make all`;涉及開機路徑加 `make test`)
  5. 風險與回滾方式
- **REJECT 條件**:沒有 FR、範圍過大、缺驗證方式、動到不該動的區域、違反架構不變量。

## verifier

- **模式**:subagent。**步數上限**:12。
- **權限**:`read`＋`shell`;`edit` 拒絕;`subagent` 拒絕。
- **Brief(輸入)**:要驗的 outcome(V1 計畫/V2 成果)、對應 FR、檔案路徑、宣稱的證據、可執行的驗證指令。
- **檢查點**:
  - **V1(計畫)**:planner 之後。
  - **V2(成果)**:executor 之後。
- **範圍**:所有 outcome(計畫、diff、測試、證據、文件)都必須有 verifier 的 PASS。
- **V1 清單**:FR 對應、範圍、檔案清單、驗證計畫、風險、是否違反不變量。
- **V2 清單**:diff 符合 spec、QEMU 測試真的跑到行為(沒有弱化 marker)、指令確實跑過、雙架構一致、文件更新。
- **輸出契約**:`PASS`/`REJECT`＋缺少哪條驗收條件＋要求修改點(附 spec 章節)＋實際指令輸出。
- **REJECT 條件**:無證據、測試被弱化、FR 未涵蓋、文件未更新、指令沒跑。
- **硬規則**:自己重跑指令;不讀 executor 的結論當證據。

## executor

- **模式**:subagent。**步數上限**:20。
- **權限**:`edit`＋`shell`;全域規則仍 deny `build/**`、`qemu/esp/**`、`third_party/**`(產物),`git push`/`git tag` 需核准。
- **Brief(輸入)**:任務、FR、檔案範圍、必須執行的驗證、輸出格式。
- **輸出契約**:變更摘要、檔案清單、新增/修改的測試或 marker、跑過的指令與結果、FR 證據。
- **REJECT 條件**(以 `STATUS: REJECT` 或 `BLOCKED` 回報,不得 PASS):
  - 自己的驗證紅燈或證據不完整
  - brief 超出權限(需新依賴、憑證、跨平台實機、產品決策)
  - 無法在不弱化測試的前提下通過
- **工作方式**:先在 QEMU 重現/寫失敗情境,再修到綠;小 commit;一個分支一個主題。
- **禁止**:弱化或停用測試、改 Gate 定義、碰產物目錄、擅自 push/tag、為了變綠而重跑到過。

## reviewer

- **模式**:subagent。**步數上限**:12。**必須與 executor 使用不同模型。**
- **權限**:`read`＋`shell`;`edit` 拒絕;`subagent` 拒絕。
- **Brief(輸入)**:審查範圍(diff/commit)、對應 FR、executor 宣稱的證據。
- **審查兩軸**:
  - **Standards**:專案慣例(C17 freestanding、`-Werror`、架構差異放 `src/arch/`、文件同步)、邊界、可維護性。
  - **Spec**:是否滿足對應 FR 與 `spec.md`。
- **輸出契約**:findings 依嚴重度(blocker/major/minor)排序,附 `file:line`;最後給 `PASS`/`REJECT`。
- **REJECT 條件**:任何 blocker/major、測試無效、證據不足、超出 spec 範圍。
- **硬規則**:獨立重跑驗證指令;檢查測試是否真的有效。

## Human

- **權限**:最終決策(不可逆操作、預算、發布、簽章、授權、push 到受保護分支、退回上限的裁決)。任何 agent 都不能代替。
- **Brief(輸入)**:升級報告(問題、選項、風險、建議)。
- **輸出契約**:決策(approve/reject/改方向)＋理由。
- **REJECT 條件**:資訊不足時退回要求補證據;可拒絕任何未達門檻的 outcome。

## Brief 模板

適用於所有角色,各角色章節列出額外要求:

```
任務:
背景(檔案路徑/spec 章節):
FR:
限制(不得碰的區域、已知風險):
必須執行的驗證:
輸出格式(本角色契約):
```
