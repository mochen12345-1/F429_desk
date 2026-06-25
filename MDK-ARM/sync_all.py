import os
import xml.etree.ElementTree as ET
import tkinter as tk
from tkinter import messagebox
import shutil
import glob
import subprocess
import time

# 隐藏自身控制台窗口（只关自己，不影响其他进程）
try:
    import ctypes
    ctypes.windll.user32.ShowWindow(ctypes.windll.kernel32.GetConsoleWindow(), 0)
except Exception:
    pass


# ============================================================
# 关闭与本工程相关的编辑器进程（不杀其他工程）
# ============================================================
def close_project_editors(project_dir):
    """只杀死命令行中包含 project_dir 路径的编辑器进程"""
    current_pid = os.getpid()
    project_path = os.path.abspath(project_dir)  # 保持 Windows 反斜杠，匹配命令行

    for img in ["UV4.exe", "Code.exe", "clion64.exe"]:
        try:
            ps_cmd = (
                f'Get-CimInstance Win32_Process -Filter "Name=\'{img}\'" | '
                f'Where-Object {{ $_.CommandLine -like \'*{project_path}*\' }} | '
                f'Select-Object -ExpandProperty ProcessId'
            )
            r = subprocess.run(
                ["powershell", "-NoProfile", "-Command", ps_cmd],
                capture_output=True, text=True,
                creationflags=subprocess.CREATE_NO_WINDOW,
                timeout=5,
            )
            for pid_str in r.stdout.strip().split():
                try:
                    pid = int(pid_str.strip())
                    if pid != current_pid:
                        subprocess.run(
                            ["taskkill", "/F", "/PID", str(pid)],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                            creationflags=subprocess.CREATE_NO_WINDOW,
                        )
                except ValueError:
                    pass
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
    return p.replace('/', '\\') if p else p


def norm_fwd(p):
    return p.replace('\\', '/') if p else p


# ============================================================
# 启用 USE MicroLIB
# ============================================================
def enable_microlib(uvprojx_path):
    """在 Keil 工程中勾选 USE MicroLIB"""
    base, _ = os.path.splitext(uvprojx_path)
    xml_path = base + '.xml'
    os.rename(uvprojx_path, xml_path)
    try:
        tree = ET.parse(xml_path)
        root = tree.getroot()
        target_option = root.find('.//Targets/Target/TargetOption')
        if target_option is None:
            target_option = root.find('.//TargetOption')
        if target_option is not None:
            ml = target_option.find('USE_MICROLIB')
            if ml is None:
                ml = ET.SubElement(target_option, 'USE_MICROLIB')
            ml.text = '1'
        indent(root)
        tree.write(xml_path, encoding='utf-8', xml_declaration=True)
        os.rename(xml_path, uvprojx_path)
        return True
    except Exception:
        if os.path.exists(xml_path):
            os.rename(xml_path, uvprojx_path)
        return False


