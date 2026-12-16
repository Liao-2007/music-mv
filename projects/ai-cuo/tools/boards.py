"""Derive all cut boundaries and transition intervals from the production timeline."""

from pathlib import Path
from decimal import Decimal, ROUND_HALF_UP

ROOT = Path(__file__).resolve().parents[1]


def frame(seconds):
    return int((Decimal(seconds) * 24).to_integral_value(rounding=ROUND_HALF_UP))


def clock(n):
    return f"{n // 1440:02d}:{(n // 24) % 60:02d}.{round(n % 24 * 1000 / 24):03d}"


def read_edit():
    rows = []
    for line, text in enumerate((ROOT / "timeline.txt").read_text().splitlines(), 1):
        if text.startswith("#") or not text.strip():
            continue
        time, name, trans, *cam, effect = text.split()
        if len(cam) != 6:
            raise ValueError(f"Camera fields at {line}")
        for j, value in enumerate(map(float, cam)):
            if not (1 <= value <= 2 if j % 3 == 2 else 0 <= value <= 1):
                raise ValueError(f"Camera range at {line}")
        rows.append((frame(time), name, trans, effect, line))
    if len(rows) != 96 or rows[0][0] != 0 or rows[-1][:2] != (5832, "END"):
        raise ValueError("Expected 95 segments and END at frame 5832")
    return rows


def intervals(rows):
    # The shader's progress u runs from 0 to (duration-1)/duration.
    fades = {
        "chain": ("tokens1", 26, 77),
        "fabric": ("gown1", 18, 82),
        "seasons": ("tree1", 18, 82),
    }
    spans = {}
    cue = []
    for i, ((start, name, transition, effect, line), (end, *_)) in enumerate(
        zip(rows, rows[1:]), 1
    ):
        count = end - start
        if count <= 0 or (transition != "C" and not (0 < int(transition) < count)):
            raise ValueError(f"Invalid cut on line {line}")
        target = ""
        until = end
        for keyword, (plate, begin, finish) in fades.items():
            if keyword in effect.split(","):
                target = plate
                first = start + (count * begin) // 100 + 1
                until = start + (count * finish + 99) // 100
                spans.setdefault(plate, []).append((first, end, line))
        if name != "BLACK":
            spans.setdefault(name, []).append((start, until, line))
        cue.append(
            f"| {i:02} | {clock(start)} | {start}–{end - 1} | [{name}](../timeline.txt#L{line})"
            f"{' → ' + target if target else ''} | {transition} | {effect} |"
        )
    return spans, cue


def pages():
    import csv

    with (ROOT / "docs/boards.tsv").open(encoding="utf-8") as f:
        data = list(csv.reader(f, delimiter="\t"))
    names = {p.stem + i for p in (ROOT / "art").glob("*.png") for i in "01"}
    spans, cue = intervals(read_edit())
    if (
        len(data) != 64
        or len(names) != 64
        or set(spans) != names
        or {row[0] for row in data} != names
    ):
        raise ValueError("Art, boards and timeline must have the same 64 plates")
    board = [
        "# 爱错　·　64 幅分镜",
        "",
        "[作品](../README.md)　/　[完整剪辑表](edit.md)　/　[原画与提示词](art-direction.md)",
        "",
        "每幅画面单列一张实交母版的抽帧。点图可查看双联原画，0 为上幅，1 为下幅。同一画面可能在多个时段出现。时间按 24 fps 换算，左端包含，右端不含。源镜头的叠化余尾不另算。锁链、纸褶与空枝按着色器混合进度标出参与区间，局部遮罩会影响最初或最后几个像素的可见性。",
        "",
    ]
    sections = {
        1: "一纸婚约",
        8: "北风与落叶",
        23: "拥有了一切",
        39: "爱的清算",
        53: "究竟是谁爱错了",
    }
    for i, (name, seconds, title, note) in enumerate(data, 1):
        if i in sections:
            board.extend(["## " + sections[i], ""])
        number = frame(seconds)
        if not any(a <= number < b for a, b, _ in spans[name]):
            raise ValueError(f"Bad frame {number} for {name}")
        links = "　·　".join(
            f"[{clock(a)} – {clock(b)}](../timeline.txt#L{line})"
            for a, b, line in spans[name]
        )
        board.extend(
            [
                f"### {i:02}　{title}",
                "",
                f"[![{title}](frames/{name}.jpg)](../art/{name[:-1]}.png)",
                "",
                note,
                "",
                f"`{name}`　抽帧 {number}　｜　{links}",
                "",
            ]
        )
    edit = [
        "# 爱错　·　放映顺序",
        "",
        "[分镜册](storyboard.md)　/　[原始时间线](../timeline.txt)　/　[渲染原理](technology.md)",
        "",
        "94 段画面及 1 段黑场片尾。帧号从零开始，下表的末帧包含在各段内。C 表示硬切，数字表示入场叠化帧数。箭头右侧是转场中另外加载的原画。点击画面编号查看相机参数。",
        "",
        "| 段 | 入点 | 帧号 | 画面 | 入场 | 特效 |",
        "|---:|---|---|---|---|---|",
        *cue,
        "",
    ]
    return {"storyboard.md": "\n".join(board), "edit.md": "\n".join(edit)}


if __name__ == "__main__":
    import sys

    for name, content in pages().items():
        p = ROOT / "docs" / name
        if "--check" in sys.argv:
            if p.read_text(encoding="utf-8") != content:
                raise SystemExit(f"Regenerate {name} with python3 tools/boards.py")
        else:
            p.write_text(content, encoding="utf-8")
    print("64 boards / 95 segments / 5832 frames")
