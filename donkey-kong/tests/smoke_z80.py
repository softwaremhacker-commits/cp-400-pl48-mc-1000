#!/usr/bin/env python3
"""Smoke test do DONKEY KONG num emulador Z80 generico, configuracao
PL48/ROM B: 48 KB de RAM (pilha em 0xBFFF), sem BIOS - carrega o
binario gaming em 0x0100, entra em 0x0200, simula AY-3-8910
(impondo a direcao do reg7, comecando errada de proposito) e a
porta 0x80, dispara a IRQ de 368 Hz e confere a VRAM CG6 em
0x8000. Variaveis lidas pelos enderecos do .map.

Limites: nao prova carga da fita, cores exatas, ritmo nem
teclado/joystick no MAME4droid/hardware real (ROM B + PL48).
Matriz: Y1(0xFD) A=01 I=02 Q=04 Y=08 1=10 9/fogo=20;
Y0(0xFE) P=04; Y5(0xDF) M=02; Y7(0x7F) O=02; Y4(0xEF) espaco=08.
"""
import re, sys
import z80
from PIL import Image

BIN = sys.argv[1] if len(sys.argv) > 1 else "donkey-kong"
symbols = {}
for line in open(BIN + ".map"):
    mm = re.match(r"(_\w+)\s+=\s+\$([0-9A-Fa-f]+)", line)
    if mm:
        symbols[mm.group(1)] = int(mm.group(2), 16)

checks = []
def check(name, cond):
    checks.append((name, bool(cond)))
    print(("OK  " if cond else "FALHOU ") + name)

class Sim:
    def __init__(self):
        self.m = z80.Z80Machine()
        self.m.set_memory_block(0x0100, open(BIN, "rb").read())
        self.m.set_memory_block(0x0038, bytes([0xC3, 0x3B, 0x00, 0xED, 0x4D]))
        self.m.pc = 0x0200
        self.m.sp = 0xBFFF          # PL48: 48 KB de RAM
        self.ay_reg = 0
        self.ay_regs = [0] * 16
        self.ay_regs[7] = 0xFF      # direcao errada de proposito
        self.keylatch = 0xFF
        self.video_mode = None
        self.pressed = {i: 0 for i in range(8)}
        self.reg7_writes = 0
        self.latches_seen = set()
        self.direction_violations = 0
        self.m.set_output_callback(self.on_output)
        self.m.set_input_callback(self.on_input)
    def on_output(self, port, value):
        port &= 0xFF
        if port == 0x80:
            self.video_mode = value
        elif port == 0x20:
            self.ay_reg = value & 0x0F
        elif port == 0x60:
            reg = self.ay_reg
            if reg == 7:
                self.reg7_writes += 1
            if reg == 14:
                if self.ay_regs[7] & 0x40:
                    self.keylatch = value
                    self.latches_seen.add(value)
                else:
                    self.direction_violations += 1
            self.ay_regs[reg] = value
    def on_input(self, port):
        port &= 0xFF
        if port == 0x40:
            if self.ay_reg == 15:
                if self.ay_regs[7] & 0x80:
                    self.direction_violations += 1
                    return self.ay_regs[15]
                data = 0xFF
                for line, mask in self.pressed.items():
                    if not (self.keylatch >> line) & 1:
                        data &= ~mask
                return data & 0xFF
            return self.ay_regs[self.ay_reg]
        return 0xFF
    def run(self, sec):
        for _ in range(int(sec * 368)):
            self.m.ticks_to_stop = 3579545 // 368
            self.m.run()
            self.m.on_handle_active_int()
    def press(self, line, mask, sec=0.4):
        self.pressed[line] = mask
        self.run(sec)
        self.pressed[line] = 0
        self.run(0.4)
    def hold(self, line, mask, sec):
        self.pressed[line] = mask
        self.run(sec)
        self.pressed[line] = 0
    def var(self, name):
        a = symbols[name]
        v = self.m.memory[a] | (self.m.memory[a + 1] << 8)
        return v - 0x10000 if v & 0x8000 else v
    def varu(self, name):
        a = symbols[name]
        return self.m.memory[a] | (self.m.memory[a + 1] << 8)
    def poke(self, name, value):
        a = symbols[name]
        self.m.memory[a] = value & 0xFF
        self.m.memory[a + 1] = (value >> 8) & 0xFF
    def poke_at(self, name, index, value):
        a = symbols[name] + index * 2
        self.m.memory[a] = value & 0xFF
        self.m.memory[a + 1] = (value >> 8) & 0xFF
    def colors(self):
        counts = [0, 0, 0, 0]
        for i in range(0x8000, 0x8000 + 6144):
            b = self.m.memory[i]
            for shift in (6, 4, 2, 0):
                counts[(b >> shift) & 3] += 1
        return counts
    def save_png(self, path):
        pal = [(32, 200, 64), (240, 220, 64), (32, 64, 220), (220, 48, 48)]
        img = Image.new("RGB", (128, 192))
        px = img.load()
        for y in range(192):
            for x in range(128):
                b = self.m.memory[0x8000 + y * 32 + (x >> 2)]
                px[x, y] = pal[(b >> (6 - (x & 3) * 2)) & 3]
        img.resize((384, 576), Image.NEAREST).save(path)