# ============================================================
# 核心同步
# ============================================================
def sync_folder(uvprojx_path, folder_path, group_name):
    """同步单个文件夹，返回 (added_c, removed_c, added_h, added_list, h_path)"""
    proj_dir = os.path.dirname(uvprojx_path)
    base, _ = os.path.splitext(uvprojx_path)
    xml_path = base + '.xml'

    os.rename(uvprojx_path, xml_path)
    try:
        tree = ET.parse(xml_path)
        root = tree.getroot()

        groups_parent = root.find('.//Targets/Target/Groups') or root.find('.//Groups')

        include_node = root.find('.//Targets/Target/VariousControls/IncludePath') \
                       or root.find('.//Cads/VariousControls/IncludePath')

        # 查找 Group（先不创建）
        target_group = None
        for g in groups_parent.findall('Group'):
            gn = g.find('GroupName')
            if gn is not None and gn.text == group_name:
                target_group = g
                break

        # 只扫描当前目录的直接文件（不递归）
        # 外层 os.walk 已逐层调用 sync_folder
        folder_rel = norm_fwd(os.path.relpath(folder_path, start=proj_dir))
        skip_patterns = ('_template.c', '_template.cpp', '_template.cc')
        c_exts = {'.c', '.cpp', '.cc'}
        h_exts = {'.h', '.hpp', '.hh'}

        disk_c = set()
        has_h = False
        try:
            for f in os.listdir(folder_path):
                full = os.path.join(folder_path, f)
                if not os.path.isfile(full):
                    continue
                if any(f.lower().endswith(e) for e in c_exts):
                    if any(f.endswith(p) for p in skip_patterns):
                        continue
                    rel = norm_fwd(os.path.relpath(full, start=proj_dir))
                    disk_c.add(rel)
                if any(f.lower().endswith(e) for e in h_exts):
                    has_h = True
        except PermissionError:
            pass

        # 如果 Group 根本不存在且磁盘上也没有 .c 源文件，直接跳过
        # （仅有 .h 的文件夹不创建空 Group）
        if target_group is None and not disk_c:
            os.rename(xml_path, uvprojx_path)
            return 0, 0, 0, [], None

        # 确保 Group 存在
        if target_group is None:
            target_group = ET.SubElement(groups_parent, 'Group')
            ET.SubElement(target_group, 'GroupName').text = group_name

        files_node = target_group.find('Files')
        if files_node is None:
            files_node = ET.SubElement(target_group, 'Files')

        # 读取当前 Group 现有文件
        existing_c = {}
        for f in files_node.findall('File'):
            fp = f.find('FilePath')
            if fp is not None and fp.text:
                existing_c[norm_fwd(fp.text)] = f

        # 扫描所有 Group 的全部文件路径（用于跨 Group 去重）
        all_project_files = set()
        for g in groups_parent.findall('Group'):
            gf = g.find('Files')
            if gf is None:
                continue
            for f in gf.findall('File'):
                fp = f.find('FilePath')
                if fp is not None and fp.text:
                    all_project_files.add(norm_fwd(fp.text))

        existing_h = set()
        if include_node is not None and include_node.text:
            existing_h = {norm_fwd(p.strip()) for p in include_node.text.split(';') if p.strip()}

        # 同步删除
        removed_c = 0
        to_rm = [
            elem
            for path, elem in existing_c.items()
            if path.startswith(folder_rel) and (
                not os.path.exists(os.path.join(proj_dir, norm(path)))
                or any(path.endswith(p) for p in skip_patterns)
            )
        ]
        for elem in to_rm:
            files_node.remove(elem)
        removed_c = len(to_rm)

        # 添加新 .c（跨 Group 去重）
        added_c = 0
        added_list = []
        for c_path in sorted(disk_c):
            if c_path not in all_project_files:
                fn = ET.SubElement(files_node, 'File')
                ET.SubElement(fn, 'FileName').text = os.path.basename(norm(c_path))
                ET.SubElement(fn, 'FileType').text = '1'
                ET.SubElement(fn, 'FilePath').text = norm_fwd(c_path)
                added_c += 1
                added_list.append(c_path)
        # 头文件目录路径（使用 .h 实际所在目录，确保编译能找到头文件）
        h_path = folder_rel if (has_h and include_node is not None and folder_rel not in existing_h) else None

        # 添加头文件路径
        added_h = 0
        if has_h and include_node is not None:
            if folder_rel not in existing_h:
                existing_h.add(folder_rel)
                added_h = 1
            include_node.text = ';'.join(norm(p) for p in sorted(existing_h) if p)

        # 保存
        indent(root)
        tree.write(xml_path, encoding='utf-8', xml_declaration=True)
        os.rename(xml_path, uvprojx_path)

        return added_c, removed_c, added_h, added_list, h_path

    except Exception:
        if os.path.exists(xml_path):
            os.rename(xml_path, uvprojx_path)
        raise


# ============================================================
# 扫描并同步
# ============================================================
def find_proj_dir(start_path):
    files = glob.glob(os.path.join(start_path, '*.uvprojx'))
    return files[0] if files else None


EXCLUDE_DIRS = {'MDK-ARM', 'EWARM', 'TrueSTUDIO', '.git', '.svn', '__pycache__',
                '.settings', 'Debug', 'Release', 'build', 'output', 'CMSIS'}


def auto_sync(uvprojx_path):
    """自动同步，返回 (总计数, 错误列表)"""
    proj_dir = os.path.dirname(uvprojx_path)
    parent_dir = os.path.dirname(proj_dir)

    if not os.path.isdir(parent_dir):
        raise Exception(f"上级目录不存在: {parent_dir}")

    # 备份
    bak = uvprojx_path + '.bak'
    if not os.path.exists(bak):
        shutil.copy2(uvprojx_path, bak)

    # 先勾选 MicroLIB
    enable_microlib(uvprojx_path)

    total_added_c = 0
    total_removed_c = 0
    total_added_h = 0
    total_folders = 0
    details_map = {}        # group_name -> {added_list: [], h_path: bool, removed_c: int}
    errors = []

    for entry in sorted(os.listdir(parent_dir)):
        entry_path = os.path.join(parent_dir, entry)
        if not os.path.isdir(entry_path):
            continue
        if entry in EXCLUDE_DIRS:
            continue
        if norm_fwd(os.path.abspath(entry_path)) == norm_fwd(os.path.abspath(proj_dir)):
            continue

        for subdir, dirs, files in os.walk(entry_path):
            dirs[:] = [d for d in dirs if d not in EXCLUDE_DIRS]

            # Group 只取 2 层深度（如 Core/BSP），底下子目录的文件都归到这个 Group
            # 使用正斜杠以匹配原工程格式
            rel = os.path.relpath(subdir, start=parent_dir)
            rel_parts = rel.split(os.sep)
            if len(rel_parts) > 2:
                rel = os.path.join(rel_parts[0], rel_parts[1])
            group_name = norm_fwd(rel)

            try:
                added_c, removed_c, added_h, added_list, h_path = sync_folder(uvprojx_path, subdir, group_name)
                total_added_c += added_c
                total_removed_c += removed_c
                total_added_h += added_h
                total_folders += 1
                if added_list or h_path or removed_c:
                    if group_name not in details_map:
                        details_map[group_name] = {'added_list': [], 'h_path': False, 'removed_c': 0}
                    d = details_map[group_name]
                    d['added_list'].extend(added_list)
                    if h_path:
                        d['h_path'] = True
                    d['removed_c'] += removed_c
            except Exception as e:
                errors.append(f"[{group_name}] {e}")

    # 将 details_map 转成列表方便序列化
    added_details = [(k, v['added_list'], v['h_path'], v['removed_c']) for k, v in details_map.items()]

    return {
        'folders': total_folders,
        'added_c': total_added_c,
        'removed_c': total_removed_c,
        'added_h': total_added_h,
        'details': added_details,
    }, errors


