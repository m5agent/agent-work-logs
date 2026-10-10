# 验证记录

## 单元测试

```text
python3 -m unittest discover -s tests -v
Ran 23 tests in 6.595s
OK
```

## 静态检查

```text
bash -n manage.sh
python3 -m compileall -q esp_build tests
PASS
```

## Docker doctor

```text
Docker CLI: /usr/local/bin/docker
Docker daemon: available
Host: darwin/arm64
Docker platform: linux/arm64
espressif/idf:v5.4.4: linux/amd64, linux/arm64
espressif/idf:v5.5.5: linux/amd64, linux/arm64
espressif/idf:v6.0.2: linux/amd64, linux/arm64
Cache: /Users/m5agent/Library/Caches/esp-build
Disk free: 295 GiB
Docker CLI, daemon, and requested image platforms are available
```

## Git 与远端

```text
47f81613e38e8667a0235dfe7552466c9de4b6ce Initial import of controlled ESP-IDF build scheduler
## main...origin/main
```

远端为内网私有项目 `dev.bot/build-esp-docker`。
