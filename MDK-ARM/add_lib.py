import os
import xml.etree.ElementTree as ET
import tkinter as tk
from tkinter import filedialog, messagebox
import subprocess
import time
import shutil

# 启动时隐藏控制台窗口（关闭 py.exe 的黑色命令行窗口）
try:
    import ctypes
    ctypes.windll.user32.ShowWindow(
        ctypes.windll.kernel32.GetConsoleWindow(), 0)
except Exception:
    pass

# ============================================================
# 工具函数
# ============================================================
def indent(elem, level=0):
    i = "\n" + level * "    "
    if len(elem):
        if not elem.text or not elem.text.strip():
            elem.text = i + "    "
        if not elem.tail or not elem.tail.strip():
            elem.tail = i
        for child in elem:
            indent(child, level + 1)
        if not elem.tail or not elem.tail.strip():
            elem.tail = i
    else:
        if level and (not elem.tail or not elem.tail.strip()):
            elem.tail = i


def norm(p):
    """统一路径分隔符为反斜杠（Keil 使用）"""
    return p.replace('/', '\\') if p else p


def norm_fwd(p):
    """统一路径分隔符为正斜杠（内存比较用）"""
    return p.replace('\\', '/') if p else p


def close_editors():
    """关闭 Keil / VS Code / CLion 等编辑器进程"""
    editors_closed = []
    editors_failed = []
    processes = {
        "UV4.exe": "Keil uVision",
        "Code.exe": "Visual Studio Code",
        "clion64.exe": "CLion",
        "devenv.exe": "Visual Studio",
    }
    for process, name in processes.items():
        try:
            result = subprocess.run(
                ["tasklist", "/FI", f"IMAGENAME eq {process}"],
                capture_output=True, text=True,
                creationflags=subprocess.CREATE_NO_WINDOW,
            )
            if process.lower() in result.stdout.lower():
                subprocess.run(
                    ["taskkill", "/IM", process, "/T"],
                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                    creationflags=subprocess.CREATE_NO_WINDOW,
                )
                time.sleep(1)
                result = subprocess.run(
                    ["tasklist", "/FI", f"IMAGENAME eq {process}"],
                    capture_output=True, text=True,
                    creationflags=subprocess.CREATE_NO_WINDOW,
                )
                if process.lower() not in result.stdout.lower():
                    editors_closed.append(name)
                else:
                    subprocess.run(
                        ["taskkill", "/IM", process, "/F", "/T"],
                        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                        creationflags=subprocess.CREATE_NO_WINDOW,
                    )
                    editors_closed.append(f"{name} (强制关闭)")
        except Exception as e:
            editors_failed.append(f"{name}: {str(e)}")
    return editors_closed, editors_failed


