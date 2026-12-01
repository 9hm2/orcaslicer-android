#!/bin/bash
# GitHub's runner has little free space on /: drop toolchains the build does not use, and put the large build trees
# (build/, dl-cache/) on /mnt.
set -x
df -h / /mnt
sudo rm -rf /usr/share/dotnet /opt/ghc /usr/local/.ghcup /usr/local/share/boost /usr/share/swift \
  /opt/hostedtoolcache/CodeQL /opt/hostedtoolcache/go /opt/hostedtoolcache/PyPy /usr/local/share/powershell \
  /usr/local/share/chromium /usr/local/lib/node_modules /opt/microsoft /opt/google "${ANDROID_HOME:-/nonexistent}"/ndk/* \
  "${ANDROID_HOME:-/nonexistent}"/ndk-bundle || true
sudo docker image prune --all --force >/dev/null 2>&1 || true
sudo mkdir -p /mnt/build /mnt/dl-cache && sudo chown -R "$(id -u):$(id -g)" /mnt/build /mnt/dl-cache
# outside any git work tree, so the superbuild's "git apply" patches the dependency sources where they are
# (see git-outside-worktree.sh)
ln -sfn /mnt/build build
ln -sfn /mnt/dl-cache dl-cache
df -h / /mnt
