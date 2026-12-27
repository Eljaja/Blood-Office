#!/usr/bin/env python3
"""Render a branded, static GitHub star-history image for Blood Office.

Fetches real stargazer timestamps from the GitHub REST API and draws dark and
light PNG variants into docs/assets/. Designed to run locally or from a
scheduled GitHub Action using the built-in GITHUB_TOKEN.
"""

from __future__ import annotations

import argparse
import datetime as dt
import json
import os
import re
import subprocess
import sys
import urllib.error
import urllib.request
from pathlib import Path
from typing import Any

from PIL import Image, ImageDraw, ImageFont

REPO = "saboorsarem/Blood-Office"
WIDTH, HEIGHT = 1200, 640
SCALE = 2

THEMES = {
    "dark": {
        "bg": "#101018",
        "panel": "#171722",
        "border": "#2f2f40",
        "grid": "#2f2f40",
        "text": "#f3f4f8",
        "muted": "#a3aac0",
        "faint": "#7d8499",
        "accent": "#d62839",
        "fill": "#4a1c29",
        "dot": "#ffffff",
    },
    "light": {
        "bg": "#ffffff",
        "panel": "#f8f9fb",
        "border": "#dfe3ea",
        "grid": "#e5e7eb",
        "text": "#18181b",
        "muted": "#5b6472",
        "faint": "#8a93a3",
        "accent": "#d62839",
        "fill": "#f5dce0",
        "dot": "#ffffff",
    },
}


def credential_token() -> str:
    """Best-effort token lookup for local runs (GitHub Actions sets GITHUB_TOKEN)."""
    token = os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN")
    if token:
        return token
    try:
        data = "protocol=https\nhost=github.com\n\n"
        out = subprocess.check_output(
            ["git", "credential", "fill"], input=data.encode(), stderr=subprocess.DEVNULL
        ).decode()
        for line in out.splitlines():
            if line.startswith("password="):
                return line.split("=", 1)[1]
    except (OSError, subprocess.CalledProcessError):
        pass
    return ""


def fetch_stars(repo: str, token: str) -> list[dt.datetime]:
    url = f"https://api.github.com/repos/{repo}/stargazers?per_page=100"
    headers = {
        "Accept": "application/vnd.github.star+json",
        "User-Agent": "blood-office-star-history",
    }
    if token:
        headers["Authorization"] = f"Bearer {token}"

    stars: list[dt.datetime] = []
    while url:
        req = urllib.request.Request(url, headers=headers)
        try:
            with urllib.request.urlopen(req, timeout=30) as resp:
                page: list[dict[str, Any]] = json.load(resp)
                for item in page:
                    stamp = item.get("starred_at")
                    if stamp:
                        stars.append(dt.datetime.fromisoformat(stamp.replace("Z", "+00:00")))
                link = resp.headers.get("Link", "")
                match = re.search(r'<([^>]+)>;\s*rel="next"', link)
                url = match.group(1) if match else ""
        except urllib.error.HTTPError as exc:
            raise RuntimeError(
                f"GitHub API returned {exc.code} for {repo}; set GITHUB_TOKEN to raise rate limits"
            ) from exc
    stars.sort()
    return stars


def load_font(size: int, bold: bool = False) -> ImageFont.FreeTypeFont:
    candidates = (
        ["C:/Windows/Fonts/segoeuib.ttf", "C:/Windows/Fonts/segoeui.ttf"]
        if bold
        else ["C:/Windows/Fonts/segoeui.ttf"]
    )
    candidates += [
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
        if bold
        else "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/System/Library/Fonts/Supplemental/Arial Bold.ttf"
        if bold
        else "/System/Library/Fonts/Supplemental/Arial.ttf",
    ]
    for path in candidates:
        if Path(path).exists():
            return ImageFont.truetype(path, size)
    return ImageFont.load_default()


def pretty_axis(t: dt.datetime, span_days: float) -> str:
    if span_days <= 2:
        return t.astimezone(dt.timezone.utc).strftime("%b %d %H:%M")
    return t.astimezone(dt.timezone.utc).strftime("%b %d")


