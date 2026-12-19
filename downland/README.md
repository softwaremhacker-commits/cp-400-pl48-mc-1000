# DOWNLAND MC-1000

Conversão homebrew do clássico **Downland** (Spectral
Associates, 1983; CP 400 Color/CoCo), recriada do zero em C
para o **CCE MC-1000** (z88dk, alvo `+mc1000`). É uma
implementação **original** das regras publicamente descritas
do jogo — explorar câmaras subterrâneas, pegar a **chave**,
abrir a **porta**, recolher **tesouros** e administrar o
**ar**, desviando de morcegos e aranhas. Nenhuma ROM foi
baixada e nenhum código, desenho, mapa ou som do original foi
copiado: as 28 câmaras, sprites e sons são originais, feitos
para o hardware do MC-1000. Sequência 01 do conjunto
**CP 400 - PL48 + MC 1000** (mais de 16 KB: exige ROM B +
PL48), pedido de Marcelo Coelho Silva em 2026-12-18.

**Crédito: Preparado por Marcelo Coelho Silva.**

Reaproveita o motor provado dos portes anteriores: modo de
jogo do MC-1000, IRQ própria de 368 Hz só contando ticks,
leitura direta da matriz pelo AY-3-8910 (reescrevendo o
registrador de direção a cada varredura), modo de entrada
escolhido por quem começa, desenho incremental com save-under
sem apagar a tela, página de variáveis do modo de jogo
reinicializada com placar espelhado, serviços de IRQ da ROM
**não** encadeados e música original de dois canais no AY.

## Vídeo: modo CG6 do MC6847

- **CG6: 128×192, 4 cores, 2 bits por pixel**, VRAM direta em
  `0x8000` (32 bytes por linha, 6 KB). Porta `0x80 = 0x98`:
  bit7 A/G=1, bits4–2 GM=`110` (CG6), bit1 CSS=0.
- **CSS=0** (verde, amarelo, azul, vermelho) foi escolhido
  deliberadamente: azul é a caverna, vermelho a rocha, amarelo
  as plataformas, a chave e os tesouros, verde as escadas e o
  explorador. O original usa o modo monocromático do MC6847,
  sem dependência de cor de artefato NTSC; a cor aqui é a real
  do chip. O CSS=1 (buff, ciano, magenta, laranja) daria
  caverna magenta e tiraria o azul e o verde.
- A câmara é desenhada uma vez, na transição. Dentro dela, só
  o explorador e os inimigos são apagados (save-under) e
  redesenhados — nada de apagar a tela toda a cada quadro.

## O jogo

- **28 câmaras originais** com nome próprio (Entrada, Galeria
  Úmida, Poço das Aranhas, Última Câmara...), plataformas,
  escadas, espinhos e lava, que se repetem em ciclo cada vez
  com mais inimigos; completar as 28 dá vida extra e sobe o
  nível.
- Em cada câmara: pegue a **chave** (100 pontos, em geral no
  alto) e chegue à **porta** (500 pontos). **Tesouros** valem
  250 pontos e **devolvem ar**.
- O **ar** dura cerca de 90 segundos por câmara e é mostrado
  na barra do HUD; sem ar, morre. **3 vidas**, renascimento no
  início da câmara com invulnerabilidade breve, recorde
  enquanto o programa estiver ligado.
- **Morcegos** voam em vai-e-vem ondulando e **aranhas**
  descem e sobem pelo fio; encostar mata. Espinhos e lava
  também.
- Som AY original: pulo, tesouro/chave, morte, câmara vencida
  e música de fundo de dois canais.

## Controles

| Ação | Teclado (começar por `M`/espaço) | Joystick 1 (começar pelo fogo) |
|---|---|---|
| Andar | `O` / `P` (ou `Y`/`1`) | esquerda/direita |
| Subir escada / pular | `Q` (ou `I`) | cima |
| Descer escada | `A` sobre a escada | baixo sobre a escada |
| Pular | `M` ou espaço | botão de fogo |
| Título/fim: começar/voltar | `M` ou espaço | botão de fogo (ou `9`) |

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
(MC-1000B)**. O binário principal tem 23.515 bytes e o BSS
termina em `0x5CDB`, bem abaixo da VRAM em `0x8000` — folga
confortável nos 48 KB, impossível nos 16 KB sem a placa.

## Como carregar

Arquivo principal: **`downland.wav`** (fita em áudio, modo de
jogo/TLOAD). Com a PL48 conectada (ou emulador configurado com
48 KB + ROM B):

1. Monte `downland.wav` como fita (no MAME4droid: menu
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

- **Versão alternativa (BASIC):** `downland-basic.wav`, monte do
  mesmo jeito, rebobine, digite **`LOAD`**, dê Play e, no prompt
  `OK`, digite **`RUN`**. Também exige a PL48. Rebobine antes de
  qualquer nova tentativa e dê Play depois do `TLOAD`/`LOAD`.

O `.cas` é o mesmo programa para outros emuladores; no MAME,
`.wav`.

## Arquivos

- `src/downland.c` — código-fonte completo e original
  (~1.112 linhas, motor comum dos portes + dados e jogo).
- `downland.bin` / `.cas` / `.wav` — principal (modo de
  jogo/TLOAD, origem `0x0100`, 23.515 bytes, BSS até `0x5CDB`).
- `downland-basic.bin` / `.cas` / `.wav` — reserva
  `LOAD` + `RUN` (23.268 bytes, também PL48).
- `downland-v1.zip` — pacote com o WAV principal.
- `downland.map` / `downland-basic.map` — símbolos do build (o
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
zcc +mc1000 -subtype=gaming -create-app -m -O3 -Cz--audio -Cz--fast -o downland src/downland.c
zcc +mc1000 -create-app -m -O3 -Cz--audio -Cz--fast -o downland-basic src/downland.c
```

## O que foi testado

- Compilação limpa das duas variantes; tamanho conferido
  contra os 48 KB da PL48 (e acima dos 16 KB da máquina base,
  como pede o conjunto).
- Smoke test em emulador Z80 genérico (sem BIOS), configuração
  **PL48/ROM B** (48 KB de RAM, pilha em `0xBFFF`), matriz do
  AY simulada impondo a direção do reg7 (começando com a
  direção errada de propósito): **14/14 verificações** —
  vídeo CG6, reg7 no título e reescrito nas
  varreduras, título, `M` começando no modo teclado com 3
  vidas, `P` andando, `Q` pulando, porta com chave vencendo a
  câmara e pontuando com placar espelhado, morte sem ar com
  fim de jogo, fogo começando no modo joystick com direita
  andando.
  `preview.png` e `preview-title.png` saíram daí.
- **Não provado pelo smoke test:** carregamento da fita, cores
  exatas, ritmo/velocidade e leitura de teclado/joystick no
  hardware/emulador real com PL48 + ROM B — é o teste do
  Marcelo. Se algo parecer errado, uma foto da tela ajuda a
  diagnosticar.

## Limitações declaradas

- As 28 câmaras são **recriações originais** no espírito do
  clássico, não cópias dos mapas do CoCo; a ligação entre
  câmaras é linear (porta → próxima), sem o mapa interligado
  com entradas/saídas múltiplas do original.
- Morcegos patrulham em linha reta ondulando e aranhas só
  sobem/descem pelo fio; não há perseguição.
- Cair de qualquer altura não machuca; só espinhos, lava,
  inimigos e falta de ar tiram vida.
- A chave fica sempre na mesma câmara da porta; não há
  chaves que abrem portas de outras câmaras.

- O WAV usa `--fast` (pensado para emulador); para um MC-1000
  real com PL48, gerar sem `--fast`.
