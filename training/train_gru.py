"""Train a Conv1D + GRU temporal model for STM32N6 SOC estimation."""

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
    format_c_macros,
    load_soc_dataframe,
    save_scaler,
)


def parse_args(argv=None):
    parser = argparse.ArgumentParser(description="Train Conv1D+GRU BMS SOC estimator.")
    parser.add_argument(
        "--data",
        default="data/soc_data.csv",
        help="Path to input CSV with V, I, T, V_avg, I_integ, SOC columns",
    )
    parser.add_argument(
        "--model-out",
        default="artifacts/soc_model_gru.h5",
        help="Output path for trained Keras .h5 model",
    )
    parser.add_argument(
        "--scaler-out",
        default="artifacts/scaler_gru.pkl",
        help="Output path for fitted StandardScaler pickle",
    )
    parser.add_argument("--time-steps", type=int, default=DEFAULT_TIME_STEPS)
    parser.add_argument("--epochs", type=int, default=150)
    parser.add_argument("--batch-size", type=int, default=64)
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
    data_X = df[list(FEATURE_COLS)].values
    data_y = df[TARGET_COL].values

    scaler = StandardScaler()
    data_X_scaled = scaler.fit_transform(data_X)

    X_seq, y_seq = create_sequences(data_X_scaled, data_y, args.time_steps)
    X_train, X_test, y_train, y_test = train_test_split(
        X_seq, y_seq, test_size=0.2, random_state=args.seed, shuffle=True
    )

    print("=" * 52)
    print(f"TIME_STEPS={args.time_steps} (C input buffer: {args.time_steps * len(FEATURE_COLS)} floats)")
    print(format_c_macros(scaler.mean_, scaler.scale_))
    print("=" * 52)

    model = keras.Sequential([
        layers.InputLayer(input_shape=(X_train.shape[1], X_train.shape[2])),
        layers.Conv1D(filters=32, kernel_size=3, activation="relu", padding="same"),
        layers.GRU(64, return_sequences=False),
        layers.Dense(32, activation="relu"),
        layers.Dropout(0.2),
        layers.Dense(1, activation="linear"),
    ])
    model.compile(
        optimizer=keras.optimizers.Adam(learning_rate=0.001),
        loss="huber",
        metrics=["mae"],
    )

    callbacks = [
        keras.callbacks.ReduceLROnPlateau(
            monitor="val_loss", factor=0.5, patience=5, min_lr=1e-5, verbose=1
        ),
        keras.callbacks.EarlyStopping(
            monitor="val_loss", patience=15, restore_best_weights=True, verbose=1
        ),
    ]

    model.fit(
        X_train,
        y_train,
        epochs=args.epochs,
        batch_size=args.batch_size,
        validation_data=(X_test, y_test),
        callbacks=callbacks,
        verbose=1,
    )

    out_model = Path(args.model_out)
    out_model.parent.mkdir(parents=True, exist_ok=True)
    model.save(out_model)
    save_scaler(scaler, args.scaler_out)

    _, mae = model.evaluate(X_test, y_test, verbose=0)
    print(f"Saved model to {out_model} (Test MAE: {mae:.5f})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