def render(theme_name: str, stars: list[dt.datetime], out_path: Path, logo: Path | None) -> None:
    c = THEMES[theme_name]
    s = SCALE
    W, H = WIDTH * s, HEIGHT * s
    img = Image.new("RGBA", (W, H), c["bg"])
    d = ImageDraw.Draw(img, "RGBA")

    f_title = load_font(34 * s, bold=True)
    f_sub = load_font(18 * s)
    f_axis = load_font(16 * s)
    f_label = load_font(20 * s, bold=True)
    f_foot = load_font(14 * s)

    x0, y0 = W - 2 * s, H - 2 * s
    d.rounded_rectangle((s, s, x0, y0), radius=16 * s, fill=c["panel"], outline=c["border"], width=s)

    # Brand header
    if logo and logo.exists():
        icon = Image.open(logo).convert("RGBA")
        icon.thumbnail((48 * s, 48 * s), Image.Resampling.LANCZOS)
        img.alpha_composite(icon, (44 * s, 40 * s))
        title_x = 108 * s
    else:
        title_x = 48 * s
    d.text((title_x, 40 * s), "Blood Office — Star history", font=f_title, fill=c["text"])
    d.text(
        (title_x, 84 * s),
        f"{REPO}  ·  {len(stars)} GitHub stars",
        font=f_sub,
        fill=c["muted"],
    )
    d.line((44 * s, 128 * s, (WIDTH - 44) * s, 128 * s), fill=c["border"], width=s)

    # Plot geometry
    left, right = 112 * s, (WIDTH - 70) * s
    top, bottom = 178 * s, (HEIGHT - 104) * s
    count = max(len(stars), 1)
    y_max = max(5, ((count + 4) // 5) * 5)
    if not stars:
        t_min = dt.datetime.now(dt.timezone.utc) - dt.timedelta(days=1)
        t_max = dt.datetime.now(dt.timezone.utc)
    else:
        t_min = stars[0]
        t_max = stars[-1]
        if t_max <= t_min:
            t_max = t_min + dt.timedelta(hours=1)
        pad = (t_max - t_min) * 0.04
        t_min -= pad
        t_max += pad
    span = (t_max - t_min).total_seconds()

    def x_at(t: dt.datetime) -> float:
        return left + (t - t_min).total_seconds() / span * (right - left)

    def y_at(value: int) -> float:
        return bottom - value / y_max * (bottom - top)

    # Grid + y ticks
    step = max(1, y_max // 4)
    ticks = list(range(0, y_max + 1, step))
    if ticks[-1] != y_max:
        ticks.append(y_max)
    for val in ticks:
        y = y_at(val)
        d.line((left, y, right, y), fill=c["grid"], width=s)
        label = str(val)
        box = d.textbbox((0, 0), label, font=f_axis)
        d.text((left - 16 * s - (box[2] - box[0]), y - (box[3] - box[1]) / 2), label, font=f_axis, fill=c["faint"])

    # X ticks (5 evenly-spaced timestamps)
    span_days = span / 86400
    for i in range(5):
        frac = i / 4
        t = t_min + dt.timedelta(seconds=span * frac)
        x = left + frac * (right - left)
        d.line((x, bottom, x, bottom + 6 * s), fill=c["grid"], width=s)
        label = pretty_axis(t, span_days)
        box = d.textbbox((0, 0), label, font=f_axis)
        d.text((x - (box[2] - box[0]) / 2, bottom + 12 * s), label, font=f_axis, fill=c["faint"])

    d.line((left, top, left, bottom), fill=c["muted"], width=s)
    d.line((left, bottom, right, bottom), fill=c["muted"], width=s)
    xlabel = "Date (UTC)"
    box = d.textbbox((0, 0), xlabel, font=f_axis)
    d.text(((left + right) / 2 - (box[2] - box[0]) / 2, bottom + 42 * s), xlabel, font=f_axis, fill=c["muted"])
    ylabel = "GitHub Stars"
    d.text((left - 52 * s, top - 30 * s), ylabel, font=f_axis, fill=c["muted"])

    # Cumulative step curve + soft area fill
    if stars:
        points: list[tuple[float, float]] = [(x_at(t_min), y_at(0))]
        for idx, t in enumerate(stars, start=1):
            x = x_at(t)
            points.append((x, y_at(idx - 1)))
            points.append((x, y_at(idx)))
        points.append((x_at(t_max), y_at(count)))
        poly = points + [(points[-1][0], bottom), (points[0][0], bottom)]
        d.polygon(poly, fill=c["fill"])
        d.line(points, fill=c["accent"], width=4 * s, joint="curve")
        for idx, t in enumerate(stars, start=1):
            x, y = x_at(t), y_at(idx)
            d.ellipse((x - 3 * s, y - 3 * s, x + 3 * s, y + 3 * s), fill=c["accent"])
        lx, ly = x_at(stars[-1]), y_at(count)
        d.ellipse((lx - 7 * s, ly - 7 * s, lx + 7 * s, ly + 7 * s), fill=c["dot"], outline=c["accent"], width=3 * s)
        badge = str(count)
        bbox = d.textbbox((0, 0), badge, font=f_label)
        bw, bh = bbox[2] - bbox[0], bbox[3] - bbox[1]
        bx, by = lx - bw - 18 * s, ly - bh - 14 * s
        d.rounded_rectangle((bx, by - 6 * s, lx - 6 * s, by + bh + 8 * s), radius=6 * s, fill=c["accent"])
        d.text((bx + 6 * s, by - 2 * s), badge, font=f_label, fill="#ffffff")

    updated = dt.datetime.now(dt.timezone.utc).strftime("%Y-%m-%d %H:%M UTC")
    d.text(
        (44 * s, H - 44 * s),
        f"Generated from GitHub stargazers · updated {updated}",
        font=f_foot,
        fill=c["faint"],
    )

    out_path.parent.mkdir(parents=True, exist_ok=True)
    img.convert("RGB").resize((WIDTH, HEIGHT), Image.Resampling.LANCZOS).save(out_path, "PNG", optimize=True)
    print(f"wrote {out_path}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", default=REPO)
    parser.add_argument("--token", default=None)
    parser.add_argument("--out-dir", default="docs/assets")
    args = parser.parse_args()

    token = args.token or credential_token()
    stars = fetch_stars(args.repo, token)
    print(f"{args.repo}: {len(stars)} stars")
    out_dir = Path(args.out_dir)
    logo = Path("docs/assets/icon-64.png")
    render("dark", stars, out_dir / "star-history-dark.png", logo)
    render("light", stars, out_dir / "star-history-light.png", logo)
    return 0


if __name__ == "__main__":
    sys.exit(main())
