# MiniKV

[![CI](https://github.com/weiguang2345/http_test/actions/workflows/ci.yml/badge.svg)](https://github.com/weiguang2345/http_test/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/weiguang2345/http_test)](https://github.com/weiguang2345/http_test/releases/latest)

一个用 C99 编写的教学型内存键值存储（MiniKV），提供命令行（CLI）和 HTTP 两种交互方式，并附带一个简单的 Web 控制台。

## 功能

- 内存键值存储：支持 `SET key value`、`GET key`，最多 1024 条记录
- 两种运行模式：交互式命令行，或 HTTP 服务（默认端口 `8080`）
- Web 控制台：浏览器访问 `http://localhost:8080/` 即可执行命令
- HTTP API：`/api/query`、`/api/health`，并托管 `web/` 下的静态文件
- 单元测试：基于 [Check](https://libcheck.github.io/check/) 的存储模块测试

## 目录结构

```
http_test/
├── CMakeLists.txt          # 构建脚本（主程序 + 测试 + CTest）
├── include/                # 头文件：storage / parser / engine / http_server / api_handler
├── src/                    # 源码
│   ├── main.c              # 入口，选择 CLI 或 HTTP 模式
│   ├── parser.c            # 命令解析（SET / GET）
│   ├── engine.c            # 命令执行与 JSON 结果组装
│   ├── storage.c           # 内存键值存储
│   ├── http_server.c       # 基于 socket 的 HTTP/1.0 服务
│   └── api_handler.c       # 路由、API 处理与静态文件服务
├── test/test_storage.c     # Check 单元测试
├── web/                    # Web 控制台（index.html / app.js / style.css）
├── docs/                   # 相关电子书资料
└── .github/workflows/      # CI 与发布流水线
```

## 构建

依赖：CMake ≥ 3.16、支持 C99 的编译器；运行测试还需要 libcheck。

```bash
# Debian / Ubuntu 安装测试依赖
sudo apt-get install -y check

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

静态链接（Linux，生成不依赖系统 glibc 版本的可执行文件）：

```bash
cmake -S . -B build -DMINIKV_STATIC=ON
cmake --build build --parallel
```

## 运行

```bash
./build/minikv
# Choose mode: 1 for CLI, 2 for HTTP:
```

- **CLI 模式（1）**：输入 `SET name minikv`、`GET name` 等命令，`Ctrl+D` 退出
- **HTTP 模式（2）**：服务监听 `0.0.0.0:8080`

> 程序会按以下顺序查找静态文件：环境变量 `MINIKV_WEB_ROOT` 指定目录 → 当前目录上一级的 `web/` → 当前目录的 `web/`。
> 因此在 `build/` 目录中运行（`cd build && ./minikv`）或解压发布包后在根目录运行都可以正常加载前端页面。

### HTTP API

| 方法与路径 | 请求体 | 说明 | 示例响应 |
| --- | --- | --- | --- |
| `POST /api/query` | `SET key value` 或 `GET key` | 执行一条命令 | `{"status":"ok"}` / `{"value":"minikv"}` |
| `GET /api/health` | — | 健康检查 | `{"status":"ok"}` |
| `GET /` | — | Web 控制台首页 | `index.html` |
| `GET /<文件名>` | — | `web/` 下的静态文件 | `style.css` / `app.js` |

```bash
curl -s http://127.0.0.1:8080/api/health
curl -s -X POST --data 'SET name minikv' http://127.0.0.1:8080/api/query
curl -s -X POST --data 'GET name' http://127.0.0.1:8080/api/query
```

## 测试

```bash
ctest --test-dir build --output-on-failure
```

## CI 与发布

- **CI**（`.github/workflows/ci.yml`）：推送到 `main`、提交 PR 或推送 `v*` 标签时，自动配置构建、运行单元测试，并对 CLI 与 HTTP 模式做冒烟测试。
- **发布**（`.github/workflows/release.yml`）：推送形如 `v1.0.0` 的标签（或在 Actions 页面手动指定已有标签）后，自动静态构建、运行测试、校验标签与 `CMakeLists.txt` 中的版本号一致，然后创建 GitHub Release 并上传 `minikv-vX.Y.Z-linux-x86_64.tar.gz` 与 `SHA256SUMS`。

发布步骤示例：

```bash
# 1. 修改 CMakeLists.txt 中的 VERSION
# 2. 提交并打标签
git tag v1.0.0
git push origin main --tags
```

## 相关链接

- 电子书：[成为开发者 MiniKV Web](https://soda.dnggentle.art/%E6%88%90%E4%B8%BA%E5%BC%80%E5%8F%91%E8%80%85minikv-web)（离线副本见 `docs/成为开发者MiniKVWeb.epub`）
- Releases：<https://github.com/weiguang2345/http_test/releases>
