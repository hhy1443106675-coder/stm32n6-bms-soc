"""Train a lightweight 5->24->12->1 DNN model for STM32N6 SOC estimation."""

import argparse
from pathlib import Path
import sys

if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from training.common import (
    FEATURE_COLS,
    TARGET_COL,
    format_c_macros,
    load_soc_dataframe,
    save_scaler,
)


def parse_args(argv=None):
    parser = argparse.ArgumentParser(description="Train DNN BMS SOC estimator.")
    parser.add_argument(
        "--data",
        default="data/soc_data.csv",
        help="Path to input CSV with V, I, T, V_avg, I_integ, SOC columns",
    )
    parser.add_argument(
        "--model-out",
        default="artifacts/battery_soc_model.h5",
        help="Output path for trained Keras .h5 model",
    )
    parser.add_argument(
        "--scaler-out",
        default="artifacts/scaler_dnn.pkl",
        help="Output path for fitted StandardScaler pickle",
    )
    parser.add_argument("--epochs", type=int, default=100)
    parser.add_argument("--batch-size", type=int, default=32)
    parser.add_argument("--seed", type=int, default=42)
    return parser.parse_args(argv)


def main(argv=None) -> int:
    args = parse_args(argv)

    import numpy as np
    import tensorflow as tf
    from sklearn.model_selection import train_test_split
    from sklearn.preprocessing import StandardScaler
    from tensorflow import keras
    from tensorflow.keras import layers

    np.random.seed(args.seed)
    tf.random.set_seed(args.seed)

    df = load_soc_dataframe(args.data)
    X = df[list(FEATURE_COLS)].values
    y = df[TARGET_COL].values

    X_train, X_test, y_train, y_test = train_test_split(
        X, y, test_size=0.2, random_state=args.seed
    )

    scaler = StandardScaler()
    X_train_scaled = scaler.fit_transform(X_train)
    X_test_scaled = scaler.transform(X_test)

    print("=" * 52)
    print("STM32 C Normalization Constants (copy to main.c):")
    print("=" * 52)
    print(format_c_macros(scaler.mean_, scaler.scale_))
    print("=" * 52)

    model = keras.Sequential([
        layers.InputLayer(input_shape=(len(FEATURE_COLS),)),
        layers.Dense(24, activation="relu"),
        layers.Dense(12, activation="relu"),
        layers.Dense(1, activation="linear"),
    ])
    model.compile(optimizer="adam", loss="mse", metrics=["mae"])

    model.fit(
        X_train_scaled,
        y_train,
        epochs=args.epochs,
        batch_size=args.batch_size,
        validation_data=(X_test_scaled, y_test),
        verbose=1,
    )

    out_model = Path(args.model_out)
    out_model.parent.mkdir(parents=True, exist_ok=True)
    model.save(out_model)
    save_scaler(scaler, args.scaler_out)

    _, mae = model.evaluate(X_test_scaled, y_test, verbose=0)
    print(f"Saved model to {out_model} (Test MAE: {mae:.5f})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
