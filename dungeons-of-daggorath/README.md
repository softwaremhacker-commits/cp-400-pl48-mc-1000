# DUNGEONS OF DAGGORATH MC-1000

Conversão homebrew do clássico **Dungeons of Daggorath**
(DynaMicro, 1982; CP 400 Color/CoCo), recriada do zero em C
para o **CCE MC-1000** (z88dk, alvo `+mc1000`). É uma
implementação **original** das regras publicamente descritas
do jogo — masmorra em **primeira pessoa**, cinco níveis,
criaturas, itens e o **coração que dispara com o esforço** e
precisa descansar. Nenhuma ROM foi baixada e nenhum código,
desenho, mapa ou som do original foi copiado: os labirintos,
criaturas e sons são originais. Sequência 01 do conjunto
**CP 400 - PL48 + MC 1000** (mais de 16 KB: exige ROM B +
PL48), pedido de Marcelo Coelho Silva em 2026-12-18.

**Crédito: Preparado por Marcelo Coelho Silva.**

Reaproveita o motor provado dos portes anteriores: modo de
jogo do MC-1000, IRQ própria de 368 Hz só contando ticks,
leitura direta da matriz pelo AY-3-8910 (reescrevendo o
registrador de direção a cada varredura), modo de entrada
escolhido por quem começa, desenho incremental (a vista só
redesenha quando algo muda), página de variáveis do modo de
jogo reinicializada com placar espelhado, serviços de IRQ da
ROM **não** encadeados e música original de dois canais no AY.

## Vídeo: modo CG6 do MC6847

- **CG6: 128×192, 4 cores, 2 bits por pixel**, VRAM direta em
  `0x8000` (32 bytes por linha, 6 KB). Porta `0x80 = 0x98`:
  bit7 A/G=1, bits4–2 GM=`110` (CG6), bit1 CSS=0.
- **CSS=0** (verde, amarelo, azul, vermelho): azul é a pedra
  fria, vermelho as paredes laterais e o perigo, amarelo a
  parede frontal e a luz da tocha, verde o chão e o coração
  calmo. O original usa o PMODE 4 monocromático, sem cor de
  artefato NTSC; a cor aqui é a real do MC6847. O CSS=1 daria
  masmorra magenta.
- A vista em primeira pessoa mostra até 4 casas de
  profundidade, com paredes laterais/frontal em perspectiva
  simples, e **só redesenha quando algo muda** (virar, andar,
  criatura, item) — nada de apagar a tela a cada quadro. Sem
  tocha, as bordas escurecem.

## O jogo

- **5 níveis** de labirinto 24×24 originais, ligados por
  **buracos** (descer vale 500 pontos). No nível 5 espera o
  **Mago**: matá-lo vence o jogo.
- **10 criaturas** (aranha, cobra, gelatina, morcego,
  esqueleto, orc, cavaleiro, golem, demônio e o Mago), cada
  vez mais fortes nos níveis fundos; elas bloqueiam o caminho,
  ferem a cada ~2 segundos e valem de 50 a 3.000 pontos.
- **Coração:** andar, virar e principalmente atacar acelera os
  batimentos; parado, ele acalma. Acima de ~140 o golpe
  enfraquece e perto de 165 você começa a perder vida — pare
  e descanse, como no clássico. O **anel** acalma mais rápido.
- **Itens no chão:** frasco (cura 40, usar com o fogo sem
  criatura na frente), tocha (ilumina por um tempo), espada
  melhor, escudo (reduz o dano) e anel. Vida única de 100,
  recorde enquanto o programa estiver ligado.
- Som AY original: golpe, ferimento, item, descida, batimento
  quando o coração dispara e música de fundo de dois canais.

## Controles

| Ação | Teclado (começar por `M`/espaço) | Joystick 1 (começar pelo fogo) |
|---|---|---|
| Virar esquerda/direita | `O` / `P` | esquerda/direita |
| Avançar | `Q` (ou `I`) | cima |
| Recuar | `A` | baixo |
| Atacar / usar frasco | `M` ou espaço | botão de fogo |
| Título/fim: começar/voltar | `M` ou espaço | botão de fogo (ou `9`) |

Segure a tecla até a vista redesenhar: o redesenho da vista
leva cerca de um segundo e um toque curto demais pode passar
despercebido.

## Regra do projeto: modo de jogo do MC-1000

Pedido do Marcelo: **usar o modo de jogo (gaming mode) do MC-1000
na implementação de jogos**. Como ficou usado aqui:

- A fita principal é compilada com `zcc +mc1000 -subtype=gaming`
  (startup=2): carregamento por **TLOAD**, origem `0x0100`,
  entrada em `0x0200`, página de variáveis de sistema do modo de
  jogo em `0x0100`–`0x01FF`.
- Na partida, o jogo **reinicializa essa página** nos valores
  seguros do cabeçalho do crt0: música/shape desligados com
  `0xFF`, ganchos `MC_JOB`/`MC_JOBM` como `RET`, `MC_KEY0` sem
  tecla pendente, placares zerados — e **espelha o placar** em
  `MC_SCOREA`/`MC_SCOREB` (pontos/100).
- Os serviços da **IRQ da ROM** (música, shape, teclado) **não
  são encadeados**: eles mexem no AY-3-8910 e na tela no meio do
  quadro. A IRQ de 368 Hz é própria (só conta ticks) e entrada,
  som e desenho são diretos no hardware.
- A leitura de controles é **direta da matriz pelo AY-3-8910**,
  reescrevendo o registrador de direção (reg7) a cada varredura.
  Quem começa escolhe o modo, porque a tecla **Q é eletricamente
  o mesmo ponto do "baixo" do joystick 1** (linha Y1: sobe=I,
  desce=Q, esquerda=Y, direita=1, fogo=9): começar com `M`/espaço
  é teclado (Q sobe), começar pelo fogo é joystick (Q/baixo
  desce). Não misture os modos no meio da partida.
