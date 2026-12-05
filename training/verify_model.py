"""Evaluate a trained DNN or GRU BMS SOC Keras model and plot error metrics."""

import argparse
from pathlib import Path
import sys

if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from training.common import (
    DEFAULT_TIME_STEPS,
    FEATURE_COLS,
    TARGET_COL,
    create_sequences,
    load_soc_dataframe,
)


def parse_args(argv=None):
    parser = argparse.ArgumentParser(description="Verify trained BMS SOC Keras model.")
    parser.add_argument("--data", default="data/soc_data.csv", help="Dataset CSV path")
    parser.add_argument("--model", default="artifacts/soc_model_gru.h5", help="Keras .h5 path")
    parser.add_argument(
        "--model-type",
        choices=("auto", "dnn", "gru"),
        default="auto",
        help="Input shape convention (2D for dnn, 3D sliding window for gru)",
    )
    parser.add_argument("--time-steps", type=int, default=DEFAULT_TIME_STEPS)
    parser.add_argument("--seed", type=int, default=42)
    parser.add_argument("--plot-out", default=None, help="Optional PNG path to save comparison plot")
    parser.add_argument("--no-show", action="store_true", help="Skip interactive plt.show()")
    return parser.parse_args(argv)


def main(argv=None) -> int:
    args = parse_args(argv)

    import matplotlib.pyplot as plt
    import numpy as np
    from sklearn.model_selection import train_test_split
    from sklearn.preprocessing import StandardScaler
    from tensorflow import keras

    df = load_soc_dataframe(args.data)
    X = df[list(FEATURE_COLS)].values
    y = df[TARGET_COL].values

    model = keras.models.load_model(args.model, compile=False)
    model_type = args.model_type
    if model_type == "auto":
        model_type = "gru" if len(model.input_shape) == 3 else "dnn"

    scaler = StandardScaler()
    if model_type == "gru":
        X_scaled = scaler.fit_transform(X)
        X_seq, y_seq = create_sequences(X_scaled, y, args.time_steps)
        _, X_test_in, _, y_test = train_test_split(
            X_seq, y_seq, test_size=0.2, random_state=args.seed, shuffle=True
        )
    else:
        X_train, X_test, _, y_test = train_test_split(
            X, y, test_size=0.2, random_state=args.seed
        )
        scaler.fit(X_train)
        X_test_in = scaler.transform(X_test)

    y_pred = model.predict(X_test_in, verbose=0).flatten()
    mae = float(np.mean(np.abs(y_test - y_pred)))
    max_error = float(np.max(np.abs(y_test - y_pred)))
    print(f"Model type: {model_type.upper()}")
    print(f"MAE:       {mae * 100:.3f}%")
    print(f"Max Error: {max_error * 100:.3f}%")

    plt.figure(figsize=(12, 5))
    plt.subplot(1, 2, 1)
    plt.plot(y_test, label="Ground Truth SOC", color="blue")
    plt.plot(y_pred, label="Predicted SOC", color="red", linestyle="--", alpha=0.7)
    plt.title(f"SOC Prediction ({model_type.upper()}) | MAE: {mae:.4f}")
    plt.xlabel("Sample Index")
    plt.ylabel("SOC")
    plt.legend()

    plt.subplot(1, 2, 2)
    error = y_test - y_pred
    plt.scatter(range(len(error)), error, alpha=0.3, color="purple", s=2)
    plt.axhline(y=0, color="black", linestyle="-")
    plt.axhline(y=0.01, color="green", linestyle="--")
    plt.axhline(y=-0.01, color="green", linestyle="--")
    plt.title("Prediction Error (Real - Pred)")
    plt.ylabel("Error")
    plt.ylim(-0.05, 0.05)
    plt.tight_layout()

    if args.plot_out:
        out_path = Path(args.plot_out)
        out_path.parent.mkdir(parents=True, exist_ok=True)
        plt.savefig(out_path, dpi=150)
        print(f"Saved comparison plot to {out_path}")
    if not args.no_show:
        plt.show()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
