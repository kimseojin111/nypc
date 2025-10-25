import configparser
import subprocess
import random
import sys
import os
from pathlib import Path
from concurrent.futures import ProcessPoolExecutor, as_completed

def compile_agent(src_path: Path, out_path: Path, flags: list[str]):
    """src_path가 out_path보다 최신이면 컴파일."""
    if out_path.exists():
        src_time = src_path.stat().st_mtime
        bin_time = out_path.stat().st_mtime
        if bin_time >= src_time:
            print(f"✅ {out_path.name} up to date (skip compile)")
            return
    cmd = ["g++"] + flags + [str(src_path), "-o", str(out_path)]
    print("⚙️ Compiling:", " ".join(cmd))
    res = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    if res.returncode != 0:
        print(f"❌ compile failed: {src_path}\n{res.stderr}")
        sys.exit(1)
    print(f"✅ Compiled {out_path.name}")

def gen_line_of_32_tiles(rng: random.Random):
    colors = ['R', 'G', 'B', 'Y']
    symbols = ['1', '2', '3', '4']
    deck = [c+s for c in colors for s in symbols for _ in range(2)]
    rng.shuffle(deck)
    return " ".join(deck)

def run_one_game_worker(args):
    (g, tool, workdir, exec_first, exec_second, line1, line2, keep_logs) = args
    game_dir = Path(workdir) / f"game_{g:02d}"
    game_dir.mkdir(exist_ok=True)
    input_txt = game_dir / "input.txt"
    log_txt = game_dir / "log.txt"

    input_txt.write_text(line1 + "\n" + line2 + "\n", encoding="utf-8")
    cmd = [
        sys.executable, str(tool),
        "-i", str(input_txt),
        "-l", str(log_txt),
        "-a", str(exec_first),
        "-b", str(exec_second)
    ]
    res = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)

    result = None
    if log_txt.exists():
        for line in log_txt.read_text(encoding="utf-8").splitlines()[::-1]:
            if line.startswith('[RESULT "'):
                result = line.split('"')[1]
                break
    result = result or "ERROR"

    if not keep_logs:
        for f in [input_txt, log_txt]:
            try: f.unlink(missing_ok=True)
            except: pass

    return g, result

def decide_winner(game_index: int, result: str):
    first = "A1" if game_index % 2 == 0 else "A2"
    if result == "1-0": winner = first
    elif result == "0-1": winner = "A2" if first == "A1" else "A1"
    elif result == "1/2-1/2": winner = "DRAW"
    else: winner = "ERROR"
    return first, winner

def main():
    config = configparser.ConfigParser()
    config.read("config.ini", encoding="utf-8")

    tool = Path(config["PATH"]["tool"]).resolve()
    agent1 = Path(config["PATH"]["agent1"]).resolve()
    agent2 = Path(config["PATH"]["agent2"]).resolve()
    workdir = Path(config["PATH"]["workdir"]).resolve()
    workdir.mkdir(exist_ok=True)

    flags = config["COMPILE"]["flags"].split()
    bin1 = (workdir / "agent1").resolve()
    bin2 = (workdir / "agent2").resolve()
    compile_agent(agent1, bin1, flags)
    compile_agent(agent2, bin2, flags)

    games = int(config["GAME"]["games"])
    seed = int(config["GAME"]["seed"])
    keep_logs = config["GAME"].getboolean("keep_logs")
    workers = None
    if "PARALLEL" in config and "workers" in config["PARALLEL"]:
        workers = max(1, int(config["PARALLEL"]["workers"]))
    else:
        workers = min(games, os.cpu_count() or 1)

    rng = random.Random(seed)
    inputs = [(gen_line_of_32_tiles(rng), gen_line_of_32_tiles(rng)) for _ in range(games)]

    tasks = []
    for g in range(games):
        if g % 2 == 0:
            exec_first, exec_second = bin1, bin2
        else:
            exec_first, exec_second = bin2, bin1
        line1, line2 = inputs[g]
        tasks.append((g, str(tool), str(workdir), str(exec_first), str(exec_second),
                      line1, line2, keep_logs))

    print(f"▶ 총 {games}판을 병렬({workers} workers)로 시작합니다...\n")

    a1w = a2w = draw = 0
    results = {}
    with ProcessPoolExecutor(max_workers=workers) as ex:
        futures = {ex.submit(run_one_game_worker, t): t[0] for t in tasks}
        for fut in as_completed(futures):
            g = futures[fut]
            try:
                gi, result = fut.result()
            except Exception:
                gi, result = g, "ERROR"
            first, winner = decide_winner(gi, result)
            results[gi] = (first, result, winner)
            if winner == "A1": a1w += 1
            elif winner == "A2": a2w += 1
            elif winner == "DRAW": draw += 1

    for g in sorted(results):
        first, result, winner = results[g]
        print(f"Game {g:02d} ({first} first) → {result} → Winner: {winner}")

    print("\n=== 결과 요약 ===")
    print(f"A1 승리: {a1w}")
    print(f"A2 승리: {a2w}")
    print(f"무승부: {draw}")
    print(f"총 {games}판 중: A1 승률 = {a1w/games:.2%}")

if __name__ == "__main__":
    main()
