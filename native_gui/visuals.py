"""Direct-drawing colour and geometry helpers for the DIND Canvas UI."""
def mix_colour(left: str, right: str, amount: float) -> str:
    def channels(value):
        raw = value.removeprefix("#")
        if len(raw) != 6:
            raise ValueError("expected #RRGGBB")
        return tuple(int(raw[i:i + 2], 16) for i in (0, 2, 4))
    t = max(0.0, min(1.0, float(amount)))
    a, b = channels(left), channels(right)
    return "#" + "".join(f"{round(x + (y - x) * t):02x}" for x, y in zip(a, b))


def rounded_points(x0, y0, x1, y1, radius=7):
    r = min(radius, max(2, (x1 - x0) / 2), max(2, (y1 - y0) / 2))
    return [x0+r,y0, x1-r,y0, x1,y0+r, x1,y1-r,
            x1-r,y1, x0+r,y1, x0,y1-r, x0,y0+r]
