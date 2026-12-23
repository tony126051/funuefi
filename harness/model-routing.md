# 模型路由與任務分級

## 角色 → 模型

| 角色 | 等級 | 說明 |
|---|---|---|
| Commander | 重(primary) | 需長 context、判斷與彙整 |
| planner | 中 | 唯讀、產計畫 |
| executor | 重 | 要寫 C/asm/Makefile、跑 QEMU、除錯 |
| verifier | 中 | 重跑指令、比對證據 |
| reviewer | 重,**且與 executor 不同模型** | 獨立審查 |

沒有兩個可用模型時,不成立「獨立驗證」,改走 [nanoharness](./nanoharness.md)。

## 任務分級

| 級 | 例子 | 流程 |
|---|---|---|
| 輕 | 文件、README、註解、harness 文字 | 單一 executor＋V2(可 nano) |
| 中 | 單一 loader 模組、smoke marker、Makefile target | planner＋executor＋V1/V2 |
| 重 | 架構入口/ABI、`arch/` 組語、`ExitBootServices`、記憶體保留、跨專案 boot 路徑 | 全流程＋reviewer |
| 人 | push/tag、簽章、發布、CI secrets、改 repo 設定、刪資料 | Human gate |

## 路由規則

- 先分級,再選角色;不要為了小事派四個 subagent。
- 同一 gate 最多退回 2 次。
- 跨專案(aerotensorg1)改動要標明屬於哪個 repo 的 outcome,且分別 commit。
- 不可逆操作一律 Human gate,不論模型多強。
