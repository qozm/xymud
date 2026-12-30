# 小雨西游（xymud）UTF-8 版运行镜像
# FluffOS v2019 驱动预编译镜像（源码：harness-2 esxi-project/fluffos master，
# commit d8c40ee = v2019.20220507；构建于 172.16.254.101，2026-12-07）。
# CI 不再从 GitHub 现场克隆+编译，避免 DPI 掐流导致单次数十分钟重试。
# 依赖修复：fork 的 ffi 包需 pkg-config+libffi-dev，pcre 包实际找的是 PCRE2
# （原 Dockerfile 的 libpcre3-dev 是错的，即便 clone 成功 cmake 也会失败）。
ARG FLUFFOS_DRIVER_IMAGE=harness.cloudops.eu.org/esxi-project/docker-esxi-harness/ci-images/fluffos-driver:v2019.20220507
# 运行环境已预装驱动所需系统库（Ubuntu 22.04 + libicu70/libmariadb3 等），
# 避免每次 CI 访问 Docker Hub / apt 源受外网超时影响。
ARG BASE_IMAGE=harness.cloudops.eu.org/esxi-project/docker-esxi-harness/mud/xymud-base:ubuntu22
FROM ${FLUFFOS_DRIVER_IMAGE} AS builder

FROM ${BASE_IMAGE}

ENV DEBIAN_FRONTEND=noninteractive \
    LANG=C.UTF-8 \
    LC_ALL=C.UTF-8

RUN ln -snf /usr/share/zoneinfo/Asia/Shanghai /etc/localtime

COPY --from=builder /usr/local/bin/driver /usr/local/bin/driver
COPY docker/entrypoint.sh /usr/local/bin/entrypoint.sh
RUN chmod +x /usr/local/bin/entrypoint.sh

# MUDLIB 内置到镜像；部署时首次运行会播种到宿主机持久化目录
COPY . /mud

WORKDIR /mud

EXPOSE 5555 6666 8888

ENTRYPOINT ["/usr/local/bin/entrypoint.sh"]
CMD ["config.ini"]
