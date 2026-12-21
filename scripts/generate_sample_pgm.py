import argparse
import os


def generate_pgm(path: str, width: int, height: int, mode: str = "mixed") -> None:
    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    header = f"P5\n{width} {height}\n255\n".encode("ascii")

    row_bytes = bytearray(width)
    with open(path, "wb") as f:
        f.write(header)
        for y in range(height):
            if mode == "hotspot":
                # 80% dark background (pixel = 0), 20% gradient strip
                if y < int(height * 0.8):
                    f.write(bytes(width))
                    continue
            for x in range(width):
                row_bytes[x] = (x * 3 + y * 5) & 0xFF
            f.write(row_bytes)

    size_mb = os.path.getsize(path) / (1024 * 1024)
    print(f"[PGM] Generated {path} ({width}x{height}, {size_mb:.2f} MB)")


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate P5 8-bit grayscale PGM sample images.")
    parser.add_argument("--out", default="data/sample_small.pgm", help="Output PGM path")
    parser.add_argument("--width", type=int, default=256, help="Image width")
    parser.add_argument("--height", type=int, default=256, help="Image height")
    parser.add_argument("--large", action="store_true", help="Generate 8000x8000 (~64 MB) benchmark image")
    parser.add_argument("--mode", choices=["mixed", "hotspot"], default="mixed")
    args = parser.parse_args()

    if args.large:
        generate_pgm("data/sample_large.pgm", 8000, 8000, args.mode)
    else:
        generate_pgm(args.out, args.width, args.height, args.mode)


if __name__ == "__main__":
    main()
