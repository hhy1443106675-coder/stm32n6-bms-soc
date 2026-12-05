"""Environment self-check utility for the BMS SOC training toolchain."""

import argparse
import os
import re
import sys

PKG_MODULE_MAP = {
    "numpy": "numpy",
    "pandas": "pandas",
    "scikit-learn": "sklearn",
    "tensorflow": "tensorflow",
    "matplotlib": "matplotlib",
}

MIN_VERSION = {
    "numpy": "1.20",
    "pandas": "1.3",
    "scikit-learn": "1.0",
    "tensorflow": "2.10",
    "matplotlib": "3.5",
}


def get_pkg_version(module_name):
    """Return installed package version string, or None if unavailable."""
    try:
        if module_name == "tensorflow":
            import tensorflow as tf
            return tf.__version__
        mod = __import__(module_name)
        return getattr(mod, "__version__", None)
    except Exception:
        return None


def check_version_installed(package_name, module_name):
    """Compare installed package version against MIN_VERSION."""
    version = get_pkg_version(module_name)
    if version is None:
        return "FAIL", None
    try:
        nums = [int(x) for x in re.findall(r"\d+", version)]
        while len(nums) < 3:
            nums.append(0)
        req_nums = [int(x) for x in MIN_VERSION.get(package_name, "0").split(".")]
        req_nums += [0] * (3 - len(req_nums))
        if tuple(nums[:3]) >= tuple(req_nums[:3]):
            return "OK", version
        return "FAIL", version
    except Exception:
        return "OK", version


def check_file_exists(filepath):
    """Return (status, size_mb) for a given path."""
    try:
        if not os.path.exists(filepath):
            return "FAIL", 0.0
        size_mb = os.path.getsize(filepath) / (1024 * 1024)
        return "OK", size_mb
    except Exception:
        return "FAIL", 0.0


def main(argv=None):
    parser = argparse.ArgumentParser(description="BMS SOC toolchain environment check")
    parser.add_argument("--dir", default=".", help="Directory containing data/artifacts")
    args = parser.parse_args(argv)

    check_dir = os.path.abspath(args.dir)
    if not os.path.isdir(check_dir):
        print(f"[FAIL] Directory does not exist: {check_dir}")
        sys.exit(1)

    results = []
    py_ver = sys.version_info
    py_str = f"{py_ver.major}.{py_ver.minor}.{py_ver.micro}"
    results.append(("OK" if py_ver >= (3, 9) else "FAIL", f"Python {py_str}"))

    for pkg_name, mod_name in PKG_MODULE_MAP.items():
        status, version = check_version_installed(pkg_name, mod_name)
        detail = f"{pkg_name} {version}" if status == "OK" else f"{pkg_name} missing"
        results.append((status, detail))

    checked_files = (
        "soc_data.csv",
        "battery_soc_model.h5",
        "soc_model_gru.h5",
        "scaler_gru.pkl",
    )
    for fname in checked_files:
        status, size_mb = check_file_exists(os.path.join(check_dir, fname))
        detail = f"{fname}: {size_mb:.2f} MB" if status == "OK" else f"{fname}: missing"
        results.append((status, detail))

    fail_count = sum(1 for s, _ in results if s == "FAIL")
    for status, detail in results:
        print(f"[{status}] {detail}")
    sys.exit(1 if fail_count > 0 else 0)


if __name__ == "__main__":
    main()
