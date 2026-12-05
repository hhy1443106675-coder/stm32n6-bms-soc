"""Unit and repository-integrity tests for stm32n6-bms-soc."""

import ast
import re
import sys
import unittest
from pathlib import Path
from unittest.mock import patch

import numpy as np

ROOT = Path(__file__).resolve().parent.parent
TRAINING_DIR = ROOT / "training"
FIRMWARE_DIR = ROOT / "firmware"

if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from training import check_env, common  # noqa: E402


class TestTrainingUtilities(unittest.TestCase):
    def test_create_sequences_shape_and_alignment(self):
        X = np.arange(50 * 5, dtype=np.float32).reshape(50, 5)
        y = np.linspace(0.0, 1.0, 50, dtype=np.float32)

        X_seq, y_seq = common.create_sequences(X, y, time_steps=30)
        self.assertEqual(X_seq.shape, (20, 30, 5))
        self.assertEqual(y_seq.shape, (20,))
        np.testing.assert_allclose(X_seq[0], X[:30])
        self.assertAlmostEqual(float(y_seq[0]), float(y[30]))

    def test_create_sequences_rejects_short_input(self):
        X = np.zeros((10, 5), dtype=np.float32)
        y = np.zeros(10, dtype=np.float32)
        with self.assertRaises(ValueError):
            common.create_sequences(X, y, time_steps=10)

    def test_format_c_macros_and_arrays(self):
        means = [0.71082, 0.752365, 0.672249, 0.71073, 1.96057]
        scales = [0.252053, 0.079167, 0.332353, 0.248663, 0.953496]

        macros = common.format_c_macros(means, scales)
        self.assertIn("#define V_MEAN      0.710820f", macros)
        self.assertIn("#define I_INT_SCALE 0.953496f", macros)

        arrays = common.format_c_arrays(means, scales)
        self.assertIn("const float MEAN_VALS[5] =", arrays)
        self.assertIn("const float STD_VALS[5]  =", arrays)

    def test_training_scripts_syntax_and_no_hardcoded_drive_paths(self):
        drive_pattern = re.compile(r"[A-Za-z]:\\\\|[A-Za-z]:/BMS")
        for py_file in sorted(TRAINING_DIR.glob("*.py")):
            source = py_file.read_text(encoding="utf-8")
            ast.parse(source, filename=str(py_file))
            self.assertIsNone(
                drive_pattern.search(source),
                f"Hardcoded local drive path found in {py_file.name}",
            )


class TestCheckEnv(unittest.TestCase):
    def test_check_file_exists(self):
        status, _ = check_env.check_file_exists(str(ROOT / "does_not_exist.txt"))
        self.assertEqual(status, "FAIL")

        status, size = check_env.check_file_exists(str(TRAINING_DIR / "check_env.py"))
        self.assertEqual(status, "OK")
        self.assertGreater(size, 0.0)

    def test_check_version_installed_cases(self):
        with patch.object(check_env, "get_pkg_version", return_value="1.24.3"):
            status, ver = check_env.check_version_installed("numpy", "numpy")
            self.assertEqual((status, ver), ("OK", "1.24.3"))

        with patch.object(check_env, "get_pkg_version", return_value="1.15.0"):
            status, ver = check_env.check_version_installed("numpy", "numpy")
            self.assertEqual((status, ver), ("FAIL", "1.15.0"))

        with patch.object(check_env, "get_pkg_version", return_value=None):
            status, ver = check_env.check_version_installed("numpy", "numpy")
            self.assertEqual((status, ver), ("FAIL", None))


class TestFirmwareIntegrity(unittest.TestCase):
    def test_firmware_variants_present_and_aligned(self):
        variants = ("SOC_N647", "SOC_N647_gru")
        required_macros = (
            "V_MEAN", "V_SCALE",
            "I_MEAN", "I_SCALE",
            "T_MEAN", "T_SCALE",
            "V_AVG_MEAN", "V_AVG_SCALE",
            "I_INT_MEAN", "I_INT_SCALE",
        )
        for name in variants:
            with self.subTest(variant=name):
                base = FIRMWARE_DIR / name
                main_c = base / "Appli" / "Core" / "Src" / "main.c"
                net_c = base / "Appli" / "X-CUBE-AI" / "App" / "network.c"
                ioc = base / "SOC_N647.ioc"
                self.assertTrue(main_c.is_file())
                self.assertTrue(net_c.is_file())
                self.assertTrue(ioc.is_file())

                code = main_c.read_text(encoding="utf-8")
                for macro in required_macros:
                    self.assertRegex(code, rf"#define\s+{macro}\s+[0-9.]+f")
                self.assertIn("ai_network_run", code)

        gru_code = (FIRMWARE_DIR / "SOC_N647_gru" / "Appli" / "Core" / "Src" / "main.c").read_text(
            encoding="utf-8"
        )
        self.assertRegex(gru_code, r"#define\s+TIME_STEPS\s+30")
        self.assertIn("test_dataset[20]", gru_code)


if __name__ == "__main__":
    unittest.main()
