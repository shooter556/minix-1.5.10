# minix-1.5.10

在 86Box 里重现 Minix 1.5 / minix386 / 早期 Linux（0.01 ~ 0.12）开发环境用的软盘。

## 目录

| 路径 | 说明 |
|---|---|
| `origin/` | Minix 1.5 原版发行盘（360K），只保存，不修改 |
| `disks/<名字>/` | 自制软盘的内容，按普通文件维护 |
| `disks/<名字>.meta` | 该盘每个文件/目录的 mode、uid、gid、mtime |
| `tools/minixfs.py` | Minix v1 文件系统打包 / 解包工具（纯 Python，不需要 root） |
| `build/<名字>.flp` | 生成的 1.2M 软盘镜像，给 86Box 用（不进 git） |

## 生成软盘

```sh
make            # 生成全部 build/*.flp，只重建有改动的盘
make list       # 列出所有盘名
```

在 86Box 里挂载 `build/<名字>.flp` 即可。

## 修改盘的内容

1. 直接编辑 / 新增 / 删除 `disks/<名字>/` 下的文件。
2. `make`。新增的文件会自动加进 `.meta`（默认 0644，可执行文件 0755，uid/gid 0，
   mtime 取文件当前时间），删掉的文件会从 `.meta` 去掉。
3. 想改某个文件在 Minix 里的权限、属主或日期，直接改 `.meta` 里那一行后再 `make`。

`.meta` 每行格式：

```
<八进制 mode> <uid> <gid> <mtime(ISO-8601)> <路径>
100744 0 0 1991-09-17T11:45:00+09:00 bash.sh
```

注意：

- 文件名最长 14 个字符（Minix v1 限制），只支持普通文件和目录。
- `disks/` 下的文件不做换行转换（`.gitattributes`），文本文件必须是 LF。
- 只改文件内容时 `.meta` 里的 mtime 不会变，需要的话手动改。

## 在 VM 里改了软盘

如果在 Minix 里往软盘写了东西，`make` 会拒绝覆盖这张盘，防止改动丢失：

```sh
make diff D=bash   # 只看 VM 改了什么，不写任何东西
make pull D=bash   # 把 VM 的改动拿回 disks/bash 和 disks/bash.meta
make               # 之后正常生成
```

不要 VM 里的改动、直接重新生成：`tools/minixfs.py pack -f disks/bash build/bash.flp`

## 工具直接用法

```sh
tools/minixfs.py ls     build/bash.flp            # 列出镜像内容
tools/minixfs.py unpack img.flp disks/foo         # 新导入一张已有的盘
tools/minixfs.py pack   disks/foo build/foo.flp   # 生成镜像（-u 同步 .meta）
```

每个子命令都有 `-h/--help`。`pack` 和 `unpack` 都支持 `-n/--dry-run`（只显示会发生什么）
和 `-f/--force`（覆盖）。

生成的镜像格式与 Minix 1.5 `mkfs` 一致：1200 块、408 个 inode、14 字符文件名、magic 0x137f。
同样的输入每次生成的镜像逐字节相同。
