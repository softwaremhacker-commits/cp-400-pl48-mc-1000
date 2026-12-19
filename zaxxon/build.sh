#!/bin/sh
# Recompila o zaxxon MC-1000 (TLOAD gaming e BASIC LOAD+RUN).
# ATENCAO: binario com mais de 16 KB - exige ROM B + PL48 (48 KB).
# Usa o z88dk local do projeto do Freeway se existir, senao o do PATH.
set -e
cd "$(dirname "$0")"
if [ -x ../freeway-mc1000/tools/z88dk/bin/zcc ]; then
    Z88DK_HOME="$PWD/../freeway-mc1000/tools/z88dk"
    PATH="$Z88DK_HOME/bin:$PATH"
    ZCCCFG="$Z88DK_HOME/lib/config"
    export Z88DK_HOME PATH ZCCCFG
fi
zcc +mc1000 -subtype=gaming -create-app -m -O3 -Cz--audio -Cz--fast -o zaxxon src/zaxxon.c
cp zaxxon zaxxon.bin
zcc +mc1000 -create-app -m -O3 -Cz--audio -Cz--fast -o zaxxon-basic src/zaxxon.c
cp zaxxon-basic zaxxon-basic.bin
ls -lh zaxxon.bin zaxxon.cas zaxxon.wav zaxxon-basic.bin zaxxon-basic.cas zaxxon-basic.wav
