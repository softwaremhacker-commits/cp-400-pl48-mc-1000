#!/bin/sh
# Recompila o downland MC-1000 (TLOAD gaming e BASIC LOAD+RUN).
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
zcc +mc1000 -subtype=gaming -create-app -m -O3 -Cz--audio -Cz--fast -o downland src/downland.c
cp downland downland.bin
zcc +mc1000 -create-app -m -O3 -Cz--audio -Cz--fast -o downland-basic src/downland.c
cp downland-basic downland-basic.bin
ls -lh downland.bin downland.cas downland.wav downland-basic.bin downland-basic.cas downland-basic.wav
