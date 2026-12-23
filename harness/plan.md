# harness 導入計畫與決策紀錄

## 背景

funuefi 是跨架構 UEFI 開機載入器(C17 freestanding + 少量組語 + Makefile + shell),與參考專案 funthumbnail(Electron/TypeScript/npm)型態完全不同,harness 不能照抄,只保留組織方式:指揮鏈、角色契約、證據階梯、任務分級、單模型模式。

## 現況(2026-12-23)

- 規格:`spec.md`(FR 編號、§12 驗收、§13 里程碑)。
- 狀態追蹤:`roadmap.md`(里程碑、Gate、進度記錄、Backlog)。
- 驗證:本機 `make all`/`make lint`/`make test`;跨專案 `make ai-demo`/`ai-demo-hw`/`ai-irq-demo`;CI 三個 job。
- 文件:`docs/ABI.md`、`docs/a2-npu-qemu.md`。

## 本次導入

1. `harness/` 七份文件(README、roles、verification、model-routing、task-prompts、nanoharness、plan)。
2. 根目錄 `AGENTS.md`:agent 入口,指向 harness 與常用指令、架構不變量。
3. `make verify`:`all + lint + test` 的聚合 Gate。

## 後續(未做)

- `.opencode/agents/` 的實際 agent 定義(planner/verifier/executor/reviewer)。
- `opencode.jsonc` 的權限政策(subagent 白名單、`git push` 需核准)。
- `skills/`:例如 QEMU/gdb 診斷、UEFI ABI 檢查。
- 把 harness Gate 與 GitHub PR 流程連起來(目前 push 到 main)。

## 決策

| # | 決策 | 理由 |
|---|---|---|
| D1 | harness 文件放 `harness/`,入口 `AGENTS.md` | 與參考專案一致;agent 會自動讀 AGENTS.md |
| D2 | 驗證以 Makefile 為單一入口 | 本專案已是 Make-based;`make verify` 聚合 |
| D3 | 跨專案驗證列為 L2,需 `AEROTENSOR_ARCEOS`/`QEMU_NPU` | ArceOS 與自訂 QEMU 不在本 repo |
| D4 | 不複製 spec/roadmap 內容 | 避免文件漂移;harness 只放規則 |
| D5 | 預設 push 需 Human 核准 | 不可逆操作;本 repo 目前直接 push main |