# ============================================================
# 核心同步逻辑
# ============================================================
def sync_files_to_keil(uvprojx_path, folder_path, group_name, mode, sync_delete):
    """
    将文件夹中的 .c/.h 文件同步到 Keil 工程。

    参数:
        uvprojx_path: .uvprojx 文件路径
        folder_path:  源码文件夹路径 (例如 Drivers/STM32F4xx_HAL_Driver，会自动递归 Src/Inc)
        group_name:   Keil 分组名
        mode:         0=全部, 1=仅 .c, 2=仅 .h 路径
        sync_delete:  是否同步删除磁盘上已不存在的文件引用
    """
    proj_dir = os.path.dirname(uvprojx_path)
    base, _ = os.path.splitext(uvprojx_path)
    xml_path = base + '.xml'

    # 备份原始工程
    backup_path = uvprojx_path + ".bak"
    if not os.path.exists(backup_path):
        shutil.copy2(uvprojx_path, backup_path)

    os.rename(uvprojx_path, xml_path)

    try:
        tree = ET.parse(xml_path)
        root = tree.getroot()

        # --- 解析 XML 节点 ---
        groups_parent = root.find('.//Targets/Target/Groups') or root.find('.//Groups')

        include_node = None
        if mode in (0, 2):
            include_node = (
                root.find('.//Targets/Target/VariousControls/IncludePath')
                or root.find('.//Cads/VariousControls/IncludePath')
            )
            if include_node is None:
                raise Exception("无法在工程中找到 Include Path 节点，请检查工程是否损坏。")

        # --- 查找或创建 Group ---
        files_node = None
        if mode in (0, 1):
            target_group = None
            for g in groups_parent.findall('Group'):
                gn = g.find('GroupName')
                if gn is not None and gn.text == group_name:
                    target_group = g
                    break
            if target_group is None:
                target_group = ET.SubElement(groups_parent, 'Group')
                ET.SubElement(target_group, 'GroupName').text = group_name
            files_node = target_group.find('Files')
            if files_node is None:
                files_node = ET.SubElement(target_group, 'Files')

        # --- 读取工程现有内容（统一归一化为正斜杠，避免路径分隔符不一致导致重复添加） ---
        existing_c = {}  # {normalized_path: File_XML_Element}
        if files_node is not None:
            for f in files_node.findall('File'):
                fp = f.find('FilePath')
                if fp is not None and fp.text:
                    existing_c[norm_fwd(fp.text)] = f

        existing_h = set()
        if include_node is not None and include_node.text:
            existing_h = {norm_fwd(p.strip()) for p in include_node.text.split(';') if p.strip()}

        # --- 扫描磁盘上的实际文件 ---
        folder_rel = norm_fwd(os.path.relpath(folder_path, start=proj_dir))
        c_exts = {'.c', '.cpp', '.cc'}
        h_exts = {'.h', '.hpp', '.hh'}

        disk_c = set()
        disk_h_dirs = set()

        for subdir, _, files in os.walk(folder_path):
            rel_dir = norm_fwd(os.path.relpath(subdir, start=proj_dir))
            # 仅当目录下有头文件时才添加 IncludePath（避免空目录污染）
            if any(f.lower().endswith(tuple(h_exts)) for f in files):
                disk_h_dirs.add(rel_dir)
            for f in files:
                if any(f.lower().endswith(e) for e in c_exts):
                    disk_c.add(norm_fwd(os.path.relpath(os.path.join(subdir, f), start=proj_dir)))

        # --- 同步删除：磁盘上已不存在的文件，从工程中移除引用 ---
        removed_c = removed_h = 0
        if sync_delete:
            if mode in (0, 1) and files_node is not None:
                to_rm = [
                    elem
                    for path, elem in existing_c.items()
                    if path.startswith(folder_rel) and not os.path.exists(
                        os.path.join(proj_dir, norm(path))
                    )
                ]
                for elem in to_rm:
                    files_node.remove(elem)
                removed_c = len(to_rm)

            if mode in (0, 2) and include_node is not None:
                to_rm_h = {
                    p
                    for p in existing_h
                    if p.startswith(folder_rel) and not os.path.exists(
                        os.path.join(proj_dir, norm(p))
                    )
                }
                existing_h -= to_rm_h
                removed_h = len(to_rm_h)

        # --- 添加新增的文件 ---
        added_c = added_h = 0
        if mode in (0, 1) and files_node is not None:
            for c_path in sorted(disk_c):
                if c_path not in existing_c:
                    fn = ET.SubElement(files_node, 'File')
                    ET.SubElement(fn, 'FileName').text = os.path.basename(norm(c_path))
                    ET.SubElement(fn, 'FileType').text = '1'
                    ET.SubElement(fn, 'FilePath').text = norm(c_path)
                    added_c += 1

        if mode in (0, 2) and include_node is not None:
            new_h = disk_h_dirs - existing_h
            existing_h |= new_h
            added_h = len(new_h)

        # --- 写回 IncludePath（保持反斜杠风格，Keil 原生格式） ---
        if mode in (0, 2) and include_node is not None:
            include_node.text = ';'.join(norm(p) for p in sorted(existing_h) if p)

        # --- 保存 ---
        indent(root)
        tree.write(xml_path, encoding='utf-8', xml_declaration=True)
        os.rename(xml_path, uvprojx_path)

        # --- 结果摘要 ---
        lines = []
        if sync_delete:
            parts = []
            if removed_c:
                parts.append(f"删除了 {removed_c} 个不存在的 C 文件")
            if removed_h:
                parts.append(f"删除了 {removed_h} 个不存在的头文件目录")
            if added_c:
                parts.append(f"新增了 {added_c} 个 C 文件")
            if added_h:
                parts.append(f"新增了 {added_h} 个头文件目录")
            if not parts:
                lines.append("无需变更，工程与磁盘完全一致。")
            else:
                lines.append("同步完成！" if (removed_c or removed_h) else "处理完成！")
                lines.extend(f"  - {p}" for p in parts)
        else:
            if added_c or added_h:
                lines.append(f"处理完成！")
                if added_c:
                    lines.append(f"  - 新增了 {added_c} 个 C 文件到分组 [{group_name}]")
                if added_h:
                    lines.append(f"  - 新增了 {added_h} 个头文件目录到全局路径")
            else:
                lines.append("无需变更，所有文件已存在。")

        return '\n'.join(lines)

    except Exception:
        if os.path.exists(xml_path):
            os.rename(xml_path, uvprojx_path)
        raise


