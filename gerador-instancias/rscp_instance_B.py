#!/usr/bin/env python3
"""
Gerador de arquivos start_k. e vac_d_n conforme especificações do usuário.

Gera:
 - start0 ... start29  (cada um com 20 linhas "i valor")
 - vac_{d}_{n} para d em [15,30,45,60,90,180,360] e n=0..29
   (cada um com 20 * d linhas "i j valor")

Uso:
    python gera_instancias.py
Opcionalmente ajuste SEED na função main para reproducibilidade.
"""

import random
import os

NUM_MAQUINISTAS = 20

def generate_start_k(k, outdir="."):
    """
    Gera startk com 20 linhas:
      i valor
    valores: 0..7 aparecendo exatamente 1 vez; 8 e 9 aparecem 2 vezes cada;
    restantes são 10 até completar 20.
    """
    values = []
    # 0..7 once
    values += list(range(0, 8))
    # 8 and 9 twice each
    values += [8, 8, 9, 9]
    # fill rest with 10
    while len(values) < NUM_MAQUINISTAS:
        values.append(10)
    assert len(values) == NUM_MAQUINISTAS
    random.shuffle(values)
    fname = os.path.join(outdir, f"start{k}")
    with open(fname, "w") as f:
        for i, val in enumerate(values):
            f.write(f"{i} {val}\n")
    return fname

def safe_choose_nonoverlapping_starts(d, length, count, existing_intervals):
    """
    Escolhe 'count' start indices para intervalos de 'length' dentro [0..d-1]
    garantindo que cada novo intervalo não sobreponha os 'existing_intervals'
    (lista de (start, end_inclusive)).
    Retorna lista de starts. Levanta ValueError se não conseguir após tentativas.
    """
    tries = 0
    starts = []
    max_tries = 5000
    while len(starts) < count and tries < max_tries:
        tries += 1
        s = random.randint(0, d - length)
        interval = (s, s + length - 1)
        # check overlap with existing_intervals and with already chosen starts
        overlap = False
        for ex in existing_intervals + [(st, st + length - 1) for st in starts]:
            if not (interval[1] < ex[0] or interval[0] > ex[1]):
                overlap = True
                break
        if not overlap:
            starts.append(s)
    if len(starts) < count:
        raise ValueError(f"Não foi possível escolher {count} intervalos de tamanho {length} em d={d} após {max_tries} tentativas")
    return starts

def set_block(matrix, i, start, length, value):
    """Marca matrix[i][start:start+length] = value"""
    for j in range(start, start + length):
        matrix[i][j] = value

