# funuefi — 跨架構 UEFI 開機載入器規格書

- **版本**: v0.1 (Draft)
- **日期**: 2026-12-21
- **狀態**: M4 完成:選單、Linux EFI stub(真實 kernel)、ELF64 + ExitBootServices、high-half(`load_offset`);AArch64 已成功開機 ArceOS helloworld
- **相關文件**: [roadmap.md](./roadmap.md)、[docs/ABI.md](./docs/ABI.md)

---

## 1. 專案概述

funuefi 是一個以 **C17** 撰寫的跨架構 **UEFI 應用程式 / 開機載入器**,同時支援 **x86_64** 與 **AArch64**。它執行在既有 UEFI 韌體之上(不做硬體初始化),先以 **QEMU + OVMF/AAVMF** 開發與驗證。

載入目標分兩階段:

1. **Linux kernel**:透過 UEFI `LoadImage` + `StartImage`(kernel 內建 EFI stub)。
2. **自製 OS**:自有 ELF loader → 取得 memory map → `ExitBootServices` → 跳轉 entry。

**核心價值**

1. **單一程式碼庫、雙架構**:x86_64 與 AArch64 共用 C 程式碼,只有極少量入口組語不同。
2. **輕量、無 libc**:只依賴 EDK2 MdePkg headers,不使用 EDK2 BaseTools 與完整建置框架。
3. **可自動化驗證**:QEMU 煙霧測試可進 CI,不需實機。

---

## 2. 名詞定義

| 名詞 | 說明 |
| --- | --- |
| UEFI | Unified Extensible Firmware Interface,開機韌體與 OS loader 之間的介面 |
| PE/COFF | UEFI 映像格式(PE32+),`.efi` 檔 |
| ESP | EFI System Partition,FAT 格式的開機分割區 |
| OVMF | 給 QEMU x86_64 的 UEFI 韌體(EDK2 建置) |
| AAVMF | 給 QEMU AArch64 的 UEFI 韌體(Ubuntu 套件名;`virt` 平台) |
| EFI stub | Linux kernel 內建的 UEFI 載入介面 |
| `ExitBootServices` | 離開開機服務、把控制權交給 OS 的 UEFI 呼叫 |
| GOP | Graphics Output Protocol |
| SFS | Simple File System Protocol |
| MS x64 ABI | x86_64 Windows/UEFI 呼叫慣例(RCX、RDX、R8、R9 + shadow space) |
| AAPCS64 | AArch64 標準呼叫慣例(x0–x7) |

---

## 3. 目標與非目標

### 3.1 目標 (Goals)

- 同一個 C 程式碼庫可建置出 `BOOTX64.EFI` 與 `BOOTAA64.EFI`。
- 在 QEMU 上可自動化開機測試(文字模式)。
- 提供開機選單、讀取 ESP 檔案、載入 Linux kernel(EFI stub)。
- 為自製 OS 保留 ELF 載入 + `ExitBootServices` 的 backend。
- 建置流程簡潔:`make` 即可,CI 可重現。

### 3.2 非目標 (Non-goals,v1 不做)

- 不開發 UEFI 韌體本身(不碰 `SEC`/`PEI`/`DXE` 階段、硬體初始化)。
- v1 不支援 Secure Boot 簽章(列為 M5 選配)。
- 不支援 32-bit UEFI(IA32 / ARM32)。
- 不做圖形化介面(v1 文字模式優先;GOP 列為後續)。
- 不支援網路開機(PXE / HTTP Boot,列為選配)。
- 不保證實體主機板相容性(以 QEMU 為準,實機另行驗證)。

---

## 4. 使用情境

| 使用者 | 情境 | 關鍵需求 |
| --- | --- | --- |
| 開發者 | 在 QEMU 上開發/除錯 loader | 一鍵建置、快速開機測試、serial 輸出 |
| 進階使用者 | 用 USB ESP 開機載入 Linux | 選單、讀取檔案、錯誤訊息 |
| 自製 OS 開發者 | 用 funuefi 載入自製 kernel | ELF 載入、memory map、`ExitBootServices` |

---

## 5. 功能需求

優先級:**M** = Must(v1)、**S** = Should、**C** = Could。

### 5.1 開機流程 (BOOT)

| ID | 需求 | 優先級 |
| --- | --- | --- |
| FR-BOOT-01 | 啟動時掃描 ESP,列出可開機項目 | M |
| FR-BOOT-02 | 顯示文字選單,可用鍵盤上下選擇、Enter 確認 | M |
| FR-BOOT-03 | 讀取設定檔(如 `\loader\loader.conf`)決定項目 | S |
| FR-BOOT-04 | 以 `LoadImage`/`StartImage` 載入 Linux kernel(EFI stub) | M |
| FR-BOOT-05 | 載入自製 OS ELF 映像,取得 memory map 後 `ExitBootServices` 並跳轉 | M |
| FR-BOOT-06 | 載入失敗時回到選單並顯示錯誤 | M |
| FR-BOOT-07 | 倒數自動開機預設項目 | C |

