"""Shared utilities for BMS SOC data loading, sequence windowing, and C macro export."""

from pathlib import Path
import pickle
from typing import Iterable, Sequence, Tuple

FEATURE_COLS: Tuple[str, ...] = ("V", "I", "T", "V_avg", "I_integ")
TARGET_COL: str = "SOC"
DEFAULT_TIME_STEPS: int = 30

C_MACRO_NAMES: Tuple[Tuple[str, str], ...] = (
    ("V_MEAN", "V_SCALE"),
    ("I_MEAN", "I_SCALE"),
    ("T_MEAN", "T_SCALE"),
    ("V_AVG_MEAN", "V_AVG_SCALE"),
    ("I_INT_MEAN", "I_INT_SCALE"),
)


def create_sequences(X, y, time_steps: int = DEFAULT_TIME_STEPS):
    """Build sliding-window sequences of shape (N - time_steps, time_steps, features)."""
    import numpy as np

    if time_steps < 1:
        raise ValueError("time_steps must be >= 1")
    if len(X) <= time_steps:
        raise ValueError(
            f"Need more than time_steps ({time_steps}) rows, got {len(X)}"
        )
    xs, ys = [], []
    for i in range(len(X) - time_steps):
        xs.append(X[i : i + time_steps])
        ys.append(y[i + time_steps])
    return np.asarray(xs), np.asarray(ys)


def load_soc_dataframe(csv_path: str | Path, feature_cols: Sequence[str] = FEATURE_COLS, target_col: str = TARGET_COL):
    """Load a BMS SOC CSV file, strip column whitespace, and validate required columns."""
    import pandas as pd

    path = Path(csv_path)
    if not path.is_file():
        raise FileNotFoundError(f"Dataset CSV not found: {path}")

    df = pd.read_csv(path)
    df.columns = df.columns.str.strip()
    required = list(feature_cols) + [target_col]
    missing = [col for col in required if col not in df.columns]
    if missing:
        raise ValueError(
            f"Missing required columns {missing}; available columns: {list(df.columns)}"
        )
    return df


def format_c_macros(means: Iterable[float], scales: Iterable[float]) -> str:
    """Format StandardScaler statistics as C #define constants for STM32 main.c."""
    mean_list = list(means)
    scale_list = list(scales)
    if len(mean_list) != len(C_MACRO_NAMES) or len(scale_list) != len(C_MACRO_NAMES):
        raise ValueError(f"Expected {len(C_MACRO_NAMES)} feature stats")

    lines = []
    for (mean_name, scale_name), mean_val, scale_val in zip(
        C_MACRO_NAMES, mean_list, scale_list
    ):
        lines.append(f"#define {mean_name:<11} {mean_val:.6f}f")
        lines.append(f"#define {scale_name:<11} {scale_val:.6f}f")
    return "\n".join(lines)


def format_c_arrays(means: Iterable[float], scales: Iterable[float]) -> str:
    """Format StandardScaler statistics as C float arrays."""
    mean_vals = ", ".join(f"{float(x):.6f}f" for x in means)
    scale_vals = ", ".join(f"{float(x):.6f}f" for x in scales)
    return (
        f"const float MEAN_VALS[{len(list(C_MACRO_NAMES))}] = {{ {mean_vals} }};\n"
        f"const float STD_VALS[{len(list(C_MACRO_NAMES))}]  = {{ {scale_vals} }};"
    )


def save_scaler(scaler, out_path: str | Path) -> Path:
    """Persist a fitted scikit-learn StandardScaler to disk."""
    path = Path(out_path)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("wb") as f:
        pickle.dump(scaler, f)
    return path


def load_scaler(scaler_path: str | Path):
    """Load a previously saved StandardScaler pickle."""
    path = Path(scaler_path)
    if not path.is_file():
        raise FileNotFoundError(f"Scaler file not found: {path}")
    with path.open("rb") as f:
        return pickle.load(f)