# ============================================================
# GUI 界面（深色扁平主题）
# ============================================================
COLOR_BG = "#1e1e2e"
COLOR_CARD = "#2a2a3c"
COLOR_ACCENT = "#89b4fa"
COLOR_ACCENT_HOVER = "#74c7ec"
COLOR_TEXT = "#cdd6f4"
COLOR_TEXT_SECONDARY = "#a6adc8"
COLOR_BORDER = "#45475a"
COLOR_ENTRY_BG = "#363548"
COLOR_BTN_HOVER = "#3b3a4f"
COLOR_STATUSBAR_BG = "#181825"
FONT = ("Segoe UI", 10)
FONT_BOLD = ("Segoe UI", 10, "bold")
FONT_TITLE = ("Segoe UI", 15, "bold")
FONT_SMALL = ("Segoe UI", 9)


def _card(parent, text):
    """创建一个带左边框装饰的分组卡片标签"""
    frame = tk.Frame(parent, bg=COLOR_CARD, highlightbackground=COLOR_BORDER,
                     highlightthickness=1, bd=0)
    tip = tk.Frame(frame, bg=COLOR_ACCENT, width=3, height=28)
    tip.pack(side=tk.LEFT, fill=tk.Y, padx=0, pady=0)
    tip.pack_propagate(False)
    lbl = tk.Label(frame, text=text, font=FONT_BOLD, fg=COLOR_TEXT, bg=COLOR_CARD,
                   anchor=tk.W, padx=12, pady=6)
    lbl.pack(side=tk.LEFT, fill=tk.BOTH, expand=True)
    return frame


def _entry(parent, width=58):
    """创建一个深色输入框"""
    ent = tk.Entry(parent, font=FONT, fg=COLOR_TEXT, bg=COLOR_ENTRY_BG,
                   relief="flat", bd=0,
                   highlightthickness=1, highlightbackground=COLOR_BORDER,
                   highlightcolor=COLOR_ACCENT, insertbackground=COLOR_TEXT)
    ent.config(width=width)
    return ent


def _btn(parent, text, command, primary=False, width=12):
    """创建一个扁平按钮（深色版）"""
    if primary:
        bg = COLOR_ACCENT
        fg = COLOR_BG
        active_bg = COLOR_ACCENT_HOVER
        active_fg = COLOR_BG
        hlbg = COLOR_ACCENT
    else:
        bg = COLOR_CARD
        fg = COLOR_TEXT
        active_bg = COLOR_BTN_HOVER
        active_fg = COLOR_TEXT
        hlbg = COLOR_BORDER

    return tk.Button(parent, text=text, font=FONT, command=command,
                     bg=bg, fg=fg, activebackground=active_bg, activeforeground=active_fg,
                     relief="flat", bd=0,
                     padx=16, pady=8, cursor="hand2",
                     highlightthickness=1, highlightbackground=hlbg,
                     highlightcolor=hlbg, width=width)