- Se o joystick de tela do MAME4droid não responder mesmo
  começando pelo fogo, confira nas configurações da máquina/DIP
  switches do MAME a opção **"JOYSTICK A (P1) keyboard mapping"
  = On**: sem ela o joystick 1 não entra na matriz.

## Exige ROM B + PL48 (mais de 16 KB)

Este conjunto é o **"CP 400 - PL48 + MC 1000"**: os jogos têm
**mais de 16 KB** e **não cabem na máquina base**. Exigem a
**expansão PL48 conectada (48 KB de RAM) com a ROM B
(MC-1000B)**. O binário principal tem 23.474 bytes e o BSS
termina em `0x5CB2`, bem abaixo da VRAM em `0x8000` — folga
confortável nos 48 KB, impossível nos 16 KB sem a placa.

## Como carregar

Arquivo principal: **`dungeons-of-daggorath.wav`** (fita em áudio, modo de
jogo/TLOAD). Com a PL48 conectada (ou emulador configurado com
48 KB + ROM B):

1. Monte `dungeons-of-daggorath.wav` como fita (no MAME4droid: menu
   **START+COIN** com a máquina rodando → **File Manager →
   Cassette**; só estar na pasta não monta a fita).
2. **Tape Control → Rewind**.
3. No BASIC, digite **`TLOAD`** e aperte Enter. A tela fica
   parada enquanto a máquina escuta a fita — isso é esperado.
4. **Tape Control → Play** e aguarde carregar (são mais de
   20 KB: leva alguns minutos).
5. Na tela de título, comece com **`M`** (teclado) ou com o
   **fogo do joystick** (joystick).

### Se não carregar

- **Versão alternativa (BASIC):** `dungeons-of-daggorath-basic.wav`, monte do
  mesmo jeito, rebobine, digite **`LOAD`**, dê Play e, no prompt
  `OK`, digite **`RUN`**. Também exige a PL48. Rebobine antes de
  qualquer nova tentativa e dê Play depois do `TLOAD`/`LOAD`.

O `.cas` é o mesmo programa para outros emuladores; no MAME,
`.wav`.

## Arquivos

- `src/dungeons-of-daggorath.c` — código-fonte completo e original
  (~1.110 linhas, motor comum dos portes + dados e jogo).
- `dungeons-of-daggorath.bin` / `.cas` / `.wav` — principal (modo de
  jogo/TLOAD, origem `0x0100`, 23.474 bytes, BSS até `0x5CB2`).
- `dungeons-of-daggorath-basic.bin` / `.cas` / `.wav` — reserva
  `LOAD` + `RUN` (23.227 bytes, também PL48).
- `dungeons-of-daggorath-v1.zip` — pacote com o WAV principal.
- `dungeons-of-daggorath.map` / `dungeons-of-daggorath-basic.map` — símbolos do build (o
  smoke test lê as variáveis por eles).
- `build.sh` — recompila as duas versões com o z88dk local do
  projeto do Freeway (`../freeway-mc1000/tools/z88dk`), se
  existir; senão, o do PATH.
- `tests/smoke_z80.py` — smoke test em emulador Z80 genérico
  com configuração PL48/ROM B (48 KB, pilha em `0xBFFF`).
- `preview.png` / `preview-title.png` — telas do jogo e do
  título capturadas nesse teste.

## Como recompilar

```sh
./build.sh
```

Equivalente:

```sh
zcc +mc1000 -subtype=gaming -create-app -m -O3 -Cz--audio -Cz--fast -o dungeons-of-daggorath src/dungeons-of-daggorath.c
zcc +mc1000 -create-app -m -O3 -Cz--audio -Cz--fast -o dungeons-of-daggorath-basic src/dungeons-of-daggorath.c
```

## O que foi testado

- Compilação limpa das duas variantes; tamanho conferido
  contra os 48 KB da PL48 (e acima dos 16 KB da máquina base,
  como pede o conjunto).
- Smoke test em emulador Z80 genérico (sem BIOS), configuração
  **PL48/ROM B** (48 KB de RAM, pilha em `0xBFFF`), matriz do
  AY simulada impondo a direção do reg7 (começando com a
  direção errada de propósito): **16/16 verificações** —
  vídeo CG6, reg7 no título e reescrito nas
  varreduras, título, `M` começando no modo teclado, virar à
  direita e de volta, avançar pelo labirinto, atacar e abater
  criatura pontuando, coração acelerando com o esforço, buraco
  descendo ao nível 2, morte por coração disparado, fogo
  começando no modo joystick.
  `preview.png` e `preview-title.png` saíram daí.
- **Não provado pelo smoke test:** carregamento da fita, cores
  exatas, ritmo/velocidade e leitura de teclado/joystick no
  hardware/emulador real com PL48 + ROM B — é o teste do
  Marcelo. Se algo parecer errado, uma foto da tela ajuda a
  diagnosticar.

## Limitações declaradas

- Os labirintos, criaturas e itens são **originais**, não
  cópias dos mapas/desenhos do CoCo; não há o analisador de
  comandos digitados do original (os comandos viraram teclas).
- A vista é perspectiva simples de painéis, não o desenho
  vetorial detalhado do clássico; criaturas são figuras
  próprias em blocos e linhas.
- Encontros são sorteados ao se mover (a criatura surge na
  frente e bloqueia); elas não andam pelo labirinto nem fogem.
- O redesenho da vista leva cerca de um segundo: segure a
  tecla até a tela mudar.

- O WAV usa `--fast` (pensado para emulador); para um MC-1000
  real com PL48, gerar sem `--fast`.