### 5.2 檔案與記憶體 (FS/MEM)

| ID | 需求 | 優先級 |
| --- | --- | --- |
| FR-FS-01 | 以 SimpleFileSystem 開啟 ESP 上的檔案 | M |
| FR-FS-02 | 目錄列舉(找 kernel / 設定檔) | S |
| FR-MEM-01 | 以 `AllocatePool` / `AllocatePages` 配置記憶體 | M |
| FR-MEM-02 | 取得 UEFI memory map 並在 `ExitBootServices` 時傳給 OS | M |

### 5.3 輸出與輸入 (IO)

| ID | 需求 | 優先級 |
| --- | --- | --- |
| FR-IO-01 | 文字輸出(`ConOut`,QEMU serial 可見) | M |
| FR-IO-02 | 鍵盤輸入(`ConIn` / SimpleTextInput) | M |
| FR-IO-03 | 清除畫面、設定游標位置 | S |
| FR-IO-04 | GOP 圖形輸出(點陣字型) | C |

### 5.4 錯誤處理 (ERR)

| ID | 需求 | 優先級 |
| --- | --- | --- |
| FR-ERR-01 | 找不到 ESP / 檔案時顯示明確錯誤 | M |
| FR-ERR-02 | 映像格式錯誤時不崩潰,回到選單 | M |
| FR-ERR-03 | `ExitBootServices` 重試(記憶体 map key 更新) | M |

---

## 6. 非功能需求

| 類別 | 需求 |
| --- | --- |
| **跨架構** | x86_64 與 AArch64 功能一致;平台差異集中於 `src/arch/` |
| **相依性** | 無 libc;EDK2 headers 之外不引入外部程式庫;compiler runtime 需要的 `mem*` 自行提供 |
| **可重現性** | clang + lld 建置;CI 固定 `ubuntu-24.04` |
| **可測試性** | 每個里程碑都有 QEMU 可自動化驗收條件 |
| **可維護性** | `-Wall -Wextra -Werror`;架構差異以目錄隔離 |
| **文件** | 每個動作都要記錄於 `roadmap.md` 的「進度記錄」;規格變更同步更新 `spec.md` |
| **映像大小** | M1 小於 16 KiB(不含 EDK2 headers) |

---

## 7. 技術架構

### 7.1 技術選型

| 層面 | 選擇 | 理由 |
| --- | --- | --- |
| 語言 | C17 | 與 UEFI ABI 直接對應、工具鏈成熟 |
| Headers | EDK2 `MdePkg/Include` | UEFI 標準型別與 protocol 定義 |
| 編譯器 | clang(`x86_64-unknown-windows-gnu` / `aarch64-unknown-windows-gnu`) | 跨架構 COFF 輸出;Windows target 預設即 UEFI 使用的 ABI |
| 連結器 | `lld-link` | 產生 PE32+ EFI application,不需 MinGW runtime |
| 建置 | Makefile | 輕量、易懂,不依賴 EDK2 BaseTools |
| 韌體 | OVMF(x86)、AAVMF/`virt`(ARM) | QEMU 上成熟的 UEFI 環境 |
| 測試 | QEMU + serial marker 比對 | 可完全自動化 |

### 7.2 模組劃分

```
src/
  main.c                # efi_main:初始化與主流程
  arch/
    x86_64/entry.S      # MS x64 ABI 入口
    aarch64/entry.S     # AAPCS64 入口
  lib/
    mem.c               # freestanding mem* + pool/page 配置包裝
    console.c           # ConOut 包裝與格式化輸出
    file.c              # SimpleFileSystem 讀檔、列目錄
    event.c             # Stall、鍵盤事件與逾時等待
  loader/
    config.c            # loader.conf 解析
    menu.c              # 文字選單、倒數、鍵盤操作
    loader.c            # backend dispatch(linux / elf)
    linux_efi.c         # Linux EFI stub:LoadImage / StartImage
    elf_boot.c          # 自製 OS:ELF64 載入、ExitBootServices、跳轉
include/funuefi/        # 共用 header
build/                  # 編譯產物(不進版控)
qemu/                   # 啟動腳本與 ESP
ci/                     # 自動化測試
docs/                   # 規劃與 ABI 筆記
```

### 7.3 建置流程

1. `make headers`:以 sparse clone 取得 EDK2 `MdePkg/Include`(不入版控)。
2. 編譯:clang cross target → COFF object。
3. 連結:`lld-link /subsystem:efi_application /entry:uefi_entry`。
4. 輸出:`build/BOOTX64.EFI`、`build/BOOTAA64.EFI`。
5. 測試:`qemu/esp` 以 QEMU vvfat 掛載為 ESP。

