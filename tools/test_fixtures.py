from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[1]

exe = root / "build/debug/avryj-printshop-cli"
fixtures = root / "tests/fixtures/pmw"

expected = {
    "0_blank.sig": "",
    "1_A.sig": "a\n",
    "2_A_Vertical.sig": "a\n",
    "3_A_Horizontal+Vertical.sig": "a\n",
    "4_b.sig": "b\n",
    "5_b_different font.sig": "b\n",
    "6_b_larger font.sig": "b\n",
    "7_b_red.sig": "b\n",
    "8_b_rotated.sig": "b\n",
    "9_b_horizontal.sig": "b\n",
    "10_rectangle.sig": "",
    "11_bmp_helmet.sig": "",
    "12_image_jpg.sig": "",
    "13_different_blank.sig": "",
    "14_samesecondblank butitgotsavedagain_.sig": "",
    "CONSUME.sig": "consume comprar " * 288 + "\n",
}

failures = 0

for name, expected_text in expected.items():
    result = subprocess.run(
        [str(exe), str(fixtures / name), "--text"],
        capture_output=True,
        text=True,
        encoding="utf-8",
    )

    passed = (
        result.returncode == 0
        and result.stdout == expected_text
    )

    if passed:
        print(f"[PASS] {name}")
    else:
        failures += 1
        print(f"[FAIL] {name}")
        print(f"  stderr: {result.stderr}")
        print(f"  expected: {expected_text[:100]!r}")
        print(f"  actual:   {result.stdout[:100]!r}")

print()
print(f"{len(expected) - failures}/{len(expected)} passed")

raise SystemExit(bool(failures))