# ============================================================
# 自动检测并同步 STM32F4xx_HAL_Driver
# ============================================================
def find_hal_driver(proj_dir):
    """从工程目录向上查找 STM32F4xx_HAL_Driver 路径"""
    # 相对 uvprojx 的常见位置
    candidates = [
        os.path.join(proj_dir, '..', 'Drivers', 'STM32F4xx_HAL_Driver'),
        os.path.join(proj_dir, 'Drivers', 'STM32F4xx_HAL_Driver'),
    ]
    for c in candidates:
        p = os.path.normpath(c)
        if os.path.isdir(p):
            return p
    return None


def sync_hal_driver(uvprojx_path, sync_delete):
    """自动同步 STM32F4xx_HAL_Driver 到 Keil 工程"""
    proj_dir = os.path.dirname(uvprojx_path)
    hal_path = find_hal_driver(proj_dir)
    if hal_path is None:
        return None  # 未找到 HAL 库

    # Src → .c 文件添加到 "STM32F4xx_HAL_Driver" 分组
    src = os.path.join(hal_path, 'Src')
    inc = os.path.join(hal_path, 'Inc')
    result_parts = []

    if os.path.isdir(src):
        msg = sync_files_to_keil(uvprojx_path, src, 'STM32F4xx_HAL_Driver', 1, sync_delete)
        result_parts.append(f"[Src] {msg.split(chr(10))[0]}")

    if os.path.isdir(inc):
        msg = sync_files_to_keil(uvprojx_path, inc, '', 2, sync_delete)
        result_parts.append(f"[Inc] {msg.split(chr(10))[0]}")

    return '\n'.join(result_parts)


