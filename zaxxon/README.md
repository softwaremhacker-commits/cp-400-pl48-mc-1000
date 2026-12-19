# ZAXXON MC-1000

Conversão homebrew do clássico **Zaxxon** (Sega, 1982;
versão CP 400 Color/CoCo), recriada do zero em C para o
**CCE MC-1000** (z88dk, alvo `+mc1000`). É uma implementação
**original** das regras publicamente descritas do jogo — voo
**isométrico** sobre a fortaleza, altitude mostrada pela
**sombra**, muros com abertura, **tanques de combustível** que
reabastecem ao serem atingidos, torres, radares, silos e
setores espaciais contra aviões. Nenhuma ROM foi baixada e
nenhum código, desenho, percurso ou som do original foi
copiado. Sequência 01 do conjunto **CP 400 - PL48 + MC 1000**
(mais de 16 KB: exige ROM B + PL48), pedido de Marcelo Coelho
Silva em 2026-12-18.

**Crédito: Preparado por Marcelo Coelho Silva.**

Reaproveita o motor provado dos portes anteriores: modo de
jogo do MC-1000, IRQ própria de 368 Hz só contando ticks,
leitura direta da matriz pelo AY-3-8910 (reescrevendo o
registrador de direção a cada varredura), modo de entrada
escolhido por quem começa, desenho incremental com save-under
e pontos do solo rolando sem apagar a tela, página de
variáveis do modo de jogo reinicializada com placar
espelhado, serviços de IRQ da ROM **não** encadeados e música
original de dois canais no AY.

## Vídeo: modo CG6 do MC6847

- **CG6: 128×192, 4 cores, 2 bits por pixel**, VRAM direta em
  `0x8000` (32 bytes por linha, 6 KB). Porta `0x80 = 0x98`:
  bit7 A/G=1, bits4–2 GM=`110` (CG6), bit1 CSS=0.
- **CSS=0** (verde, amarelo, azul, vermelho): azul é o
  solo/céu, vermelho os tanques e o perigo, amarelo a nave,
  os tiros e a barra de altitude, verde a grade do solo, as
  torres e a sombra. Sem dependência de cor de artefato NTSC:
  a cor é a real do MC6847. O CSS=1 daria céu magenta.
- Os objetos vêm em diagonal (isometria simplificada) e são
  desenhados/apagados com save-under; os pontos do solo rolam
  um a um — nada de apagar a tela toda a cada quadro.

## O jogo

- **8 setores originais** (Fortaleza Um, Muralha Norte,
  Espaço Aberto, Base do Rio, Fortaleza Dois, Céu Inimigo,
  Muralha Final e Núcleo Zaxxon), cada um com 88 posições de
  percurso próprio; completar os 8 dá 2.000 pontos, vida
  extra e recomeça mais rápido.
- **Altitude em 6 níveis**, mostrada pela barra ALT e pela
  **sombra** no solo (quanto mais longe da nave, mais alto).
  Voar baixo demais na pista de um tanque/torre/radar/silo
  colide; **muros** só passam na altura da abertura (200
  pontos); aviões dos setores espaciais colidem na mesma
  pista e altura.
- **Combustível** cai sem parar: atire nos **tanques
  vermelhos** para reabastecer (+35 e 100 pontos). Torres e
  silos atiram de volta; radares valem 300, aviões 200,
  torres/silos 150. **3 vidas**, recorde enquanto o programa
  estiver ligado.
- Som AY original: tiro, explosão, reabastecimento, morte e
  música de fundo de dois canais.

## Controles

| Ação | Teclado (começar por `M`/espaço) | Joystick 1 (começar pelo fogo) |
|---|---|---|
| Mudar de pista | `O` / `P` (ou `Y`/`1`) | esquerda/direita |
| Subir / descer altitude | `Q` (ou `I`) / `A` | cima / baixo |
| Atirar | `M` ou espaço | botão de fogo |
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
(MC-1000B)**. O binário principal tem 20.631 bytes e o BSS
termina em `0x5197`, bem abaixo da VRAM em `0x8000` — folga
confortável nos 48 KB, impossível nos 16 KB sem a placa.

## Como carregar

Arquivo principal: **`zaxxon.wav`** (fita em áudio, modo de
jogo/TLOAD). Com a PL48 conectada (ou emulador configurado com
48 KB + ROM B):

1. Monte `zaxxon.wav` como fita (no MAME4droid: menu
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

- **Versão alternativa (BASIC):** `zaxxon-basic.wav`, monte do
  mesmo jeito, rebobine, digite **`LOAD`**, dê Play e, no prompt
  `OK`, digite **`RUN`**. Também exige a PL48. Rebobine antes de
  qualquer nova tentativa e dê Play depois do `TLOAD`/`LOAD`.

O `.cas` é o mesmo programa para outros emuladores; no MAME,
`.wav`.

## Arquivos

- `src/zaxxon.c` — código-fonte completo e original
  (~1.109 linhas, motor comum dos portes + dados e jogo).
- `zaxxon.bin` / `.cas` / `.wav` — principal (modo de
  jogo/TLOAD, origem `0x0100`, 20.631 bytes, BSS até `0x5197`).
- `zaxxon-basic.bin` / `.cas` / `.wav` — reserva
  `LOAD` + `RUN` (20.384 bytes, também PL48).
- `zaxxon-v1.zip` — pacote com o WAV principal.
- `zaxxon.map` / `zaxxon-basic.map` — símbolos do build (o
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
zcc +mc1000 -subtype=gaming -create-app -m -O3 -Cz--audio -Cz--fast -o zaxxon src/zaxxon.c
zcc +mc1000 -create-app -m -O3 -Cz--audio -Cz--fast -o zaxxon-basic src/zaxxon.c
```

## O que foi testado

- Compilação limpa das duas variantes; tamanho conferido
  contra os 48 KB da PL48 (e acima dos 16 KB da máquina base,
  como pede o conjunto).
- Smoke test em emulador Z80 genérico (sem BIOS), configuração
  **PL48/ROM B** (48 KB de RAM, pilha em `0xBFFF`), matriz do
  AY simulada impondo a direção do reg7 (começando com a
  direção errada de propósito): **15/15 verificações** —
  vídeo CG6, reg7 no título e reescrito nas
  varreduras, título, `M` começando no modo teclado com 3
  vidas e combustível cheio, `P` mudando de pista, `Q` subindo
  de altitude, `M` atirando, objetos do percurso surgindo e
  ativos, morte sem combustível com fim de jogo, fogo
  começando no modo joystick com direita mudando de pista.
  `preview.png` e `preview-title.png` saíram daí.
- **Não provado pelo smoke test:** carregamento da fita, cores
  exatas, ritmo/velocidade e leitura de teclado/joystick no
  hardware/emulador real com PL48 + ROM B — é o teste do
  Marcelo. Se algo parecer errado, uma foto da tela ajuda a
  diagnosticar.

## Limitações declaradas

- A isometria é **simplificada** (diagonal com pistas e
  altitude discretas), não a projeção completa do arcade/CoCo;
  o percurso dos 8 setores é original.
- Não há o robô-chefe final desenhado peça a peça: o Núcleo
  Zaxxon é um setor denso de torres, silos, radares e muros.
- Torres e silos atiram um tiro reto ao se aproximarem; não
  há mísseis teleguiados nem tiros em leque.
- O ritmo é o que o desenho incremental sustenta no MC-1000;
  ajuste fino de velocidade fica para depois do primeiro
  teste real.

- O WAV usa `--fast` (pensado para emulador); para um MC-1000
  real com PL48, gerar sem `--fast`.
