#!/bin/sh
set -e

# MUDLIB 运行时需要写入的目录；log_file() 不会自动创建父目录
mkdir -p \
    log/static log/user log/system log/maze log/login log/cmds/file log/edit/backup \
    data data/user data/login data/board obj backup

exec /usr/local/bin/driver "$@"