# ============================================================
# 入口
# ============================================================

def show_result(title, text):
    """弹出可滚动的文本窗口（替代 messagebox，不限长度）"""
    win = tk.Toplevel()
    win.title(title)
    win.geometry("700x500")
    win.attributes('-topmost', True)

    frame = tk.Frame(win)
    frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)

    text_widget = tk.Text(frame, wrap=tk.NONE, font=("Consolas", 10))
    v_scroll = tk.Scrollbar(frame, orient=tk.VERTICAL, command=text_widget.yview)
    h_scroll = tk.Scrollbar(frame, orient=tk.HORIZONTAL, command=text_widget.xview)
    text_widget.configure(yscrollcommand=v_scroll.set, xscrollcommand=h_scroll.set)

    text_widget.grid(row=0, column=0, sticky="nsew")
    v_scroll.grid(row=0, column=1, sticky="ns")
    h_scroll.grid(row=1, column=0, sticky="ew")
    frame.grid_rowconfigure(0, weight=1)
    frame.grid_columnconfigure(0, weight=1)

    text_widget.insert(tk.END, text)
    text_widget.configure(state=tk.DISABLED)

    btn = tk.Button(win, text="确定", command=win.destroy, width=10)
    btn.pack(pady=(0, 10))

    win.grab_set()
    win.wait_window()


def main():
    script_dir = os.path.dirname(os.path.abspath(__file__))
    uvprojx_path = find_proj_dir(script_dir)

    if uvprojx_path is None:
        root = tk.Tk()
        root.withdraw()
        messagebox.showerror("错误", f"未在 {script_dir} 中找到 .uvprojx 工程文件！")
        root.destroy()
        return

    # 只关闭与本工程相关的编辑器进程
    proj_dir = os.path.dirname(uvprojx_path)
    parent_dir = os.path.dirname(proj_dir)
    close_project_editors(parent_dir)
    time.sleep(1)

    root = tk.Tk()
    root.withdraw()

    try:
        counts, errors = auto_sync(uvprojx_path)

        lines = []

        # 摘要
        parts = []
        if counts['added_c']:
            parts.append(f"新增 {counts['added_c']} 个 C 文件")
        if counts['removed_c']:
            parts.append(f"移除 {counts['removed_c']} 个已删除的 C 文件")
        if counts['added_h']:
            parts.append(f"添加 {counts['added_h']} 个头文件目录")
        if counts['folders']:
            parts.append(f"扫描 {counts['folders']} 个文件夹")

        lines.append("+ USE MicroLIB 已勾选")
        if parts:
            lines.append("+ " + '，'.join(parts))
        else:
            lines.append("+ 所有文件已同步，无需变更")

        total = counts['folders'] + len(errors)
        success_count = counts['folders']
        fail_count = len(errors)
        lines.append("")
        lines.append(f"总计: {total}  成功: {success_count}  失败: {fail_count}")

        # 变更摘要（按 Group 显示，不列具体文件路径）
        if counts['details']:
            lines.append("")
            lines.append("变更详情:")
            for group_name, added_list, h_path, removed_c in counts['details']:
                parts = []
                if added_list:
                    parts.append(f"新增 {len(added_list)} 个文件")
                if h_path:
                    parts.append(f"添加头文件目录")
                if removed_c:
                    parts.append(f"移除 {removed_c} 个已删除文件")
                if parts:
                    lines.append(f"  [{group_name}] {'，'.join(parts)}")
        else:
            lines.append("")
            lines.append("无新增或移除文件")

        if errors:
            lines.append("")
            lines.append("失败详情:")
            for e in errors:
                lines.append(f"  - {e}")

        show_result("同步完成", '\n'.join(lines))
        root.destroy()

    except Exception as e:
        messagebox.showerror("错误", str(e))
        root.destroy()


if __name__ == '__main__':
    main()