def allocate_vacations(d, n):
    """
    Retorna matriz 20 x d com valores em {-10, -1, 10} segundo as regras corrigidas.
    Garantia: intervalos múltiplos NÃO se sobrepõem.
    """
    mat = [[10 for _ in range(d)] for _ in range(NUM_MAQUINISTAS)]
    all_indices = list(range(NUM_MAQUINISTAS))

    def pick_k(k, exclude=set()):
        choices = [x for x in all_indices if x not in exclude]
        return random.sample(choices, k)

    def pick_intervals(d, length, k):
        """
        Devolve k intervalos não sobrepostos: [(s,e), ...]
        """
        intervals = []
        tries = 0
        while len(intervals) < k and tries < 5000:
            tries += 1
            s = random.randint(0, d - length)
            new = (s, s + length - 1)

            conflict = False
            for (a, b) in intervals:
                if not (new[1] < a or new[0] > b):
                    conflict = True
                    break
            if not conflict:
                intervals.append(new)

        # fallback garantido sem erro
        if len(intervals) < k:
            intervals = []
            step = d // (k + 1)
            for t in range(k):
                s = t * step
                if s + length > d:
                    s = d - length
                intervals.append((s, s + length - 1))

        return intervals

    def apply_intervals(m, intervals, value):
        for (s, e) in intervals:
            for j in range(s, e + 1):
                mat[m][j] = value

    def assign_minus1(qtd):
        """Define qtd maquinistas (com ou sem férias) para receber 1 dia marcado -1 fora das férias."""
        chosen = random.sample(all_indices, qtd)
        for m in chosen:
            free_days = [j for j in range(d) if mat[m][j] != -10]
            if free_days:
                mat[m][random.choice(free_days)] = -1

    # ================================================================
    # ==================== CASOS POR D ================================
    # ================================================================

    # ---------------------- d = 15 ----------------------------------
    if d == 15:
        vac_count = 1 if n < 15 else 2
        vac_m = pick_k(vac_count)

        for m in vac_m:
            start = random.randint(0, d - 10)
            apply_intervals(m, [(start, start + 9)], -10)

        # dois maquinistas recebem -1
        assign_minus1(2)

    # ---------------------- d = 30 ----------------------------------
    elif d == 30:
        vac_count = 1 if n < 15 else 2
        vac_m = pick_k(vac_count)

        for m in vac_m:
            if n < 15:
                length = random.choice([30, 15])
                if length == 30:
                    apply_intervals(m, [(0, 29)], -10)
                else:
                    s = random.randint(0, d - 15)
                    apply_intervals(m, [(s, s + 14)], -10)
            else:
                length = random.choice([15, 10])
                s = random.randint(0, d - length)
                apply_intervals(m, [(s, s + length - 1)], -10)

        assign_minus1(2)

    # ---------------------- d = 45 / 60 ------------------------------
    elif d in (45, 60):
        vac_count = 1 if n < 15 else 2
        vac_m = pick_k(vac_count)

        for m in vac_m:
            L = random.choice([30, 15, 10])
            s = random.randint(0, d - L)
            apply_intervals(m, [(s, s + L - 1)], -10)

        assign_minus1(3)

    # ---------------------- d = 90 ----------------------------------
    elif d == 90:
        vac_count = 1 if n < 15 else 2
        vac_m = pick_k(vac_count)

        for m in vac_m:
            L = random.choice([30, 15, 10])
            s = random.randint(0, d - L)
            apply_intervals(m, [(s, s + L - 1)], -10)

        assign_minus1(4)

    # ---------------------- d = 180 ---------------------------------
    elif d == 180:
        vac_count = 6 if n < 15 else 9
        vac_m = pick_k(vac_count)

        for m in vac_m:
            mode = random.choice(["1x30", "2x15", "3x10"])
            if mode == "1x30":
                intervals = pick_intervals(d, 30, 1)
            elif mode == "2x15":
                intervals = pick_intervals(d, 15, 2)
            else:
                intervals = pick_intervals(d, 10, 3)

            apply_intervals(m, intervals, -10)

        assign_minus1(4)

    # ---------------------- d = 360 ---------------------------------
    elif d == 360:
        vac_count = 12 if n < 15 else NUM_MAQUINISTAS
        vac_m = pick_k(vac_count)

        for m in vac_m:
            mode = random.choice(["1x30", "2x15", "3x10"])
            if mode == "1x30":
                intervals = pick_intervals(d, 30, 1)
            elif mode == "2x15":
                intervals = pick_intervals(d, 15, 2)
            else:
                intervals = pick_intervals(d, 10, 3)
            apply_intervals(m, intervals, -10)

        assign_minus1(6)

    return mat


def write_vac_file(mat, d, n, outdir="."):
    fname = os.path.join(outdir, f"vac_{d}_{n}")
    with open(fname, "w") as f:
        for i in range(NUM_MAQUINISTAS):
            for j in range(d):
                f.write(f"{i} {j} {mat[i][j]}\n")
    return fname

def main(outdir="output_instances", seed=None):
    """
    Gera todos os arquivos em outdir. Se seed != None usa random.seed(seed).
    """
    if seed is not None:
        random.seed(seed)
    os.makedirs(outdir, exist_ok=True)

    # gerar start files
    for k in range(30):
        fname = generate_start_k(k, outdir=outdir)
        print(f"Gerado {fname}")

    ds = [15, 30, 45, 60, 90, 180, 360]
    for d in ds:
        for n in range(30):
            mat = allocate_vacations(d, n)
            fname = write_vac_file(mat, d, n, outdir=outdir)
            print(f"Gerado {fname}")

if __name__ == "__main__":
    # Para reproducibilidade, seed=1234
    main(outdir="instances", seed=1234)
