#!/bin/bash
# git for the dependency superbuild in CI. Orca's deps/CMakeLists.txt asks "rev-parse --is-inside-work-tree" and, in a
# git checkout, patches with "git apply --directory <build dir relative to the Orca checkout>", which assumes the build
# tree inside that checkout; here it is on /mnt ("../../..."), which git rejects. Answering "not a work tree" makes
# the patches apply in the dependency's own source folder, outside any work tree. Everything else is plain git.
[ "$1 $2" = "rev-parse --is-inside-work-tree" ] && { echo false; exit 128; }
exec git "$@"