### 7.4 測試環境

| 架構 | 指令 | 韌體 |
| --- | --- | --- |
| x86_64 | `qemu-system-x86_64 -machine q35` | OVMF(CODE + VARS pflash) |
| AArch64 | `qemu-system-aarch64 -machine virt -cpu max` | AAVMF(CODE + VARS pflash) |

驗證方式:serial 輸出比對 `funuefi: Hello from <arch> UEFI!`;M1 app 印完訊息後 `ResetSystem(EfiResetShutdown)` 讓 QEMU 結束。

---

## 8. ABI 摘要

詳見 [docs/ABI.md](./docs/ABI.md)。

| 架構 | 呼叫慣例 | PE Machine | 入口 |
| --- | --- | --- | --- |
| x86_64 | MS x64 ABI(32 bytes shadow space、no red zone) | `0x8664` | `uefi_entry`(組語) |
| AArch64 | AAPCS64(SP 16-byte 對齊) | `0xAA64` | `uefi_entry`(組語) |

兩者皆為 PE32+、Subsystem 10(EFI Application)。

---

## 9. 資料模型

M1/M3 為服務層;M4 起有設定與選單狀態:

```c
typedef struct {
  UINTN   TimeoutSeconds;   // loader.conf: timeout
  CHAR16  DefaultId[64];    // loader.conf: default(entry id 或數字)
  UINTN   EntryCount;
  FUNUEFI_CONFIG_ENTRY Entries[8];
} FUNUEFI_CONFIG;

typedef struct {
  CHAR16  Id[32], Title[64], Loader[16];   // loader: linux | elf
  CHAR16  Path[128], Options[128], BootArg[16];
} FUNUEFI_CONFIG_ENTRY;

typedef struct {
  CONST CHAR16  *Id;        // 例如 "services" / "linux"
  CONST CHAR16  *Title;
  CONST CHAR16  *Description;
} FUNUEFI_MENU_ENTRY;

typedef struct {
  CONST CHAR16             *Title;
  UINTN                     EntryCount;
  CONST FUNUEFI_MENU_ENTRY  *Entries;
} FUNUEFI_MENU;
```

`loader.conf` 格式:

```ini
timeout = 3          # 秒,0 = 不倒數
default = linux      # entry id 或數字索引

[entry]
id = linux
title = Linux kernel
loader = linux       # backend: linux | elf
path = \kernel\vmlinuz
options = console=ttyS0
bootarg = bootinfo   # ELF backend 的 entry 參數:bootinfo | fdt
load_offset = 0xffff000000000000  # high-half ELF:segment 與 entry 都減去此值
```

ELF backend 傳給 OS 的 handoff 結構(`include/funuefi/bootinfo.h`):

```c
typedef struct {
  uint32_t Magic;                      // FUNUEFI_BOOT_INFO_MAGIC ("FUNF")
  uint32_t Version;
  uint64_t MemoryMap;                  // EFI_MEMORY_DESCRIPTOR 陣列
  uint64_t MemoryMapSize;
  uint64_t MemoryMapDescriptorSize;
  uint32_t MemoryMapDescriptorVersion;
  uint32_t Reserved;
  uint64_t AcpiRsdp;
  uint64_t Fdt;
} FUNUEFI_BOOT_INFO;
```

- Entry ABI:x86_64 `RDI`、AArch64 `X0`。預設指向 `FUNUEFI_BOOT_INFO`;若 `bootarg = fdt` 則改傳 device tree(例如 ArceOS AArch64 的 `x0 = DTB`)。
- 此結構位於 loader 映像(`EfiLoaderData`),OS 必須先複製再重用該記憶體。
## 10. 錯誤處理與邊界情境

| 情境 | 偵測 | 處理 |
| --- | --- | --- |
| 沒有 ESP | `LocateProtocol` 失敗 | 顯示錯誤並停止 |
| 設定檔不存在 | SFS Open 失敗 | 使用內建預設項目 |
| 映像不是 PE/ELF | `LoadImage` 回傳錯誤 | 顯示錯誤、回選單 |
| kernel 載入失敗 | `StartImage` 回傳錯誤 | 顯示 error code、回選單 |
| `ExitBootServices` 失敗 | 回傳非 EFI_SUCCESS | 重新取得 memory map key 後重試 |
| 記憶體不足 | Allocate 回傳錯誤 | 縮小讀取緩衝、顯示錯誤 |

---

## 11. 測試策略

