# 每次更新怎样上传 GitHub

本项目由助手管理本地提交；远程创建和推送由你执行。上传前先看助手本次提供的提交说明和验证结果。

## 第一次：创建仓库并连接

在 GitHub 登录后选择 **New repository**：

- Repository name：`AlgoMotion`
- Visibility：Public
- 不勾选自动生成 README、.gitignore 或 LICENSE，保留空仓库。

在项目目录打开 PowerShell，下面地址中的 `YOUR_USERNAME` 替换为你的 GitHub 用户名：

```powershell
Set-Location -LiteralPath 'D:\code\shusuan\DAZUOYE'
git status
git remote add origin https://github.com/YOUR_USERNAME/AlgoMotion.git
git push -u origin main
git push origin --tags
```

若 origin 已存在，先执行 `git remote -v` 检查，正确时直接 push，不重复 add。HTTPS 推送可能弹出 GitHub 登录界面，按提示登录即可，不把令牌写进代码、聊天或仓库。

## 后续更新

助手已经完成本地提交时，你通常只需：

```powershell
Set-Location -LiteralPath 'D:\code\shusuan\DAZUOYE'
git status
git log -3 --oneline
git push origin main
```

助手新增版本标签时再执行：

```powershell
git push origin --tags
```

不必重复 `git add` / `git commit` 已经提交的更改。你自己修改了文件而尚未提交时，先检查差异，再按实际文件名添加并提交：

```powershell
git diff
git add README.md
git commit -m "docs: clarify local build instructions"
git push origin main
```

## 遇到问题

- `not a git repository`：确认终端位于 DAZUOYE。
- `remote origin already exists`：检查 `git remote -v`，不要盲目重复添加或更换地址。
- `repository not found` / 无权限：检查用户名、仓库地址和登录账号。
- `rejected` / `non-fast-forward`：把完整错误发回来，先检查远程提交，再决定合并；不要使用 `--force`。
- 网络失败：本地提交仍在，恢复网络后重试相同 push。

提交作业前用 `git rev-parse HEAD` 取得真实提交 SHA，并在浏览器确认 GitHub 上对应提交可访问。