# teclas: (linha, mascara)
KEY_M = (5, 0x02); KEY_P = (0, 0x04); KEY_O = (7, 0x02)
KEY_Q = (1, 0x04); KEY_A = (1, 0x01); KEY_FIRE = (1, 0x20)
KEY_RIGHT = (1, 0x10); KEY_UP = (1, 0x02); KEY_SPACE = (4, 0x08)

sim = Sim(); sim.run(6)
check("video CG6 CSS=0 (0x98)", sim.video_mode == 0x98)
check("reg7 reescrito nas varreduras", sim.reg7_writes > 20)
check("sem violacao de direcao do AY", sim.direction_violations == 0)
check("titulo com 3+ cores", sum(1 for c in sim.colors() if c > 200) >= 3)
sim.save_png("preview-title.png")
sim.press(*KEY_M)
check("M comeca no modo teclado", sim.var("_control_joystick_mode") == 0)
check("3 vidas, fase 1", sim.var("_lives") == 3 and sim.var("_stage_no") == 0)
x0 = sim.var("_hero_x"); sim.hold(*KEY_P, 2.0)
check("P anda para a direita", sim.var("_hero_x") > x0)
sim.run(6)
check("gorila joga barris", sum(sim.m.memory[symbols["_bar_on"] + i*2] for i in range(6)) >= 1)
sim.save_png("preview.png")
sim.press(*KEY_Q, 0.15)
check("Q pula", sim.var("_jumps_count") >= 1)
sim.run(1.0)
# alcanca a princesa
sim.poke("_hero_x", sim.var("_pauline_x")); sim.poke("_hero_y", sim.var("_pauline_y") + 2)
sim.run(6.0)
check("princesa vence a fase", sim.var("_stages_cleared") >= 1)
check("bonus somado", sim.varu("_score") >= 1000)
check("foi para a fase 2", sim.var("_stage_no") == 1)
# fase dos rebites: ultimo rebite
sim.poke("_stage_no", 3); sim.poke("_lives", 1); sim.poke("_bonus_left", 50)
sim.run(8.0)
check("bonus zerado mata e acaba", sim.var("_deaths_count") >= 1)
sim.press(*KEY_M); sim.run(0.5)
sim2 = Sim(); sim2.run(6); sim2.press(*KEY_FIRE)
check("fogo comeca no modo joystick", sim2.var("_control_joystick_mode") == 1)
x0 = sim2.var("_hero_x"); sim2.hold(*KEY_RIGHT, 2.0)
check("joystick direita anda", sim2.var("_hero_x") > x0)


failed = [n for n, ok in checks if not ok]
print(f"SMOKE TEST: {len(checks)-len(failed)}/{len(checks)} verificacoes")
if failed:
    print("FALHAS:", failed)
    sys.exit(1)