| 層級 | 範圍 | 工具 |
| --- | --- | --- |
| 建置測試 | 雙架構可編譯、連結 | `make all` |
| 開機煙霧測試 | QEMU 載入、serial marker | `make test`(CI) |
| 靜態檢查 | PE header(machine/subsystem)、編譯警告 | `llvm-objdump`、`-Werror` |
| 功能測試(M4) | 選單操作、kernel 載入 | QEMU + serial 腳本 |
| 實機測試 | 真實主機板 | 手動清單(後續) |

---

## 12. 驗收標準

### M1

- [x] x86_64:QEMU/OVMF 開機並輸出 `funuefi: Hello from x86_64 UEFI!`
- [x] AArch64:QEMU/AAVMF 開機並輸出 `funuefi: Hello from aarch64 UEFI!`
- [x] 兩個 `.EFI` 皆為 PE32+、Subsystem 10
- [x] `make clean && make all` 可重建

### M3

- [x] 可列舉 ESP 根目錄(`EFI [dir]`、`loader [dir]`)
- [x] 可讀取 `loader\loader.conf` 並完整輸出內容(130 bytes)
- [x] `FunPrint` 支援 `%s`/`%a`/`%c`/`%d`/`%u`/`%x`/`%X`/`%p`/`%%`
- [x] 記憶體 pool/page 配置與釋放包裝 API
- [x] 鍵盤讀取與逾時等待 API
- [x] AArch64 執行驗證(QEMU + AAVMF)
- [ ] 記憶體洩漏量測

### M4

- [x] 顯示選單、倒數、預設項目(`loader.conf` 的 `timeout` / `default`)
- [x] 上下鍵移動、Enter 選擇
- [x] 倒數結束自動選取預設項目
- [x] 選擇後 dispatch(entries / services demo / reboot / shutdown)
- [x] Linux kernel 載入機制(EFI stub;以 test kernel stub 雙架構驗證)
- [x] 真實 Linux kernel 開機驗證(Alpine `vmlinuz-virt`,雙架構;無 rootfs 時 panic 為預期)
- [x] 載入失敗回選單(第二次選單不倒數)
- [x] 自製 OS ELF64 載入 + `ExitBootServices`(test OS 雙架構驗證)
- [x] Boot info 傳遞(memory map / ACPI RSDP / FDT)
- [x] high-half kernel(`load_offset`:載入到 `vaddr - offset`,跳 `entry - offset`,OS 自行建立 MMU)
- [x] ArceOS AArch64 helloworld 由 funuefi 開機(`bootarg = fdt`;AAVMF 無 FDT table 時傳 0)
- [x] Multiboot1 handoff x86_64(ArceOS 進入 kernel,自有 GDT/IDT/CR3)
- [ ] ArceOS x86_64 helloworld 輸出可見

---

## 13. 里程碑

| 里程碑 | 內容 |
| --- | --- |
| M1 | 雙架構 hello world + QEMU 煙霧測試 |
| M2 | 建置與 CI 完善 |
| M3 | UEFI 服務層(記憶體、檔案系統、GOP、事件) |
| M4 | Loader(選單、Linux EFI stub、自製 OS ELF boot) |
| M5(選配) | Secure Boot 簽章、圖形選單、網路開機 |

---

## 14. 風險與未決問題

| 風險 | 影響 | 對策 |
| --- | --- | --- |
| x86_64 ABI 細節(shadow space、red zone、`__chkstk`) | 崩潰 | 入口組語處理對齊;`-mno-red-zone`;避免大堆疊框 |
| AArch64 頁面大小(4K/64K)與 `virt` 差異 | 執行失敗 | 固定 QEMU `virt` + `-cpu max`;CI 驗證 |
| PE 重定位 | 載入失敗 | 保持 position-independent;`lld-link` 產生 `.reloc` |
| Secure Boot 阻擋 | 無法開機 | 測試環境關閉;M5 處理簽章 |
| 本機缺少 ARM QEMU/韌體 | 無法即時驗證 | CI 覆蓋;必要時安裝 `qemu-system-arm`、`qemu-efi-aarch64` |
| Linux kernel 版本/設定差異 | EFI stub 載入失敗 | 以 distro 標準 kernel 測試;錯誤碼顯示 |
| ELF 映像為 high-half / 需要 MMU | 跳轉失敗 | 以 `load_offset` 載入到物理位址,OS entry 自行建立 page table(AArch64 ArceOS 已驗證) |
| arceos snapshot 無 UEFI boot path | 無法直接開機 | AArch64 已以 `load_offset` + `bootarg = fdt` 開機成功;x86_64 multiboot 尚未支援 |

**未決問題**

1. 實機目標(哪塊 x86 主機板 / ARM 開發板)待定。
2. 自製 OS 的 kernel 映像格式(ELF64 可執行檔?平坦 binary?)待定;參考實作:`aerotensorg1` 的 arceos。
3. 是否需要在 M4 就支援 Secure Boot。
