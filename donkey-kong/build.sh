#!/bin/sh
# Recompila o donkey-kong MC-1000 (TLOAD gaming e BASIC LOAD+RUN).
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
zcc +mc1000 -subtype=gaming -create-app -m -O3 -Cz--audio -Cz--fast -o donkey-kong src/donkey-kong.c
cp donkey-kong donkey-kong.bin
zcc +mc1000 -create-app -m -O3 -Cz--audio -Cz--fast -o donkey-kong-basic src/donkey-kong.c
cp donkey-kong-basic donkey-kong-basic.bin
ls -lh donkey-kong.bin donkey-kong.cas donkey-kong.wav donkey-kong-basic.bin donkey-kong-basic.cas donkey-kong-basic.wav