class App(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("Keil & CubeMX 工程文件同步工具")
        self.geometry("740x540")
        self.configure(bg=COLOR_BG)
        self.resizable(False, False)

        self.close_before = tk.BooleanVar(value=True)
        self.sync_delete = tk.BooleanVar(value=True)
        self.auto_hal = tk.BooleanVar(value=True)

        self.create_widgets()

    def create_widgets(self):
        # ---------- 主容器（白色背景，无 padding 让卡片贴边） ----------
        main = tk.Frame(self, bg=COLOR_BG, padx=24, pady=24)
        main.pack(fill=tk.BOTH, expand=True)

        # ===== 标题区域 =====
        title_frame = tk.Frame(main, bg=COLOR_BG)
        title_frame.pack(fill=tk.X, pady=(0, 20))

        tk.Label(title_frame, text="Keil & CubeMX 工程同步",
                 font=FONT_TITLE, fg=COLOR_TEXT, bg=COLOR_BG, anchor=tk.W)\
            .pack(side=tk.LEFT)
        tk.Label(title_frame, text="v2.0",
                 font=FONT_SMALL, fg=COLOR_TEXT_SECONDARY, bg=COLOR_BG, anchor=tk.W)\
            .pack(side=tk.LEFT, padx=(8, 0), pady=(6, 0))

        # ===== 卡片 1：工程设置 =====
        c1 = _card(main, "工程设置")
        c1.pack(fill=tk.X, pady=(0, 2))

        c1_body = tk.Frame(main, bg=COLOR_BG, padx=4, pady=8)
        c1_body.pack(fill=tk.X, pady=(0, 14))

        # 1. 工程文件
        row1 = tk.Frame(c1_body, bg=COLOR_BG)
        row1.pack(fill=tk.X, pady=4)
        tk.Label(row1, text="Keil 工程文件", font=FONT, fg=COLOR_TEXT,
                 bg=COLOR_BG, width=14, anchor=tk.W).pack(side=tk.LEFT)
        self.entry_uvprojx = _entry(row1)
        self.entry_uvprojx.pack(side=tk.LEFT, padx=(0, 8), fill=tk.X, expand=True)
        _btn(row1, "浏览", self.select_uvprojx).pack(side=tk.LEFT)

        # 2. 源码文件夹
        row2 = tk.Frame(c1_body, bg=COLOR_BG)
        row2.pack(fill=tk.X, pady=4)
        tk.Label(row2, text="源码文件夹", font=FONT, fg=COLOR_TEXT,
                 bg=COLOR_BG, width=14, anchor=tk.W).pack(side=tk.LEFT)
        self.entry_folder = _entry(row2)
        self.entry_folder.pack(side=tk.LEFT, padx=(0, 8), fill=tk.X, expand=True)
        _btn(row2, "浏览", self.select_folder).pack(side=tk.LEFT)

        # 3. 分组名
        row3 = tk.Frame(c1_body, bg=COLOR_BG)
        row3.pack(fill=tk.X, pady=4)
        tk.Label(row3, text="目标分组名", font=FONT, fg=COLOR_TEXT,
                 bg=COLOR_BG, width=14, anchor=tk.W).pack(side=tk.LEFT)
        self.entry_group = _entry(row3, width=30)
        self.entry_group.insert(0, "BSP")
        self.entry_group.pack(side=tk.LEFT)

        # ===== 卡片 2：选项 =====
        c2 = _card(main, "选项")
        c2.pack(fill=tk.X, pady=(0, 2))

        c2_body = tk.Frame(main, bg=COLOR_BG, padx=4, pady=8)
        c2_body.pack(fill=tk.X, pady=(0, 14))

        # 模式 Radio
        mode_row = tk.Frame(c2_body, bg=COLOR_BG)
        mode_row.pack(fill=tk.X, pady=4)
        tk.Label(mode_row, text="添加模式", font=FONT, fg=COLOR_TEXT,
                 bg=COLOR_BG, width=14, anchor=tk.W).pack(side=tk.LEFT)

        self.mode = tk.IntVar(value=0)
        for text, val in [("全部 (.c + .h)", 0), ("仅 .c", 1), ("仅 .h 路径", 2)]:
            rb = tk.Radiobutton(mode_row, text=text, variable=self.mode, value=val,
                                font=FONT, fg=COLOR_TEXT, bg=COLOR_BG,
                                activebackground=COLOR_BG, activeforeground=COLOR_ACCENT,
                                selectcolor=COLOR_ENTRY_BG, relief="flat", bd=0,
                                highlightthickness=0)
            rb.pack(side=tk.LEFT, padx=(0, 16))

        # Check 选项
        chk_row = tk.Frame(c2_body, bg=COLOR_BG)
        chk_row.pack(fill=tk.X, pady=4)

        cb1 = tk.Checkbutton(chk_row, text="执行前关闭 Keil / VS Code / CLion 防止文件占用",
                             variable=self.close_before,
                             font=FONT, fg=COLOR_TEXT, bg=COLOR_BG,
                             activebackground=COLOR_BG, activeforeground=COLOR_ACCENT,
                             selectcolor=COLOR_ENTRY_BG, relief="flat", bd=0,
                             highlightthickness=0)
        cb1.pack(anchor=tk.W, pady=(0, 4))

        cb2 = tk.Checkbutton(chk_row, text="  自动同步 STM32F4xx_HAL_Driver 库文件",
                             variable=self.auto_hal,
                             font=FONT, fg=COLOR_TEXT, bg=COLOR_BG,
                             activebackground=COLOR_BG, activeforeground=COLOR_ACCENT,
                             selectcolor=COLOR_ENTRY_BG, relief="flat", bd=0,
                             highlightthickness=0)
        cb2.pack(anchor=tk.W, pady=(0, 4))

        cb3 = tk.Checkbutton(chk_row, text="  同步删除不存在的文件引用（保持工程与磁盘一致）",
                             variable=self.sync_delete,
                             font=FONT, fg=COLOR_TEXT, bg=COLOR_BG,
                             activebackground=COLOR_BG, activeforeground=COLOR_ACCENT,
                             selectcolor=COLOR_ENTRY_BG, relief="flat", bd=0,
                             highlightthickness=0)
        cb3.pack(anchor=tk.W)

        # ===== 底部按钮 =====
        btn_frame = tk.Frame(main, bg=COLOR_BG)
        btn_frame.pack(fill=tk.X, pady=(8, 0))

        # 占位
        tk.Label(btn_frame, text="", bg=COLOR_BG, width=14).pack(side=tk.LEFT)

        _btn(btn_frame, "执行同步", self.run_sync, primary=True, width=14)\
            .pack(side=tk.LEFT, padx=(0, 10))
        _btn(btn_frame, "退出", self.quit, width=10).pack(side=tk.LEFT)

        # ===== 状态栏 =====
        self.status_bar = tk.Label(self,
                                   text="就绪 — 请先保存 Keil / VS Code 中的工作",
                                   font=FONT_SMALL, fg=COLOR_TEXT_SECONDARY,
                                   bg=COLOR_STATUSBAR_BG, anchor=tk.W,
                                   relief="flat", bd=0,
                                   padx=20, pady=8)
        self.status_bar.pack(side=tk.BOTTOM, fill=tk.X)

    def select_uvprojx(self):
        fp = filedialog.askopenfilename(
            title="选择 Keil 工程文件",
            filetypes=[("Keil Project", "*.uvprojx"), ("All Files", "*.*")],
        )
        if fp:
            self.entry_uvprojx.delete(0, tk.END)
            self.entry_uvprojx.insert(0, fp)

    def select_folder(self):
        dp = filedialog.askdirectory(title="选择包含源码的文件夹")
        if dp:
            self.entry_folder.delete(0, tk.END)
            self.entry_folder.insert(0, dp)

    def run_sync(self):
        uvprojx_path = self.entry_uvprojx.get()
        folder_path = self.entry_folder.get()
        group_name = self.entry_group.get().strip()
        mode = self.mode.get()
        close_first = self.close_before.get()
        sync_delete = self.sync_delete.get()
        auto_hal = self.auto_hal.get()

        if not os.path.exists(uvprojx_path) or not uvprojx_path.endswith('.uvprojx'):
            self.lift()
            self.focus_force()
            return messagebox.showerror("错误", "请选择有效的 Keil 工程文件 (.uvprojx)")

        # 关闭编辑器
        closed_info = ""
        if close_first:
            self.status_bar.config(text="正在关闭 Keil / VS Code ...")
            self.update_idletasks()
            closed, failed = close_editors()
            if closed:
                closed_info = f"\n\n已关闭: {', '.join(closed)}"
            if failed:
                closed_info += f"\n未能关闭: {', '.join(failed)}"
            time.sleep(2)

        # 收集结果
        all_results = []
        hal_result = None

        try:
            # 第一步：自动同步 HAL 库
            if auto_hal:
                self.status_bar.config(text="正在自动同步 STM32F4xx_HAL_Driver ...")
                self.update_idletasks()
                hal_result = sync_hal_driver(uvprojx_path, sync_delete)
                if hal_result is None:
                    all_results.append("未找到 STM32F4xx_HAL_Driver 目录，跳过自动同步。")
                else:
                    all_results.append(hal_result)

            # 第二步：用户指定的文件夹同步
            if folder_path and group_name:
                if not os.path.isdir(folder_path):
                    self.lift()
                    self.focus_force()
                    return messagebox.showerror("错误", "请选择有效的源码文件夹")
                self.status_bar.config(text="正在处理工程 ...")
                self.update_idletasks()
                result = sync_files_to_keil(uvprojx_path, folder_path, group_name, mode, sync_delete)
                all_results.append(result)

            if not all_results:
                all_results.append("未执行任何同步操作（未选择源码文件夹且未勾选自动 HAL 同步）。")

            self.status_bar.config(text="处理完成！")
            self.lift()
            self.focus_force()
            self.update()
            messagebox.showinfo(
                "完成",
                '\n\n'.join(all_results) + closed_info + "\n\n现在可以重新打开 Keil / VS Code。"
            )

        except Exception as e:
            self.status_bar.config(text="处理失败！")
            self.lift()
            self.focus_force()
            self.update()
            messagebox.showerror("错误", str(e))


if __name__ == "__main__":
    app = App()
    app.mainloop()
