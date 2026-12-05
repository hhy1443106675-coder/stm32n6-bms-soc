"""Export fitted StandardScaler statistics as C constants for STM32 firmware."""

import argparse
from pathlib import Path
import sys

if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from training.common import format_c_arrays, format_c_macros, load_scaler


def parse_args(argv=None):
    parser = argparse.ArgumentParser(description="Export scaler.pkl to C constants.")
    parser.add_argument(
        "--scaler",
        default="artifacts/scaler_gru.pkl",
        help="Path to saved StandardScaler pickle",
    )
    parser.add_argument(
        "--format",
        choices=("macros", "arrays", "both"),
        default="both",
        help="C output format",
    )
    return parser.parse_args(argv)


def main(argv=None) -> int:
    args = parse_args(argv)
    scaler = load_scaler(args.scaler)
    if args.format in ("macros", "both"):
        print(format_c_macros(scaler.mean_, scaler.scale_))
    if args.format == "both":
        print()
    if args.format in ("arrays", "both"):
        print(format_c_arrays(scaler.mean_, scaler.scale_))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
